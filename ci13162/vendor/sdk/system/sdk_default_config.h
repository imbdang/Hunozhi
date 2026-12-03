/**
 * @file sdk_default_config.h
 * @brief sdkConfiguration file
 * @version 1.0
 * @date 2019-08-08
 * 
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef _SDK_DEFAULT_CONFIG_H_
#define _SDK_DEFAULT_CONFIG_H_

#if defined(CI_CONFIG_FILE)
#include CI_CONFIG_FILE
#endif  

/******************************** sdk 发布使能 *********************************/
#define SDK_RELEASE_EN                      1

#if SDK_RELEASE_EN
#define ASSERT_OPEN_PRINT                   0
#else
#define ASSERT_OPEN_PRINT                   1
#endif

/******************************** sdk config *********************************/
// SDK VER
#define SDK_VERSION                    3
#define SDK_SUBVERSION                 0
#define SDK_REVISION                   9
#define SDK_TYPE                       "Offline"

/******************************** Development board selection **********************************/
//Board level support configuration
#ifndef BOARD_PORT_FILE
#define BOARD_PORT_FILE                "CI-F32XGT01D-V10.h"
#endif

// //Example board-level support configuration
// #ifndef BOARD_PORT_FILE
// #define BOARD_PORT_FILE            "board_port_xxx.h"
// #endif




// Exit wake time
#ifndef EXIT_WAKEUP_TIME
#define EXIT_WAKEUP_TIME                15000   //default exit wakeup time,unit ms
#endif

// volume set
#ifndef VOLUME_MAX
#define VOLUME_MAX                      7       //voice play max volume level
#endif
#ifndef VOLUME_MID
#define VOLUME_MID                      5       //voice play middle volume level
#endif
#ifndef VOLUME_MIN
#define VOLUME_MIN                      1       //voice play min volume level
#endif

#ifndef VOLUME_DEFAULT
#define VOLUME_DEFAULT                  5       //voice play default volume level
#endif

// customer Ver (user define)
#ifndef USER_VERSION_MAIN_NO
#define USER_VERSION_MAIN_NO            1
#endif
#ifndef USER_VERSION_SUB_NO
#define USER_VERSION_SUB_NO             0
#endif
#ifndef USER_TYPE
#define USER_TYPE                       "CustomerAA"
#endif


// Use COLOR three-color lighting control
#ifndef GS0XJ_BOARD_PA_AUTO
#define GS0XJ_BOARD_PA_AUTO             0      //Whether the automatic detection function of GS0XJ series board PA is enabled. 0. Close (default low level is active). 1. Turn on.    
#endif


/* Serial port debugging LOG output */
#ifndef CONFIG_CI_LOG_UART
#define CONFIG_CI_LOG_UART                  HAL_UART0_BASE
#endif

/* Whether to open the command line console */
#ifndef COMMAND_LINE_CONSOLE_EN
#define COMMAND_LINE_CONSOLE_EN         0
#endif

/* The driver interrupt is configured as 1 using the event standard group and 0 as the global variable. */
#ifndef DRIVER_OS_API
#define DRIVER_OS_API                       0
#endif

#ifndef CONFIG_DIRVER_BUF_USED_FREEHEAP_EN
#define CONFIG_DIRVER_BUF_USED_FREEHEAP_EN  1
#endif

/* Whether to pause voice input during playback. Generally speaking, if aec is enabled, it will not be enabled to pause voice input, otherwise it will be enabled. */
#ifndef PAUSE_VOICE_IN_WITH_PLAYING
#define PAUSE_VOICE_IN_WITH_PLAYING         1
#endif

/*Whether to allow turning off the reminder sound */
#ifndef PROMPT_CLOSE_EN
#define PROMPT_CLOSE_EN                     1
#endif

/*Abnormal reset skips power-on reporting */
#ifndef EXCEPTION_RST_SKIP_BOOT_PROMPT
#define EXCEPTION_RST_SKIP_BOOT_PROMPT      1
#endif

/*Default model group ID, identification environment for the first run after booting */
#ifndef DEFAULT_MODEL_GROUP_ID
#define DEFAULT_MODEL_GROUP_ID              0
#endif

