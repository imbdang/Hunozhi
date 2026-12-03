/**
 * @file ci110x_lowpower.c
 * @brief Power management driver
 * @version 1.0
 * @date 2019-02-23
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */

#if 1

#include "ci_lowpower.h"
#include "ci_scu.h"
#include "ci_log.h"
#include "ci_log_config.h"
#include "ci_assert.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "sdk_default_config.h"
#include "ci_uart.h"
#include "ci_dpmu.h"
#include "board.h"


typedef int32_t (*exit_low_power_mode)(void);
static exit_low_power_mode g_switch_to_normal = NULL;
static power_mode_t g_curr_power_mode = POWER_MODE_NORMAL;
static volatile bool g_scu_int = false;
static unsigned char backup_int[32];
static unsigned int clkgate_state[4] = {0};
typedef void(*lower_hook_fn)(void);
lower_hook_fn user_enter_lowpower = NULL;
lower_hook_fn user_exit_lowpower = NULL;

/**
 * @brief Save peripheral clock gata and NVIC
 * 
 * @attention cannot be saved repeatedly. Pop must be called before calling push. It is currently guaranteed by power_mode_switch.
 * 
 */
static void push_device_status(void)
{
	/*for(int i = 0; i < ECLIC_NUM_INTERRUPTS;i++)
	{
		backup_int[i]= *(volatile uint8_t *)(SOC_ECLIC_CTRL_ADDR+ECLIC_INT_IE_OFFSET+ (i+19) * 4);
		*(volatile uint8_t *)(SOC_ECLIC_CTRL_ADDR+ECLIC_INT_IE_OFFSET+ (i+19) * 4) = 0;
	}*/

    // Unlock_Ckconfig();
    // Unlock_Rstconfig();
    // clkgate_state[1] = SCU->PRE_CLKGATE0_CFG;
    // clkgate_state[2] = SCU->PRE_CLKGATE1_CFG;
}


/**
 * @brief Restore peripheral clock gata and NVIC
 * 
 */
static void pop_device_status(void)
{
    /*  Restore system state */
    // Unlock_Ckconfig();
    // Unlock_Rstconfig();
    // SCU->PRE_CLKGATE0_CFG = clkgate_state[1];
    // SCU->PRE_CLKGATE1_CFG = clkgate_state[2];
  
	/*for(int i = 0; i < ECLIC_NUM_INTERRUPTS;i++)
	{
		*(volatile uint8_t *)(SOC_ECLIC_CTRL_ADDR+ECLIC_INT_IE_OFFSET+ (i+19) * 4) = backup_int[i];
	}*/
}


/*************************Normal full speed mode, multiple command words, full function*************************************/
/**
 * @brief Switch to normal mode
 * 
 * @return int32_t 
 */
static int32_t switch_normal_mode(void)
{
    if(NULL != g_switch_to_normal)
    {
        if(RETURN_OK != g_switch_to_normal())
        {
            return RETURN_ERR; 
        }
        else
        {
            g_switch_to_normal = NULL;
        }
    }
    return RETURN_OK;
}
/***************************************************************************************/



/************************* Down-frequency mode only guarantees recognition function mode *************************************/
static int32_t exit_down_frequency_mode(void)
{
    //Restore normal mode frequency
    uint32_t main_freq = MAIN_FREQUENCY;
    dpmu_pll_config(SRC_FREQUENCY_LOWPOWER, main_freq);
    main_freq = dpmu_get_pll_frequency();
    set_ipcore_clk(main_freq);
    set_ahb_clk(main_freq);
    set_apb_clk(main_freq/2);

    // Reconfigure and enable the printing serial port
    UARTPollingConfig((UART_TypeDef*)CONFIG_CI_LOG_UART_PORT, UART_BaudRate921600);

    //Configure serial port baud rate
    #if MSG_COM_USE_UART_EN  
    //Scu_Setdiv_Parameter(UART_PROTOCOL_NUMBER,8);  
    #endif

    //Configure the IIS clock. The current solution IIS uses the RC clock as the clock source, so there is no need to configure it.


    /* Restore peripheral gata */
    pop_device_status();
    
    if(user_exit_lowpower != NULL)
    {
        user_exit_lowpower();
    }

    return RETURN_OK;
}


