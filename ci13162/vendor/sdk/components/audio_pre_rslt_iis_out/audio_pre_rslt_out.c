#include "codec_manager.h"
#include "audio_pre_rslt_out.h"
#include <string.h>
#include "ci_system.h"
#include "ci_codec.h"
#include "ci_dpmu.h"
#include "ci_gpio.h"
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "sdk_default_config.h"
#include "ci_uart.h"
#include "board.h"
#include "ci_dma.h"
#include "debug_time_consuming.h"
#include "ci_log.h"

#define BUFFER_NUM (4)

#ifndef UART_NUM_SEND_AUDIO_NUM
#define UART_NUM_SEND_AUDIO_NUM (UART1)//Which UART port is used to send voice data?
#endif

#ifndef USE_UART_SEND_PRE_RSLT_AUDIO
#define USE_UART_SEND_PRE_RSLT_AUDIO 0  //Whether to use UART to send voice data
#endif

typedef struct
{
    audio_pre_rslt_out_init_t init_str;
    //How many times have data been written?
    uint32_t write_data_cnt;
    //How many times data has been sent, the frequency of writing data is fixed, we cannot change it, we can only change the frequency of sending data,
    //If it is sent too fast, the previous buf will be sent again in mute mode.
    //If the sending is too slow, a buf will be thrown away and not sent.
    uint32_t send_data_cnt;
    
    int32_t write_send_sub_slave;//In slave mode, the difference between write and send
    //Whether to use hardware tx merge function
    bool hardware_tx_merge;
}audio_pre_init_tmp_t;

#if USE_UART_SEND_PRE_RSLT_AUDIO

typedef struct 
{
    uint32_t addr;
    uint32_t size;
}uart_voice_msg_t;

QueueHandle_t uart_voice_msg_queue = NULL;    /*Serial port audio collection is sent via queue*/
static uint8_t uart_send_flag = 0;            /*1 means data is being sent*/

//DMA interrupt service function
void UART_VOICE_DMA_IRQHandler(void)
{
    dma_without_os_int();
}

//Configure UART DMA mode send address and size
static void uart_audio_dma_config(uint32_t addr,uint32_t size)
{
    DMAC_Peripherals uart_dma_peripherals_num = DMAC_Peripherals_UART0_TX;
    uint32_t uart_fifo_addr = UART0FIFO_BASE;
    if(((uint32_t)UART_NUM_SEND_AUDIO_NUM == (uint32_t)UART1))
    {
        uart_dma_peripherals_num = DMAC_Peripherals_UART1_TX;
        uart_fifo_addr = UART1FIFO_BASE;
    }
    else if(((uint32_t)UART_NUM_SEND_AUDIO_NUM == (uint32_t)UART2))
    {
        uart_fifo_addr = UART2FIFO_BASE;
        uart_dma_peripherals_num = DMAC_Peripherals_UART2_TX;
    }
    DMAC_M2P_P2M_advance_config(DMACChannel0,uart_dma_peripherals_num,M2P_DMA,addr,uart_fifo_addr,size,
                                TRANSFERWIDTH_8b,BURSTSIZE1,DMAC_AHBMaster1);
}

//DMA interrupt callback function, configured to send when there is a message in the queue
void uart_voice_dma_callback()
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    uart_voice_msg_t recv_msg = {0};

    BaseType_t xResult = xQueueReceiveFromISR(uart_voice_msg_queue, &recv_msg, xHigherPriorityTaskWoken);
    if (pdTRUE == xResult)
    {
        uart_audio_dma_config(recv_msg.addr,recv_msg.size);
    }
    else
    {
        uart_send_flag = 0;
    }

    portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
}

//Serial port sound collection initialization
void uart_send_voice_init(void)
{
    __eclic_irq_set_vector(DMA_IRQn, (int32_t)UART_VOICE_DMA_IRQHandler);
    set_dma_int_callback(DMACChannel0, uart_voice_dma_callback);
    eclic_irq_enable(DMA_IRQn);

    UARTDMAConfig((UART_TypeDef *)UART_NUM_SEND_AUDIO_NUM, UART_BaudRate921600);
#if !UART1_PIN_EN
    /* This board leaves UART1 to its user (UART1_PIN_EN 0), so pad_config_for_uart()
     * muxed nothing: route the TX pin here. RX stays free. */
    if ((uint32_t)UART_NUM_SEND_AUDIO_NUM == (uint32_t)UART1)
    {
        dpmu_set_io_reuse(UART1_TX_PIN, UART1_TX_PIN_REUSE);
        dpmu_set_io_open_drain(UART1_TX_PIN, UART1_OPEN_DRAIN_EN);
        dpmu_set_io_pull(UART1_TX_PIN, UART1_TX_PULL);
    }
#endif
    
    uart_voice_msg_queue = xQueueCreate(5, sizeof(uart_voice_msg_t));
    if (!uart_voice_msg_queue)
    {
        mprintf("not enough memory\n");
    }
}

