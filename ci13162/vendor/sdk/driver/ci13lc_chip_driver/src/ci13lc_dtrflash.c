#include "ci_dtrflash.h"
#include "ci_system.h"
#include "ci_dma.h"
#include "romlib_api.h"

#if (0)
extern void dma_channel0_lock(void);
extern void dma_channel0_unlock(void *xHigherPriorityTaskWoken);
#define DMAC_CHANNEL0_LOCK()          dma_channel0_lock();
#define DMAC_CHANNEL0_UNLOCK()        dma_channel0_unlock(NULL);
#else
#define DMAC_CHANNEL0_LOCK()          do{}while(0);
#define DMAC_CHANNEL0_UNLOCK()        do{}while(0);
#endif

#define SPIC_TIMEOUT                  (5000)
#define SPIC_FIFO_ADDR                (0x50000000)    /*cpu accesses this address in FLASH normal mode, dma accesses this address in XIP mode, dma accesses this address in FLASH normal mode*/
#define SPIC_DMA_FIFO_ADDR            (0x60000000)    //dma accesses this address in FLASH normal mode

#define SPIC_CS_HIGH_CYCLE            (1)
#define SPIC_CS_LOW_CYCLE             (1)

#define SPIC_WFIFO_AMFULL_LEVEL       (60)
#define SPIC_RFIFO_AMEMPTY_LEVEL      (30)
#define SPIC_RFIFO_AMFULL_LEVEL       (2)

#define STATE_REG_GM_DONE_INT         (0x1 << 3)

#define SPIC_CMD_SIZE                 (1)
#define SPIC_CMD_EN                   (1)
#define SPIC_PREFETCH_EN              (1)      

static uint8_t spi_dma_buf[512];      /* DMA access */

static uint32_t global_flash_sel = 0;     
static uint32_t global_addr_size = 0;     
DMACChannelx dmachanel = DMACChannel0;

typedef enum/*!< Function: Relationship between flash fifo clock and sram clock frequency */
{
    RAM_CLK_MD_0 = 0,/*!< Function: same frequency */
    RAM_CLK_MD_2 = 1,/*!< Function: 2-way frequency */
    RAM_CLK_MD_4 = 2,/*!< Function: 4-way frequency */
}ram_clk_md_t;

typedef volatile struct spic_register
{
    uint32_t globe_cfg;/*!< Attribute: RW Offset: 0x00 Bit Width: 32 Function: Global Configuration Register 0 */
    uint32_t globe1_cfg;/*!< Attribute: RW Offset: 0x04 Bit Width: 32 Function: Global Configuration Register 1 */
    uint32_t rx_clk_cfg;/*!< Attribute: RW offset: 0x08 Bit width: 32 Function: Receive clock configuration register */
    uint32_t addr_mask_cfg;/*!< Attribute: RW Offset: 0x0C Bit width: 32 Function: Address MASK register */
    /*!< Function: addr_mask[x]: 1 = nomask, 0 = mask; Example:
    The device size is 16MB, the effective address of the device is 24bit, addr_mask = 16'h00FF;
    The device size is 32MB, the effective address of the device is 25bit, addr_mask = 16'h01FF; */
    uint32_t gm_cfg;/*!< Attribute: RW Offset: 0x10 Bit Width: 32 Function: General Mode Configuration Register 0 */
    uint32_t gm1_cfg;/*!< Attribute: RW Offset: 0x14 Bit Width: 32 Function: General Mode Configuration Register 1 */
    uint32_t gm_addr_cfg;/*!< Attribute: RW Offset: 0x18 Bit width: 32 Function: General mode read and write address */
    uint32_t gm_data_szie_cfg;/*!< Attribute: RW Offset: 0x1C Bit Width: 32 Function: General Mode Data Size Configuration Register */
    uint32_t rd_cfg;/*!< Attribute: RW Offset: 0x20 Bit width: 32 Function: Read operation mode configuration register 0 */
    uint32_t rd1_cfg;/*!< Attribute: RW Offset: 0x24 Bit width: 32 Function: Read operation mode configuration register 1 */
    uint32_t wr_cfg;/*!< Attribute: RW Offset: 0x28 Bit width: 32 Function: Write operation mode configuration register 0 (for PSRAM) */
    uint32_t wr1_cfg;/*!< Attribute: RW Offset: 0x2C Bit width: 32 Function: Write operation mode configuration register 1 (for PSRAM) */
    uint32_t fifo_level_cfg;/*!< Attribute: RW Offset: 0x30 Bit width: 32 Function: FIFO waterline configuration register */
    uint32_t rw_data0_cfg;/*!< Attribute: RW Offset: 0x34 Bit width: 32 Function: Read and write data register 0 */
    uint32_t rw_data1_cfg;/*!< Attribute: RW Offset: 0x38 Bit width: 32 Function: Read and write data register 1 */
    uint32_t int_ctrl_cfg;/*!< Attribute: RW Offset: 0x3C Bit width: 32 Function: Interrupt control register */
    uint32_t state_reg;/*!< Attribute: RO Offset: 0x40 Bit width: 32 Function: Status register */
}spic_register_t,*spic_register_p;