static int32_t switch_down_frequency_mode(void)
{
    if(g_curr_power_mode == POWER_MODE_NORMAL)
    {
    	/*for(int i = 0; i < ECLIC_NUM_INTERRUPTS;i++)
    	{
    		backup_int[i]= *(volatile uint8_t *)(SOC_ECLIC_CTRL_ADDR+ECLIC_INT_IE_OFFSET+ (i+19) * 4);
    	}*/

        /* Save peripheral gata */
        // Unlock_Ckconfig();
        // Unlock_Rstconfig();
        // clkgate_state[1] = SCU->PRE_CLKGATE0_CFG;
        // clkgate_state[2] = SCU->PRE_CLKGATE1_CFG;
    }

    // if(g_curr_power_mode == POWER_MODE_OSC_FREQUENCY)
    // {
    //     /* System upscaling */
    //     Scu_Setdiv_Parameter(M4_SYSTICK_BASE,12);  //90/12*2=15M

    //     #if !USE_IIS_PLL_TO_LOWPOWER
    //     //Scu_SetDeviceGate(HAL_IIS3_BASE,DISABLE);
    //     //Scu_Setdiv_Parameter(HAL_IIS3_BASE,20);   //82/20=4.1M
    //     //Scu_SetDeviceGate(HAL_IIS3_BASE,ENABLE);
    //     iis3_div_para_change_to_half_of_180M_clk();
    //     iis1_div_para_change_to_half_of_180M_clk();
    //     #endif
    //     #if MSG_COM_USE_UART_EN  
    //     Scu_Setdiv_Parameter(UART_PROTOCOL_NUMBER,4);  
    //     #endif

    //     scu_pll_12d288_config(MAIN_FREQUENCY);
    //     set_ipcore_clk(MAIN_FREQUENCY/2);
    //     set_ahb_clk(MAIN_FREQUENCY/2);
    //     set_apb_clk(MAIN_FREQUENCY/4);
    // }


    //NVIC->ICER[0] = ~0x330; //Except VAD, DNN, IIS_DMA0, other interrupts are turned off
    /* TODO: Turning everything off and then enabling it will cause an error
    NVIC_EnableIRQ(IIS_DMA0_IRQn);
    NVIC_EnableIRQ(VAD_IRQn);
    NVIC_EnableIRQ(DNN_IRQn);*/

    /* TODO: Turn off unnecessary peripheral clocks. It is best to turn off DNN and FFT when they are not needed. Then you only need to leave iisdma0, vad, iis3, and codec here. */
    // Unlock_Ckconfig();
    // Unlock_Rstconfig();
    // SCU->PRE_CLKGATE0_CFG = PLL_CLKGATE0|DNN_CLKGATE0|QSPI_CLKGATE0|CODEC_CLKGATE0|IISDMA0_CLKGATE0;
    #if MSG_COM_USE_UART_EN  
    // if(UART_PROTOCOL_NUMBER == HAL_UART0_BASE) 
    // {
    //     SCU->PRE_CLKGATE1_CFG = MCLK3_CLKGATE1|IIS3_CLKGATE1|MCLK1_CLKGATE1|IIS1_CLKGATE1|UART0_CLKGATE1;
    //     //NVIC_EnableIRQ(UART0_IRQn);
    // }
    // else if(UART_PROTOCOL_NUMBER == HAL_UART1_BASE) 
    // {
    //     SCU->PRE_CLKGATE1_CFG = MCLK3_CLKGATE1|IIS3_CLKGATE1|MCLK1_CLKGATE1|IIS1_CLKGATE1|UART1_CLKGATE1;
    //     //NVIC_EnableIRQ(UART1_IRQn);
    // }
    // #else
    // SCU->PRE_CLKGATE1_CFG = MCLK3_CLKGATE1|IIS3_CLKGATE1|MCLK1_CLKGATE1|IIS1_CLKGATE1;
    #endif

    // if(g_curr_power_mode != POWER_MODE_OSC_FREQUENCY)
    {
        // Turn off peripherals
        scu_set_device_gate((unsigned int)UART0, DISABLE);

        /* System downclocking */
        uint32_t main_freq = 140000000;//120000000;//140000000;
        dpmu_pll_config(SRC_FREQUENCY_LOWPOWER, main_freq);
        main_freq = dpmu_get_pll_frequency();
        set_ipcore_clk(main_freq);
        set_ahb_clk(main_freq);
        set_apb_clk(main_freq/2);

        
        // Reconfigure and enable the printing serial port
        UARTPollingConfig((UART_TypeDef*)CONFIG_CI_LOG_UART_PORT, UART_BaudRate921600);

    //     /* System downclock */
    //     // scu_pll_12d288_config(MAIN_FREQUENCY);
    //     set_ipcore_clk(MAIN_FREQUENCY/2);
    //     set_ahb_clk(MAIN_FREQUENCY/2);
    //     set_apb_clk(MAIN_FREQUENCY/4);
    //     // Scu_Setdiv_Parameter(M4_SYSTICK_BASE,12);  //90/12*2=15M

    //     #if !USE_IIS_PLL_TO_LOWPOWER
    //     //Scu_SetDeviceGate(HAL_IIS3_BASE,DISABLE);
    //     //Scu_Setdiv_Parameter(HAL_IIS3_BASE,20);   //82/20=4.1M
    //     //Scu_SetDeviceGate(HAL_IIS3_BASE,ENABLE);
    //     // iis3_div_para_change_to_half_of_180M_clk();
    //     // iis1_div_para_change_to_half_of_180M_clk();
    //     #endif
    //     #if MSG_COM_USE_UART_EN  
    //     // Scu_Setdiv_Parameter(UART_PROTOCOL_NUMBER,4);  
    //     #endif
    }

    // if(user_enter_lowpower != NULL)
    // {
    //     user_enter_lowpower();
    // }

    g_switch_to_normal = exit_down_frequency_mode;
    return RETURN_OK;
}
/***************************************************************************************/

