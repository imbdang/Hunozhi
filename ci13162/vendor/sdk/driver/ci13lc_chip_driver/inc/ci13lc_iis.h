/**
 * @file ci13lc_iis.h
 * @brief Third-generation chip IIS underlying driver interface header file
 * @version 0.1
 * @date 2021-07-05
 * 
 * @copyright Copyright (c) 2021  Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef __CI13LC_IIS_H
#define __CI13LC_IIS_H

#include "ci_system.h"
#include "ci_iisdma.h" 
#include "ci_scu.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif 

/**
 * @brief IISController definition
 */
typedef enum
{
    IIS0 = HAL_IIS0_BASE,
    IIS1 = HAL_IIS1_BASE,
}iis_base_t;

/**
 * @brief IISdata width
 * 
 */
typedef enum
{
    IIS_DW_16BIT = 0,
    IIS_DW_24BIT = 1,
    IIS_DW_32BIT = 2,
    IIS_DW_20BIT = 3,
}iis_data_width_t;

/**
 * @brief IIS Data format (standard IIS format, left-aligned format, right-aligned format)
 * 
 */
typedef enum
{
    IIS_DF_IIS = 0,   /*!<IIS format standard */
    IIS_DF_MSB = 1,   /*!<Left-aligned (MSB) format standard */
    IIS_DF_LSB = 2,   /*!< Right justified (LSB) format standard */
}iis_data_format_t;

/**
 * @brief IIS Channel selection (mono or dual channel)
 * 
 */
typedef enum
{
    IIS_SC_STEREO = 0, /*!< Binaural */
    IIS_SC_MONO   = 1, /*!< mono */
}iis_sound_channel_t;

/**
 * @brief IIS TX transmit channel selection
 * 
 */
typedef enum
{
    IIS_TX_CHANNAL_TX0 = 0,
    IIS_TX_CHANNAL_TX1 = 1,
}iis_tx_channal_t;

/**
 * @brief IIS TX transmit FIFO trigger level configuration
 * 
 */
typedef enum
{
    IIS_TX_FIFO_1D2 = 0,    /*!< Send FIFO trigger depth 1/2 empty (16 words) */
    IIS_TX_FIFO_1D4 = 1,    /*!< Send FIFO trigger depth 1/4 empty (8 words) */
}iis_txfifo_trig_t;

/**
 * @brief IIS RX receiving channel
 * 
 */
typedef enum
{
    IIS_RX_CHANNAL_RX0 = 0,
    IIS_RX_CHANNAL_RX1 = 1,
    IIS_RX_CHANNAL_RX2 = 2,
}iis_rx_channal_t;

/**
 * @brief IIS RX receive FIFO trigger level configuration
 * 
 */
typedef enum
{
    IIS_RX_FIFO_1D4 = 0,    /*!<Receive FIFO trigger depth 1/4 full (32 words) */
    IIS_RX_FIFO_1D8 = 1,    /*!<Receive FIFO trigger depth 1/8 full (16 words) */
    IIS_RX_FIFO_1D16 = 2,   /*!<Receive FIFO trigger depth 1/16 full (8 words) */
    IIS_RX_FIFO_1D32 = 3,   /*!<Receive FIFO trigger depth 1/32 full (4 words) */
}iis_rxfifo_trig_t;

/**
 * @brief IIS The proportional relationship between SCK and LRCK on the bus
 * 
 */
typedef enum
{
    IIS_SCK_LRCK_32 = 0,    /*!< Only 16bit can be configured*/
    IIS_SCK_LRCK_64 = 1,    /*!< */
}iis_sck_lrck_t;

typedef enum
{
    IIS_ENABLE = 1,     /*!< enable*/
    IIS_DISABLE = 0,    /*!<Disable */
}iis_cmd_t;

/**
 * @brief IIS TX initialization structure
 * 
 */
typedef struct
{
    iis_sck_lrck_t sck_lrck;          /*!<The proportional relationship between SCK and LRCK on the bus */
    iis_tx_channal_t cha;             /*!<TX transmit channel selection */
    iis_txfifo_trig_t txfifo_trig;    /*!< TX transmit FIFO trigger level configuration */
    iis_data_width_t txch_dw;         /*!< TX data width*/
    uint32_t txch_copy;               /*!< TX channel copy function, single channel data is copied to dual channels and sent out (can only be configured if mono channel is configured)*/
    iis_data_format_t tx_df;          /*!< IIS data format (standard IIS format, left-aligned format, right-aligned format)*/
    iis_sound_channel_t tx_sc;        /*!< IIS channel selection (mono or dual channel)*/
    uint32_t tx_merge;                /*!< Dual-channel merge together (can only be configured when dual-channel is configured, and the data width must be 16bit), 1 enable; 0 disable*/
    uint32_t tx_swap;                 /*!< The left and right channel data are swapped when sending (the left channel is sent to the right channel in mono), 1 enable; 0 disable*/
}iis_tx_config_t,*iis_tx_config_p;

