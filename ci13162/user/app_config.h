#ifndef _APP_CONFIG_H_
#define _APP_CONFIG_H_

#define LOG_ENABLE                  0
#define DEBUGGER_ENABLE             LOG_ENABLE
#define APP_MIC_STREAM_ENABLE       0
#define APP_MIC_STREAM_LOG          (APP_MIC_STREAM_ENABLE && LOG_ENABLE)
#define FW_VERSION                 "261203"
#define FW_VERSION_NUMBER           261203

#define APP_FIXED_ADC_GAIN_DB       22
#define APP_MIC_HPF_HZ              245
#define DECODER_BEAM                (9.0f)

#define VOLUME_DEFAULT              4
#define VOLUME_MAX                  7
#define VOLUME_MIN                  1
#define VOLUME_DAC_GAIN_MAX         100
#define VOLUME_DAC_GAIN(level)      (((VOLUME_DAC_GAIN_MAX - 7) * (level) / VOLUME_MAX) + 7)

#define MAX_STOP_VAD_FRM            (35)
#define DEFAULT_STOP_SILCNT         (20)
#define MAX_STOP_CFD_ENABLE         (0)
#define DEFAULT_STOP_SILPROB        (0.9f)
#define ADAPTIVE_CNT_ENABLE         (0)
#define POST_MIN_CNT                (2)
#define RECOVER_RESULT_ENABLE       (0)
#define APP_VAD_START_GAIN          3
#define APP_VAD_ROLL_FRAMES         60
#define VAD_START_BACK_FRAMES       APP_VAD_ROLL_FRAMES

#define UART0_BAUDRATE              UART_BaudRate115200
#define COMMAND_UART_NUMBER         HAL_UART0_BASE
#define COMMAND_UART_BAUDRATE       UART_BaudRate115200
#define CONFIG_CI_LOG_UART          0
#define MSG_COM_USE_UART_EN         0
#define UART_PROTOCOL_NUMBER        HAL_UART0_BASE
#define UART_PROTOCOL_BAUDRATE      UART0_BAUDRATE
#define UART_PROTOCOL_VER           255
#define APP_NOTIFY_FRAMES_EN        0

#define CI_CHIP_TYPE                13162
#define BOARD_CONFIG_FILE           "CI-F1316XGS0XJ-V10.h"
#define MAIN_FREQUENCY              210000000

#define USE_IIS1_OUT_PRE_RSLT_AUDIO  APP_MIC_STREAM_ENABLE
#define USE_UART_SEND_PRE_RSLT_AUDIO APP_MIC_STREAM_ENABLE

#define USE_SEPARATE_WAKEUP_EN      1
#define DEFAULT_MODEL_GROUP_ID      1
#define CI_OTA_ENABLE               0
#define OTA_BACKUP_EN               0
#define ADAPTIVE_THRESHOLD          0
#define ASR_SKIP_FRAME_CONFIG       0
#define EXIT_WAKEUP_TIME            (15 * 1000)

#if (!USE_SEPARATE_WAKEUP_EN)
#undef  DEFAULT_MODEL_GROUP_ID
#define DEFAULT_MODEL_GROUP_ID      0
#endif

#define PLAY_WELCOME_EN             1
#define PLAY_ENTER_WAKEUP_EN        1
#define PLAY_EXIT_WAKEUP_EN         1
#define PLAY_OTHER_CMD_EN           1

#define AUDIO_PLAYER_ENABLE         1
#define PLAYER_CONTROL_PA           1
#if AUDIO_PLAYER_ENABLE
#define USE_PROMPT_DECODER          1
#define USE_MP3_DECODER             1
#define AUDIO_PLAY_SUPPT_MP3_PROMPT 1
#endif

#if (APP_MIC_HPF_HZ != 1) && (APP_MIC_HPF_HZ != 20) && \
    (APP_MIC_HPF_HZ != 245) && (APP_MIC_HPF_HZ != 612)
#error "APP_MIC_HPF_HZ must be 1, 20, 245 or 612: the codec has no other cut-off"
#endif
#if (APP_VAD_START_GAIN < 1) || (APP_VAD_START_GAIN > 15)
#error "APP_VAD_START_GAIN must be 1..15"
#endif
#if (APP_VAD_ROLL_FRAMES < 55) || (APP_VAD_ROLL_FRAMES > 65)
#error "APP_VAD_ROLL_FRAMES must be 55..65: the burst at VAD start goes into an 80-frame FE buffer"
#endif

#endif /* _APP_CONFIG_H_ */