/* Enable non-wake state switching model */
#ifndef USE_SEPARATE_WAKEUP_EN
#define USE_SEPARATE_WAKEUP_EN              1
#endif 

/* Enable downclocking mode */
#ifndef USE_LOWPOWER_DOWN_FREQUENCY
#define USE_LOWPOWER_DOWN_FREQUENCY         0       
#endif

/* Enable low power mode */
// #ifndef USE_LOWPOWER_OSC_FREQUENCY
// #define USE_LOWPOWER_OSC_FREQUENCY 0 //Cannot be used temporarily
// #endif

/*************************** Decoding parameter configuration ************************************/
#ifndef DECODER_MIN_ACTIVE
#define DECODER_MIN_ACTIVE  (400)   //The default is 400. If the number of nodes is less than 8000, you can try changing it to 300; the minimum value is 200 and the maximum value is 800.
#endif

#ifndef DECODER_BEAM    
#define DECODER_BEAM    (9.5f)  //Minimum value 3.5 Maximum value 15.5
#endif

#ifndef DEFAULT_CONFIDENCE 
#define DEFAULT_CONFIDENCE      (60) // Configure default confidence macro: The default value of Excel entries that do not configure confidence, theoretical range [1-255], recommended range [30-150]
#endif 

#ifndef DEFAULT_CNT 
#define DEFAULT_CNT             (6) // Configure the default cnt macro: the default value of Excel entries that are not configured with cnt, the theoretical range [1-255], the recommended range [4-20]
#endif 

//The following macros are related to response speed
#ifndef ADAPTIVE_CNT_ENABLE    
#define ADAPTIVE_CNT_ENABLE     (1)  //Configure the adaptive cnt enable macro, 1: turn on the adaptive cnt; 0: turn off, speed up the response, but you must manually configure the cnt of short words in excel;
#endif 

//The following macros are related to response speed
#ifndef MAX_STOP_VAD_FRM
#if (MULTI_INTENTS > 1)
#define MAX_STOP_VAD_FRM        (60)  //Configure the VAD_END frame number macro. Maximum number of pause and silence interval frames 30=300ms. The larger the value, the longer the recognition response time will be; if it is too short, it will cause truncation, and long words will be recognized as short words. Recommendation: English/small language The value should be at least 35, theoretical range [1-60], recommended range [20-50]
#else
#define MAX_STOP_VAD_FRM        (30)
#endif
#endif

//The following macros are related to response speed
#ifndef MAX_STOP_CFD_ENABLE
#define MAX_STOP_CFD_ENABLE      (0) // The function of ending the score early when the score exceeds the threshold is 0 off 1 on (can improve the response speed)
#endif 

#ifndef MAX_STOP_CFD_NOCNT
#define MAX_STOP_CFD_NOCNT      (50) // MAX_STOP_CFD_ENABLE is valid as 1. Words without cnt configuration, maximum end threshold, theoretical range [5-200], recommended range [50-150]; 
#endif

#ifndef MAX_STOP_CFD_CNT
#define MAX_STOP_CFD_CNT        (60) // MAX_STOP_CFD_ENABLE is valid as 1. For words configured with cnt, the maximum end threshold is at least larger than MAX_STOP_CFD_NOCNT. The theoretical range is [5-200], and the recommended range is [50-150];
#endif

#ifndef DEFAULT_STOP_SILPROB
#define DEFAULT_STOP_SILPROB    (0.9f) // Recognition end pause silence probability threshold, theoretical range [0-1], the larger the value, the longer the pause time supported
#endif

//The following macros are related to response speed
#ifndef DEFAULT_STOP_SILCNT
#if (MULTI_INTENTS > 1)
#define DEFAULT_STOP_SILCNT     (15)  // Macro for the number of consecutive times of identifying the end of silence: identifying the end of pause silence. The larger the value, the longer the pause time supported. Theoretical range [1-200] Recommended range [1-10]
#else
#define DEFAULT_STOP_SILCNT     (2) 
#endif
#endif