#if 1
/******** PLL bypass mode only guarantees VAD function. It needs to be switched to a mode that can be recognized normally after VAD START ******/
static int32_t exit_osc_frequency_mode(void)
{
    // Scu_Setdiv_Parameter(M4_SYSTICK_BASE,24);  //180/24*2=15M
    // #if MSG_COM_USE_UART_EN  
    // Scu_Setdiv_Parameter(UART_PROTOCOL_NUMBER,8);  
    // #endif
    // #if !USE_IIS_PLL_TO_LOWPOWER
    //     #if USE_OUTSIDE_IIS_TO_ASR
    //     //Scu_SetDeviceGate(HAL_IIS1_BASE,DISABLE);
    //     //Scu_Setdiv_Parameter(HAL_IIS1_BASE,40);    //164/40=4.1M
    //     #else
    //     //Scu_SetDeviceGate(HAL_IIS3_BASE,DISABLE);
    //     //Scu_Setdiv_Parameter(HAL_IIS3_BASE,40);    //164/40=4.1M
    //     #endif
    // #endif
    // scu_pll_12d288_config(MAIN_FREQUENCY*2);
    // set_ipcore_clk(MAIN_FREQUENCY);
    // set_ahb_clk(MAIN_FREQUENCY);
    // set_apb_clk(MAIN_FREQUENCY/2);
    // #if !USE_IIS_PLL_TO_LOWPOWER
    //     #if USE_OUTSIDE_IIS_TO_ASR
    //     #else
   
    //     //Scu_SetDeviceGate(HAL_IIS3_BASE,ENABLE);
    //     #endif
    // #endif
    
    
    // Turn off peripherals
        scu_set_device_gate((unsigned int)UART0, DISABLE);

        /* System downclocking */
        uint32_t main_freq = MAIN_FREQUENCY;//140000000;
        dpmu_pll_config(SRC_FREQUENCY_LOWPOWER, main_freq);
        main_freq = dpmu_get_pll_frequency();
        set_ipcore_clk(main_freq);
        set_ahb_clk(main_freq);
        set_apb_clk(main_freq/2);

        
        // Reconfigure and enable the printing serial port
        UARTPollingConfig((UART_TypeDef*)CONFIG_CI_LOG_UART_PORT, UART_BaudRate921600);

    /* Restore peripheral gata */
    pop_device_status();
    
    if(user_exit_lowpower != NULL)
    {
        user_exit_lowpower();
    }

    return RETURN_OK;
}


