#ifndef __SPIC_H_
#define __SPIC_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#define SPIC_DMA_MODEFI              0      /*After the chip comes back and the main frequency is increased, we will test which method is more efficient and requires less code.*/

#define FLASH_F_SAME_AS_IP_CORE     (0)     /*1: The flash clock and IPCORE have the same frequency. 0: different frequency */

#define RX_NAGE_SAMPLE               0      /*FLASH timing window adjustment: 0 rising edge sampling, 1 falling edge sampling */
#define RX_NAGE_EN                   1      /*FLASH timing window adjustment: 0, 1    */
#define DELAY_LINE                   0x1a   /*FLASH timing window adjustment: 1 ~ 32  */

typedef enum/*!< Function: Relationship between flash device clock and core_clk clock frequency */
{
    FLASH_CLK_DIV_2 = 0,/*!< Function: 2-way frequency */
    FLASH_CLK_DIV_4 = 1,/*!< Function: 4-way frequency */
    FLASH_CLK_DIV_6 = 2,/*!< Function: 6-way frequency */
    FLASH_CLK_DIV_8 = 3,/*!< Function: 8-way frequency */
}flash_clk_div_t;

typedef enum/*!< Function: Mode selection for sending commands, addresses, and data */
{
    MD_SEL_LINE_1           =  0,/*!< Function: Single line mode */
    MD_SEL_LINE_4           =  1,/*!< Function: Four-wire mode */
    MD_SEL_LINE_8           =  2,/*!< Function: Eight-wire mode */
    MD_SEL_RESERVED_0       =  3,/*!< Function: Reserved */
    MD_SEL_LINE_1_MERGE     =  4,/*!< Function: Single line MERGE mode */
    MD_SEL_LINE_4_MERGE     =  5,/*!< Function: Four-wire MERGE mode */
    MD_SEL_RESERVED_1       =  6,/*!< Function: Reserved */
    MD_SEL_RESERVED_2       =  7,/*!< Function: Reserved */
    MD_SEL_DTR_LINE_1       =  8,/*!< Function: DTR single line mode */
    MD_SEL_DTR_LINE_4       =  9,/*!< Function: DTR four-wire mode */
    MD_SEL_DTR_LINE_8       = 10,/*!< Function: DTR eight-wire mode */
    MD_SEL_RESERVED_3       = 11,/*!< Function: Reserved */
    MD_SEL_DTR_LINE_1_MERGE = 12,/*!< Function: DTR single line MERGE mode */
    MD_SEL_DTR_LINE_4_MERGE = 13,/*!< Function: DTR four-wire MERGE mode */
    MD_SEL_RESERVED_4       = 14,/*!< Function: Reserved */
}md_sel_t;

typedef enum
{
    FLASH_FLAG_WRITE = 0,/*!< write */
    FLASH_FLAG_READ  = 1,/*!< read */
}flash_flag_t;

typedef struct
{
    flash_clk_div_t flash_clk_div;/*!< Function: flash clock frequency division */
    uint32_t flash_sel;/*!< Function: flash selection: 0: flash0; 1: flash1 */
    uint32_t addr_size;/*!< Function: Address width (unit Byte) */
}spic_init_t,*spic_init_p;

typedef struct
{
    md_sel_t cmd_md;/*!< Function: Command mode (the general address mode is the same as the command mode) */
    md_sel_t data_md;/*!< Function: Data Mode */
    uint32_t cmd0;/*!< Function: Command 0 */
    uint32_t cmd1;/*!< Function: Command 1 */
    uint32_t addr;/*!< Function: Operation address */
    uint32_t addr_en;/*!< Function: Whether the address is valid */
    uint32_t dummy;/*!< Function: Dummy Cycle */
    uint32_t dummy_en;/*!< Function: Is Dummy valid? */
}spic_base_config_t,*spic_base_config_p;

int32_t spic_cmd(uint32_t spic_base,spic_base_config_p spic_base_config);

int32_t spic_read_by_cpu(uint32_t spic_base,spic_base_config_p spic_base_config,uint8_t* read_data,uint32_t read_len);

int32_t spic_write_by_cpu(uint32_t spic_base,spic_base_config_p spic_base_config,uint8_t* write_data,uint32_t write_len);

int32_t spic_readwrite_by_dma(uint32_t spic_base,spic_base_config_p spic_base_config,uint8_t* data,uint32_t len,flash_flag_t flag);

int32_t spic_read_xip(uint32_t spic_base,spic_base_config_p spic_base_config,uint8_t* read_data,uint32_t read_len);

int32_t spic_init(uint32_t spic_base,spic_init_p init);

int32_t spic_clk_phase_set(uint32_t spic_base,uint32_t tx_shift,uint32_t tx_nege_en,uint32_t rx_shift,uint32_t rx_nege_en);

void spic_hardware_reset(uint32_t spic_base,uint8_t enable);

int32_t spic_xip_config(uint32_t spic_base,spic_base_config_p spic_base_config);

uint32_t spic_prefetch_en(uint32_t spic_base,bool en);

void spic_change_clk(uint32_t spic_base,flash_clk_div_t clk);

#ifdef __cplusplus
}
#endif

#endif
