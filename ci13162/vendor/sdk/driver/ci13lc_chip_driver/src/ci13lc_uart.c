/**
 * @file ci13lc_uart.c
 * @brief  UARTdriver file
 * @version 0.1
 * @date 2019-10-25
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#include "ci_uart.h"
#include "ci_scu.h"
#include "ci_core_eclic.h"
#include "ci_log.h"
#include "board.h"
#include "ci_dpmu.h"
#include "ci_dma.h"
#include "board.h"

int UART_CLK = 0; /*!< UART clock */

/**
 * @brief Under special circumstances, the data transmission master cannot issue stop. After a period of time, subsequent data transmission continues, and the module can resume transmission.
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param cmd ENABLE: Enable UART; DISABLE: Disable UART
 */
void UART_NO_STOP_EN(UART_TypeDef *UARTx,FunctionalState cmd)
{
    if (cmd != ENABLE)
    {
        UARTx->UARTCR &= ~(1 << 2);
    }
    else
    {
        UARTx->UARTCR |= (1 << 2);
    }
}

/**
 * @brief UARTReceive data in non-blocking mode (make sure the receiving FIFO is not empty when using it)
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @retval char received data
 */
unsigned char UART_RXDATA(UART_TypeDef *UARTx)
{
    return UARTx->UARTRdDR & 0xFF;
}

/**
 * @brief UARTerror flag status
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param uarterrorflag error flag
 * @retval 0 no error flag
 * @retval Non-zero values have corresponding error flags
 */
int UART_ERRORSTATE(UART_TypeDef *UARTx, UART_ERRORFLAG uarterrorflag)
{
    return UARTx->UARTRdDR & (1 << (uarterrorflag + 8));
}

/**
 * @brief UARTSend data in non-blocking mode (make sure the send FIFO is not full when using it)
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param val Need to send data
 */
void UART_TXDATAConfig(UART_TypeDef *UARTx, unsigned int val)
{
    UARTx->UARTWrDR = val;
}

/**
 * @brief Read UART Flags Register
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param uartflag UART status flag bit
 * @retval 0 no error flag
 * @retval Non-zero values have corresponding error flags
 */
int UART_FLAGSTAT(UART_TypeDef *UARTx, UART_FLAGStatus uartflag)
{
    return UARTx->UARTFlag & (1 << uartflag);
}

/**
 * @brief UARTbaud rate configuration
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param uartbaudrate baud rate
 * @retval RETURN_OK Parameters are correct
 * @retval PARA_ERROR Parameter error
 */
int UART_BAUDRATEConfig(UART_TypeDef *UARTx, UART_BaudRate uartbaudrate)
{
    unsigned int tmp;

    UartSetCLKBase(UARTx);

    UARTx->UARTIBrd = (UART_CLK / (16 * uartbaudrate));
    tmp = (UART_CLK % (16 * uartbaudrate)) * 8 / uartbaudrate;
    tmp = (tmp >> 1) + (tmp & 0x1);
    UARTx->UARTFBrd = tmp;
    if (tmp > 63) /*reg UARTFBrd is [0:5]*/
    {
        UARTx->UARTIBrd += 1;
        UARTx->UARTFBrd = 0;
    }
    return RETURN_OK;
}

/**
 * @brief Clear UART FIFO data
 *
 * @param UARTx UART group: UART0, UART1, UART2
 */
void UART_FIFOClear(UART_TypeDef *UARTx)
{
    UARTx->UARTLCR |= (1 << 4);
}

/**
 * @brief Configure UART data bits, stop bits, and parity bits
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param wordlength The number of valid data per frame, UART_WordLength_5b,...,UART_WordLength_8b
 * @param uartstopbits Stop bits, UART_StopBits_1, UART_StopBits_1_5, UART_StopBits_2
 * @param uartparity Parity selection
 * @retval RETURN_OK Parameters are correct
 * @retval PARA_ERROR Parameter error
 */
