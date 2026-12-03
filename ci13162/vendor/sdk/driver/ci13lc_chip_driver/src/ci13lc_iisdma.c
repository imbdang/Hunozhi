/**
 * @file ci13lc_iisdma.c
 * @brief Second-generation chip IISDMA underlying driver interface
 * @version 0.1
 * @date 2019-05-10
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#include "ci13lc_iisdma.h"
#include "ci_scu.h"
#include "ci_log.h"


#define IISDC_CI_ASSERT(x,msg)                                                                                                    \
    if( ( x ) == 0 )                                                                                                        \
    {                                                                                                                       \
        mprintf("%s",msg);                                                                                                   \
        mprintf("IISDC Line:%d\n",__LINE__);                                                                                   \
        while(1)  asm volatile ("ebreak");                                                                                  \
    }

/**
 * @brief IISDMAReceive data enable
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param cmd enable or disable
 */
void IISDMA_DMICModeConfig(IISDMA_TypeDef* IISDMAx, FunctionalState cmd)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if(cmd != ENABLE)
    {
        IISDMA->IISDMACTRL &=~(0x3<<20);
    }
    else
    {
        IISDMA->IISDMACTRL |= (0x3<<20);
    }
}


/**
 * @brief IISDMATransmit or receive enable of a channel
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param iisdma_txrx_sel IISDMA input or output mode selection
 * @param cmd enable or disable
 */
void IISDMA_ChannelENConfig(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx,IISDMA_TXRX_ENx iisdma_txrx_sel, FunctionalState cmd)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    uint32_t iisdma_ctrl_reg = IISDMA->IISDMACTRL;
    // if((iisx >= 3)||(iisdma_txrx_sel >= 3))
    // {
    //     IISDC_CI_ASSERT(0,"iisx or iisdma_txrx_sel err!");
    // }
    if(cmd!=ENABLE)
    {
        iisdma_ctrl_reg &=~(1<<((13+iisx*2+iisdma_txrx_sel) & 0xff));   //
    }
    else
    {
        iisdma_ctrl_reg |=(1<<((13+iisx*2+iisdma_txrx_sel) & 0xff)); //
    }
    IISDMA->IISDMACTRL = iisdma_ctrl_reg;
}


/**
 * @brief IISDMAAfter the send/receive transfer is completed, BusMatrix needs to enable the interrupt for address switching.
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param iisdma_txrx_sel IISDMA input or output mode selection
 * @param cmd enable or disable
 */
void IISDMA_ADDRRollBackINT(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx,IISDMA_TXRX_ENx iisdma_txrx_sel,FunctionalState cmd)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    uint32_t iisdma_ctrl_reg = IISDMA->IISDMACTRL;
    if((iisx >= 3)||(iisdma_txrx_sel >= 3))
    {
        IISDC_CI_ASSERT(0,"iisx or iisdma_txrx_sel err!");
    }
    if(cmd!=ENABLE)
    {
        iisdma_ctrl_reg  &= ~(1<<(6+iisx+3*(iisdma_txrx_sel)));
    }
    else
    {
        iisdma_ctrl_reg  |= (1<<(6+iisx+3*(iisdma_txrx_sel)));
    }
    IISDMA->IISDMACTRL = iisdma_ctrl_reg;
}


/**
 * @brief IISDMAOnce the transmit/receive channel data transmission is completed, an interrupt is enabled.
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param iisdma_txrx_sel IISDMA input or output mode selection
 * @param cmd enable or disable
 */
void IISDMA_ChannelIntENConfig(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx,IISDMA_TXRX_ENx iisdma_txrx_sel,FunctionalState cmd)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if((iisx >= 3)||(iisdma_txrx_sel >= 3))
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }
    if(cmd!=ENABLE)
    {
        IISDMA->IISDMACTRL &= ~(1<<(iisx*2+iisdma_txrx_sel));
    }
    else
    {
        IISDMA->IISDMACTRL |= (1<<(iisx*2+iisdma_txrx_sel));
    }
}


/**
 * @brief IISDMAenable control
 *
 * @param IISDMAx IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param cmd enable or disable
 */
void IISDMA_EN(IISDMA_TypeDef* IISDMAx, FunctionalState cmd)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    uint32_t iisdma_ctrl_reg = IISDMA->IISDMACTRL;
    
    if(cmd != ENABLE)
    {
        iisdma_ctrl_reg &=~(1<<19);
    }
    else
    {
        iisdma_ctrl_reg |=(1<<19);
    }
    IISDMA->IISDMACTRL = iisdma_ctrl_reg;
}


