/**
 ******************************************************************************
 * @file ci13lc_it.c
 * @Version V1.0.0
 * @Date 2022-2-11
 * @Summary This file is the peripheral interrupt service function of chipintelli's CI13LC chip program.
 ******************************************************************************
 * @note
 *
 * Copyright belongs to chipintelli company and may not be used or modified without permission
 *
 ******************************************************************************
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdint.h>
#include "ci_dma.h"
#include "ci_it.h"
#include "ci_iic.h"
#include "ci_iwdg.h"
#include "ci_log.h"
#include "ci_iisdma.h"

__attribute__((weak)) void SCU_IRQHandler(void){}
__attribute__((weak)) void EPWM_IRQHandler(void){}
__attribute__((weak)) void DMA_IRQHandler(void){}
__attribute__((weak)) void TIMER0_IRQHandler(void){}
__attribute__((weak)) void TIMER1_IRQHandler(void){}

__attribute__((weak)) void IIC0_IRQHandler(void){}
__attribute__((weak)) void PA_IRQHandler(void){}
__attribute__((weak)) void PB_IRQHandler(void){}
__attribute__((weak)) void UART0_IRQHandler(void){}
__attribute__((weak)) void UART1_IRQHandler(void){}
__attribute__((weak)) void UART2_IRQHandler(void){}
__attribute__((weak)) void IIS0_IRQHandler(void){}
__attribute__((weak)) void IIS1_IRQHandler(void){}
__attribute__((weak)) void IIS_DMA_IRQHandler(void){}
__attribute__((weak)) void ALC_TIMEOUT_IRQHandler(void){}
__attribute__((weak)) void DTR_IRQHandler(void){}
__attribute__((weak)) void V11_OK_IRQHandler(void){}
__attribute__((weak)) void VDT_IRQHandler(void){}
__attribute__((weak)) void EXT0_IRQHandler(void){}
__attribute__((weak)) void EXT1_IRQHandler(void){}
__attribute__((weak)) void IWDG_IRQHandler(void){}
__attribute__((weak)) void PVDC_IRQHandler(void){}
__attribute__((weak)) void EFUSE_IRQHandler(void){}
__attribute__((weak)) void PC_IRQHandler(void){}

/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/