_XIF_ static void audio_pre_rslt_write_data_from_uart(uint32_t addr,uint32_t size)
{
    uart_voice_msg_t send_msg = {0};
    send_msg.addr = addr;
    send_msg.size = size;
    if (errQUEUE_FULL == xQueueSend(uart_voice_msg_queue, &send_msg, 0))
    {
        mprintf("uart voice queue full\n");
    }

    //When the interrupt service queue is not processed, it is actively processed here.
    if(0 == uart_send_flag)
    {
        uart_voice_msg_t recv_msg = {0};
        BaseType_t xResult = xQueueReceive(uart_voice_msg_queue, &recv_msg, 0);
        if (pdTRUE == xResult)
        {
            uart_audio_dma_config(recv_msg.addr,recv_msg.size);
        }
        uart_send_flag = 1;
    }
}

#endif

static audio_pre_init_tmp_t sg_init_tmp_str;

#if USE_UART_SEND_PRE_RSLT_AUDIO && APP_MIC_STREAM_LOG
#include "m_uart.h"
/*
 * APP_MIC_STREAM_LOG: the second channel becomes a data channel that carries
 * the debug log next to the audio, so both share PA2 and line up in time.
 * Per 10 ms frame (160 samples):
 *   [0] STREAM_MAGIC; its low byte is 0x00, which log text never contains
 *   [1] sequence (7 bit) << 8 | flags
 *   [2] number of log bytes in this frame (0..314)
 *   [3..] the bytes, two per sample, low byte first, zero padded
 * The library marks VAD start / end by filling right[] with +/-30000
 * (set_pcm_vad_mark_flag); they become flags here. Decoded by
 * vendor/tools/mic_capture.py.
 */
#define STREAM_MAGIC            ((int16_t)0xA500)
#define STREAM_HEAD             3
#define STREAM_VAD_MARK         30000
#define STREAM_FLAG_VAD_START   0x01U
#define STREAM_FLAG_VAD_END     0x02U
#define STREAM_FLAG_LOG_LOST    0x04U

static uint8_t s_stream_text[2 * (AUDIO_CAP_POINT_NUM_PER_FRM - STREAM_HEAD)];

_XIF_ static void audio_stream_pack(int16_t *pcm, const int16_t *left, const int16_t *right, int num)
{
    static uint8_t seq = 0U;
    uint16_t room = (uint16_t)(2 * (num - STREAM_HEAD));
    uint16_t flags = 0U;
    uint16_t len;
    bool lost = false;
    int i;

    if (room > sizeof(s_stream_text))
    {
        room = sizeof(s_stream_text);
    }
    if ((right[0] == STREAM_VAD_MARK) && (right[num - 1] == STREAM_VAD_MARK))
    {
        flags |= STREAM_FLAG_VAD_START;
    }
    else if ((right[0] == -STREAM_VAD_MARK) && (right[num - 1] == -STREAM_VAD_MARK))
    {
        flags |= STREAM_FLAG_VAD_END;
    }
    len = m_uart_log_take(s_stream_text, room, &lost);
    if (lost)
    {
        flags |= STREAM_FLAG_LOG_LOST;
    }
    for (i = 0; i < num; i++)
    {
        pcm[2 * i] = left[i];
    }
    pcm[1] = STREAM_MAGIC;
    pcm[3] = (int16_t)(((uint16_t)seq << 8) | flags);
    pcm[5] = (int16_t)len;
    for (i = 0; i < num - STREAM_HEAD; i++)
    {
        uint16_t lo = ((uint16_t)(2 * i) < len) ? s_stream_text[2 * i] : 0U;
        uint16_t hi = ((uint16_t)(2 * i + 1) < len) ? s_stream_text[2 * i + 1] : 0U;

        pcm[2 * (i + STREAM_HEAD) + 1] = (int16_t)(lo | (hi << 8));
    }
    seq = (uint8_t)((seq + 1U) & 0x7FU);
}
#endif


