/**
 * @file ci13lc_spiflash.c
 * @brief  SPIFLASHdriver file
 *
 * @version 0.1
 * @date 2019-03-27
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#include <string.h>
#include "ci_spiflash.h"
#include "ci_dma.h"
#include "ci_scu.h"
#include "ci_dpmu.h"
#include "ci_core_eclic.h"
#include "ci_dtrflash.h"
#include "romlib_api.h"
#include "ci_log.h"

#define SPIC_MS                     (get_apb_clk() / 1000)   /* 60000000 / 1000 */
#define OTHER_TIMR                  (20UL)                   /* ms */
#define ERASE_64K                   (64 * 1024)
#define ERASE_4K                    (4 * 1024)
#define FLASH_PAGE_SIZE             (256)

#if FLASH_MSF
#define FLASH_SISZE_16M             (16 * 1024 * 1024)
#endif
      
#define SPIC_DUMMY_BYTE             (8)                      /*In single-wire mode, the dummy cycle of 1 byte data is 8*/

/*****************************************Configuration items*******************************************************/

#define SPIFLASH_CPU                (1)               /*!<Data FIFO: 0, DMA mode, 1, CPU mode */
#define SPIFLASH_CMD_QUAD           (MD_SEL_LINE_1)   /*!<Command mode: 0, single line, 1, four lines */
#define SPIFLASH_DATA_QUAD          (MD_SEL_LINE_4)   /*!<Data mode: 0, single line, 1, four lines */

#define SPIFLASH_NORMAL_READ        (1)               /*!< 0: Do not use normal reading, 1: Use normal reading */

#if (USE_V7 || USE_V5)
#define SPIFLASH_NORMAL_CLK         (FLASH_CLK_DIV_2) /*The current clock of V7 is too low, so it is temporarily changed to divide by 2 */
#else
#define SPIFLASH_NORMAL_CLK         (FLASH_CLK_DIV_4) /*!240M main frequency, reading and writing in normal mode can only be divided by 4 */
#endif

#define SPIFLASH_XIP_CLK            (FLASH_CLK_DIV_2) /*!240M main frequency, XIP can divide by 2 */

#define SPIC_FLASH_SEL              (0)               /*Dual Flash selection: 0 or 1*/
#define SPIC_ADDR_SIZE              (3)               /*Address data length: unit Bytes*/

#define SPIC_FLASH_DRV0_DRV1        (1)               /*!< FLASH drive capability, 0: 25%, 1: 50%, 2: 75%, 3: 100% */

#define FLASH_READ_STATUS           (0)               /*FLASH read status register switch*/

/******************************************************************************************************/

static uint8_t spic_cmd_quad_flag = MD_SEL_LINE_1;    /*command mode flag*/
static uint8_t spic_data_quad_flag = MD_SEL_LINE_1;   /*Data mode flag*/

/**
 * @brief SPIProtection type definition
 */
typedef enum{
    SPIC_SOFTWAREPROTECTION        =0,     /*!< Software Protection */
    SPIC_HARDWAREPROTECTION        =1,     /*!< Protection is determined by hardware. If WP is low, protection */
    SPIC_POWERSUPPLYLOCK_DOWN      =2,     /*!< Must generate power-on sequence to write */
    SPIC_ONETIMEPROGRAM            =3,     /*!< One-time programming protection, flash is permanently protected */
    SPIC_RESV                      =-1,    /*!< Reserved */
}spic_status_protect_t;

static uint8_t flash_status_size = 0;
static void flash_set_status_size()
{
    uint8_t jedec_id[3] = {0};
    spic_read_jedec_id(QSPI0,jedec_id);
    if((jedec_id[0] == 0X5E) ||  //ZBIT
       (jedec_id[0] == 0X20) ||  //XM
       (jedec_id[0] == 0X85) ||  //PUYA
       (jedec_id[0] == 0X68))    //BOYA
    {
        flash_status_size = 2; //Two registers need to be configured to write status1 and status2
    }
    else
    {
        flash_status_size = 1; //Configure 1 register to write status1 and status2
    }

    #if FLASH_READ_STATUS
    mprintf("flash_status_size %d\n",flash_status_size);
    #endif
}

static uint8_t flash_get_status_size()
{
    return flash_status_size;
}

/**
 * @brief Send command to flash
 *
 * @param spic spiflash controller group
 * @param cmd command
 *
 * @retval RETURN_OK、RETURN_ERR
 */
static int32_t spic_send_cmd(spic_base_t spic, spic_cmd_code_t cmd)
{
    spic_base_config_t spic_base_config = {0};
	spic_base_config.cmd_md = spic_cmd_quad_flag;
    spic_base_config.data_md = spic_cmd_quad_flag;
    spic_base_config.cmd0 = cmd;
    if(spic_cmd(spic,&spic_base_config))
    {
        RETURN_ERR;
    }
    return RETURN_OK;
}

/**
 * @brief Read the value of some flash commands
 *
 * @param spic spiflash controller group
 * @param cmd command
 * @param value Value buffer address
 * @param value_len value length
 *
 * @retval RETURN_OK、RETURN_ERR
 */