typedef struct
{
    /*======gm&xip=======*/
    spic_base_config_t base_config;
    /*========gm=========*/
    uint32_t gm_data_size;
    uint32_t gm_write_en;
    uint32_t gm_read_en;
    uint32_t gm_dma_en;
    uint32_t gm_data_store_md;  /*Read and write data storage mode: 0, fifo; 1, rw_data_reg*/
}spic_config_t,*spic_config_p;

/**
 * @brief Switch the flash clock frequency division
 */
void spic_change_clk(uint32_t spic_base,flash_clk_div_t clk)
{
    spic_register_p spic = (spic_register_p)spic_base;
    spic->globe_cfg &= ~(0x3 << 0);
    spic->globe_cfg |= (clk << 0);
}

/**
 * @brief Wait for spic to be free
 *
 * @return int32_t 0: Success; 1: Failure;
 */
static int32_t spic_wait_idle(uint32_t spic_base)
{
    spic_register_p spic = (spic_register_p)spic_base;
    //uint32_t timeout_arbt = SPIC_TIMEOUT;
    uint32_t timeout_main_ctrl = SPIC_TIMEOUT;
    //while((spic->state_reg & (0x1 << 7))  && timeout_arbt--);
    while((spic->state_reg & (0x1 << 8)) && timeout_main_ctrl--);
    //if((0 == timeout_arbt) || (0 == timeout_main_ctrl))
    if(0 == timeout_main_ctrl)
    {
        return -1;
    }
    return 0;
}

/**
 * @brief spicIs it possible to switch modes?
 *
 * @return int32_t 0: Success; 1: Failure;
 */
static int32_t spic_ready_change_mode(uint32_t spic_base)
{
    spic_register_p spic = (spic_register_p)spic_base;
    if(spic_wait_idle(spic_base))
    {
        return -1;
    }
    /*The mode must be switched by always enabling it to be turned off.*/
    spic->gm_cfg &= ~(0x1 << 0);
    spic->rd_cfg &= ~(0x1 << 0);
    //spic->wr_cfg &= ~(0x1 << 0);
    if(spic_wait_idle(spic_base))
    {
        return -2;
    }
    return 0;
}

/**
 * @brief Common mode configuration
 *
 * @param config Configuration structure pointer
 * @return int32_t 0: Success; 1: Failure;
 */