#define PI (3.1416926f)
_XIF_ void sine_wave_generate(int16_t* sine_wave, uint32_t sample_rate,uint32_t wave_fre,uint32_t point_num)
{
    int16_t num_of_one_period = sample_rate/wave_fre;//Number of sampling points per cycle
    for(int i=0;i<point_num;i++)
    {
        sine_wave[i] = (int16_t)(32767.0f * sinf( (2*PI*i) / num_of_one_period ));
    }
}


uint32_t tmp_voice_addr = 0;


_XIF_ void audio_pre_rslt_out_play_card_init(void)
{
    uint16_t block_size = AUDIO_CAP_POINT_NUM_PER_FRM * 2 * sizeof(int16_t);
    
    sg_init_tmp_str.init_str.block_size = block_size;
    sg_init_tmp_str.write_data_cnt = 0;
    sg_init_tmp_str.send_data_cnt = 0;

    #if USE_IIS1_OUT_PRE_RSLT_AUDIO
        #if USE_UART_SEND_PRE_RSLT_AUDIO
        uart_send_voice_init();
        tmp_voice_addr = pvPortMalloc(block_size);
        CI_ASSERT(tmp_voice_addr,"\n");
        #else
        audio_pre_rslt_out_codec_init();
        #endif
    #endif
}


/**
 * @brief Write data to the sender
 * 
 * @param rslt Starting pointer for processing results
 * @param origin Starting pointer of raw data
 *  This function is not available for interrupts
 */
_XIF_ void audio_pre_rslt_write_data(const int16_t* left,const int16_t* right)
{
    
    uint32_t block_size = sg_init_tmp_str.init_str.block_size;

    
    #if USE_IIS1_OUT_PRE_RSLT_AUDIO
        #if USE_UART_SEND_PRE_RSLT_AUDIO
        int16_t* pcm_data_p = (int16_t*)tmp_voice_addr;

        int num = block_size/sizeof(int16_t)/2;

        #if APP_MIC_STREAM_LOG
        audio_stream_pack(pcm_data_p, left, right, num);
        #else
        for(int i=0;i<num;i++)
        {
            pcm_data_p[2*i] = left[i];
            pcm_data_p[2*i + 1] = right[i];
        }
        #endif
        audio_pre_rslt_write_data_from_uart((uint32_t)tmp_voice_addr,block_size);
        #else
        uint32_t write_pcm_addr = 0;
        cm_get_pcm_buffer(PLAY_PRE_AUDIO_CODEC_ID,&write_pcm_addr,0);    //TODO HSL
        int16_t* pcm_data_p = (int16_t*)write_pcm_addr;
        if(0 == write_pcm_addr)
        {
            return;
        }

        int num = block_size/sizeof(int16_t)/2;

        for(int i=0;i<num;i++)
        {
            pcm_data_p[2*i] = left[i];
            pcm_data_p[2*i + 1] = right[i];
        }
        
        cm_write_codec(PLAY_PRE_AUDIO_CODEC_ID, (void*)write_pcm_addr,0);

        if(0 == sg_init_tmp_str.send_data_cnt)
        {
            cm_start_codec(PLAY_PRE_AUDIO_CODEC_ID, CODEC_OUTPUT);
        }
        #endif
    #endif

    sg_init_tmp_str.send_data_cnt++;

    sg_init_tmp_str.write_data_cnt++;
}


/**
 * @brief Voice preprocessing output stops
 * 
 */
_XIF_ void audio_pre_rslt_stop(void)
{
    #if USE_IIS1_OUT_PRE_RSLT_AUDIO
        #if USE_UART_SEND_PRE_RSLT_AUDIO
        #else
        cm_stop_codec(PLAY_PRE_AUDIO_CODEC_ID, CODEC_OUTPUT);
        #endif
    #endif
}


/**
 * @brief Voice preprocessing output starts
 * 
 */
_XIF_ void audio_pre_rslt_start(void)
{
    #if USE_IIS1_OUT_PRE_RSLT_AUDIO
        #if USE_UART_SEND_PRE_RSLT_AUDIO
        #else
        cm_start_codec(PLAY_PRE_AUDIO_CODEC_ID, CODEC_OUTPUT);
        #endif
    #endif
}

/********** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/