/**
 * @brief IISDMAReceive address configuration
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param rxaddr receiving address
 */
void IISxDMA_RADDR(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, unsigned int rxaddr)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if(iisx >= 3)
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }
    IISDMA->IISxDMA[iisx].IISxDMARADDR = rxaddr;
}


/**
 * @brief IISDMAReceive data length configuration
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param iisrxtointerrupt The receiving channel completes (iisrxtointerrupt+1) requests and generates a transmission completion interrupt.
 * @param rollbacktimes After the receiving channel completes (rollbacktimes +1) transmissions, the transmission address jumps to RADDR and an address switching interrupt is generated.
 * @param rxsinglesize The data size sent by each request of the receiving channel (16*rxsinglesize) bytes
 */
void IISxDMA_RNUM(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_RXxInterrupt iisrxtointerrupt,
                IISDMA_RXTXxRollbackADDR rollbacktimes,IISDMA_TXRXSingleSIZEx rxsinglesize)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if((iisx>= 3))
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }
    IISDMA->IISxDMA[iisx].IISxDMARNUM=  ((iisrxtointerrupt & 0x1f)<<16)|
            ((rollbacktimes & 0x3ff)<<6)|((rxsinglesize & 0x1f)<<0);
}


/**
 * @brief IISDMA TADDR0 transmit address register configuration
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param txaddr0 TADDR0 address
 */
void IISxDMA_TADDR0(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, unsigned int txaddr0)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if(iisx >= 3)
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }
    IISDMA->IISxDMA[iisx].IISxDMATADDR0 = txaddr0;
}


/**
 * @brief
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param rollbackaddr After the sending channel completes (rollbackaddr +1) transmissions, the transmission address jumps to TADDR1 and a transmission address switching interrupt is generated.
 * @param txsinglesize The data size sent by each request of the sending channel (16*txsinglesize) bytes
 */
void IISxDMA_TNUM0(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_RXTXxRollbackADDR rollbackaddr,
                    IISDMA_TXRXSingleSIZEx txsinglesize)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if(iisx >= 3)
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }
    IISDMA->IISxDMA[iisx].IISxDMATNUM0 = ((rollbackaddr & 0X3FF) << 6)|
        ((txsinglesize & 0X1F) << 0);
}


/**
 * @brief IISDMA TADDR1 transmit address register configuration
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param txaddr1 TADDR1 address
 */
void IISxDMA_TADDR1(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, unsigned int txaddr1)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if(iisx >= 3)
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }	
    IISDMA->IISxDMA[iisx].IISxDMATADDR1 = txaddr1;
}


/**
 * @brief
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param rollbackaddr After the sending channel completes (rollbackaddr +1) transmissions, the transmission address jumps to TADDR0 and an address switching interrupt is generated.
 * @param txsinglesize The data size sent by each request of the sending channel (16*txsinglesize) bytes
 */
void IISxDMA_TNUM1(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_RXTXxRollbackADDR rollbackaddr,
                    IISDMA_TXRXSingleSIZEx txsinglesize)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if(iisx >= 3)
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }	
    IISDMA->IISxDMA[iisx].IISxDMATNUM1 = ((rollbackaddr & 0X3FF) <<6)|
        ((txsinglesize & 0X1F)<<0);
}


/**
 * @brief IISDMAAll interrupt status cleared
 *
 * @param IISDMAx IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 */
void IISDMA_INT_All_Clear(IISDMA_TypeDef* IISDMAx)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    IISDMA->IISDMACLR = 0x1;
}


/**
 * @brief IISDMAClear the interrupt of a channel individually
 *
 * @param IISDMAx IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param tmp Interrupt bits that need to be cleared
 */
void IISDMA_INT_Clear(IISDMA_TypeDef* IISDMAx,unsigned int tmp)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    IISDMA->IISDMACLR = tmp;
}


/**
 * @brief Clear the number of internal transmissions sent by IISDMA, and select the address where the next transmission starts as TADDR0 or TADDR1
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param txrestart_addr The starting address of the next transfer TADDR0 or TADDR1
 */