static int32_t spic_general_mode_config(uint32_t spic_base,spic_config_p config)
{
    spic_register_p spic = (spic_register_p)spic_base;
    spic_base_config_p base_config = &(config->base_config);
    volatile uint32_t value = spic->gm_cfg;
    if((base_config->cmd0 == 0x00) || ((0x00 == base_config->cmd0) && (0x00 == base_config->cmd1)))
    {
        return -1;
    }
    if(spic_ready_change_mode(spic_base))
    {
        return -2;
    }
	/*gm_cfg, address mode and command mode are the same*/
	value &= ~((0xF << 2) | (0xF << 7) | (0xF << 15) | (0x1 << 20));
    value = ((base_config->cmd_md << 2) | (base_config->cmd_md << 7) | 
             (base_config->data_md << 15) | (global_flash_sel << 20));
    spic->gm_cfg = value;
    /*gm1_cfg*/
    value = ((base_config->cmd0 << 0) | (base_config->cmd1 << 8) | 
             ((global_addr_size - 1) << 24) | ((SPIC_CMD_SIZE - 1) << 26));
    spic->gm1_cfg = value;

    spic->gm_addr_cfg = base_config->addr;
    spic->gm_data_szie_cfg = config->gm_data_size;
    /*gm_cfg*/
    value = spic->gm_cfg;
	value &= ~((0x1 << 1) | (0x1 << 1) | (0x1 << 12) | (0x1 << 13) | (0x1 << 14) | (0x1 << 21) | 
	           (0x1 << 1) | (0x1 << 23) | (0x1F << 24));
    value |= ((SPIC_CMD_EN << 1) | (base_config->addr_en << 6) | (base_config->dummy_en << 12) |
              (config->gm_read_en << 13) | (config->gm_write_en << 14) | (config->gm_dma_en << 21) | 
              (config->gm_data_store_md << 23) | ((base_config->dummy - 1) << 24));
    spic->gm_cfg = value;
    /*Always enable it and open it last.*/
    spic->gm_cfg |= (0x1 << 0);
    return 0;
}

/**
 * @brief XIPConfiguration
 *
 * @param config Configuration structure pointer
 * @return int32_t 0: Success; 1: Failure;
 */
int32_t spic_xip_config(uint32_t spic_base,spic_base_config_p base_config)
{
    spic_register_p spic = (spic_register_p)spic_base;
    volatile uint32_t value = spic->rd_cfg;
    if(spic_ready_change_mode(spic_base))
    {
        return -1;
    }
    /*rd_cfg, address mode and command mode are the same*/
    value &= ~((0x1 << 1) | (0xF < 2) | (0xF << 4) | (0x1 << 11) | (0xF << 12) | (0x1 << 16) | 
	           (0x1F << 17) | (0x1 << 22));
    value = ((SPIC_CMD_EN << 1) | (base_config->cmd_md << 2) | (base_config->cmd_md << 6) | 
             (base_config->dummy_en << 11) | (base_config->data_md << 12) | (global_flash_sel << 16) | 
             ((base_config->dummy - 1) << 17) | (SPIC_PREFETCH_EN << 22));
    spic->rd_cfg = value;
    /*rd1_cfg*/
    value = ((base_config->cmd0 << 0) | (base_config->cmd1 << 8) | 
             ((global_addr_size - 1) << 24) | ((SPIC_CMD_SIZE - 1) << 26));
    spic->rd1_cfg = value;
    /*Always enable it and open it last.*/
    spic->rd_cfg |= (0x1 << 0);
    return 0;
}

/**
 * @brief spicSend command to flash
 *
 * @param spic_base_config Configuration structure pointer
 * @return int32_t 0: Success; 1: Failure;
 */
int32_t spic_cmd(uint32_t spic_base,spic_base_config_p spic_base_config)
{
    spic_config_t config = {0};
    memcpy(&config,spic_base_config,sizeof(spic_base_config_t));
    return spic_general_mode_config(spic_base,&config);
}

/**
 * @brief spicRead data from flash using CPU
 *
 * @param spic_base_config Configuration structure pointer
 * @param read_data data pointer
 * @param read_len Data length
 * @return int32_t 0: Success; 1: Failure;
 */