static int32_t switch_osc_frequency_mode(void)
{
    // if(g_curr_power_mode == POWER_MODE_NORMAL)
    // {
    // 	/*for(int i = 0; i < ECLIC_NUM_INTERRUPTS;i++)
    // 	{
    // 		backup_int[i]= *(volatile uint8_t *)(SOC_ECLIC_CTRL_ADDR+ECLIC_INT_IE_OFFSET+ (i+19) * 4);
    // 	}*/

    //     /* Save peripheral gata */
    //     Unlock_Ckconfig();
    //     Unlock_Rstconfig();
    //     clkgate_state[1] = SCU->PRE_CLKGATE0_CFG;
    //     clkgate_state[2] = SCU->PRE_CLKGATE1_CFG;
    // }

    // //NVIC->ICER[0] = ~0x230; //Except VAD, DNN, IIS_DMA0, other interrupts are turned off TODO: Actual measurement found that turning off the dnn interrupt will reduce the wake-up rate??
    // /* TODO: Turning it off and then on will cause an error
    // NVIC_EnableIRQ(IIS_DMA0_IRQn);
    // NVIC_EnableIRQ(VAD_IRQn);*/
    
    // /* Turn off unnecessary peripheral clocks, here you only need to leave iisdma0, vad, iis3, codec */
    // Unlock_Ckconfig();
    // Unlock_Rstconfig();
    // SCU->PRE_CLKGATE0_CFG = PLL_CLKGATE0|DNN_CLKGATE0|QSPI_CLKGATE0|CODEC_CLKGATE0|IISDMA0_CLKGATE0;
    // #if MSG_COM_USE_UART_EN  
    // if(UART_PROTOCOL_NUMBER == HAL_UART0_BASE) 
    // {
    //     SCU->PRE_CLKGATE1_CFG = MCLK3_CLKGATE1|IIS3_CLKGATE1|MCLK1_CLKGATE1|IIS1_CLKGATE1|UART0_CLKGATE1;
    //     //NVIC_EnableIRQ(UART0_IRQn);
    // }
    // else if(UART_PROTOCOL_NUMBER == HAL_UART1_BASE) 
    // {
    //     SCU->PRE_CLKGATE1_CFG = MCLK3_CLKGATE1|IIS3_CLKGATE1|MCLK1_CLKGATE1|IIS1_CLKGATE1|UART1_CLKGATE1;
    //     //NVIC_EnableIRQ(UART1_IRQn);
    // }
    // #else
    // SCU->PRE_CLKGATE1_CFG = MCLK3_CLKGATE1|IIS3_CLKGATE1|MCLK1_CLKGATE1|IIS1_CLKGATE1;
    // #endif

    // /* PLL bypass */
    // scu_pll_12d288_config(0);
    // set_ipcore_clk(6144000);
    // set_ahb_clk(6144000);
    // set_apb_clk(3072000);
    // Scu_Setdiv_Parameter(M4_SYSTICK_BASE,2); //6.144/2*2=6.144M
    // set_systick_clk(6144000);
    // #if !USE_IIS_PLL_TO_LOWPOWER
    //     #if USE_OUTSIDE_IIS_TO_ASR
    //     //Scu_SetDeviceGate(HAL_IIS1_BASE,DISABLE);
    //     //Scu_Setdiv_Parameter(HAL_IIS1_BASE,2);   //6.144/2=3.072M
    //     //Scu_SetDeviceGate(HAL_IIS1_BASE,ENABLE);
    //     #else
    //     //Scu_SetDeviceGate(HAL_IIS3_BASE,DISABLE);
    //     //Scu_Setdiv_Parameter(HAL_IIS3_BASE,2);   //6.144/2=3.072M
    //     //Scu_SetDeviceGate(HAL_IIS3_BASE,ENABLE);
    //     #endif
    // #endif
    // #if MSG_COM_USE_UART_EN  
    // Scu_Setdiv_Parameter(UART_PROTOCOL_NUMBER,2);  //6.144/2=3.072M
    // //TODO: uart needs to be reconfigured
    // #endif
    
    
    
    // Turn off peripherals
        scu_set_device_gate((unsigned int)UART0, DISABLE);

        /* System downclocking */
        uint32_t main_freq = 60000000;//140000000;
        dpmu_pll_config(SRC_FREQUENCY_LOWPOWER, main_freq);
        main_freq = dpmu_get_pll_frequency();
        set_ipcore_clk(main_freq);
        set_ahb_clk(main_freq);
        set_apb_clk(main_freq/2);

        
        // Reconfigure and enable the printing serial port
        UARTPollingConfig((UART_TypeDef*)CONFIG_CI_LOG_UART_PORT, UART_BaudRate921600);

    if(user_enter_lowpower != NULL)
    {
        user_enter_lowpower();
    }

    g_switch_to_normal = exit_osc_frequency_mode;
    return RETURN_OK;
}
/***************************************************************************************/
#endif

