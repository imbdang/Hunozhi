#ifndef CI13LC_DPMU_H
#define CI13LC_DPMU_H

#include "ci_system.h"
#include "ci_scu.h"

typedef enum
{
    DPMU_IO_PULL_DISABLE = 0,
    DPMU_IO_PULL_UP     = 1,
    DPMU_IO_PULL_DOWN   = 2,
}Dpmu_Io_Pull_t;

typedef enum
{
    DPMU_IO_DIRECTION_INPUT = 0,
    DPMU_IO_DIRECTION_OUTPUT = 1,
}Dpmu_Io_Direction_t;

typedef enum
{
    DPMU_LOWPOWER_NO_MODE = 0,
    DPMU_LOWPOWER_SLEEP_MODE = 1,
    DPMU_LOWPOWER_DEEP_SLEEP_MODE = 2,
	DPMU_LOWPOWER_BOTH_MODE = 3,
}Dpmu_Lowpower_Mode_t;

/**
 * @brief Whether the system is reset when it exits low power consumption and enters the system reset process
 *
 */
typedef enum
{
    DPMU_WAKEUP_RESET_GPIO2            = 0, //aon gpio module
    DPMU_WAKEUP_RESET_IWDG             = 1, //iwdg module
    DPMU_WAKEUP_RESET_EFUSE            = 2, //efuse ctrl module
    DPMU_WAKEUP_RESET_TIMER_PWM        = 3, //timer0/1_gpwm0/1 module
    DPMU_WAKEUP_RESET_IO_REG           = 4, //IO related control register
    DPMU_WAKEUP_RESET_PMU_RC           = 5, //PMU and RC related control registers
}Dpmu_Wakeup_Reset_Cfg_t;

/**
 * @brief Wake-up source
 *
 */
typedef enum
{
    DPMU_WAKEUP_SRC_V11_OK         = 2, //V11_OK
	DPMU_WAKEUP_SRC_VDT            = 3, //VDT
    DPMU_WAKEUP_SRC_IWDG           = 6, //IWDG
    DPMU_WAKEUP_SRC_GPIO2          = 7, //aon gpio
}Dpmu_Wakeup_SRC_t;

/**
 * @brief Crystal oscillator function
 *
 */
typedef enum
{
    DPMU_XTAL_EN      = 10,    //Crystal oscillator function starts to be enabled
    DPMU_XTAL_BYP     = 9,     //Crystal oscillator BYPASS
    DPMU_XTAL_RF_EN   = 8,     //Crystal feedback enable
}Dpmu_Xtal_Mode_t;

/**
 * @brief IOTrigger selection
 *
 */
typedef enum
{
    DPMU_IO_SCHMITT_TRIGGER_DISABLE = 0,  //Normal trigger
    DPMU_IO_SCHMITT_TRIGGER_ENABLE = 1,   //Schmitt trigger
}Dpmu_Io_Schmitt_Trigger_t;

/**
 * @brief IOVoltage slew rate mode
 *
 */
typedef enum
{
    DPMU_IO_SLEW_RATE_SLOW = 0,    //Slow conversion rate
    DPMU_IO_SLEW_RATE_FAST = 1,    //Fast conversion rate
}Dpmu_Io_Slew_Rate_t;

/**
 * @brief IODrive strength (the larger the number, the stronger the drive ability)
 *
 */
typedef enum
{
    DPMU_IO_DRIVER_STRENGTH_0 = 0,
    DPMU_IO_DRIVER_STRENGTH_1 = 1,
    DPMU_IO_DRIVER_STRENGTH_2 = 2,
    DPMU_IO_DRIVER_STRENGTH_3 = 3,
}Dpmu_Io_Driver_Strength_t;

/**
 * @brief SRCClock source selection
 * 
 */
typedef enum
{
    /*System default selection, PAD, and efuse selection*/
    DPMU_SRC_USE_SYSTEM_DEFAULT = 0,
    /*The SRC clock comes from the internal RC*/
    DPMU_SRC_USE_INNER_RC = 1,
    /*System default selection*/
    DPMU_SRC_USE_SYSTEM_DEFAULT_ELSE = 2,
    /*SRC clock comes from external OSC*/
    DPMU_SRC_USE_OUTSIDE_OSC = 3,
}Dpmu_Src_Source_Sel_t;