int32_t spic_read_by_cpu(uint32_t spic_base,spic_base_config_p spic_base_config,uint8_t* read_data,uint32_t read_len)
{
	uint32_t data_reg[2] = {0};
    spic_register_p spic = (spic_register_p)spic_base;
    spic_config_t config = {0};
    memcpy(&config,spic_base_config,sizeof(spic_base_config_t));
    config.gm_data_size = (read_len+3) & (~3);
    if(read_len <= 8)
	{
    	config.gm_data_store_md = 1;
	}
    config.gm_read_en = 1;
    spic->state_reg |= STATE_REG_GM_DONE_INT;
    //spic->gm_cfg |= (0x1 << 22);
    if(spic_general_mode_config(spic_base,&config))
    {
        return -1;
    }
    if(read_len > 8)
    {
    	memcpy(read_data,(void *)SPIC_FIFO_ADDR,(read_len/4)*4);
    }
    while(!(spic->state_reg & STATE_REG_GM_DONE_INT));
    spic->state_reg |= STATE_REG_GM_DONE_INT;
    if(read_len <= 8)
    {
    	data_reg[0] =  spic->rw_data0_cfg;
		data_reg[1] = spic->rw_data1_cfg;
		// spic->rw_data0_cfg = 0xFFFFFFFF;
		// spic->rw_data1_cfg = 0xFFFFFFFF;
		// data_reg[0] = ((data_reg[0]&0xFF)<< 24)|((data_reg[0]&0xFF00)<<8)|((data_reg[0]&0xFF0000)>>8)|((data_reg[0]&0xFF000000)>>24);
		// data_reg[1] = ((data_reg[1]&0xFF)<< 24)|((data_reg[1]&0xFF00)<<8)|((data_reg[1]&0xFF0000)>>8)|((data_reg[1]&0xFF000000)>>24);
		memcpy(read_data,data_reg,read_len);
    }
    if(spic_wait_idle(spic_base))
    {
        return -2;
    }
    return 0;
}

/**
 * @brief spicWrite data to flash using CPU
 *
 * @param spic_base_config Configuration structure pointer
 * @param write_data data pointer
 * @param write_len Data length
 * @return int32_t 0: Success; 1: Failure;
 */
int32_t spic_write_by_cpu(uint32_t spic_base,spic_base_config_p spic_base_config,uint8_t* write_data,uint32_t write_len)
{
	uint32_t data_reg[2] = {0};
    spic_register_p spic = (spic_register_p)spic_base;
    spic_config_t config = {0};
    //spic->gm_cfg |= (0x1 << 22);
    memcpy(&config,spic_base_config,sizeof(spic_base_config_t));
    if(write_len > 8)
    {
        config.gm_data_size = (write_len/4)*4;
    }
    else
	{
        config.gm_data_size = write_len;
    	config.gm_data_store_md = 1;
    	memcpy(data_reg,write_data,write_len);
    	spic->rw_data0_cfg = ((data_reg[0]&0xFF)<< 24) | ((data_reg[0]&0xFF00)<<8) |
                             ((data_reg[0]&0xFF0000)>>8) | ((data_reg[0]&0xFF000000)>>24);
    	spic->rw_data1_cfg = ((data_reg[1]&0xFF)<< 24) | ((data_reg[1]&0xFF00)<<8) |
                             ((data_reg[1]&0xFF0000)>>8) | ((data_reg[1]&0xFF000000)>>24);
	}
    config.gm_write_en = 1;
    if(spic_general_mode_config(spic_base,&config))
    {
        return -1;
    }
    if(write_len > 8)
    {
    	memcpy((void *)SPIC_FIFO_ADDR,write_data,(write_len/4)*4);
    }
    while(!(spic->state_reg & STATE_REG_GM_DONE_INT));
    spic->state_reg |= STATE_REG_GM_DONE_INT;
    if(spic_wait_idle(spic_base))
    {
        return -2;
    }
    return 0;
}

/**
 * @brief spicWrite/read data in flash using DMA
 *
 * @param spic_base_config Configuration structure pointer
 * @param data data pointer
 * @param len Data length
 * @param flag Read and write flag
 * @return int32_t 0: Success; 1: Failure;
 */