/**
 * @brief Register user extension function for switching in and out of low power mode
 * 
 * @param enter_lowpower_fn Enter low-power user extended function pointer
 * @param exit_lowpower_fn Exit low power user extended function pointer
 */
void register_lowpower_user_fn(void * enter_lowpower_fn,void * exit_lowpower_fn)
{
    user_enter_lowpower = (lower_hook_fn)enter_lowpower_fn;
    user_exit_lowpower = (lower_hook_fn)exit_lowpower_fn;
}

static uint32_t enter_critical(void)
{
    uint32_t  base_pri = eclic_get_mth();
    eclic_set_mth((0x6<<5)|0x1f); //0XDF
    return base_pri;
}

static void exit_critical(uint32_t base_pri)
{
    eclic_set_mth(base_pri);
}

/**
 * @brief Switch power mode
 * 
 * @param power_mode Power mode, optional parameters:
 * @arg POWER_MODE_NORMAL normal mode
 * @arg POWER_MODE_DOWN_FREQUENCY_EN frequency reduction mode
 * @arg POWER_MODE_OSC_FREQUENCY_EN crystal oscillator mode
 * @arg POWER_MODE_SLEEP sleep mode
 * @arg POWER_MODE_DEEP_SLEEP deep sleep
 * 
 * @note After the system initialization is completed, it should be in normal mode.
 * 
 * @return The power mode before switching. If the switch fails, err will be returned.
 * 
 */