int UART_LCRConfig(UART_TypeDef *UARTx, UART_WordLength wordlength,
                   UART_StopBits uartstopbits, UART_Parity uartparity)
{
    UARTx->UARTLCR &= ~(0x7F << 0);
    UARTx->UARTLCR |= (wordlength << 5) | (uartstopbits << 2) | (uartparity << 0);
    return RETURN_OK;
}

/**
 * @brief Set the UART transmit FIFO data bit width
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param uarttxfifobit UART_Byte/UART_Word, send data to TXFIFO in byte/word mode
 * @retval RETURN_OK Parameters are correct
 * @retval PARA_ERROR Parameter error
 */
int UART_TXFIFOByteWordConfig(UART_TypeDef *UARTx, UART_ByteWord uarttxfifobit)
{
    if (UART_Word == uarttxfifobit)
    {
        UARTx->UARTLCR &= ~(1 << 8);
    }
    else
    {
        UARTx->UARTLCR |= (1 << 8);
    }
    return RETURN_OK;
}

/**
 * @brief UART enable control
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param cmd ENABLE: Enable UART; DISABLE: Disable UART
 */
void UART_EN(UART_TypeDef *UARTx, FunctionalState cmd)
{
    if (cmd != ENABLE)
    {
        UARTx->UARTCR &= ~(1 << 0);
    }
    else
    {
        UARTx->UARTCR |= (1 << 0);
    }
}

/**
 * @brief UART Signal enable control
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param crbitctrl Control signal selection
 * @param cmd ENABLE: enable; DISABLE: disable
 */
void UART_CRConfig(UART_TypeDef *UARTx, UART_CRBitCtrl crbitctrl, FunctionalState cmd)
{
    if (cmd != ENABLE)
    {
        UARTx->UARTCR &= ~(1 << crbitctrl);
    }
    else
    {
        UARTx->UARTCR |= (1 << crbitctrl);
    }
}

/**
 * @brief UART Receive FIFO trigger depth selection
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param fifoleve FIFO trigger depth selection
 */
void UART_RXFIFOConfig(UART_TypeDef *UARTx, UART_FIFOLevel fifoleve)
{
    UARTx->UARTFIFOlevel &= ~(0x7 << 3);
    UARTx->UARTFIFOlevel |= (fifoleve << 3);
}

/**
 * @brief UART Send FIFO trigger depth selection
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param fifoleve FIFO trigger depth selection
 */
void UART_TXFIFOConfig(UART_TypeDef *UARTx, UART_FIFOLevel fifoleve)
{
    UARTx->UARTFIFOlevel &= ~(0x7 << 0);
    UARTx->UARTFIFOlevel |= (fifoleve << 0);
}

/**
 * @brief UART Interrupt mask settings
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param intmask Interrupt control bits that need to be masked
 * @param cmd ENABLE: shield; DISABLE: not shield
 */
void UART_IntMaskConfig(UART_TypeDef *UARTx, UART_IntMask intmask, FunctionalState cmd)
{
    if (cmd != ENABLE)
    {
        UARTx->UARTMaskInt &= ~(1 << intmask);
    }
    else
    {
        UARTx->UARTMaskInt |= (1 << intmask);
    }
    if (UART_AllInt == intmask)
    {
        UARTx->UARTMaskInt = (cmd != ENABLE) ? 0 : 0xFFF;
    }
}

/**
 * @brief UART Original interrupt (before interrupt masking) status
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param intmask Need to query the interrupt status control bit
 * @retval 0 Query interrupt bit has no original interrupt flag
 * @retval Non-0 query interrupt bit has original interrupt flag
 */
int UART_RawIntState(UART_TypeDef *UARTx, UART_IntMask intmask)
{
    return UARTx->UARTRIS & (1 << intmask);
}