int32_t spic_readwrite_by_dma(uint32_t spic_base,spic_base_config_p spic_base_config,uint8_t* data,uint32_t len,flash_flag_t flag)
{
    spic_register_p spic = (spic_register_p)spic_base;
    spic_config_t config = {0};
    memcpy(&config,spic_base_config,sizeof(spic_base_config_t));
    dma_config_t dam_config = {0};

    dam_config.srcaddr = (uint32_t)spi_dma_buf;
    dam_config.destaddr = SPIC_DMA_FIFO_ADDR;
    config.gm_data_size = (len/4)*4;
    config.gm_dma_en = 1;
    if(FLASH_FLAG_READ == flag)
    {
        config.gm_read_en = 1;
        dam_config.srcaddr = SPIC_DMA_FIFO_ADDR;
        dam_config.destaddr = (uint32_t)spi_dma_buf;
        dam_config.flowctrl = P2M_DMA;
    }
    else
    {
        config.gm_write_en = 1;
        memcpy(spi_dma_buf,data,len);
        dam_config.flowctrl = M2P_DMA;
    }

    /*Configure DMA*/
    #if SPIC_DMA_MODEFI
    DMAC_CHANNEL0_LOCK();
    spic_dma_transfer_config(srcaddr, destaddr, len / 4);
    #else
    dam_config.busrtsize = BURSTSIZE1;
    dam_config.transferwidth = TRANSFERWIDTH_32b;
    dam_config.transfersize = len / 4;
    DMAC_CHANNEL0_LOCK();
    spic_dma_config(dmachanel,&dam_config);
    #endif

    if(FLASH_FLAG_READ == flag)
    {
        spic->state_reg |= STATE_REG_GM_DONE_INT;
    }
    spic->gm_cfg &= ~(0x1 << 22);
    if(spic_general_mode_config(spic_base,&config))
    {
        return -1;
    }
    while(!(spic->state_reg & STATE_REG_GM_DONE_INT));
    spic->state_reg |= STATE_REG_GM_DONE_INT;
    if(spic_wait_idle(spic_base))
    {
        return -2;
    }
    if(RETURN_ERR == wait_dma_translate_flag(dmachanel,SPIC_TIMEOUT))
    {
        DMAC_CHANNEL0_UNLOCK();
        return -3;
    }
    DMAC_CHANNEL0_UNLOCK();

    if(FLASH_FLAG_READ == flag)
    {
        memcpy(data,spi_dma_buf,(len/4)*4);
    }
    return 0;
}

/**
 * @brief spicController initialization
 *
 * @param init Initialization structure
 * @return int32_t 0: Success; 1: Failure;
 */
int32_t spic_init(uint32_t spic_base,spic_init_p init)
{
    spic_register_p spic = (spic_register_p)spic_base;
    //Configure globe_cfg register
    spic->globe_cfg = ((init->flash_clk_div << 0) | (RAM_CLK_MD_0 << 2));
    //flash_clk_bypass
    #if FLASH_F_SAME_AS_IP_CORE
    spic->globe_cfg |= (0x1 << 13);
    #endif
    //Configure globe_cfg1 register
    spic->globe1_cfg = ((0x1 << 1) | (SPIC_CS_HIGH_CYCLE << 11) | (SPIC_CS_LOW_CYCLE << 14));
    //Configure rx_clk_cfg register
    spic->rx_clk_cfg = ((DELAY_LINE << 4) | (RX_NAGE_SAMPLE << 21));
    //In non-DTR mode, the receive clock uses falling edge sampling
    #if FLASH_F_SAME_AS_IP_CORE
    spic->rx_clk_cfg |= (0x1 << 21);
    #endif
    //Configure addr_mask_cfg register
    spic->addr_mask_cfg = 0xfc0;     /*8M is equipped with 0xf80, 4M is equipped with 0xfc0, this configuration will affect the use of xip mode*/
    //Configure the int_ctrl_cfg register
    spic->int_ctrl_cfg = 0;
    //Configure fifo_level_cfg register
    spic->fifo_level_cfg = ((SPIC_WFIFO_AMFULL_LEVEL << 0) | (SPIC_RFIFO_AMEMPTY_LEVEL << 7) | (SPIC_RFIFO_AMFULL_LEVEL << 13));
    //Save configuration information
    global_flash_sel = init->flash_sel;
    global_addr_size = init->addr_size;
    return 0;
}

/**
 * @brief flashclock phase modulation
 *
 * @param tx_shift Offset X core_clk, note that X must be less than the frequency multiple of core_clk and flash_clk (less than half of the multiple in dtr mode)
 * @param tx_nege_en When configured to 1, the shift is shifted backward by half a core_clk cycle.
 * @param rx_shift Offset X core_clk, note that X must be less than the frequency multiple of core_clk and flash_clk (less than half of the multiple in dtr mode)
 * @param rx_nege_en When configured to 1, the shift is shifted backward by half a core_clk cycle.
 * @return int32_t 0: Success; 1: Failure;
 */