power_mode_t power_mode_switch(power_mode_t power_mode)
{
    int32_t ret = RETURN_ERR;
    power_mode_t  last_power_mode = g_curr_power_mode;

    uint32_t  base_pri = enter_critical();

    if(power_mode != last_power_mode)
    {
        switch (power_mode)
        {
            case POWER_MODE_NORMAL:
                ci_loginfo(LOG_PM,"switch to NORMAL!\n");
                ret = switch_normal_mode();
                break;

        #if POWER_MODE_DOWN_FREQUENCY_EN
            case POWER_MODE_DOWN_FREQUENCY:
                ci_loginfo(LOG_PM,"switch to DOWN_FREQUENCY!\n");
                ret = switch_down_frequency_mode();
                break;
        #endif
        
        #if POWER_MODE_OSC_FREQUENCY_EN
            case POWER_MODE_OSC_FREQUENCY:
                ci_loginfo(LOG_PM,"switch to OSC_FREQUENCY!\n");
                ret = switch_osc_frequency_mode();
                break;
        #endif

        #if POWER_MODE_SLEEP_EN
            case POWER_MODE_SLEEP:
                ci_loginfo(LOG_PM,"switch to SLEEP!\n");
                ret = switch_sleep_mode();
                break;
        #endif

        #if POWER_MODE_DEEP_SLEEP_EN
            case POWER_MODE_DEEP_SLEEP:
                ci_loginfo(LOG_PM,"switch to DEEP_SLEEP!\n");
                ret = switch_deep_sleep_mode();
                break;
        #endif

            default:
                ci_logwarn(LOG_PM,"warr : switch to NORMAL!\n");
                break;
        }

        if(ret != RETURN_OK)
        {
            //ci_logerr(LOG_PM,"switch err!\n");
            g_curr_power_mode = POWER_MODE_NORMAL;
            last_power_mode = POWER_MODE_ERR;
        }
        else
        {
            g_curr_power_mode = power_mode;
            //ci_loginfo(LOG_PM,"switch ok!\n");
        }
    }

    exit_critical(base_pri);
    
    return last_power_mode;
}

/**
 * @brief Query the current mode
 * 
 * @return power_mode_t Current mode
 */
power_mode_t get_curr_power_mode(void)
{
    return g_curr_power_mode;
}


#if 0
/*************************Power Mode Template*******************************************************/
/****************************************************************************************
Switching frequency process:
    1.Save peripheral gate
    2. Reduce the AHB clock and then the cpu clock in one of two ways
        a. Turn off the PLL and use an external crystal oscillator 12M. At this time, AHB12M APB6M IP_CORE12M
        b. Do not close the PLL, only reduce the AHB frequency division, at this time IP_CORE168M
    3. Configure the peripheral gates that need to retain the clock, and close the unnecessary peripheral gates
    4. Configure related peripheral frequency division to ensure that the required peripherals work properly
Exit process:
    1.Restore cpu clock
    2. Restore peripheral gata
****************************************************************************************/
static int32_t exit_template_mode(void)
{
    /* 1.Restore CPU clock */


    /* 2. Restore peripheral gata */
    //pop_device_status();

    return RETURN_OK;
}

static int32_t switch_template_mode(void)
{
    /* 1. Save peripheral gata */
    push_device_status();

    /* 2. Reduce cpu clock */

    /* 3. Configure peripheral gata */

    /* 4. Configure peripheral frequency division and NVIC interrupt */

    g_switch_to_normal = exit_template_mode;
    return RETURN_OK;
}
/***************************************************************************************/


/*******************************Clock query and print debug using ************************************/
typedef enum
{
    CPU_CLK = 0,
    AHB_CLK,
    IP_CORE,
    APB_CLK,
    SYS_PLL,

    ASR_CLK,
    VAD_CLK,
    IIS_CLK,
    SPI_CLK,
    UART1_CLK,
}
clk_info_t;

/**
 * @brief Get the clock by reading the SCU register
 * 
 * @param device peripherals
 * @return uint32_t Clock, unit is HZ. Returning 0 indicates that the module is currently OFF.
 */