static int32_t spic_read_cmd_value(spic_base_t spic, spic_cmd_code_t cmd, uint8_t* value, uint8_t value_len)
{
    spic_base_config_t spic_base_config = {0};
    /*The command mode and data mode of some configurations can only be single-line*/
    spic_base_config.cmd_md = MD_SEL_LINE_1;
    spic_base_config.data_md = MD_SEL_LINE_1;
    spic_base_config.cmd0 = cmd;
    
    switch (cmd)
    {
        case SPIC_CMD_CODE_READ_UNIQUE_ID:
        {
            spic_base_config.addr = 0x00;
            spic_base_config.addr_en = 1;
            spic_base_config.dummy = SPIC_DUMMY_BYTE;
            spic_base_config.dummy_en = 1;
        }
        break;
        case SPIC_CMD_CODE_RELEASEPOWERDOWN:
        {

            spic_base_config.dummy = SPIC_DUMMY_BYTE * 3;
            spic_base_config.dummy_en = 1;
        }
        break;
	    case SPIC_CMD_CODE_READJEDECID:
	    case SPIC_CMD_CODE_READSTATUSREG1:
        {
            /*Data mode and command mode are the same*/
	        spic_base_config.cmd_md = spic_cmd_quad_flag;
            spic_base_config.data_md = spic_cmd_quad_flag;
        }
	    break;
        default:
        break;
    }

    if(spic_read_by_cpu(spic,&spic_base_config,value,value_len))
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
}

#if FLASH_MSF
/**
 * @brief Read extended address register
 *
 * @param spic spiflash controller group
 * @param cmd command
 * @param reg Register value ((24 ~ 31) bit of flash address, used to access FLASH above 16M)
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t spic_read_extend_addr_register(spic_base_t spic,uint8_t* reg)
{
    if(spic_read_cmd_value(spic, SPIC_CMD_CODE_READ_EXTENDED_ADDR_REG, reg, 1))
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
}

/**
 * @brief Write extended address register
 *
 * @param spic spiflash controller group
 * @param reg Register value ((24 ~ 31) bit of flash address, used to access FLASH above 16M)
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t spic_write_extend_addr_register(spic_base_t spic,uint8_t reg)
{
    if(spic_send_cmd(spic, SPIC_CMD_CODE_WRITE_ENABLE))
    {
        return RETURN_ERR;
    }
    spic_base_config_t spic_base_config = {0};
    spic_base_config.cmd_md = MD_SEL_LINE_1;
    spic_base_config.data_md = MD_SEL_LINE_1;
    spic_base_config.cmd0 = SPIC_CMD_CODE_WRITE_EXTENDED_ADDR_REG;
    if(spic_write_by_cpu(spic,&spic_base_config,reg,1))
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
}
#endif

static int32_t spic_quad_enable(spic_base_t spic,uint8_t cmd_md, uint8_t data_md)
{
    spic_cmd_code_t cmd = SPIC_CMD_CODE_DISABLE_QUAD;
    spic_cmd_quad_flag = MD_SEL_LINE_4;         //Use 4-wire mode to send commands to switch to single-wire mode
    if(cmd_md)
    {
    	spic_cmd_quad_flag = MD_SEL_LINE_1;     //Use single-wire mode to send commands to switch to 4-wire mode
    	cmd = SPIC_CMD_CODE_ENABLE_QUAD;
    }
    if(spic_send_cmd(spic, cmd))
    {
        return RETURN_ERR;
    }
    spic_cmd_quad_flag = cmd_md;                //Configure subsequent command mode
    spic_data_quad_flag = data_md;              //Configure subsequent data mode
    return RETURN_OK;
}

/**
 * @brief Read status register
 *
 * @param spic spiflash controller group
 * @param reg status register
 * @param status The status value read
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_read_status_register(spic_base_t spic,spic_cmd_code_t reg,uint8_t *status)
{
    if(spic_read_cmd_value(spic, reg, status, 1))
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
}

/**
 * @brief Check BUSY status
 *
 * @param spic spiflash controller group
 * @param timeout timeout
 *3
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t spic_check_busy(spic_base_t spic,int32_t timeout)
{
    uint8_t status;
    do
    {
        if(RETURN_ERR == spic_read_status_register(spic,
                                                   SPIC_CMD_CODE_READSTATUSREG1,&status))
        {
            return RETURN_ERR;
        }
    } while ((status & (0x1 << 0)) && timeout--);
    if(0 >= timeout)
    {
        return RETURN_ERR;
    }
    else
    {
        return RETURN_OK;
    }
}

/**
 * @brief Write status register
 *
 * @param spic spiflash controller group
 * @param reg1 Status register 1 value
 * @param reg2 Status register 2 value
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t spic_write_status_register(spic_base_t spic,char reg1,char reg2,char reg3)
{
    uint8_t temp[3] = {0};
    if(spic_send_cmd(spic, SPIC_CMD_CODE_WRITE_ENABLE))
    {
        return RETURN_ERR;
    }
    temp[0] = reg1;
    temp[1] = reg2;
    temp[2] = reg3;
    spic_base_config_t spic_base_config = {0};
    /*Data mode and command mode are the same*/
    spic_base_config.cmd_md = spic_cmd_quad_flag;
    spic_base_config.data_md = spic_cmd_quad_flag;
    
    /*Some flash models can configure status1 and status2 by writing status register 0x01.*/
    if(1 == flash_get_status_size()) 
    {
        spic_base_config.cmd0 = SPIC_CMD_CODE_WRSTATUSREG1;
        if(spic_write_by_cpu(spic,&spic_base_config,temp,2))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == spic_check_busy(spic,OTHER_TIMR * SPIC_MS))
        {
            return RETURN_ERR;
        }
    }
    /*Some flash models status1 and status2 need to be configured separately.*/
    else 
    {
        spic_base_config.cmd0 = SPIC_CMD_CODE_WRSTATUSREG1;
        if(spic_write_by_cpu(spic,&spic_base_config,temp,1))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == spic_check_busy(spic,OTHER_TIMR * SPIC_MS))
        {
            return RETURN_ERR;
        }

        if(spic_send_cmd(spic, SPIC_CMD_CODE_WRITE_ENABLE))
        {
            return RETURN_ERR;
        }
        spic_base_config.cmd0 = SPIC_CMD_CODE_WRSTATUSREG2;
        if(spic_write_by_cpu(spic,&spic_base_config,&temp[1],1))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == spic_check_busy(spic,OTHER_TIMR * SPIC_MS))
        {
            return RETURN_ERR;
        }
    }

    if(spic_send_cmd(spic, SPIC_CMD_CODE_WRITE_ENABLE))
    {
        return RETURN_ERR;
    }
    spic_base_config.cmd0 = SPIC_CMD_CODE_WRSTATUSREG3;
    if(spic_write_by_cpu(spic,&spic_base_config,&temp[2],1))
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
}