/**
 * @brief System working clock selection
 * 
 */
typedef enum
{
    DPMU_SYS_CLK_SRC = 0,
    DPMU_SYS_CLK_PLL = 1,
}Dpmu_Sys_Clk_Sel_t;


/**
 * @brief PMUConfigure the update items of update
 * 
 */
typedef enum
{
    DPMU_UPDATE_EN_LDO1 = 0,
    DPMU_UPDATE_EN_LDO3 = 2,
    DPMU_UPDATE_EN_VDT  = 3,
    DPMU_UPDATE_EN_TRIM = 4,
}Dpmu_Update_En_t;

/**
 * @brief Test clock selection
 * 
 */
typedef enum
{
    /*The test clock comes from an external crystal oscillator*/
    DPMU_TEST_CLK_EXT_OSC  = 0,
    /*The test clock comes from the internal crystal oscillator*/
    DPMU_TEST_CLK_INTER_RC = 1,
    /*The test clock comes from PLL*/
    DPMU_TEST_CLK_PLL      = 2,
}Dpmu_Test_Clk_Sel_t;

/**
 * @brief IWDGClock selection
 * 
 */
typedef enum
{
    /*The test clock comes from an external crystal oscillator*/
    DPMU_IWDG_CLK_EXT_OSC  = 1,
    /*The test clock comes from the internal crystal oscillator*/
    DPMU_IWDG_CLK_INTER_RC = 0,
}Dpmu_Iwdg_Clk_Sel_t;

/**
 * @brief Unlock dpmu configuration register
 */
void dpmu_unlock_cfg_config(void);

/**
 * @brief Lock dpmu configuration register
 */
void dpmu_lock_cfg_config(void);

/**
 * @brief Configure pin multiplexing corresponding functions
 * @param pin, pin name
 * @param io_function, Xth function selection
 */
void dpmu_set_io_reuse(PinPad_Name pin,IOResue_FUNCTION io_function);

/**
 * @brief Configuration pin digital analog function
 * @param pin Pin name
 * @param adio_mode Digital/analog, function selection
 */
void dpmu_set_adio_reuse(PinPad_Name pin,ADIOResue_MODE adio_mode);

/**
 * @brief Configure the pin open-drain function (for example, IIC needs the pin to be configured for this function)
 * @param pin, pin name
 * @param cmd, ENABLE enables the open-drain function, DISABLE, disables the open-drain function
 */
void dpmu_set_io_open_drain(PinPad_Name pin,FunctionalState cmd);

/**
 * @brief Configure pin pull-up and pull-down functions
 * @param pin, pin name
 * @param pull, turn off the pull-down, turn on the pull-up, turn on the pull-down
 */
void dpmu_set_io_pull(PinPad_Name pin,Dpmu_Io_Pull_t pull);

/**
 * @brief Configure pin direction
 * @param pin, pin name
 * @param dir, input (IE is 1), output (IE is 0)
 */
void dpmu_set_io_direction(PinPad_Name pin,Dpmu_Io_Direction_t dir);

/**
 * @brief Configure pin voltage slew rate mode
 * @param pin, pin name
 * @param slew_rate, voltage conversion rate slow, fast
 */
void dpmu_set_io_slew_rate(PinPad_Name pin,Dpmu_Io_Slew_Rate_t slew_rate);

/**
 * @brief Configure pin flip-flop mode
 * @param pin, pin name
 * @param schmitt_trigger, trigger mode normal, schmitt trigger
 */
void dpmu_set_io_schmitt_trigger(PinPad_Name pin,Dpmu_Io_Schmitt_Trigger_t schmitt_trigger);

/**
 * @brief Configure pin drive strength
 * @param pin, pin name
 * @param driver_strength, drive strength level selection
 */