//This code has high timing requirements, and two bits need to be pulled at the same time.
void IISxDMA_TXADDRRollbackInterruptClear(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx,IISDMA_TXADDR_Sel txrestart_addr)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    uint32_t iisdma_iis_clr_reg = IISDMA->IISDMAIISCLR;
    
    if(iisx >= 3)
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }
    //IISDMA->IISDMAIISCLR &=~(0x3<<(6+iisx*2));
    
    //IISDMA->IISDMAIISCLR |= (txrestart_addr & 0x1)<<(6+iisx*2);
    iisdma_iis_clr_reg |= (1<<(7+iisx*2)) | ((txrestart_addr & 0x1)<<(6+iisx*2));
    IISDMA->IISDMAIISCLR = iisdma_iis_clr_reg;
}


/**
 * @brief Clear the number of transmissions received/sent by IISDMA. After clearing, the addresses sent and received are the currently configured addresses.
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param iisdmarxtx RX or TX selection
 */
void IISDMA_RXTXClear(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_TXRX_ENx iisdmarxtx)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if(iisx >= 3)
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }
    IISDMA->IISDMAIISCLR |= (1 << (iisx*2+iisdmarxtx));
}


/**
 * @brief Returns whether the address currently being transmitted by TX is TADDR0 or TADDR1
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @return int 0: TADDR0 is currently being transmitted
 *           Non-0: TADDR1 is currently being transmitted
 */
int IISDMA_TX_ADDR_Get(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx)
{
    return (IISDMAx->IISDMASTATE & (1 << (16+iisx)) );
}

#if IIS_DMA_TEST
/**
 * @brief IISDMAPriority settings
 *
 * @param IISDMAx IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisdma_priority Configure priority response order
 */
void IISDMA_PriorityConfig(IISDMA_TypeDef* IISDMAx, IISDMA_Priorityx iisdma_priority)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    IISDMA->IISDMAPTR = iisdma_priority;
}

/**
 * @brief Returns the address being moved by IISDMA TX (TADDR0 or TADDR1)
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @return int 0: The data of TADDR0 is transferred
 *             1: The data of TADDR1 is transferred
 */
int IISDMA_TXAddrCheck(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    return IISDMA->IISDMASTATE & (1<<(16+iisx));
}

/**
 * @brief IISDMAThe status of the send/receive transmission channel completing an address switch
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @param iisdma_txrx_sel IISDMA input or output mode selection
 * @return int Non-0: Channel transmission completes an address switch;
 *               0: Channel transmission has not completed an address switch.
 */
int IISDMA_ADDRRollBackSTATE(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx, IISDMA_TXRX_ENx iisdma_txrx_sel)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    return IISDMA->IISDMASTATE & (1<<(7+iisx+iisdma_txrx_sel*3));
}


/**
 * @brief IISDMAData bus busy status
 *
 * @param IISDMAx IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @return int 0: idle
 *           Non-0: data is being transmitted
 */
int CHECK_IISDMA_DATABUSBUSY(IISDMA_TypeDef* IISDMAx)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    return IISDMA->IISDMASTATE & 0x1;
}


/**
 * @brief Clears the count of completed transfers on the IISDMA receive channel
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 */
void IISDMA_RXCompleteClear(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    if(iisx >= 3)
    {
        IISDC_CI_ASSERT(0,"iisx err!\n");
    }
    IISDMA->IISDMAIISCLR |=(1<<(12+iisx));
}

/**
 * @brief IISDMAReceive channel address configuration
 *
 * @param IISDMAx CI13LC: IISDMA0 and IISDMA1 optional
 * @param iisx CI13LC: IISCha0, IISCha1, IISCha2 optional
 * @return unsigned int
 */
unsigned int IISxDMA_RXADDR(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx)
{
    IISDMA_TypeDef* IISDMA = IISDMAx;
    return IISDMA->IISDMARADDR[iisx & 0x3];
}

/**
 * @brief Returns the current IISDMA data reception and storage first address
 *
 * @param IISDMAx IISDMA0 and IISDMA1 are optional
 * @param iisx IIS0, IIS1 optional
 * @return uint32_t Current IISDMA data reception, the first address of storage
 */
uint32_t Get_IISxDMA_RADDR(IISDMA_TypeDef* IISDMAx, IISDMAChax iisx)
{
    uint32_t rxaddr = 0;
    IISDMA_TypeDef* IISDMA = IISDMAx;
    rxaddr = IISDMA->IISxDMA[iisx].IISxDMARADDR;
    return rxaddr;
}