/**
 * @brief Read Unique ID
 *
 * @param spic spiflash controller group
 * @param unique Winbond: 64bit, GD: 128bit
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_read_unique_id(spic_base_t spic,uint8_t* unique)
{
    /*When the flash has been configured in 4-wire command and 4-wire data mode, reading Unique ID must be switched to single-wire mode.*/
    spic_quad_enable(QSPI0,MD_SEL_LINE_1,MD_SEL_LINE_1);
    uint8_t temp[20] = {0};
    if(spic_read_cmd_value(spic, SPIC_CMD_CODE_READ_UNIQUE_ID, temp, 20))
    {
        return RETURN_ERR;
    }
    memcpy((void*)unique,(void*)temp,16);
    spic_quad_enable(QSPI0, SPIFLASH_CMD_QUAD, SPIFLASH_DATA_QUAD);
    return RETURN_OK;
}

/**
 * @brief Read jedec ID
 *
 * @param spic spiflash controller group
 * @param jedec
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_read_jedec_id(spic_base_t spic,uint8_t* jedec)
{
    uint8_t temp[4] = {0};
    if(spic_read_cmd_value(spic, SPIC_CMD_CODE_READJEDECID, temp, 4))
    {
        return RETURN_ERR;
    }
    // jedec[0] = temp[3];
    // jedec[1] = temp[2];
    // jedec[2] = temp[1];
    memcpy((void*)jedec,(void*)temp,3);
    return RETURN_OK;
}

/**
 * @brief Set FLASH four-wire mode
 *
 * @param spic spiflashcontroller
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_quad_mode(spic_base_t spic)
{
    uint8_t reg1,reg2,reg3;
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG1,&reg1))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG2,&reg2))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG3,&reg3))
    {
        return RETURN_ERR;
    }

    #if FLASH_READ_STATUS
    mprintf("spic_quad_mode before 0x%x 0x%x 0x%x\n",reg1,reg2,reg3);
    #endif

    if(0 == (reg2 & (0x1 << 1)))
    {
        reg2 |= (0x1 << 1);
        if(RETURN_ERR == spic_write_status_register(spic,reg1,reg2,reg3))
        {
            return RETURN_ERR;
        }
    }
    int ret = spic_check_busy(spic,OTHER_TIMR * SPIC_MS);
    
    #if FLASH_READ_STATUS
    reg1,reg2,reg3 = 0;
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG1,&reg1))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG2,&reg2))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG3,&reg3))
    {
        return RETURN_ERR;
    }
    mprintf("spic_quad_mode after 0x%x 0x%x 0x%x\n",reg1,reg2,reg3);
    #endif

    return ret;
}

/**
 * @brief powerdown release
 *
 * @param spic spiflashcontroller
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t spic_powerdown_release(spic_base_t spic)
{
    uint8_t ID = 0;
    volatile int32_t timeout;
    if(spic_send_cmd(spic, SPIC_CMD_CODE_POWERDOWN))
    {
        return RETURN_ERR;
    }
    timeout = 0x5FFF;    /*Delay waiting for successful configuration*/
    while(timeout--);
    if(spic_read_cmd_value(spic, SPIC_CMD_CODE_RELEASEPOWERDOWN, &ID, 1))
    {
        return RETURN_ERR;
    }
    timeout = 0x5FFF;    /*Delay waiting for successful configuration*/
    while(timeout--);
    return RETURN_OK;
}

/**
 * @brief reset flash
 *
 * @param spic spiflashcontroller
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_reset(spic_base_t spic)
{
    volatile int32_t timeout;
    /*4-wire write-once reset*/
    spic_cmd_quad_flag = MD_SEL_LINE_4;
    if(spic_send_cmd(spic, SPIC_CMD_CODE_ENABLERESET))
    {
        return RETURN_ERR;
    }
    if(spic_send_cmd(spic, SPIC_CMD_CODE_RESET))
    {
        return RETURN_ERR;
    }
    timeout = 0x3D70;
    while(timeout--);
    /*Single-wire write-once reset*/
    spic_cmd_quad_flag = MD_SEL_LINE_1;
    if(spic_send_cmd(spic, SPIC_CMD_CODE_ENABLERESET))
    {
        return RETURN_ERR;
    }
    if(spic_send_cmd(spic, SPIC_CMD_CODE_RESET))
    {
        return RETURN_ERR;
    }
    timeout = 0x3D70;
    while(timeout--);
    return RETURN_OK;
}