#ifndef RECOVER_RESULT_ENABLE
#define RECOVER_RESULT_ENABLE    (1)  //Speech recognition result recycling is enabled and configured (the whole speech is over, there is no valid result, and then the search results are backtracked and the score meets the threshold [CNT does not meet]). When the human voice noise recognition rate is enabled, the recognition rate of human voice noise will increase, but the misrecognition outside the set will increase.
#endif 

#ifndef RECOVER_RESULT_MODE
#define RECOVER_RESULT_MODE      (0) // RECOVER_RESULT_ENABLE is 1, valid, speech recognition result recovery enable mode, 0 command word and wake-up word; 1 wake-up word
#endif 

#ifndef RECOVER_RESULT_MAX_FRM
#define RECOVER_RESULT_MAX_FRM   (0) // RECOVER_RESULT_ENABLE is 1, valid, recycling is enabled. Add the number of timeout frames based on CNT, 10=300 ms, theoretical range [0-200], recommended range [0-20]
#endif 


//Intermediate recognition result print switch
#ifndef ASR_MIDDLE_RESULT_OUT_EN
#define ASR_MIDDLE_RESULT_OUT_EN    0   //Print intermediate recognition results. A release build must not print them
#if SDK_RELEASE_EN && ASR_MIDDLE_RESULT_OUT_EN
#error "ASR_MIDDLE_RESULT_OUT_EN ENABLE MUST SET SDK_RELEASE_EN 0\n"
#endif
#endif
#define ASR_SERIAL_FLOW            1    //Do not modify

#ifndef POST_MIN_CNT
#define POST_MIN_CNT               2    //Default 2. 1: recognition rate rises 2-3 points, false recognition rises too. 3: lowest false recognition
#endif

//The macros below affect the response speed
#ifndef VAD_START_BACK_FRAMES
#define VAD_START_BACK_FRAMES     (55)  //Frames of ASR features taken back at VAD start. Default 55, recommended 20~60. Smaller responds slightly faster, but recognition drops about 3%~5% at very low volume or low SNR
#endif

#ifndef VAD_START_BACK_FRAMES_ADAPTIVE_EN
#define VAD_START_BACK_FRAMES_ADAPTIVE_EN     (0)   //Adaptive roll-back at VAD start: normally VAD_START_BACK_FRAMES_FASTER frames, VAD_START_BACK_FRAMES in special cases.
                                                    //For PRO6 when response speed matters most (recognition drops about 3%~5% at very low volume / SNR); responds 40~100 ms faster
#endif

#ifndef VAD_START_BACK_FRAMES_FASTER
#define VAD_START_BACK_FRAMES_FASTER        (20)  //Used when VAD_START_BACK_FRAMES_ADAPTIVE_EN is 1: the normal roll-back at VAD start
#endif

/*************************** Voice front-end algorithm config *******************************/


/*Dynamic alc:ALC AUTO SWITCH*/
#ifndef USE_ALC_AUTO_SWITCH_MODULE
#define USE_ALC_AUTO_SWITCH_MODULE                0
#endif

/*Whether codec recording only supports a single channel, it needs to be used according to the algorithm selection.*/
#ifndef AUDIO_CAPTURE_USE_SINGLE_CHANNEL
#define AUDIO_CAPTURE_USE_SINGLE_CHANNEL   1
#endif


/*Whether to use resampling*/
#ifndef INNER_CODEC_AUDIO_IN_USE_RESAMPLE
#define INNER_CODEC_AUDIO_IN_USE_RESAMPLE   0   //Open by default 0: Disable resampling 1: Enable resampling
#endif


/*FE memory-saving scheme (about 15K). Fixed at 1 from SDK 3.0: do not modify*/
#define ASR_FE_REDUCE_MEM                   1


/*Configure the memory size according to the number of channels used by the codec*/
#if !CONFIG_DIRVER_BUF_USED_FREEHEAP_EN
#if AUDIO_CAPTURE_USE_SINGLE_CHANNEL
    #define AUDUI_CAPTURE_NO_USE_MALLOC_BLOCK_SIZE (512U)
