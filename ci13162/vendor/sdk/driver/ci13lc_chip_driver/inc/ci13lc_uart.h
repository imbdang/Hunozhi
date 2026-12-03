/**
 * @file ci13lc_uart.h
 * @brief  UARTdriver file
 * @version 0.1
 * @date 2019-10-25
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#ifndef _CI13LC_UART_H_
#define _CI13LC_UART_H_


#include <stdio.h>
#include <ci_system.h>

#ifdef __cplusplus
 extern "C" {
#endif

/**
 * @ingroup ci13lc_chip_driver
 * @defgroup ci13lc_uart ci13lc_uart
 * @brief CI13LCChip UART driver
 * @{
 */

#define UART0_DMA_ADDR 0x61000000 /*!< UART0 DMA address */
#define UART1_DMA_ADDR 0x62000000 /*!< UART1 DMA address */
#define UART2_DMA_ADDR 0x63000000 /*!< UART2 DMA address */

/**
 * @brief UARTReceive error flag register definition
 */
typedef enum
{
    UART_FramingError    = 0,  /*!< Frame error */
    UART_ParityError     = 1,  /*!< Parity error */
    UART_BreakError      = 2,  /*!< break error */
    UART_OverrunError    = 3,  /*!< Run timeout error */
}UART_ERRORFLAG;

/**
 * @brief UARTFlag register definition
 */
typedef enum
{
    UART_CTS     = 0,  /*!< Send clear flag */
    UART_DSR     = 1,  /*!<Data ready flag */
    UART_DCD     = 2,  /*!< Data carrier check flag */
    UART_RI      = 3,  /*!< Bell Indicator Signal */
    UART_BUSY    = 4,  /*!< UART busy flag */
    UART_RXFF    = 5,  /*!<Receive FIFO full flag */
    UART_RXFE    = 6,  /*!<Receive FIFO empty flag */
    UART_TXFF    = 7,  /*!< Send FIFO full flag */
    UART_TXFE    = 8,  /*!< Send FIFO empty flag */
    UART_EOC     = 9,  /*!<Complete current transfer flag */
    UART_EDF     = 10, /*!< data error flag */
}UART_FLAGStatus;

/**
 * @brief UARTBaud rate definition
 */
typedef enum
{
    UART_BaudRate2400       = 2400,    /*!< 2400Bps */
    UART_BaudRate4800       = 4800,    /*!< 4800Bps */
    UART_BaudRate9600       = 9600,    /*!< 9600Bps */
    UART_BaudRate19200      = 19200,   /*!< 19200Bps */
    UART_BaudRate38400      = 38400,   /*!< 38400Bps */
    UART_BaudRate57600      = 57600,   /*!< 57600Bps */
    UART_BaudRate115200     = 115200,  /*!< 115200Bps */
    UART_BaudRate230400     = 230400,  /*!< 230400Bps */
    UART_BaudRate380400     = 380400,  /*!< 380400Bps */
    UART_BaudRate460800     = 460800,  /*!< 460800Bps */
    UART_BaudRate921600     = 921600,  /*!< 921600Bps */
    UART_BaudRate1M         = 1000000, /*!< 1MBps */
    UART_BaudRate2M         = 2000000, /*!< 2MBps */
    UART_BaudRate3M         = 3000000, /*!< 3MBps */
}UART_BaudRate;


/**
 * @brief UARTDefinition of valid data bits in each frame
 */
typedef enum
{
    UART_WordLength_5b    = 0, /*!< 5Bit valid bit */
    UART_WordLength_6b    = 1, /*!< 6Bit valid bit */
    UART_WordLength_7b    = 2, /*!< 7Bit valid bit */
    UART_WordLength_8b    = 3, /*!< 8Bit valid bit */
}UART_WordLength;

/**
 * @brief UARTStop bit definition
 */
typedef enum
{
    UART_StopBits_1        = 0, /*!< 1Bit stop bit */
    UART_StopBits_1_5      = 1, /*!< 1.5Bit stop bit */
    UART_StopBits_2        = 2, /*!< 2Bit stop bit */
}UART_StopBits;

/**
 * @brief UARTParity check definition
 */
typedef enum
{
    UART_Parity_No         = 0x0, /*!< No parity */
    UART_Parity_Odd        = 0x01, /*!< odd parity */
    UART_Parity_Even       = 0x03, /*!< even parity */
}UART_Parity;

/**
 * @brief UARTBus data transfer mode definition
 */