/**
 * @brief UART Interrupt status after masking
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param intmask Need to query the interrupt status control bit
 * @retval 0 Query interrupt bit has no original interrupt flag
 * @retval Non-0 query interrupt bit has original interrupt flag
 */
int UART_MaskIntState(UART_TypeDef *UARTx, UART_IntMask intmask)
{
    return UARTx->UARTMIS & (1 << intmask);
}

/**
 * @brief UART clear interrupt flag
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param intmask Need to clear the interrupt status control bit
 */
void UART_IntClear(UART_TypeDef *UARTx, UART_IntMask intmask)
{
    if (UART_AllInt != intmask)
    {
        UARTx->UARTICR |= (1 << intmask);
    }
    else
    {
        UARTx->UARTICR = 0xFFF;
    }
}

/**
 * @brief UART DMA send/receive control enable
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param uartdma UART_RXDMA: receive dma enable; UART_TXDMA: transmit dma enable
 */
void UART_TXRXDMAConfig(UART_TypeDef *UARTx, UART_TXRXDMA uartdma)
{
    UARTx->UARTDMACR |= (1 << uartdma);
}

/**
 * @brief UART  Timeout settings
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param time Timeout size: sending or receiving Bit time (1/Baudrate) Default:32,Max:1023
 */
void UART_TimeoutConfig(UART_TypeDef *UARTx, unsigned short time)
{
    UARTx->UARTTimeOut = time & 0x3FF;
}

/**
 * @brief UART DMA Byte/word transfer mode setting (only configured in DMA mode)
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param cmd ENABLE: UART DMA Byte transfer mode; DISABLE: UART DMA Word transfer mode
 */
void UART_DMAByteWordConfig(UART_TypeDef *UARTx, FunctionalState cmd)
{
    if (cmd != ENABLE)
    {
        UARTx->BYTE_HW_MODE &= ~(1 << 0);
    }
    else
    {
        UARTx->BYTE_HW_MODE |= (1 << 0);
    }
}

/**
 * @brief UART Send one byte of data in query mode
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param ch characters sent
 */
void UartPollingSenddata(UART_TypeDef *UARTx, char ch)
{
    while (UART_FLAGSTAT(UARTx,UART_TXFF))
        ;
    UARTx->UARTWrDR = (unsigned int)ch;
}

/**
 * @brief UART Query mode to receive one byte of data
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @retval char characters received
 */
char UartPollingReceiveData(UART_TypeDef *UARTx)
{
    while (UART_FLAGSTAT(UARTx,UART_RXFE))
        ;
    return UARTx->UARTRdDR & 0xff;
}

/**
 * @brief Wait for UART to complete sending
 *
 * @param UARTx UART group: UART0, UART1, UART2
 */
void UartPollingSenddone(UART_TypeDef *UARTx)
{
    while (0 == UART_FLAGSTAT(UARTx,UART_TXFE))
        ;
}


/**
 * @brief Configure the corresponding peripheral clock according to the baud rate and turn on the peripheral clock
 *
 * @param UARTx UART group: UART0, UART1, UART2
 */
void UartSetCLKBase(UART_TypeDef *UARTx)
{
    scu_set_device_gate((unsigned int)UARTx,DISABLE);
    scu_set_div_parameter((unsigned int)UARTx,2);

    #if (USE_V7 || USE_V5)
    UART_CLK = get_src_clk();    //This is only required for FPGA testing and needs to be removed after the actual chip comes back.
	#else
	UART_CLK = get_ahb_clk()/2;
    #endif
    scu_set_device_gate((unsigned int)UARTx, ENABLE);
}


/**
 * @brief UART Query mode initialization
 *
 * @param UARTx UART group: UART0, UART1, UART2
 */