/**
 * @brief IIS RX initialization structure
 * 
 */
typedef struct
{
    iis_sck_lrck_t sck_lrck;          /*!<The proportional relationship between SCK and LRCK on the bus */
    iis_rx_channal_t cha;             /*!< RX receiving channel selection */
    iis_rxfifo_trig_t rxfifo_trig;    /*!< RX receive FIFO trigger level configuration */
    iis_data_width_t rxch_dw;         /*!<RX data width*/
    iis_data_format_t rx_df;          /*!< IIS data format (standard IIS format, left-aligned format, right-aligned format)*/
    iis_sound_channel_t rx_sc;        /*!< IIS channel selection (mono or dual channel)*/
    uint32_t rx_merge;                /*!< Two 16bit merges together (the data width is 16bit to merge), 1 enable; 0 disable */
    uint32_t rx_swap;                 /*!< The left and right channel data are swapped during reception (the left channel is sent to the right channel in mono), 1 enable; 0 disable */
}iis_rx_config_t,*iis_rx_config_p;

/**
 * @brief IIS TX initialization structure
 * 
 */
typedef struct
{
    //!IISDMA transfer address wraparound interrupt occurs, how many times does IISDMA need to be transferred?
    IISDMA_RXTXxRollbackADDR rollbackaddr0size;
    //!IISDMA transfer address wraparound interrupt occurs, how many times does IISDMA need to be transferred?
    IISDMA_RXTXxRollbackADDR rollbackaddr1size;
    //!Data size of a single transfer by IISDMA
    IISDMA_TXRXSingleSIZEx tx0singlesize;
    //!Data size of a single transfer by IISDMA
    IISDMA_TXRXSingleSIZEx tx1singlesize;
    //!IISDMACha
    IISDMAChax iisdmacha;
}IIS_DMA_TXInit_Typedef;


/**
 * @brief IIS RX initialization structure
 * 
 */
typedef struct
{
    //!RX address setting
    unsigned int rxaddr;
    //!After how many times IISDMA transfers, a transfer completion interrupt is generated.
    IISDMA_RXxInterrupt rxinterruptsize;
    //!After how many times IISDMA transfers, an address wraparound interrupt occurs.
    IISDMA_RXTXxRollbackADDR rollbackaddrsize;
    //!IISDMA single transfer data size
    IISDMA_TXRXSingleSIZEx rxsinglesize;
    //!IISDMACha
    IISDMAChax iisdmacha;
}IIS_DMA_RXInit_Typedef;

void iis_tx_enable(uint32_t iis_base,iis_tx_channal_t cha,FunctionalState cmd);
void iis_tx_l_mute(uint32_t iis_base,iis_tx_channal_t cha,FunctionalState cmd);
void iis_tx_r_mute(uint32_t iis_base,iis_tx_channal_t cha,FunctionalState cmd);
void iis_tx_chk(uint32_t iis_base,iis_tx_channal_t cha,FunctionalState cmd);
void iis_tx_config(uint32_t iis_base,iis_tx_config_p tx_cfg);
void iis_tx_same(uint32_t iis_base,FunctionalState cmd);

void iis_rx_enable(uint32_t iis_base,iis_rx_channal_t cha,FunctionalState cmd);
void iis_rx_mute(uint32_t iis_base,iis_rx_channal_t cha,FunctionalState cmd);
void iis_rx_chk(uint32_t iis_base,iis_rx_channal_t cha,FunctionalState cmd);
void iis_rx_dma_chk(uint32_t iis_base,iis_rx_channal_t cha,FunctionalState cmd);
void iis_rx_config(uint32_t iis_base,iis_rx_config_p rx_cfg);
void iis_rx_cha_merge(uint32_t iis_base,uint8_t enable_rx0,uint8_t enable_rx1,uint8_t enable_rx2);

void iis_int_handler(uint32_t iis_base);

void IISx_TXDMA_Init(IIS_DMA_TXInit_Typedef* IISDMA_Str);
void IISx_RXDMA_Init(IIS_DMA_RXInit_Typedef* IISDMA_Str);

#ifdef __cplusplus
}
#endif 

#endif /*__IIS_H*/

/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/