typedef enum
{
    UART_Byte    = 1, /*!< Send data to TxFIFO in Byte mode */
    UART_Word    = 0, /*!< Send data to TxFIFO in Word mode */
}UART_ByteWord;

/**
 * @brief UARTControl register definition
 */
typedef enum
{
    UART_CTSHardwareFlowCtrl    = 15, /*!< CTS hardware flow control signal control bit */
    UART_RTSHardwareFlowCtrl    = 14, /*!<RTS hardware flow control signal control bit */
    UART_Out2_RI                = 13, /*!<  */
    UART_Out1_DCD               = 12, /*!<  */
    UART_RTS                    = 11, /*!< Request to send */
    UART_DTR                    = 10, /*!<Data transfer ready control bit */
    UART_RXE                    = 9,  /*!< UART allows receiving control bits */
    UART_TXE                    = 8,  /*!< UART allows sending control bits */
    UART_LoopBackE              = 7,  /*!< UART loopback mode control bit */
    UART_NCED                   = 1,  /*!< Ignore error data flag control bit */
}UART_CRBitCtrl;

/**
 * @brief UART Tx/RxFIFO trigger depth definition
 */
typedef enum
{
    UART_FIFOLevel1_8      = 0, /*!< 2Word (both RX/TXFIFO can be configured) */
    UART_FIFOLevel1_4      = 1, /*!< 4Word (both RX/TXFIFO can be configured) */
    UART_FIFOLevel1_2      = 2, /*!< 8Word (both RX/TXFIFO can be configured) */
    UART_FIFOLevel3_4      = 3, /*!< 12Word (both RX/TXFIFO can be configured) */
    UART_FIFOLevel7_8      = 4, /*!< 14Word (both RX/TXFIFO can be configured) */
    UART_FIFOLevel1        = 5, /*!< 1Byte (only RxFIFO configurable) */
    UART_FIFOLevel2        = 6, /*!< 2Byte (only RxFIFO configurable) */
}UART_FIFOLevel;

/**
 * @brief UARTInterrupt flag definition
 */
typedef enum
{
    UART_ErrorDataInt        = 11, /*!<Data error interrupt flag */
    UART_OverrunErrorInt     = 10, /*!< Run timeout error interrupt flag */
    UART_BreakErrorInt       = 9,  /*!< break error break flag */
    UART_ParityErrorInt      = 8,  /*!< Parity error interrupt flag */
    UART_FramingErrorInt     = 7,  /*!< Frame error interrupt flag */
    UART_RXTimeoutInt        = 6,  /*!<Receive timeout interrupt flag */
    UART_TXInt               = 5,  /*!< Send interrupt flag */
    UART_RXInt               = 4,  /*!<Receive interrupt flag */
    UART_DSRModemInt         = 3,  /*!< Data carrier check interrupt flag */
    UART_DCDModemInt         = 2,  /*!<Data ready interrupt flag */
    UART_CTSModemInt         = 1,  /*!< Send clear interrupt flag */
    UART_RIModemInt          = 0,  /*!< Ring interrupt flag */
    UART_AllInt              = 12, /*!< Operate all interrupt flags */
}UART_IntMask;

/**
 * @brief UART definition
 */
typedef enum
{
    UART_RXDMA        = 0, /*!< UART receives DMA enable signal */
    UART_TXDMA        = 1, /*!< UART sends DMA enable signal */
}UART_TXRXDMA;

/**
 * @brief Oversampling rate used for baud rate detection
 */
typedef enum
{
    UART_BAUD_SAMPLERATE_64        = 0, /*!< 64 times */
    UART_BAUD_SAMPLERATE_128       = 1, /*!< 128 times */
}UART_BaudSampleRate;

/**
 * @brief Baud rate offset status
 */
typedef enum
{
    UART_BAUD_STATUS_NO        = 0, /*!< no deviation */
    UART_BAUD_STATUS_LOW       = 1, /*!< low deviation */
    UART_BAUD_STATUS_HIGH      = 2, /*!< high deviation */
    UART_BAUD_STATUS_UNCERTAIN = 3, /*!< uncertain */
}UART_BaudStatus;

/**
 * @brief Baud rate interrupt status
 */
