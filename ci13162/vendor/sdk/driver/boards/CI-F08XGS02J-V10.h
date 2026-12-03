

#ifndef __CI_F08XGS01J_V10_H__
#define __CI_F08XGS01J_V10_H__


#define BD_SURPPORT_CHIP_NAME       13080/13081/13082/13082/13082v       // Specify chip model


//Clock configuration/////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define SRC_FREQUENCY_NORMAL        12288000U               // Configure clock source frequency
#define SRC_FREQUENCY_LOWPOWER      SRC_FREQUENCY_NORMAL        
#define USE_EXTERNAL_CRYSTAL_OSC    0                       //Whether to use an external crystal oscillator. 0: Do not use external crystal oscillator clock; 1: Use external crystal oscillator clock;

//Microphone pin configuration//////////////////////////////////////////////////////////////////////////////////////////////////////
#define MIC_DIFF_SINGLE             1                       // Whether the MIC uses differential input, 0: uses differential input, 1: uses single-ended input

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
#define UART1_PIN_EN                0                       // Whether to use UART1 pin configuration, 1: enabled, 0: disable.

//UART2 pin configuration///////////////////////////////////////////////////////////////////////////////////////////////////////////
#define UART2_PIN_EN                0                       // Whether to use UART2 pin configuration, 1: enabled, 0: disable.

//IIS pin configuration////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define EXT_IIS_PIN_EN              0                       // Whether to enable IIS pin configuration, 1: enabled, 0: disable.

//IIC//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define IIC0_PIN_EN                 0                       // Whether to enable IIC0 pin configuration, 1: enabled, 0: not enabled.
#define IIC0_SDA_PIN                PB5                     // IIC0 SDA pin selection
#define IIC0_SDA_PIN_REUSE          THIRD_FUNCTION          // IIC0 SDA pin alternate function selection
#define IIC0_SCL_PIN                PB6                     // IIC0 SCL pin selection
#define IIC0_SCL_PIN_REUSE          THIRD_FUNCTION          // IIC0 SCL pin alternate function selection

//Power amplifier mute pin configuration//////////////////////////////////////////////////////////////////////////////////////////////////////////
#define AMP_MUTE_PIN_EN             0                       // Whether to enable power amplifier pin configuration, 1: enabled, 0: disable.

#define INNER_VCM                   0                       // Using external VCM

#endif