/**
 * @brief SPIflashProtection settings
 *
 * @param spic spiflashcontroller
 * @param cmd Protection switch
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_protect(spic_base_t spic,FunctionalState cmd)
{
    uint8_t reg1 = 0,reg2 = 0,reg3 = 0,srp1 = 0,srp0 = 0,ret = 0;
    volatile spic_status_protect_t status = SPIC_RESV;
    if(RETURN_ERR == spic_read_status_register(spic,
                                               SPIC_CMD_CODE_READSTATUSREG1,&reg1))
    {
        return RETURN_ERR;
    }

    if(RETURN_ERR == spic_read_status_register(spic,
                                               SPIC_CMD_CODE_READSTATUSREG2,&reg2))
    {
        return RETURN_ERR;
    }

    if(RETURN_ERR == spic_read_status_register(spic,
                                               SPIC_CMD_CODE_READSTATUSREG3,&reg3))
    {
        return RETURN_ERR;
    }

    #if FLASH_READ_STATUS
    mprintf("spic_protect before 0x%x 0x%x 0x%x\n",reg1,reg2,reg3);
    #endif

    srp0 = (reg1 &(1 << 7))?1:0;
    srp1 = (reg2 &(1 << 0))?1:0;
    status =(spic_status_protect_t)((srp1 << 1) | (srp0 << 0));

    switch (status)
    {
        case SPIC_SOFTWAREPROTECTION:
            ret=0;/*Can be written normally, must be enabled after writing*/
            break;
        case SPIC_HARDWAREPROTECTION:
            ret=1;/*Hardware protection control, if /WP pin is low level, writing cannot*/
            break;
        case SPIC_POWERSUPPLYLOCK_DOWN:
            ret=2;/*It cannot be written until the next power-down power-up sequence.*/
            if(RETURN_ERR == spic_powerdown_release(spic))
            {
                return RETURN_ERR;
            }
            break;
        case SPIC_ONETIMEPROGRAM:
            ret=3;/*One-time programming protection, cannot be written again*/
            return ret;
        default:
            ret=0XFF;
            break;
    }
    if(cmd != ENABLE)
    {
          reg1 &= ~(0x7 << 2);//block protec disable
          reg1 &= ~(0x1 << 5);//Top/Bottom Block protect disbale
          reg1 &= ~(0x1 << 6);//Sector /SEC
          reg2 &= ~(0x1 << 6);//CMP =0
          reg2 &= ~(0x7 << 3);//BP2,BP1,BP0
    }
    else
    {
          reg1 &= ~(0xF << 2);
          reg1 |= (0xB << 2);//256K before protection
          reg2 &= ~(0x1 << 6);//CMP =0
    }
    reg3 &= ~(0x3 << 5);
    reg3 |= (SPIC_FLASH_DRV0_DRV1 << 5);

    if(RETURN_ERR == spic_write_status_register(spic,reg1,reg2,reg3))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_check_busy(spic,OTHER_TIMR * SPIC_MS))
    {
        return RETURN_ERR;
    }
    
    #if FLASH_READ_STATUS
    reg1,reg2,reg3 = 0;
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG1,&reg1))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG2,&reg2))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_read_status_register(spic,SPIC_CMD_CODE_READSTATUSREG3,&reg3))
    {
        return RETURN_ERR;
    }
    mprintf("spic_protect after 0x%x 0x%x 0x%x\n",reg1,reg2,reg3);
    #endif

    return ret;
}

