/**
 * @file ci13lc_iisdma.h
 * @brief The header file of the second-generation chip IISDMA underlying driver interface
 * @version 0.1
 * @date 2019-05-10
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */
#ifndef __CI13LC_IISDMA_H
#define __CI13LC_IISDMA_H


#include "ci_system.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @ingroup ci13lc_chip_driver
 * @defgroup ci13lc_iisdma ci13lc_iisdma
 * @brief CI13LCChip iisdma driver
 * @{
 */

#define IIS_DMA_TEST 1

/**
 * @brief IISDMA TX or RX selection
 *
 */
typedef enum
{
	//!Enable IISDMA TX
	IISxDMA_TX_EN 	=1,
	//!Enable IISDMA RX
	IISxDMA_RX_EN	=0,
}IISDMA_TXRX_ENx;


/**
 * @brief IISDMAPriority settings for different channels in
 *
 */
typedef enum
{
	//!IIS0>IIS1>IIS2
	IISDMA_Priority0 =0,
	//!IIS0>IIS2>IIS1
    IISDMA_Priority1,
	//!IIS1>IIS0>IIS2
	IISDMA_Priority2,
	//!IIS1>IIS2>IIS0
	IISDMA_Priority3,
	//!IIS2>IIS0>IIS1
	IISDMA_Priority4,
	//!IIS2>IIS1>IIS0
	IISDMA_Priority5,
	//!IIS0>IIS1>IIS2
	IISDMA_Priority6,
}IISDMA_Priorityx;


/**
 * @brief Channel corresponding to each IISDMA
 *
 */
typedef enum
{
	//!Channel 0
	IISDMACha0=0,
	//!Channel 1
	IISDMACha1=1,
	//!Channel 2
	IISDMACha2=2,
}IISDMAChax;


/**
 * @brief IISDMAData size for a single transfer
 *
 */
typedef enum
{
	//!Transfer 16byte of data at a time
	IISDMA_TXRXSINGLESIZE16bytes =1,
	//!Transfer 32byte of data at a time
	IISDMA_TXRXSINGLESIZE32bytes =2,
	//!Transfer 48bytes of data at a time
	IISDMA_TXRXSINGLESIZE48bytes =3,
	//!Transfer 64 bytes of data at a time
	IISDMA_TXRXSINGLESIZE64bytes =4,
	//!Transfer 80byte of data at a time
	IISDMA_TXRXSINGLESIZE80bytes =5,
	//!Transfer 96 bytes of data at a time
	IISDMA_TXRXSINGLESIZE96bytes =6,
	/*...*/
	//!Transfer 128byte of data at a time
	IISDMA_TXRXSINGLESIZE128bytes =8,
	//!Transfer 496 bytes of data at a time
	IISDMA_TXRXSINGLESIZE496bytes =31,
}IISDMA_TXRXSingleSIZEx;


/**
 * @brief IISDMAAfter how many times it has been moved, the address wraps around and is interrupted.
 *
 */
typedef enum
{
	//!Write wraparound occurs during one transfer. If the address wraparound interrupt is enabled, an address wraparound interrupt will be generated.
	IISDMA_RXTX1RollbackADDR 	=0,
	//!Write wraparound occurred during 2 transfers. If the address wraparound interrupt is enabled, an address wraparound interrupt will be generated.
	IISDMA_RXTX2RollbackADDR	=1,
	//!Write wraparound occurs after 3 transfers. If address wraparound interrupt is enabled, address wraparound interrupt will be generated.
	IISDMA_RXTX3RollbackADDR	=3,
	/*...*/
	//!Write wraparound occurs after 16 transfers. If address wraparound interrupt is enabled, address wraparound interrupt will be generated.
	IISDMA_RXTX16RollbackADDR	=15,
	//!Write wraparound occurs after 32 transfers. If address wraparound interrupt is enabled, address wraparound interrupt will be generated.
	IISDMA_RXTX32RollbackADDR	=31,
	//!Write wraparound occurs after 40 transfers. If the address wraparound interrupt is enabled, an address wraparound interrupt will occur.
	IISDMA_RXTX40RollbackADDR   =39,
	//!Write wraparound occurs after 64 transfers. If address wraparound interrupt is enabled, address wraparound interrupt will be generated.
    IISDMA_RXTX64RollbackADDR   =63,
	//!Write wraparound occurs after 512 transfers. If address wraparound interrupt is enabled, address wraparound interrupt will be generated.
	IISDMA_RXTX512RollbackADDR  =511,
	//!Write wraparound occurred during transfer 1024 times. If the address wraparound interrupt is enabled, an address wraparound interrupt will be generated.
	IISDMA_RXTX1024RollbackADDR	=1023,
}IISDMA_RXTXxRollbackADDR;


/**
 * @brief IISDMAAfter how many times of transmission, the transmission is completed and interrupted.
 *
 */
typedef enum
{
	//!After 1 transfer, if the transfer completion interrupt is enabled, a transfer completion interrupt will be generated.
	IISDMA_RX1Interrupt 	=0,
	//!After 2 transfers, if the transfer completion interrupt is enabled, a transfer completion interrupt will be generated.
	IISDMA_RX2Interrupt		=1,
	//!After 3 transfers, if the transfer completion interrupt is enabled, a transfer completion interrupt will be generated.
	IISDMA_RX3Interrupt		=2,
	//!After 8 transfers, if the transfer completion interrupt is enabled, a transfer completion interrupt will be generated.
    IISDMA_RX8Interrupt     =7,
	//!After 8 transfers, if the transfer completion interrupt is enabled, a transfer completion interrupt will be generated.
    IISDMA_RX16Interrupt    =15,
	//!After 8 transfers, if the transfer completion interrupt is enabled, a transfer completion interrupt will be generated.
    IISDMA_RX20Interrupt    =19,

	/*.........*/
	//!After 32 transfers, if the transfer completion interrupt is enabled, a transfer completion interrupt will be generated.
	IISDMA_RX32Interrupt	=31,
}IISDMA_RXxInterrupt;



/**
 * @brief TADDR0Or TADDR1 selection
 *
 */
typedef enum
{
	//!TXADDR0
	IISDMA_TXAAD_Sel_ADDR0=0,
	//!TXADDR1
	IISDMA_TXAAD_Sel_ADDR1=1,
}IISDMA_TXADDR_Sel;



void IISDMA_DMICModeConfig(IISDMA_TypeDef* IISDMAx, FunctionalState cmd);
void IISDMA_ChannelENConfig(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, \
                           IISDMA_TXRX_ENx iisdma_txrx_sel, FunctionalState cmd);
void IISDMA_ADDRRollBackINT(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx,\
                           IISDMA_TXRX_ENx iisdma_txrx_sel,FunctionalState cmd);
void IISDMA_ChannelIntENConfig(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx,\
                              IISDMA_TXRX_ENx iisdma_txrx_sel,FunctionalState cmd);
void IISDMA_EN(IISDMA_TypeDef* IISDMAx, FunctionalState cmd);
void IISxDMA_RADDR(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, unsigned int rxaddr);
void IISxDMA_RNUM(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_RXxInterrupt iisrxtointerrupt ,\
                 IISDMA_RXTXxRollbackADDR rollbacktimes,IISDMA_TXRXSingleSIZEx rxsinglesize);
void IISxDMA_TADDR0(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, unsigned int txaddr0);
void IISxDMA_TNUM0(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_RXTXxRollbackADDR rollbackaddr,\
                  IISDMA_TXRXSingleSIZEx txsinglesize);
void IISxDMA_TADDR1(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, unsigned int txaddr1);
void IISxDMA_TNUM1(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_RXTXxRollbackADDR rollbackaddr,\
                  IISDMA_TXRXSingleSIZEx txsinglesize);
void IISDMA_PriorityConfig(IISDMA_TypeDef* IISDMAx, IISDMA_Priorityx iisdma_priority);
void IISDMA_INT_All_Clear(IISDMA_TypeDef* IISDMAx);
void IISDMA_INT_Clear(IISDMA_TypeDef* IISDMAx,unsigned int tmp);
int IISDMA_ADDRRollBackSTATE(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_TXRX_ENx iisdma_txrx_sel);
int CHECK_IISDMA_DATABUSBUSY(IISDMA_TypeDef* IISDMAx);
void IISDMA_RXCompleteClear(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx);
void IISxDMA_TXADDRRollbackInterruptClear(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx,\
                                         IISDMA_TXADDR_Sel txrestart_addr);
void IISDMA_RXTXClear(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_TXRX_ENx iisdmarxtx);
unsigned int IISxDMA_RXADDR(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx);
int IISDMA_TX_ADDR_Get(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx);
uint32_t Get_IISxDMA_RADDR(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx);
void i2s_dma_straight_to_vad(uint32_t,uint32_t block_times,uint32_t endroll_addr);

#if IIS_DMA_TEST
typedef struct
{
	IISDMA_TypeDef*              IISDMAx;
	uint32_t                  block_size;
	/*---------------------------------*/
	IISDMA_TXRXSingleSIZEx tx_single_size;
	IISDMAChax                       TxChax;
	uint8_t                    iisdma_tx;
	uint32_t        iisdma_tx_data_addr0;
	uint32_t        iisdma_tx_block_num0;
	uint32_t        iisdma_tx_data_addr1;
	uint32_t        iisdma_tx_block_num1;
	/*---------------------------------*/
	IISDMA_TXRXSingleSIZEx rx_single_size;
	IISDMAChax                       RxChax;
	uint8_t                    iisdma_rx;
	uint32_t         iisdma_rx_data_addr;
	uint32_t         iisdma_rx_block_num;
}iisdma_config_t,*iisdma_config_p;
typedef struct
{
	IISDMAChax cha;
	uint32_t addr;
}iis_data_t;
void iisdma_config(iisdma_config_p config);
#endif

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif /*__IISDMA_H*/
/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/