#else
    #define AUDUI_CAPTURE_NO_USE_MALLOC_BLOCK_SIZE (1024U)
#endif
#endif


/******************************** VP config **********************************/

//1: Turn on VP calculation; 0: Turn off VP calculation
// #ifndef USE_VP
// #define USE_VP                              0
// #endif

// #ifndef VP_TEMPLATE_NUM
// #define VP_TEMPLATE_NUM                     10
// #endif

/******************************** command word self-learning config **********************************/
#ifndef USE_CWSL
#define USE_CWSL                             0 //command word self-learning
#endif

#ifndef CICWSL_TOTAL_TEMPLATE
#define CICWSL_TOTAL_TEMPLATE                10 //The number of templates that can be stored is set to the best number, and the space will be reserved as much as you set it.
#endif


/**************************** audio player config ****************************/
/* Register prompt decoder */
#ifndef USE_PROMPT_DECODER
#define USE_PROMPT_DECODER                   1
#endif

/* Register mp3 decoder */
#ifndef USE_MP3_DECODER
#define USE_MP3_DECODER                     1
#endif

/* Register m4a(aac) decoder */
// #ifndef USE_AAC_DECODER
// #define USE_AAC_DECODER                     0
// #endif

// /* Register ms wav decoder */
// #ifndef USE_MS_WAV_DECODER
// #define USE_MS_WAV_DECODER                  0
// #endif

// /* Register flac decoder */
// #ifndef USE_FLAC_DECODER
// #define USE_FLAC_DECODER                    0
// #endif

/* The command word supports MP3 format audio. Note that currently only MP3 files with CI special header format are supported. */
#ifndef AUDIO_PLAY_SUPPT_MP3_PROMPT
#define AUDIO_PLAY_SUPPT_MP3_PROMPT         0
#endif
#if AUDIO_PLAY_SUPPT_MP3_PROMPT
#if !USE_MP3_DECODER
#error "if AUDIO_PLAY_SUPPT_MP3_PROMPT enabled please config USE_MP3_DECODER enable in your user_config.h"
#endif
#endif

/* The command word supports FLAC format audio. Note that currently only FLAC files with CI special header format are supported. */
// #ifndef AUDIO_PLAY_SUPPT_FLAC_PROMPT
// #define AUDIO_PLAY_SUPPT_FLAC_PROMPT        0
// #endif
// #if AUDIO_PLAY_SUPPT_FLAC_PROMPT
// #if !USE_FLAC_DECODER
// #error "if AUDIO_PLAY_SUPPT_FLAC_PROMPT enabled please config USE_FLAC_DECODER enable in your user_config.h"
// #endif
// #endif

/* Command words support standard IMA ADPCM format audio */
// #ifndef AUDIO_PLAY_SUPPT_IMAADPCM_PROMPT
// #define AUDIO_PLAY_SUPPT_IMAADPCM_PROMPT    1
// #endif

/* The number of underlying buffers in the player */
#ifndef AUDIO_PLAY_BLOCK_CONT
    #define AUDIO_PLAY_BLOCK_CONT          (4)
#endif

/* Decoder memory uses dynamic allocation */
#ifndef AUDIO_PLAY_USE_DYNAMIC_DECODER_MEM
#define AUDIO_PLAY_USE_DYNAMIC_DECODER_MEM  0
#endif

/* Data combination broadcast */
#ifndef AUDIO_PLAY_USE_QSPI_FLASH_LIST
#define AUDIO_PLAY_USE_QSPI_FLASH_LIST      0
#endif

/* Enable network playback (requires lwip support) */
// #ifndef AUDIO_PLAY_USE_NET
// #define AUDIO_PLAY_USE_NET                  0
// #endif

/* Enable playback of custom external data sources */
#ifndef AUDIO_PLAY_USE_OUTSIDE
#define AUDIO_PLAY_USE_OUTSIDE              0
#endif

/* Enable playback of custom external data sources */
#ifndef AUDIO_PLAY_USE_OUTSIDE_V2
#define AUDIO_PLAY_USE_OUTSIDE_V2           0
#endif