uint32_t Scu_GetClk(clk_info_t device)
{
    uint32_t CLK = 0;
    uint32_t cpu_clk, ahb_clk,sys_pll,ip_core,apb_clk;
    uint32_t reg[3];
    uint8_t pll_flag;

    Unlock_Ckconfig();
    Unlock_Rstconfig();

    reg[0] = SCU->SYS_CTRL;
    reg[1] = SCU->SYS_PLL_REG;
    reg[2] = SCU->CLKDIV_PAPAM0;
    pll_flag = (reg[0] & (0x1 << 3)) ? 1 : 0;
    sys_pll = 12000000 * (reg[1] & 0x7F) / ((reg[1] >> 8) & 0xf) / (0x1 << ((reg[1] >> 12) & 0x1) + (2 * ((reg[1] >> 13) & 0x1)));
    ahb_clk = pll_flag ? 12000000 : sys_pll / 2;
    ip_core = pll_flag ? 12000000 : sys_pll / 2;
    ahb_clk /= (reg[2] & 0x7f);
    apb_clk = ahb_clk/((reg[2]>>8) & 0x7f);
    cpu_clk = ahb_clk;
    sys_pll = pll_flag ? 0 : sys_pll;
  
    switch (device)
    {
        case CPU_CLK:
            CLK = cpu_clk;
            break;

        case AHB_CLK:
            CLK = ahb_clk;
            break;
        
        case IP_CORE:
            CLK = ip_core;
            break;

        case APB_CLK:
            CLK = apb_clk;
            break;

        case SYS_PLL:
            CLK = sys_pll;
            break;

        // TODO: Add related peripherals
        case ASR_CLK:
            break;
        case VAD_CLK:
            CLK = (SCU->PRE_CLKGATE0 >> 27) & 0x1 ? ahb_clk / ((SCU->CLKDIV_PAPAM1 >> 8) & 0x3f) : 0;
            break;
        case IIS_CLK:
            break;
        case SPI_CLK:
            break;
        case UART1_CLK:
            CLK = ( SCU->PRE_CLKGATE1 >> 17) & 0x1 ? ip_core / ((SCU->CLKDIV_PAPAM4 >> 0) & 0x3f) : 0;
            break;

        default:
            break;
    }

    return CLK;
}


#define CLKPRINTF(name,device)                                           \
    do{                                                                  \
        uint32_t _CLK = Scu_GetClk(device);                              \
        if(_CLK != 0)                                                    \
        {                                                                \
            ci_logdebug(LOG_PM,"%s:\t\t\t%d Hz\n",(name), _CLK);         \
        }                                                                \
        else                                                             \
        {                                                                \
            ci_logdebug(LOG_PM,"%s:\t\t\tOFF\n",(name));                 \
        }                                                                \
    }while(0)


/**
 * @brief Printing system CLK
 * 
 * @param run_freq_only 1: Print only the system clock 0: Print all peripheral clocks
 */
void printRunFrequency(int32_t run_freq_only)
{
    ci_logdebug(LOG_PM,"**********************clk monitor**************************\n");
    ci_logdebug(LOG_PM,"***********************************************************\n");
    ci_logdebug(LOG_PM,"CPU:\t\t\t%d Hz\n", Scu_GetClk(CPU_CLK));
    ci_logdebug(LOG_PM,"AHB:\t\t\t%d Hz\n", Scu_GetClk(AHB_CLK));
    ci_logdebug(LOG_PM,"APB:\t\t\t%d Hz\n", Scu_GetClk(APB_CLK));
    ci_logdebug(LOG_PM,"IP_C:\t\t\t%d Hz\n", Scu_GetClk(IP_CORE));
    CLKPRINTF("SYSPLL", SYS_PLL);
    if (!run_freq_only)
    {
        ci_logdebug(LOG_PM,"***********************************************************\n");
        CLKPRINTF("VAD", VAD_CLK);
        CLKPRINTF("UART1", UART1_CLK);
    }
    ci_logdebug(LOG_PM,"***********************************************************\n");
    ci_logdebug(LOG_PM,"\r\n");
}
/***************************************************************************************/
#endif

#endif