void UARTPollingConfig(UART_TypeDef *UARTx, UART_BaudRate uartbaudrate)
{
    scu_set_device_reset((unsigned int)UARTx);
    scu_set_device_reset_release((unsigned int)UARTx);

    UART_BAUDRATEConfig(UARTx, uartbaudrate);

    pad_config_for_uart(UARTx);
    
    UART_EN(UARTx, DISABLE);
    UART_CRConfig(UARTx, UART_TXE, ENABLE);
    UART_CRConfig(UARTx, UART_RXE, ENABLE);

    UART_TXFIFOByteWordConfig(UARTx, UART_Byte);
    UART_LCRConfig(UARTx, UART_WordLength_8b, UART_StopBits_1, UART_Parity_No);
    UART_RXFIFOConfig(UARTx, UART_FIFOLevel1_4);
    UART_TXFIFOConfig(UARTx, UART_FIFOLevel1_8);

    UART_IntClear(UARTx, UART_AllInt);
    UART_IntMaskConfig(UARTx, UART_AllInt, ENABLE);
    UART_FIFOClear(UARTx);
    UART_CRConfig(UARTx, UART_NCED, DISABLE);
    UART_EN(UARTx, ENABLE);
}

/**
 * @brief UART Interrupt mode initialization
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param bd Send/receive baud rate
 */
void UARTInterruptConfig(UART_TypeDef *UARTx, UART_BaudRate bd)
{
    IRQn_Type Uart_IRQ_Num = UART2_IRQn;
    if (UART0 == UARTx)
    {
        Uart_IRQ_Num = UART0_IRQn;
    }
    else if (UART1 == UARTx)
    {
        Uart_IRQ_Num = UART1_IRQn;
    }
    scu_set_device_reset((unsigned int)UARTx);
    scu_set_device_reset_release((unsigned int)UARTx);

    #if UART_BAUDRATE_CALIBRATE
    scu_set_device_gate((unsigned int)UARTx, ENABLE);
    UartBaudIntMask(UARTx, 0, ENABLE);
    UartBaudSampleRateSet(UARTx, (bd < 460800) ? UART_BAUD_SAMPLERATE_128:UART_BAUD_SAMPLERATE_64);
    // baudrate_calibrate_init(UART_PROTOCOL_NUMBER, UART_PROTOCOL_BAUDRATE); // Initialize baud rate calibration
    #endif

    UART_BAUDRATEConfig(UARTx, bd);

    pad_config_for_uart(UARTx);

    UART_EN(UARTx, DISABLE); 


    UART_EN(UARTx, DISABLE);
    UART_CRConfig(UARTx, UART_TXE, ENABLE);
    UART_CRConfig(UARTx, UART_RXE, ENABLE);
    UART_IntClear(UARTx, UART_AllInt);
    UART_IntMaskConfig(UARTx, UART_AllInt, ENABLE);
    UART_TXFIFOByteWordConfig(UARTx, UART_Byte);
    UART_LCRConfig(UARTx, UART_WordLength_8b, UART_StopBits_1, UART_Parity_No);
    UART_RXFIFOConfig(UARTx, UART_FIFOLevel1);
    UART_TXFIFOConfig(UARTx, UART_FIFOLevel1_8);
    UART_FIFOClear(UARTx);
    UART_CRConfig(UARTx, UART_NCED, ENABLE);
    /*if TX FIFO is empty,then TX int coming 
    Turn on interrupt and go in immediately*/
    UART_IntMaskConfig(UARTx, UART_TXInt, ENABLE);
    /*NO_STOP_EN function, UART_FramingErrorInt interrupt needs to be enabled*/
    //UART_IntMaskConfig(UARTx, UART_FramingErrorInt, DISABLE);
    UART_NO_STOP_EN(UARTx,ENABLE);
    UART_IntMaskConfig(UARTx, UART_RXInt, DISABLE);
    #if UART_BAUDRATE_CALIBRATE
    UartBaudCheckEnable(UARTx,ENABLE);
    #endif
    UART_EN(UARTx, ENABLE);
    eclic_irq_enable(Uart_IRQ_Num);
}