/**
 * @brief Erase FLASH security register
 *
 * @param spic spiflashcontroller
 * @param reg Erase register
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_erase_security_reg(spic_base_t spic,spic_security_reg_t reg)
{
    if(spic_send_cmd(spic, SPIC_CMD_CODE_WRITE_ENABLE))
    {
        return RETURN_ERR;
    }
    spic_base_config_t spic_base_config = {0};
    spic_base_config.cmd_md = MD_SEL_LINE_1;
    spic_base_config.data_md = MD_SEL_LINE_1;
    spic_base_config.cmd0 = SPIC_CMD_CODE_ERASE_SECURITY_REG;
    spic_base_config.addr = (reg * 0x1000);
    spic_base_config.addr_en = 1;
    if(spic_cmd(spic,&spic_base_config))
    {
        return RETURN_ERR;
    }
    return spic_check_busy(spic, OTHER_TIMR* SPIC_MS);
}

/**
 * @brief Write FLASH security register
 *
 * @param spic spiflashcontroller
 * @param reg Erase register
 * @param buf mem address
 * @param addr FLASH register address: Winbond (0 - 256), GD (0 - 1024)
 * @param size Number of bytes written to FLASH: Winbond (0 - 256), GD (0 - 1024)
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_write_security_reg(spic_base_t spic,spic_security_reg_t reg,
                              uint32_t buf,uint32_t addr,uint32_t size)
{
#if FLASH_F_SAME_AS_IP_CORE
    spic_clk_bypass_en(spic,DISABLE);
#else
    spic_change_clk(spic, SPIFLASH_NORMAL_CLK);
#endif
    if(spic_send_cmd(spic, SPIC_CMD_CODE_WRITE_ENABLE))
    {
        return RETURN_ERR;
    }
    spic_base_config_t spic_base_config = {0};
    spic_base_config.cmd_md = MD_SEL_LINE_1;
    spic_base_config.data_md = MD_SEL_LINE_1;
    spic_base_config.cmd0 = SPIC_CMD_CODE_WRITE_SECURITY_REG;
    spic_base_config.addr = (reg * 0x1000) | addr;
    spic_base_config.addr_en = 1;
    if(spic_write_by_cpu(spic,&spic_base_config,(uint8_t *)buf,size))
    {
        return RETURN_ERR;
    }
    return spic_check_busy(spic, OTHER_TIMR * SPIC_MS);
}

/**
 * @brief Read FLASH security register
 *
 * @param spic spiflashcontroller
 * @param reg Erase register
 * @param buf mem address
 * @param addr FLASH register address: Winbond (0 - 256), GD (0 - 1024)
 * @param size Number of bytes written to FLASH: Winbond (0 - 256), GD (0 - 1024)
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_read_security_reg(spic_base_t spic,spic_security_reg_t reg,
                              uint32_t buf,uint32_t addr,uint32_t size)
{
#if FLASH_F_SAME_AS_IP_CORE
    spic_clk_bypass_en(spic,DISABLE);
#else
    spic_change_clk(spic, SPIFLASH_NORMAL_CLK);
#endif
    spic_base_config_t spic_base_config = {0};
    spic_base_config.cmd_md = MD_SEL_LINE_1;
    spic_base_config.data_md = MD_SEL_LINE_1;
    spic_base_config.cmd0 = SPIC_CMD_CODE_READ_SECURITY_REG;
    spic_base_config.addr = (reg * 0x1000) | addr;
    spic_base_config.addr_en = 1;
    spic_base_config.dummy = SPIC_DUMMY_BYTE;
    spic_base_config.dummy_en = 1;
    if(spic_read_by_cpu(spic,&spic_base_config,(uint8_t *)buf,size))
    {
        return RETURN_ERR;
    }
    return spic_check_busy(spic,OTHER_TIMR * SPIC_MS);
}

/**
 * @brief FLASHThe security register is locked, use with caution: after locking, the security register cannot be programmed.
 *
 * @param spic spiflashcontroller
 * @param reg register
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_security_reg_lock(spic_base_t spic,spic_security_reg_t reg)
{
    uint32_t lock = 0x1 << (reg + 2);
    int8_t reg1,reg2,reg3;
    if(RETURN_ERR == spic_read_status_register(spic,
                                               SPIC_CMD_CODE_READSTATUSREG1,&reg1))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_read_status_register(spic,
                                               SPIC_CMD_CODE_READSTATUSREG2,&reg2))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_read_status_register(spic,
                                               SPIC_CMD_CODE_READSTATUSREG3,&reg3))
    {
        return RETURN_ERR;
    }
    reg2 |= lock;
    if(RETURN_ERR == spic_write_status_register(spic,reg1,reg2,reg3))
    {
        return RETURN_ERR;
    }
    return spic_check_busy(spic,OTHER_TIMR * SPIC_MS);
}

/**
 * @brief Erase FLASH
 *
 * @param spic spiflashcontroller
 * @param code Erase command
 * @param addr Erase address
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_erase(spic_base_t spic,spic_cmd_code_t code,uint32_t addr)
{
    if(spic_send_cmd(spic, SPIC_CMD_CODE_WRITE_ENABLE))
    {
        return RETURN_ERR;
    }
    spic_base_config_t spic_base_config = {0};
    spic_base_config.cmd_md = spic_cmd_quad_flag;
    spic_base_config.data_md = spic_cmd_quad_flag;
    spic_base_config.cmd0 = code;
    spic_base_config.addr = addr;
    spic_base_config.addr_en = 1;
    if(spic_cmd(spic,&spic_base_config))
    {
        return RETURN_ERR;
    }
    return spic_check_busy(spic,OTHER_TIMR * SPIC_MS);
}

#if SPIC_DMA_MODEFI
void spic_dma_init(DMAC_FLOWCTRL flowctrl)
{
    dma_config_temp config;
    config.flowctrl = flowctrl;
    config.busrtsize = BURSTSIZE1;
    config.transferwidth = TRANSFERWIDTH_32b;
    extern DMACChannelx dmachanel;
    spic_dma_config_temp(dmachanel,&config);
}
#endif //#if SPIC_DMA_MODEFI

/**
 * @brief Write a certain page in FLASH
 *
 * @param spic spiflashcontroller
 * @param buf mem address
 * @param addr FLASH address
 * @param size Number of bytes written to FLASH
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_quad_write_page(spic_base_t spic,uint32_t buf,uint32_t addr,
                                    uint32_t size)
{
    if(spic_send_cmd(spic, SPIC_CMD_CODE_WRITE_ENABLE))
    {
        return RETURN_ERR;
    }
    spic_base_config_t spic_base_config = {0};
    spic_base_config.cmd_md = spic_cmd_quad_flag;
    spic_base_config.data_md = spic_data_quad_flag;
    spic_base_config.cmd0 = SPIC_CMD_CODE_PAGEPROGRAM;   
    if((MD_SEL_LINE_1 == spic_cmd_quad_flag) && (MD_SEL_LINE_4 == spic_data_quad_flag))
    {
        spic_base_config.cmd0 = SPIC_CMD_CODE_QUADINPUTPAGEPROGRAM; /*Single line command, 4 lines data*/
    }
    spic_base_config.addr = addr;
    spic_base_config.addr_en = 1;
#if SPIFLASH_CPU
    if(spic_write_by_cpu(spic,&spic_base_config,(uint8_t*)buf,size))
    {
        return RETURN_ERR;
    }
#else
	if(spic_readwrite_by_dma(spic,&spic_base_config,(uint8_t *)buf,size,FLASH_FLAG_WRITE))
	{
		return RETURN_ERR;
	}
#endif
    return spic_check_busy(spic,OTHER_TIMR * SPIC_MS);
}

#if SPIFLASH_NORMAL_READ
/**
 * @brief Read a certain piece of FLASH
 *
 * @param spic spiflashcontroller
 * @param buf mem address
 * @param addr FLASH address
 * @param size Read the number of bytes in FLASH
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t spic_quad_read_page(spic_base_t spic,uint32_t buf,uint32_t addr,
                                    uint32_t size)
{
    spic_base_config_t spic_base_config = {0};
    spic_base_config.cmd_md = spic_cmd_quad_flag;
    spic_base_config.data_md = spic_data_quad_flag;
    spic_base_config.cmd0 = SPIC_CMD_CODE_FASTREAD;   
    if((MD_SEL_LINE_1 == spic_cmd_quad_flag) && (MD_SEL_LINE_4 == spic_data_quad_flag))
    {
        spic_base_config.cmd0 = SPIC_CMD_CODE_FASTREADQUADOUTPUT;   /*Single line command, 4 lines data*/
    }
    spic_base_config.addr = addr;
    spic_base_config.addr_en = 1;
    spic_base_config.dummy = SPIC_DUMMY_BYTE;
    if(MD_SEL_LINE_4 == spic_base_config.cmd_md)
    {
    	spic_base_config.dummy = SPIC_DUMMY_BYTE / 4;
    }
    spic_base_config.dummy_en = 1;
