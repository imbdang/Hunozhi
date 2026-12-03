/**
  ******************************************************************************
  * @file main.c
  * @Version V1.0.0
  * @Date 2018-5-22
  * @Summary This file is the main function of chipintelli's CI13LC chip program.
  ******************************************************************************
  * @note
  *
  * Copyright belongs to chipintelli company and may not be used or modified without permission
  *
  ******************************************************************************
  */

#include <stdint.h>
#include <string.h>
#include "ci_scu.h"
#include "ci_dma.h"
#include "ci_log.h"
#include "ci_uart.h"
#include "ci_spiflash.h"
#include "ci_timer.h"
#include "ci_system.h"
#include "ci_core_eclic.h"
#include "sdk_default_config.h"
#include "stdlib.h"
#include "FreeRTOS.h"

#include "flash_update.h"
#include "ci_spiflash.h"


/**************************************************************************
                    type define
****************************************************************************/
 
typedef enum
{
    UPDATE_REQTIMEOUT = 0,
    UPDATE_UPDATING,
    UPDATE_UPDATECOMPLETE,
}Update_State_t;


/**************************************************************************
                    extern
****************************************************************************/
extern FileConfig_Struct FileConfigInfo;

/**************************************************************************
                    global
****************************************************************************/
static uint32_t Update_state;

void updater_uart_handler(void)
{
    if(UART_MaskIntState(OTA_UPDATE_PORT,UART_RXInt))
    {
        while(0 == (OTA_UPDATE_PORT->UARTFlag & (0x1 << 6)))
        {
            receive_func(UART_RXDATA(OTA_UPDATE_PORT));
        }
    }
    UART_IntClear(OTA_UPDATE_PORT,UART_AllInt);
}


void platform_init(uint32_t baudrate)
{
    /* Upgrade serial port */
    UARTPollingConfig(OTA_UPDATE_PORT,(UART_BaudRate)baudrate);/*update port*/
    if (OTA_UPDATE_PORT == UART0)
    {
    	__eclic_irq_set_vector(UART0_IRQn,(int)updater_uart_handler);
    }
    else if (OTA_UPDATE_PORT == UART1)
    {
    	__eclic_irq_set_vector(UART1_IRQn,(int)updater_uart_handler);
    }
    UARTInterruptConfig(OTA_UPDATE_PORT,(UART_BaudRate)baudrate);

    /* QFLASH0 initialization*/
    ////scu_set_device_reset(HAL_QSPI0_BASE);
    ////scu_set_device_reset_release(HAL_QSPI0_BASE);
    flash_init(QSPI0);
    spic_protect(QSPI0,DISABLE);
}



/**
  * @Function: Main function, the entrance to the application
  * @Note: None
  * @parameter:none
  * @return value: none
  */
int firmware_update_main(uint32_t baudrate)
{
    mprintf("Enter update mode\n");
    //vTaskDelay(pdMS_TO_TICKS(100));
        
    
    /* Platform related initialization */
    platform_init(baudrate);
    flash_update_buf_init();
    while(1)
    {
        if(RETURN_OK == have_a_new_message())// TODO: need modify
        {
            Resolution_func(); 
        }
        else
        {
            switch(Update_state)
            {
                case UPDATE_REQTIMEOUT:                    
                    break;

                case UPDATE_UPDATING:                  
                    if(RETURN_OK == get_update_state())
                        Update_state = UPDATE_UPDATECOMPLETE;
                    break;

                case UPDATE_UPDATECOMPLETE:
                    {
                        //uint32_t UserCodeStartAddr = 0;
                        //uint32_t UserCodeSize = 0;
                        
                        //Prioritize loading from the most recently successfully updated User code partition.
                        //if (FileConfigInfo.UserCode1CompltStatus == USER_CODE_AREA_STA_OK)
                        //{
                        //    UserCodeStartAddr = FileConfigInfo.UserCode1StartAddr;
                        //    UserCodeSize = FileConfigInfo.UserCode1Size;
                        //}
                        //else if (FileConfigInfo.UserCode2CompltStatus == USER_CODE_AREA_STA_OK)
                        //{
                        //    UserCodeStartAddr = FileConfigInfo.UserCode2StartAddr;
                        //    UserCodeSize = FileConfigInfo.UserCode2Size;
                        //}
                    }
                    break;
                    
                default:
                    break;

            }
        }  
    }
}


