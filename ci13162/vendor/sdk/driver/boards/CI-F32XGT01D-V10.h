

#ifndef __CI_F32XGT01D_V10_H__
#define __CI_F32XGT01D_V10_H__


#define BD_SURPPORT_CHIP_NAME       13320/13321/13322/13322S             // Specify supported chip models


//Clock configuration/////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define SRC_FREQUENCY_NORMAL        12288000U               // Configure clock source frequency
#define SRC_FREQUENCY_LOWPOWER      SRC_FREQUENCY_NORMAL        
#define USE_EXTERNAL_CRYSTAL_OSC    1                       //Whether to use an external crystal oscillator. 0: Do not use external crystal oscillator clock; 1: Use external crystal oscillator clock;

//Microphone pin configuration//////////////////////////////////////////////////////////////////////////////////////////////////////
#define MIC_DIFF_SINGLE             0                       // Whether the MIC uses differential input, 0: uses differential input, 1: uses single-ended input

//UART0 pin configuration//////////////////////////////////////////////////////////////////////////////////////////////////////
#define UART0_PIN_EN                1                       // Whether to use UART0 pin configuration, 1: enabled, 0: disable.
#define UART0_TX_PIN                PB5                     // UART0 TX pin selection
#define UART0_TX_PULL               DPMU_IO_PULL_DISABLE    // UART0 TX pin pull-down selection
#define UART0_TX_PIN_REUSE          SECOND_FUNCTION         // UART0 TX pin alternate function selection
#define UART0_RX_PIN                PB6                     // UART0 RX pin selection
#define UART0_RX_PULL               DPMU_IO_PULL_DISABLE    // UART0 RX pin pull-down selection
#define UART0_RX_PIN_REUSE          SECOND_FUNCTION         // UART0 RX pin alternate function selection
#define UART0_OPEN_DRAIN_EN         0                       // Whether UART0 uses open-drain mode, 1: uses open-drain mode, 0: does not use open-drain mode
                                                            //Note: Push-pull mode IO can only be connected to 3.3V level IO, open-drain mode can be connected to 5V level IO (requires external pull-up to 5V)

//UART1 pin configuration//////////////////////////////////////////////////////////////////////////////////////////////////////
#define UART1_PIN_EN                1                       // Whether to use UART1 pin configuration, 1: enabled, 0: disable.
#define UART1_TX_PIN                PA2                     // UART1 TX pin selection
#define UART1_TX_PULL               DPMU_IO_PULL_DISABLE    // UART1 TX pin pull-down selection
#define UART1_TX_PIN_REUSE          FORTH_FUNCTION          // UART1 TX pin alternate function selection
#define UART1_RX_PIN                PA3                     // UART1 RX pin selection
#define UART1_RX_PULL               DPMU_IO_PULL_DISABLE    // UART1 RX pin pull-down selection
#define UART1_RX_PIN_REUSE          FORTH_FUNCTION          // UART1 RX pin alternate function selection
#define UART1_OPEN_DRAIN_EN         0                       // Whether UART1 uses open-drain mode, 1: uses open-drain mode, 0: does not use open-drain mode
                                                            //Note: Push-pull mode IO can only be connected to 3.3V level IO, open-drain mode can be connected to 5V level IO (requires external pull-up to 5V)

//UART2 pin configuration///////////////////////////////////////////////////////////////////////////////////////////////////////////
#define UART2_PIN_EN                1                       // Whether to use UART2 pin configuration, 1: enabled, 0: disable.
#define UART2_TX_PIN                PB1                     // UART2 TX pin selection
#define UART2_TX_PULL               DPMU_IO_PULL_DISABLE    // UART2 TX pin pull-down selection
#define UART2_TX_PIN_REUSE          THIRD_FUNCTION          // UART2 TX pin alternate function selection
#define UART2_RX_PIN                PB2                     // UART2 RX pin selection
#define UART2_RX_PULL               DPMU_IO_PULL_DISABLE    // UART2 RX pin pull-down selection
#define UART2_RX_PIN_REUSE          THIRD_FUNCTION          // UART2 RX pin alternate function selection
#define UART2_OPEN_DRAIN_EN         0                       // Whether UART2 uses open-drain mode, 1: uses open-drain mode, 0: does not use open-drain mode
                                                            //Note: Push-pull mode IO can only be connected to 3.3V level IO, open-drain mode can be connected to 5V level IO (requires external pull-up to 5V)

//IIS pin configuration////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define EXT_IIS_PIN_EN              1                       // Whether to enable IIS pin configuration, 1: enabled, 0: disable.
#define EXT_IIS_SDI_PIN             PA2                     // IIS SDI pin selection
#define EXT_IIS_SDI_PIN_REUSE       SECOND_FUNCTION         // IIS SDI pin multiplexing function selection
#define EXT_IIS_LRCLK_PIN           PA3                     // IIS LRCLK pin selection
#define EXT_IIS_LRCLK_PIN_REUSE     SECOND_FUNCTION         // IIS LRCLK pin alternate function selection
#define EXT_IIS_SDO_PIN             PA4                     // IIS SDO pin selection
#define EXT_IIS_SDO_PIN_REUSE       SECOND_FUNCTION         // IIS SDO pin multiplexing function selection
#define EXT_IIS_SCLK_PIN            PA5                     // IIS SCLK pin selection
#define EXT_IIS_SCLK_PIN_REUSE      SECOND_FUNCTION         // IIS SCLK pin multiplexing function selection
#define EXT_IIS_MCLK_PIN            PA6                     // IIS MCLK pin selection
#define EXT_IIS_MCLK_PIN_REUSE      SECOND_FUNCTION         // IIS MCLK pin multiplexing function selection 

//IIC//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define IIC0_PIN_EN                 0                       // Whether to enable IIC0 pin configuration, 1: enabled, 0: not enabled.
#define IIC0_SDA_PIN                PA2                     // IIC0 SDA pin selection
#define IIC0_SDA_PIN_REUSE          THIRD_FUNCTION          // IIC0 SDA pin alternate function selection
#define IIC0_SCL_PIN                PA3                     // IIC0 SCL pin selection
#define IIC0_SCL_PIN_REUSE          THIRD_FUNCTION          // IIC0 SCL pin alternate function selection

//Power amplifier mute pin configuration//////////////////////////////////////////////////////////////////////////////////////////////////////////
#define AMP_MUTE_PIN_EN             1                       // Whether to enable power amplifier pin configuration, 1: enabled, 0: disable.
#define AMP_MUTE_LEVEL_AUTO_DET     1                       // Whether to automatically detect the mute level of the mute pin of the power amplifier (depends on the hardware using pull-up and pull-down resistors to pull it to the mute level)
#define AMP_MUTE_PIN                PB7                     // Power amplifier mute pin selection
#define AMP_MUTE_GPIO_PORT          PB                      // Power amplifier mute pin GPIO port selection 
#define AMP_MUTE_GPIO_PIN           pin_7                   // Power amplifier mute pin GPIO pin number selection 
#define AMP_MUTE_PIN_REUSE          FIRST_FUNCTION          // Power amplifier mute pin multiplexing function selection
#define AMP_MUTE_PIN_PULL           DPMU_IO_PULL_DISABLE    // Power amplifier mute pin pull-down selection

#if (AMP_MUTE_LEVEL_AUTO_DET == 0)
#define AMP_MUTE_PIN_MUTE_LEVEL     1                       // Set the mute level of the power amplifier enable pin
#endif


#endif