#if SPIFLASH_CPU
    if(spic_read_by_cpu(spic,&spic_base_config,(uint8_t*)buf,size))
    {
        return RETURN_ERR;
    }
#else
    if(spic_readwrite_by_dma(spic,&spic_base_config,(uint8_t *)buf,size,FLASH_FLAG_READ))
	{
		return RETURN_ERR;
	}
#endif
    return spic_check_busy(spic,OTHER_TIMR * SPIC_MS);
}
#endif

int32_t spic_xipconfig(spic_base_t spic)
{
    #if FLASH_F_SAME_AS_IP_CORE
    spic_clk_bypass_en(spic,ENABLE);
    #else
    spic_change_clk(spic,SPIFLASH_XIP_CLK);
    #endif
    spic_base_config_t spic_base_config = {0};
    spic_base_config.cmd_md = spic_cmd_quad_flag;
    spic_base_config.data_md = spic_data_quad_flag;
    spic_base_config.cmd0 = SPIC_CMD_CODE_FASTREAD;   
    if((MD_SEL_LINE_1 == spic_cmd_quad_flag) && (MD_SEL_LINE_4 == spic_data_quad_flag))
    {
        spic_base_config.cmd0 = SPIC_CMD_CODE_FASTREADQUADOUTPUT;   /*Single line command, 4 lines data*/
    }
    spic_base_config.addr_en = 1;
    spic_base_config.dummy = SPIC_DUMMY_BYTE;
    if(MD_SEL_LINE_4 == spic_base_config.cmd_md)
    {
    	spic_base_config.dummy = SPIC_DUMMY_BYTE / 4;
    }
    spic_base_config.dummy_en = 1;
    return spic_xip_config(spic,&spic_base_config);
}
/**
 * @brief FLASHinitialization
 *
 * @param spic spiflashcontroller
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t flash_init(spic_base_t spic)
{
    dpmu_set_io_driver_strength(SPI0_CS_PAD, 0);
    dpmu_set_io_driver_strength(SPI0_D1_PAD, 0);
    dpmu_set_io_driver_strength(SPI0_D2_PAD, 0);
    dpmu_set_io_driver_strength(SPI0_D0_PAD, 0);
    dpmu_set_io_driver_strength(SPI0_CLK_PAD, 1);
    dpmu_set_io_driver_strength(SPI0_D3_PAD, 0);

    scu_set_device_reset(HAL_GDMA_BASE);           //DMA hardware reset
    scu_set_device_reset_release(HAL_GDMA_BASE);    //DMA reset completed
    scu_set_device_gate(HAL_GDMA_BASE,ENABLE);      //Turn on DMA clock
    //eclic_irq_enable(DMA_IRQn); //DMA interrupt enable
    extern DMACChannelx dmachanel;
    clear_dma_translate_flag(dmachanel);      //The DMA transfer completion flag is cleared, and DMA channel 0 is used by DTR FLASH.

    scu_set_device_reset((uint32_t)spic);         //DTRFLASH controller hardware reset
    scu_set_device_reset_release((uint32_t)spic);  //DTRFLASH controller reset completed

    scu_set_div_parameter(HAL_DTRFLASH_BASE,0);
    scu_set_div_parameter(HAL_DTRFLASH_RAM_BASE,0);

    scu_set_device_gate((uint32_t)spic,ENABLE);    //Turn on DTRFLASH controller clock
    // scu_spiflash_no_boot_set(); //Reserved
    #if !SPIFLASH_CPU
    #if SPIC_DMA_MODEFI
    spic_dma_stady_init(dmachanel);
    #endif
    #endif
    spic_init_t init;
    init.flash_clk_div = SPIFLASH_NORMAL_CLK;
    init.flash_sel = SPIC_FLASH_SEL;
    init.addr_size = SPIC_ADDR_SIZE;
    spic_init(spic,&init);
    spic_clk_phase_set(spic,0,0,0,RX_NAGE_EN); 
    /*First use a single line to write a power-down and reset*/
    spic_cmd_quad_flag = MD_SEL_LINE_1;
    if(RETURN_ERR == spic_powerdown_release(spic))       
    {
        return RETURN_ERR;
    }
    /*Then use 4 lines to write a power-off and reset*/
    spic_cmd_quad_flag = MD_SEL_LINE_4;              
    if(RETURN_ERR == spic_powerdown_release(spic))       
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_reset(spic))
    {
        return RETURN_ERR;
    }         
    spic_init(spic,&init);
    spic_clk_phase_set(spic,0,0,0,RX_NAGE_EN); 
    flash_set_status_size();
    if(RETURN_ERR == spic_protect(spic,ENABLE))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == spic_quad_mode(spic))
	{
		return RETURN_ERR;
	}
	spic_quad_enable(QSPI0, SPIFLASH_CMD_QUAD, SPIFLASH_DATA_QUAD);
    return RETURN_OK;
}

/**
 * @brief FLASHErase
 *
 * @param spic spiflashcontroller
 * @param addr address
 * @param size size
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t flash_policy_erase(spic_base_t spic,uint32_t addr,uint32_t size)
{
    /* other erase */
    uint32_t current_addr = addr;
    uint32_t current_size = size;
    do
    {
        if((0 == (current_addr % ERASE_64K)) && (size >= ERASE_64K))
        {
            current_size = ERASE_64K;
            if(RETURN_ERR == spic_erase(spic,SPIC_CMD_CODE_BLOCKERASE64K,
                                        current_addr))
            {
                return RETURN_ERR;
            }
        }
        else if((0 == (current_addr % ERASE_4K)) && (size >= ERASE_4K))
        {
            current_size = ERASE_4K;
            if(RETURN_ERR == spic_erase(spic,SPIC_CMD_CODE_SECTORERASE4K,
                                        current_addr))
            {
                return RETURN_ERR;
            }
        }
        else
        {
            return RETURN_ERR;
        }
        size -= current_size;
        current_addr += current_size;
    }
    while(size > 0);
    return RETURN_OK;
}