/* Enable file system playback */
// #ifndef AUDIO_PLAY_USE_SD_CARD
// #define AUDIO_PLAY_USE_SD_CARD              0
// #endif

/*! Enable the player's dual-channel mixing to the right channel function */
#ifndef AUDIO_PLAY_USE_MIX_2_CHANS
#define AUDIO_PLAY_USE_MIX_2_CHANS                     0
#endif

/*! Automatic audio recognition file header (consumes additional memory, must be turned on when playing m4a, flac, non-mono 16Kwav audio formats) */
#ifndef AUDIO_PLAYER_CONFIG_AUTO_PARSE_AUDIO_FILE
#define AUDIO_PLAYER_CONFIG_AUTO_PARSE_AUDIO_FILE      0
#endif

/*! For the TTS audio double-speed playback function, please note that only acceleration/deceleration playback of TTS vocals is supported, and music is not supported. */
#ifndef AUDIO_PLAY_USE_SPEEDING_SPEECH
#define AUDIO_PLAY_USE_SPEEDING_SPEECH                 0
#endif


#ifndef AUDIO_SHARE_MEM_SIZE
#define AUDIO_SHARE_MEM_SIZE    (32652) //The mp3 player needs 32652 bytes; adjust for other mp3 formats
#endif

/*! Wake word play word resident in memory */
#ifndef AUDIO_PLAY_SUPPT_WAKEUP_VOICE_IN_RAM
#define AUDIO_PLAY_SUPPT_WAKEUP_VOICE_IN_RAM           0
#endif

/*! Used to solve offset misalignment problems that may exist in applications */
#ifndef AUDIO_PLAYER_FIX_OFFSET_ISSUE
#define AUDIO_PLAYER_FIX_OFFSET_ISSUE                  0
#endif


/****************************** Amplifier control config *******************************/

/*Whether the PA switch is controled by audio player*/
#ifndef PLAYER_CONTROL_PA
#define PLAYER_CONTROL_PA                              0
#endif


/****************************** Serial protocol config *******************************/
#ifndef MSG_COM_USE_UART_EN
#define MSG_COM_USE_UART_EN                0
#endif


#ifndef UART_PROTOCOL_NUMBER
#define UART_PROTOCOL_NUMBER	          (HAL_UART1_BASE)// HAL_UART0_BASE ~ HAL_UART2_BASE
#endif

#ifndef UART_PROTOCOL_BAUDRATE
#define UART_PROTOCOL_BAUDRATE            (UART_BaudRate9600)
#endif

#ifndef UART_PROTOCOL_VER
#define UART_PROTOCOL_VER                 2   //Serial port protocol version number, 1: first generation protocol, 2: second generation protocol, 255: platform generated protocol (only sending but not receiving)
#endif

#ifndef UART1_PAD_OPENDRAIN_MODE_EN
#define UART1_PAD_OPENDRAIN_MODE_EN        0   //The UART pin turns on open-drain mode and supports 5V level. 0: Turn off the open-drain mode; 1: Turn on the open-drain mode.
#endif

#ifndef UART2_PAD_OPENDRAIN_MODE_EN
#define UART2_PAD_OPENDRAIN_MODE_EN        0   //The UART pin turns on open-drain mode and supports 5V level. 0: Turn off the open-drain mode; 1: Turn on the open-drain mode.
#endif



#ifndef UART_BAUDRATE_CALIBRATE
#define UART_BAUDRATE_CALIBRATE            0       //Whether to enable baud rate calibration function
#endif

#ifndef BAUDRATE_SCAN_EN
#define BAUDRATE_SCAN_EN                   0       // Whether to enable baud rate scanning
#endif

#ifndef BAUDRATE_SYNC_PERIOD
#define BAUDRATE_SYNC_PERIOD               300000  // Baud rate synchronization period, in milliseconds
#endif

#ifndef BAUDRATE_FAST_SYNC_PERIOD
#define BAUDRATE_FAST_SYNC_PERIOD          5000    // After a baud rate calibration identification, the next synchronization period, in milliseconds
#endif