/**
 * @brief UART DMA mode initialization (dma transfers by byte width)
 *
 * @param UARTx UART group: UART0, UART1, UART2
 */
void UARTDMAConfig(UART_TypeDef *UARTx, UART_BaudRate uartbaudrate)
{
    pad_config_for_uart(UARTx);

    // scu_set_device_reset((unsigned int)HAL_GDMA_BASE);
    // scu_set_device_reset_release((unsigned int)HAL_GDMA_BASE);
    scu_set_device_gate((unsigned int)HAL_GDMA_BASE, ENABLE);
    //eclic_irq_enable(DMA_IRQn);
    clear_dma_translate_flag(DMACChannel0);

    scu_set_device_reset((unsigned int)UARTx);
    scu_set_device_reset_release((unsigned int)UARTx);

    UART_BAUDRATEConfig(UARTx,uartbaudrate); // LT, fpga's APB 10MHz, 921600 error   

    UART_EN(UARTx, DISABLE);

    UART_CRConfig(UARTx, UART_TXE, ENABLE);
    UART_CRConfig(UARTx, UART_RXE, ENABLE);    
    UART_TXFIFOByteWordConfig(UARTx, UART_Byte); // LT, when RXFIFOConfig byte or half-word mode, 2018.11.15
    UART_LCRConfig(UARTx, UART_WordLength_8b, UART_StopBits_1, UART_Parity_No);
    UART_RXFIFOConfig( UARTx, UART_FIFOLevel1 ); // LT, byte mode

    UART_TXFIFOConfig(UARTx, UART_FIFOLevel1_2);

    UART_DMAByteWordConfig(UARTx, ENABLE);

    UART_IntClear(UARTx, UART_AllInt);
    UART_IntMaskConfig(UARTx, UART_AllInt, ENABLE);
    UART_FIFOClear(UARTx);
    UART_CRConfig(UARTx, UART_NCED, ENABLE);
    UART_TXRXDMAConfig(UARTx, UART_RXDMA);
    UART_TXRXDMAConfig(UARTx, UART_TXDMA);
    UART_EN(UARTx, ENABLE);
}

/**
 * @brief UART DMA mode initialization (dma can optionally transmit by byte, halfword, word width)
 *
 * @param UARTx UART group: UART0, UART1, UART2
 */
void UARTDMAElseConfig(UART_TypeDef *UARTx, UART_BaudRate uartbaudrate, UART_DmaWidth width_type)
{
    pad_config_for_uart(UARTx);

    // scu_set_device_reset((unsigned int)HAL_GDMA_BASE);
    // scu_set_device_reset_release((unsigned int)HAL_GDMA_BASE);
    scu_set_device_gate((unsigned int)HAL_GDMA_BASE, ENABLE);
    //eclic_irq_enable(DMA_IRQn);
    clear_dma_translate_flag(DMACChannel0);

    scu_set_device_reset((unsigned int)UARTx);
    scu_set_device_reset_release((unsigned int)UARTx);

    UART_BAUDRATEConfig(UARTx,uartbaudrate); // LT, fpga's APB 10MHz, 921600 error   

    UART_EN(UARTx, DISABLE);
    UART_CRConfig(UARTx, UART_TXE, ENABLE);
    UART_CRConfig(UARTx, UART_RXE, ENABLE);    
    UART_LCRConfig(UARTx, UART_WordLength_8b, UART_StopBits_1, UART_Parity_No);
    
    if(width_type == UART_DmaWidth_Word)
    {
        //word
        UART_TXFIFOByteWordConfig(UARTx, UART_Word);
        UART_DMAByteWordConfig(UARTx, DISABLE);
        UART_RXFIFOConfig( UARTx, UART_FIFOLevel1_4 ); // LT, byte mode
    }
    else
    {
        //byte、halfword
        UART_TXFIFOByteWordConfig(UARTx, UART_Byte);
        UART_DMAByteWordConfig(UARTx, ENABLE);
        UART_RXFIFOConfig( UARTx, UART_FIFOLevel1 + width_type); // LT, byte mode
    }

    UART_TXFIFOConfig(UARTx, UART_FIFOLevel1_2);
    UART_IntClear(UARTx, UART_AllInt);
    UART_IntMaskConfig(UARTx, UART_AllInt, ENABLE);
    UART_FIFOClear(UARTx);
    UART_CRConfig(UARTx, UART_NCED, ENABLE);
    UART_TXRXDMAConfig(UARTx, UART_RXDMA);
    UART_TXRXDMAConfig(UARTx, UART_TXDMA);
    UART_EN(UARTx, ENABLE);
}