/**
 * @brief spiflash write rules
 *
 * @param spic spiflashcontroller
 * @param buf mem address
 * @param addr flash address
 * @param size size
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t flash_write_rule(spic_base_t spic,uint32_t buf,uint32_t addr,
                                uint32_t size)
{
    uint32_t write_64word_count = size / 256;
    uint32_t write_1word_count = (size % 256) / 4;
    #if !SPIFLASH_CPU
    #if SPIC_DMA_MODEFI
    spic_dma_init(M2P_DMA);
    #endif
    #endif
    for(int i = 0;i < write_64word_count;i++)
    {
        if(RETURN_ERR == spic_quad_write_page(spic,buf,addr,256))
        {
            return RETURN_ERR;
        }
        buf += 256;
        addr += 256;
    }
    for(int i = 0;i < write_1word_count;i++)
    {
        if(RETURN_ERR == spic_quad_write_page(spic,buf,addr,4))
        {
            return RETURN_ERR;
        }
        buf += 4;
        addr += 4;
    }

    return RETURN_OK;
}

/**
 * @brief Write FLASH
 *
 * @param spic spiflashcontroller
 * @param addr FLASH address
 * @param buf mem address
 * @param size size
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t flash_quad_write(spic_base_t spic,uint32_t addr,uint32_t buf, uint32_t size)
{
    uint8_t temp[256] = {0};
    uint32_t size_word = 0;
    uint32_t page_size_head = 0,page_size_tail = 0,page_count = 0;
    page_size_head = addr % FLASH_PAGE_SIZE;
    if(0 != page_size_head)
    {
        page_size_head = FLASH_PAGE_SIZE - page_size_head;
    }
    if(page_size_head > size)
    {
        page_size_head = size;
    }
	/*Less than one page left*/
    page_size_tail = ((size - page_size_head) % FLASH_PAGE_SIZE);
	/*number of pages*/
    page_count = ((size - page_size_head) / FLASH_PAGE_SIZE);
    if(0 != page_size_head)
    {
        memcpy((void*)temp,(void*)buf,page_size_head);
		size_word = page_size_head;
        if(page_size_head % 4)
        {
            size_word = ((page_size_head + 4) / 4) * 4;
        }
        for(int i = 0;i < (size_word - page_size_head);i++)
        {
            temp[page_size_head + i] = 0xFF;
        }
        if(RETURN_ERR == flash_write_rule(spic,(uint32_t)temp,addr,size_word))
        {
            return RETURN_ERR;
        }
        buf += page_size_head;
        addr += page_size_head;
    }
    for(int i = 0;i < page_count;i++)
    {
        memcpy((void*)temp,(void*)buf,FLASH_PAGE_SIZE);
        if(RETURN_ERR == flash_write_rule(spic,(uint32_t)temp,addr,FLASH_PAGE_SIZE))
        {
            return RETURN_ERR;
        }
        buf += FLASH_PAGE_SIZE;
        addr += FLASH_PAGE_SIZE;
    }
    if(0 != page_size_tail)
    {
        memcpy((void*)temp,(void*)buf,page_size_tail);
		size_word = page_size_tail;
        if(page_size_tail % 4)
        {
            size_word = ((page_size_tail + 4) / 4) * 4;
        }
        for(int i = 0;i < (size_word - page_size_tail);i++)
        {
            temp[page_size_tail + i] = 0xFF;
        }
        if(RETURN_ERR == flash_write_rule(spic,(uint32_t)temp,addr,size_word))
        {
            return RETURN_ERR;
        }
    }
    return RETURN_OK;
}

#if SPIFLASH_NORMAL_READ
/**
 * @brief Read FLASH
 *
 * @param spic spiflashcontroller
 * @param buf mem address
 * @param addr FLASH address
 * @param size size
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
static int32_t flash_quad_read(spic_base_t spic,uint32_t buf,uint32_t addr,
                        uint32_t size)
{
    uint8_t temp[256] = {0};
    uint32_t size_word = 0;
    uint32_t block_count = 0;
    uint32_t block_size_tail = 0;

    uint32_t size_start = addr % 4;   

    #if !SPIFLASH_CPU
    #if SPIC_DMA_MODEFI
    spic_dma_init(P2M_DMA);
    #endif
    #endif
    
	/*When the address is not aligned with 4 bytes, read 4 bytes first to ensure data accuracy.*/
    if(0 != size_start)
    {
        /*Address of reading data: addr & 0xFFFFFC*/
        if(RETURN_ERR == spic_quad_read_page(spic,(uint32_t)temp,addr & 0xFFFFFC,4))
        {
            return RETURN_ERR;
        }
        uint32_t real_size = 4 - size_start;
        if(size < real_size)
        {
            real_size = size;
        }
        memcpy((void*)buf,(void*)temp+size_start,real_size);
        buf += real_size;
        addr += real_size;
        size -= real_size;
    }
    /*Number of blocks*/
    block_count = size / FLASH_PAGE_SIZE;
	/*Less than 1 block of data length remains*/
    block_size_tail = size % FLASH_PAGE_SIZE;

    for(int i = 0;i < block_count;i++)
    {
        if(RETURN_ERR == spic_quad_read_page(spic,(uint32_t)temp,addr,FLASH_PAGE_SIZE))
        {
            return RETURN_ERR;
        }
        memcpy((void*)buf,(void*)temp,FLASH_PAGE_SIZE);
        buf += FLASH_PAGE_SIZE;
        addr += FLASH_PAGE_SIZE;
    }
    if(0 != block_size_tail)
    {
	    size_word = block_size_tail;
        if(block_size_tail % 4)
        {
            size_word = (block_size_tail + 3) & 0xFFFFFFFC;
        }
        if(RETURN_ERR == spic_quad_read_page(spic,(uint32_t)temp,addr,size_word))
        {
            return RETURN_ERR;
        }
        memcpy((void*)buf,(void*)temp,block_size_tail);
    }
    return RETURN_OK;
}
#endif