typedef enum
{
    UART_BAUD_INT_DTCT_VAILD       = 0, /*!< baud_dtct_valid_int */
    UART_BAUD_INT_DTCT_BIGERR      = 1, /*!< baud_dtct_bigerr_int */
    UART_BAUD_INT_DTCT_UNSTABLERR  = 2, /*!< baud_dtct_unstablerr_int */
    UART_BAUD_INT_STUCK_ZERO_ERR   = 3, /*!< baud_stuck_zero_err_int */
}UART_BaudInt;

/**
 * @brief DMAdata width
 */
typedef enum
{
    UART_DmaWidth_Byte       = 0, /*!<Transmit by byte */
    UART_DmaWidth_Halfword   = 1, /*!<Transmit by halfword */
    UART_DmaWidth_Word       = 2, /*!< Transfer by word */
}UART_DmaWidth;

void UartPollingSenddata(UART_TypeDef* UARTx, char ch);
char UartPollingReceiveData(UART_TypeDef* UARTx);
void UARTPollingConfig(UART_TypeDef* UARTx, UART_BaudRate uartbaudrate);
void UART_IntMaskConfig(UART_TypeDef* UARTx,UART_IntMask intmask,FunctionalState cmd);
void UARTInterruptConfig(UART_TypeDef* UARTx,UART_BaudRate bd);
void UARTDMAConfig(UART_TypeDef* UARTx, UART_BaudRate uartbaudrate);
int UART_MaskIntState(UART_TypeDef* UARTx,UART_IntMask intmask);
void UART_IntClear(UART_TypeDef* UARTx,UART_IntMask intmask);
unsigned char UART_RXDATA(UART_TypeDef* UARTx);
int UART_ERRORSTATE(UART_TypeDef* UARTx,UART_ERRORFLAG uarterrorflag);
void UART_TXDATAConfig(UART_TypeDef* UARTx,unsigned int val);
int UART_FLAGSTAT(UART_TypeDef* UARTx,UART_FLAGStatus uartflag);
int UART_BAUDRATEConfig(UART_TypeDef* UARTx,UART_BaudRate uartbaudrate);
void UART_FIFOClear(UART_TypeDef* UARTx);
int UART_LCRConfig(UART_TypeDef* UARTx,UART_WordLength wordlength,\
          UART_StopBits uartstopbits,UART_Parity uartparity);
int UART_TXFIFOByteWordConfig(UART_TypeDef* UARTx,UART_ByteWord uarttxfifobit);
void UART_EN(UART_TypeDef* UARTx,FunctionalState cmd);
void UART_CRConfig(UART_TypeDef* UARTx,UART_CRBitCtrl crbitctrl,FunctionalState cmd);
void UART_RXFIFOConfig(UART_TypeDef* UARTx,UART_FIFOLevel fifoleve);
void UART_TXFIFOConfig(UART_TypeDef* UARTx,UART_FIFOLevel fifoleve);
int UART_RawIntState(UART_TypeDef* UARTx,UART_IntMask intmask);
void UART_TXRXDMAConfig(UART_TypeDef* UARTx,UART_TXRXDMA uartdma);
void UART_TimeoutConfig(UART_TypeDef* UARTx,unsigned short time);
void UartPollingSenddone(UART_TypeDef* UARTx);
void UART_DMAByteWordConfig(UART_TypeDef* UARTx, FunctionalState cmd);
void UartSetCLKBase(UART_TypeDef *UARTx);
void UART_NO_STOP_EN(UART_TypeDef *UARTx,FunctionalState cmd);

UART_BaudStatus UartBaudStatusRead(UART_TypeDef *UARTx);
void UartBaudSampleRateSet(UART_TypeDef *UARTx,UART_BaudSampleRate sample);
void UartBaudIntClear(UART_TypeDef *UARTx, UART_BaudInt status);
uint32_t UartBaudIntStatus(UART_TypeDef *UARTx, UART_BaudInt status);
void UartBaudIntMask(UART_TypeDef *UARTx, UART_BaudInt status, FunctionalState en);
void UARTDMAElseConfig(UART_TypeDef* UARTx, UART_BaudRate uartbaudrate, UART_DmaWidth width_type);
uint32_t UartBaudSampleRateGet(UART_TypeDef *UARTx);
void UartBaudCheckEnable(UART_TypeDef *UARTx,FunctionalState en);
uint32_t UartBaudIntRawStatus(UART_TypeDef *UARTx, UART_BaudInt status);
uint32_t UartBaudSample0ReadCount(UART_TypeDef *UARTx);
uint32_t UartBaudSample0ReadBit(UART_TypeDef *UARTx);

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif /*__UART_H*/