/***************************** flash encryption config ******************************/
/*flash copy protection encryption */
#ifndef COPYRIGHT_VERIFICATION
#define COPYRIGHT_VERIFICATION          0 //1: Enable flash encryption verification to prevent flash copying. You need to increase the ROM segment size in the lds file. 0: Disable flash encryption verification
#endif

#if (COPYRIGHT_VERIFICATION == 1)
#define ENCRYPT_DEFAULT                 0 //Default encryption algorithm
#define ENCRYPT_USER_DEFINE             1 //User-defined encryption algorithm

#define ENCRYPT_ALGORITHM               ENCRYPT_DEFAULT //Set encryption method
#endif


/****************************** i2c communicate config *******************************/
#ifndef MSG_USE_I2C_EN
#define MSG_USE_I2C_EN                0                  /*Enable IIC communication protocol*/
#endif

#ifndef I2C_PROTOCOL_SPEED
#define I2C_PROTOCOL_SPEED            (100)              /*IIC transmission speed*/
#endif


// Announcement tone configuration
#ifndef PLAY_WELCOME_EN
#define PLAY_WELCOME_EN                     1 //Welcome speech broadcast =1 Yes =0 No
#endif
#ifndef PLAY_ENTER_WAKEUP_EN
#define PLAY_ENTER_WAKEUP_EN                1 //Wake word broadcast =1 Yes =0 No
#endif
#ifndef PLAY_EXIT_WAKEUP_EN
#define PLAY_EXIT_WAKEUP_EN                 1 //Exit wake-up broadcast =1 Yes =0 No
#endif
#ifndef PLAY_OTHER_CMD_EN
#define PLAY_OTHER_CMD_EN                   1 //Command word broadcast =1 yes =0 no
#endif

/******************************ASR config************************************/

#ifndef ASR_SKIP_FRAME_CONFIG
#define ASR_SKIP_FRAME_CONFIG               0   //Frame skipping mode 0: turn off frame skipping, 1: only command word network skips frames, 2: all models skip frames
#endif
#endif /*_SDK_DEFAULT_CONFIG_H_*/


#define FLASH_CPU_READ_BASE_ADDR	(0x50000000U)



#define VAD_SENSITIVITY_HIGH        1        // VAD has high sensitivity and is suitable for low-volume speech, quiet, or various noisy environments, but the power consumption is high.
#define VAD_SENSITIVITY_MID         3        // VAD has medium sensitivity, suitable for quiet and mildly noisy environments, and has moderate power consumption.
#define VAD_SENSITIVITY_LOW         9        // VAD has low sensitivity and is only suitable for quiet environments to reduce false triggering and power consumption.


#ifndef VAD_SENSITIVITY
#define VAD_SENSITIVITY         VAD_SENSITIVITY_HIGH    //Used to configure VAD sensitivity
#endif



//Speech related macros
/*********************** Use external IIS to input speech for recognition ***********************/
#ifndef AUDIO_IN_BUFFER_NUM
#define AUDIO_IN_BUFFER_NUM (8)
#endif


//Speech processed using IIS output algorithm
#ifndef USE_IIS1_OUT_PRE_RSLT_AUDIO
#define USE_IIS1_OUT_PRE_RSLT_AUDIO  (0)
#endif


//Determined based on HOST_MIC_RECORD_CODEC_ID
// #ifndef MIC_FROM_WHICH_IIS
// #define MIC_FROM_WHICH_IIS 1//0: MIC connected to external CODEC 1: MIC connected to internal CODEC
// #endif


//Determined based on PLAY_CODEC_ID
// #ifndef USE_OUTSIDE_CODEC_PLAY
// #define USE_OUTSIDE_CODEC_PLAY 0//Use external codec for playback
// #endif

#ifndef HOST_MIC_RECORD_CODEC_ID              
#define HOST_MIC_RECORD_CODEC_ID     1   //Main MIC recording codec id: 0: Main MIC connected to external CODEC 1: Main MIC connected to internal CODEC
#endif

#ifndef HOST_CODEC_CHA_NUM              
#define HOST_CODEC_CHA_NUM     1   //The number of channels of the main COEDC should be 2 when using dual-mic algorithm and single-MIC AEC.
#endif