/**
 * @brief FLASHErase, compatible with Flash above 32M
 *
 * @param spic spiflashcontroller
 * @param addr address
 * @param size size
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t flash_erase(spic_base_t spic,uint32_t addr,uint32_t size)
{
#if FLASH_MSF
    uint32_t extend_addr,flash_addr;
    extend_addr = addr >> 24;
    flash_addr = 0xFFFFFF & addr;
    if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
    {
        return RETURN_ERR;
    }
    if(RETURN_ERR == flash_policy_erase(spic,flash_addr,size))
    {
        return RETURN_ERR;
    }
    return RETURN_OK;
#else
    return flash_policy_erase(spic,addr,size);
#endif
}

/**
 * @brief Write FLASH, compatible with Flash above 32M
 *
 * @param spic spiflashcontroller
 * @param addr FLASH address
 * @param buf mem address
 * @param size size
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t flash_write(spic_base_t spic,uint32_t addr,uint32_t buf,uint32_t size)
{
#if FLASH_F_SAME_AS_IP_CORE
    spic_clk_bypass_en(spic,DISABLE);
#else
    spic_change_clk(spic, SPIFLASH_NORMAL_CLK);
#endif

#if FLASH_MSF
    uint32_t extend_addr,mem_addr,flash_addr,write_size,residue_size,block_count;
    residue_size = size;
    mem_addr = buf;
    extend_addr = addr >> 24;
    flash_addr = 0xFFFFFF & addr;
    write_size = FLASH_SISZE_16M - flash_addr;
    if(write_size < residue_size)
    {
        /* There is a cross-border situation */
        if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == flash_quad_write(spic,flash_addr,mem_addr,write_size))
        {
            return RETURN_ERR;
        }
        flash_addr += write_size;
        mem_addr += write_size;
        residue_size -= write_size;
        extend_addr += 1;
    }
    else
    {
        /* No cross-border situations */
        if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == flash_quad_write(spic,flash_addr,mem_addr,residue_size))
        {
            return RETURN_ERR;
        }
        return RETURN_OK;
    }
    /* Calculate how many blocks are left */
    block_count = residue_size / FLASH_SISZE_16M;
    for(int i = 0;i < block_count;i++)
    {
        if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == flash_quad_write(spic,flash_addr,mem_addr,FLASH_SISZE_16M))
        {
            return RETURN_ERR;
        }
        flash_addr += FLASH_SISZE_16M;
        mem_addr += FLASH_SISZE_16M;
        residue_size -= FLASH_SISZE_16M;
        extend_addr += 1;
    }
    /* Is there less than one piece of data left? */
    if(residue_size)
    {
        if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == flash_quad_write(spic,flash_addr,mem_addr,residue_size))
        {
            return RETURN_ERR;
        }
    }
    return RETURN_OK;
#else
    return flash_quad_write(spic,addr,buf,size);
#endif
}

#if SPIFLASH_NORMAL_READ
/**
 * @brief Read FLASH, compatible with Flash above 32M
 *
 * @param spic spiflashcontroller
 * @param buf mem address
 * @param addr FLASH address
 * @param size size
 *
 * @retval RETURN_OK
 * @retval RETURN_ERR
 */
int32_t flash_read(spic_base_t spic,uint32_t buf,uint32_t addr,uint32_t size)
{
#if FLASH_F_SAME_AS_IP_CORE
    spic_clk_bypass_en(spic,ENABLE);
#else
    spic_change_clk(spic, SPIFLASH_NORMAL_CLK);
#endif

#if FLASH_MSF
    uint32_t extend_addr,mem_addr,flash_addr,write_size,residue_size,block_count;
    residue_size = size;
    mem_addr = buf;
    extend_addr = addr >> 24;
    flash_addr = 0xFFFFFF & addr;
    write_size = FLASH_SISZE_16M - flash_addr;
    if(write_size < residue_size)
    {
        /* There is a cross-border situation */
        if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == flash_quad_read(spic,mem_addr,flash_addr,write_size))
        {
            return RETURN_ERR;
        }
        flash_addr += write_size;
        mem_addr += write_size;
        residue_size -= write_size;
        extend_addr += 1;
    }
    else
    {
        /* No cross-border situations */
        if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == flash_quad_read(spic,mem_addr,flash_addr,residue_size))
        {
            return RETURN_ERR;
        }
        return RETURN_OK;
    }
    /* Calculate how many blocks are left */
    block_count = residue_size / FLASH_SISZE_16M;
    for(int i = 0;i < block_count;i++)
    {
        if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == flash_quad_read(spic,mem_addr,flash_addr,FLASH_SISZE_16M))
        {
            return RETURN_ERR;
        }
        flash_addr += FLASH_SISZE_16M;
        mem_addr += FLASH_SISZE_16M;
        residue_size -= FLASH_SISZE_16M;
        extend_addr += 1;
    }
    /* Is there less than one piece of data left? */
    if(residue_size)
    {
        if(RETURN_ERR == spic_write_extend_addr_register(spic,extend_addr))
        {
            return RETURN_ERR;
        }
        if(RETURN_ERR == flash_quad_read(spic,mem_addr,flash_addr,residue_size))
        {
            return RETURN_ERR;
        }
    }
    return RETURN_OK;
#else
    return flash_quad_read(spic,buf,addr,size);
#endif
}
#endif