int32_t spic_clk_phase_set(uint32_t spic_base,uint32_t tx_shift,uint32_t tx_nege_en,uint32_t rx_shift,uint32_t rx_nege_en)
{
    spic_register_p spic = (spic_register_p)spic_base;
    uint32_t max_shift = 2 * ((spic->globe_cfg & 0x3) + 1);
    md_sel_t mode = (spic->gm_cfg & 0x3C) >> 2;
    if(mode > MD_SEL_RESERVED_2)
    {
        max_shift /= 2;
    }
    if((tx_shift > max_shift) || (rx_shift > max_shift))
    {
        return -1;
    }
    if(mode > MD_SEL_RESERVED_2)
    {
        spic->globe_cfg &= ~(0xF << 8);
        spic->globe_cfg |= (tx_shift << 8) | (tx_nege_en << 11);
    }
    else
    {
        spic->globe_cfg &= ~(0xF << 4);
        spic->globe_cfg |= (tx_shift << 4) | (tx_nege_en << 7);
    }
    spic->rx_clk_cfg &= ~0xF;
    spic->rx_clk_cfg |= (rx_shift << 0) | (rx_nege_en << 3);
    return 0;
}

#if 0
/**
 * @brief flashHardware reset, you need to connect the reset pin of the FLASH device
 *
 * @param enable 0: No reset; 1: Reset;
 */
void spic_hardware_reset(uint32_t spic_base,uint8_t enable)
{
    spic_register_p spic = (spic_register_p)spic_base;
    if(enable)
    {
        spic->globe1_cfg |= (0x1 << 1);
    }
    else
    {
        spic->globe1_cfg &= ~(0x1 << 1);
    }
}
#endif

/**
 * @brief flashprefetch switch
 *
 * @param en enable: turn on; disable: turn off;
 */
uint32_t spic_prefetch_en(uint32_t spic_base,bool en)
{
    spic_register_p spic = (spic_register_p)spic_base;
	spic->rd_cfg &= ~(0x1 << 22);
	spic->rd_cfg |= (en << 22);
	return 0;
}

/**
 * @brief flashClock frequency switch
 *
 * @param en enable: turn on (same frequency); disable: turn off (default 2 frequency);
 */
int32_t spic_clk_bypass_en(uint32_t spic_base,bool en)
{
    spic_register_p spic = (spic_register_p)spic_base;
    if(en)
    {
        #if FLASH_F_SAME_AS_IP_CORE
        spic->globe_cfg |= (0x1 << 13);
        #endif
        spic->rx_clk_cfg |= (0x1 << 21);
    }
    else
    {
        #if FLASH_F_SAME_AS_IP_CORE
        spic->globe_cfg &= ~(0x1 << 13);
        #endif
        spic->rx_clk_cfg &= ~(0x1 << 21);
        spic->globe_cfg &= ~(0x3 << 0);
        spic->globe_cfg |= (FLASH_CLK_DIV_2 << 0);
    }
	return 0;
}

/**
 * @brief flashrx_sample configuration
 *
 * @param sample:0, rising edge sampling. 1. Falling edge sampling.
 */
void spic_rx_sample(uint32_t spic_base,uint8_t sample)
{
    spic_register_p spic = (spic_register_p)spic_base;
    spic->rx_clk_cfg &= ~(0x1 << 21);
    spic->rx_clk_cfg |= (sample << 21);
    
}

/**
 * @brief flashdelay_line configuration
 *
 * @param delay：1 ~ 32
 */
void spic_delay_line(uint32_t spic_base,uint8_t delay)
{
    spic_register_p spic = (spic_register_p)spic_base;
    spic->rx_clk_cfg &= ~(0xFF << 4);
    spic->rx_clk_cfg |= (delay << 4);
}

/**
 * @brief flashdelay_line configuration
 *
 * @param nege：0、1
 */
void spic_rx_nege_en(uint32_t spic_base,uint8_t nege)
{
    spic_register_p spic = (spic_register_p)spic_base;
    spic->rx_clk_cfg &= ~(0x1 << 3);
    spic->rx_clk_cfg |= (nege << 3);
}