/**
 * @brief Read the total number of offset sampling points corresponding to the total number of bits of the baud rate deviation.
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @retval data read
 */
uint32_t UartBaudSample0ReadCount(UART_TypeDef *UARTx)
{
    return (UARTx->BAUD_SMPL_0 >> 16);
}

/**
 * @brief Read the total number of bits of baud rate deviation
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @retval data read
 */
uint32_t UartBaudSample0ReadBit(UART_TypeDef *UARTx)
{
    return (UARTx->BAUD_SMPL_0 & 0xf);
}

/**
 * @brief Read baud rate offset status
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @retval offset state
 */
UART_BaudStatus UartBaudStatusRead(UART_TypeDef *UARTx)
{
    return ((UARTx->BAUD_STATUS & (0x3 << 16)) >> 16); 
}

/**
 * @brief Set the oversampling rate configuration for baud rate detection
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param sample : Oversampling rate
 */
void UartBaudSampleRateSet(UART_TypeDef *UARTx,UART_BaudSampleRate sample)
{
    UARTx->BAUD_SMPL_RATE &= ~(0x1 << 0);
    UARTx->BAUD_SMPL_RATE |= (sample << 0);
}

/**
 * @brief Read the oversampling rate configuration for baud rate detection
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param sample : Oversampling rate
 */
uint32_t UartBaudSampleRateGet(UART_TypeDef *UARTx)
{
    return (UARTx->BAUD_SMPL_RATE & 1) ? 128:64;
}

/**
 * @brief Baud rate detection enabled
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param en : enable configuration
 */
void UartBaudCheckEnable(UART_TypeDef *UARTx,FunctionalState en)
{
    UARTx->BAUD_CR &= ~(0x1 << 0);
    UARTx->BAUD_CR |= (en << 0);
}

/**
 * @brief Baud rate detection interrupt clear
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param status : interrupt selection
 */
void UartBaudIntClear(UART_TypeDef *UARTx, UART_BaudInt status)
{
    UARTx->BAUD_ICR |= (0x1 << status);
}

/**
 * @brief Read baud rate to detect raw interrupt status
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param status : interrupt selection
 * @retval interrupt status
 */
uint32_t UartBaudIntRawStatus(UART_TypeDef *UARTx, UART_BaudInt status)
{
    return ((UARTx->BAUD_RIS & (0x1 << status)) >> status);
}

/**
 * @brief Read baud rate detection interrupt status
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param status : interrupt selection
 * @retval interrupt status
 */
uint32_t UartBaudIntStatus(UART_TypeDef *UARTx, UART_BaudInt status)
{
    return ((UARTx->BAUD_MIS & (0x1 << status)) >> status);
}

/**
 * @brief Baud rate detection interrupt mask configuration
 *
 * @param UARTx UART group: UART0, UART1, UART2
 * @param status : interrupt selection
 * @param en : ENABLE, shield; DISABLE, not shield
 */
void UartBaudIntMask(UART_TypeDef *UARTx, UART_BaudInt status, FunctionalState en)
{
    if(ENABLE == en)
    {
        UARTx->BAUD_MASK_INT |= (0x1 << status);
    }
    else
    {
        UARTx->BAUD_MASK_INT &= ~(0x1 << status);
    }
}




/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/