#ifndef ASSIST_MIC_RECORD_CODEC_ID              
#define ASSIST_MIC_RECORD_CODEC_ID     2   //Sub-MIC recording codec id: 0: Sub-MIC connected to external CODEC 1: Sub-MIC connected to internal CODEC
#endif


#ifndef REF_RECORD_CODEC_ID              
#define REF_RECORD_CODEC_ID     0   //Reference signal recording codec id: 0: The reference signal is connected to the external CODEC 1: The reference signal is connected to the internal CODEC
#endif                              //Only used when reference and MIC use different CODECs

#if ((HOST_MIC_RECORD_CODEC_ID + ASSIST_MIC_RECORD_CODEC_ID + REF_RECORD_CODEC_ID) != 3)
#error "error\n"
#endif

#if (ASSIST_MIC_RECORD_CODEC_ID == HOST_MIC_RECORD_CODEC_ID)
#error "error\n"
#endif

#ifndef PLAY_CODEC_ID              
#define PLAY_CODEC_ID           1   //Broadcasting codec id 0: Broadcasting uses external CODEC 1: Broadcasting uses internal CODEC
#endif


#ifndef PLAY_PRE_AUDIO_CODEC_ID
#define PLAY_PRE_AUDIO_CODEC_ID      0  //The codec id of the preprocessed voice can only be played using external IIS and can only be 0.
#endif


#ifndef AUDIO_CAP_POINT_NUM_PER_FRM    
#define AUDIO_CAP_POINT_NUM_PER_FRM    (160)//(256)//The number of sampling points in each frame of sound recording. The number of sampling points in the next frame with 16K sampling rate, 160
#endif


/**********I2S interface config**********/
#ifndef USE_I2S_INTERFACE_SCK_LRCK_32
#define USE_I2S_INTERFACE_SCK_LRCK_32              0//When I2S transmits voice data to WIFI, whether the ratio of SCK to LRCK is 32, otherwise it is 64
#endif


#ifndef IF_JUST_CLOSE_HPOUT_WHILE_NO_PLAY
#define IF_JUST_CLOSE_HPOUT_WHILE_NO_PLAY    0//Only turn off HP when there is no broadcast: 0: Turn off DAC when there is no broadcast (save power, but it will interfere with ADC when Bluetooth broadcast)
#endif    


/************* Power configuration selection *************************/
#ifndef USE_INNER_LDO3
#define USE_INNER_LDO3                      1    // 1: Use internal 1.1V; 0: Use external 1.1V
#endif


/*! Online application related support switches */
#ifndef ON_LINE_SUPPORT
#define ON_LINE_SUPPORT                     0    // 0: Close support for online applications; 1: Enable support for online applications.
#endif


#if USE_EXTERNAL_CRYSTAL_OSC
#undef UART_BAUDRATE_CALIBRATE
#define UART_BAUDRATE_CALIBRATE             0               //When using an external crystal oscillator, there is no need to calibrate the baud rate.
#endif


#if (USE_LOWPOWER_DOWN_FREQUENCY)
#undef INNER_CODEC_AUDIO_IN_USE_RESAMPLE
#define INNER_CODEC_AUDIO_IN_USE_RESAMPLE   0
#endif

#ifndef USE_V7
#define USE_V7  0
#endif

#ifndef USE_V5
#define USE_V5  0
#endif

#if (USE_V7 + USE_V5 >= 2)
    #error "NO!"
#endif

#if (MULTI_INTENTS > 1)
#define NLP_CMD_CNT_DEFAULT                 39             //Number of command word outputs 
#define NLP_CMD_CNT_END                     14
#define NLP_STL_LEN                         11
#define NLP_NODES_CFD_TIMES                 31             //Node confidence level, used to determine whether there is voice input
#define NLP_POWER_ON_WAIT_TIMES             4             //The number of intervals between startup and the next word, used to eliminate startup
#define NLP_POWER_OFF_WAIT_TIMES            12            //The number of intervals between fan shutdown and the next word, used to eliminate startup
#endif