void dpmu_set_io_driver_strength(PinPad_Name pin,Dpmu_Io_Driver_Strength_t driver_strength);

/**
 * @brief Configure crystal oscillator pins PA0 and PA1 function selection (crystal oscillator/GPIO)
 * 
 * @param en: ENABLE (GPIO function), DISABLE (crystal oscillator function)
 */
void dpmu_osc_pad_for_gpio(FunctionalState en);

/**
 * @brief Test clock source selection, which can be viewed through PAD
 * 
 * @param src Source
 */
void dpmu_test_clk_sel(Dpmu_Test_Clk_Sel_t src);

/**
 * @brief IWDGClock source selection
 * 
 * @param src Source
 */
void dpmu_iwdg_clk_sel(Dpmu_Iwdg_Clk_Sel_t src);


/**
 * @brief Configure dpmu_pll
 * @note Note the optional clock validity
 * 
 * @param in_clk pll input clock frequency
 * @param out_clk pll output clock frequency
 */
void dpmu_pll_config(uint32_t in_clk, uint32_t out_clk);

//Reset system, reset bus, do not reset configuration
void dpmu_iwdg_reset_none_config(void);
void dpmu_iwdg_reset_system_config(void);
void dpmu_iwdg_reset_bus_config(void);
void dpmu_software_reset_none_config(void);
void dpmu_software_reset_system_config(void);
void dpmu_software_reset_bus_config(void);
void dpmu_core_reset_none_config();
void dpmu_core_reset_system_config();
void dpmu_core_reset_bus_config();

//LDO configuration
void dpmu_ldo1_lv_set(uint8_t lv);
void dpmu_ldo3_lv_set(uint8_t lv);
void dpmu_ldo3_en(bool en);
void dpmu_enter_lowpower_ldo1_lv(uint8_t lv);
void dpmu_enter_lowpower_ldo3_lv(uint8_t lv);
void dpmu_enter_lowpower_ldo3_en(bool en);
void dpmu_exit_lowpower_ldo1_lv(uint8_t lv);
void dpmu_exit_lowpower_ldo3_lv(uint8_t lv);
void dpmu_exit_lowpower_ldo3_en(bool en);
void dpmu_set_pmu_update_en(Dpmu_Update_En_t num);
void dpmu_set_ldo_mask(bool en);

//RC configuration
void dpmu_set_rc_trim_c_value(uint8_t val);
void dpmu_set_rc_trim_f_value(uint8_t val);
void dpmu_set_rc_en(bool en);
void dpmu_set_rc_update_cfg(void);

//Crystal oscillator IO frequency and drive capability selection: 0~7
void dpmu_osc_pad_cfg_fma(uint8_t num);
void dpmu_osc_pad_cfg_en(Dpmu_Xtal_Mode_t mode,FunctionalState cmd);

//PLL configuration
void dpmu_pll_12d_config(uint32_t clk);
uint32_t dpmu_get_pll_frequency();

//SRC clock source configuration
void dpmu_set_src_source(Dpmu_Src_Source_Sel_t sel);
//Select system working clock
void dpmu_sys_clk_sel_cfg(Dpmu_Sys_Clk_Sel_t sel);

//Clear reset status
void dpmu_clean_reset_state(void);

void dpmu_set_low_power_mode(Dpmu_Lowpower_Mode_t mode);
void dpmu_set_wakeup_int(Dpmu_Wakeup_SRC_t wake_int_num,FunctionalState flag);
void dpmu_set_vdt_mask(bool en);
uint32_t dpmu_get_wakeup_state(void);
void dpmu_wakeup_reset_cfg(Dpmu_Wakeup_Reset_Cfg_t model, FunctionalState flag);
void dpmu_use_rc(void);
int32_t dpmu_set_div_parameter(uint32_t device_base,uint32_t div_num);
void dpmu_set_ext_filter_config(Ext_Num num,FunctionalState flag,uint32_t param);
void dpmu_set_iwdg_halt();
void dpmu_clean_iwdg_halt();

#endif /*CI13LC_DPMU_H*/