/**
 * @brief IISPass-through mode configuration
 *
 * @param iis CI13LC: IIS0, IIS1 optional
 * @param block_times Transmission threshold settings
 * @param endroll_addr The last address to receive address wraparound
 */
void i2s_dma_straight_to_vad(uint32_t iis,uint32_t block_times,uint32_t endroll_addr)
{
    int32_t vad_sel = 0;
    IISDMA_TypeDef* iisdma = IISDMA0;
    if(HAL_IIS0_BASE == iis)
    {
        //vad_sel = 0;
        //IISDC_CI_ASSERT(0,"para_err\n");
    }
    else if(HAL_IIS1_BASE == iis)
    {
        vad_sel = 0;
    }

    iisdma->RX_VAD_CTRL = ((0 << 24) | (1 << 16) | (vad_sel << 8) | (block_times << 0));
    iisdma->RX_LAST_ADDR = endroll_addr;
    iisdma->IIS_END_NUM_EN = (1 << vad_sel);
}

void iisdma_config(iisdma_config_p config)
{
	scu_set_device_gate((unsigned int)config->IISDMAx,ENABLE);
	uint32_t tx_temp0 = config->block_size/(16*config->tx_single_size)*config->iisdma_tx_block_num0;
	uint32_t tx_temp1 = config->block_size/(16*config->tx_single_size)*config->iisdma_tx_block_num1;
	uint32_t rx_temp = config->block_size/(16*config->rx_single_size)*config->iisdma_rx_block_num;
	IISDMA_EN(config->IISDMAx,DISABLE);
    IISDMA_INT_All_Clear(config->IISDMAx);
    
	if(config->iisdma_tx)
	{
        IISxDMA_TXADDRRollbackInterruptClear(config->IISDMAx,config->TxChax,IISDMA_TXAAD_Sel_ADDR0);
        IISDMA_RXTXClear(config->IISDMAx,config->TxChax,IISxDMA_TX_EN);
		IISDMA_ChannelENConfig(config->IISDMAx,config->TxChax,IISxDMA_TX_EN,DISABLE);
		IISDMA_ADDRRollBackINT(config->IISDMAx,config->TxChax,IISxDMA_TX_EN,ENABLE);
		IISDMA_ChannelIntENConfig(config->IISDMAx,config->TxChax,IISxDMA_TX_EN,DISABLE);
		IISxDMA_TADDR0(config->IISDMAx,config->TxChax,config->iisdma_tx_data_addr0);
		IISxDMA_TNUM0(config->IISDMAx,config->TxChax,tx_temp0-1,config->tx_single_size);
		IISxDMA_TADDR1(config->IISDMAx,config->TxChax,config->iisdma_tx_data_addr1);
		IISxDMA_TNUM1(config->IISDMAx,config->TxChax,tx_temp1-1,config->tx_single_size);
		IISDMA_ChannelENConfig(config->IISDMAx,config->TxChax,IISxDMA_TX_EN,ENABLE);
	}
	if(config->iisdma_rx)
	{
        IISDMA_RXCompleteClear(config->IISDMAx,config->RxChax);
        IISDMA_RXTXClear(config->IISDMAx,config->RxChax,IISxDMA_RX_EN);
		IISDMA_ChannelENConfig(config->IISDMAx,config->RxChax,IISxDMA_RX_EN,DISABLE);
		IISDMA_ADDRRollBackINT(config->IISDMAx,config->RxChax,IISxDMA_RX_EN,DISABLE);
		IISDMA_ChannelIntENConfig(config->IISDMAx,config->RxChax,IISxDMA_RX_EN,DISABLE);
		IISxDMA_RADDR(config->IISDMAx,config->RxChax,config->iisdma_rx_data_addr);
		IISxDMA_RNUM(config->IISDMAx, config->RxChax, (rx_temp/config->iisdma_rx_block_num)-1, rx_temp - 1, config->rx_single_size);
		IISDMA_ChannelIntENConfig(config->IISDMAx,config->RxChax,IISxDMA_RX_EN,ENABLE);
        IISDMA_ChannelENConfig(config->IISDMAx,config->RxChax,IISxDMA_RX_EN,ENABLE);
        // IISDMA_ADDRRollBackINT(config->IISDMAx,config->RxChax,IISxDMA_RX_EN,ENABLE);
	}
	IISDMA_EN(config->IISDMAx,ENABLE);

}
#endif


/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/
