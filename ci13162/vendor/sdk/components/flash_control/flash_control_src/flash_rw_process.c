/**
 * @file flash_rw_process.c
 * @brief Used to uniformly manage software reading and writing flash to avoid conflicts with hardware reading and writing flash.
 * @version 2.0
 * @date 2018-07-10
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */
#include <stdbool.h>
#include "flash_rw_process.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "status_share.h"


// #include "asr_api.h"

#include "ci_spiflash.h"
#include "ci_dtrflash.h"
#include "ci_scu.h"

static bool before_asr_run = true;
SemaphoreHandle_t flash_ctl_xSemaphore = NULL;

/**
 * @brief Set asr to be started, and subsequent flash operations need to be notified to dnn
 * 
 */
void set_asr_run_flag(void)
{
    before_asr_run = false;
}

/**
 * @brief Set asr to stop, subsequent flash operations do not need to be notified to dnn
 * 
 */
void set_asr_stop_flag(void)
{
    before_asr_run = true;
}


/**
 * @brief Initialize flash management tasks
 * @note this init before task run,maybe other task used these resource
 * 
 */
int32_t flash_ctl_init(void)
{
    flash_ctl_xSemaphore = xSemaphoreCreateMutex();
    if(NULL == flash_ctl_xSemaphore)
    {
        ci_logerr(LOG_FLASH_DATA,"flash_ctl_xSemaphore creat fail\r\n");   
        return RETURN_ERR;
    }

    return RETURN_OK;
}

static void wait_flash_sem(void)
{
    if(pdFAIL == xSemaphoreTake(flash_ctl_xSemaphore,pdMS_TO_TICKS(3000)))
    {
        CI_ASSERT(0,"\n");
    }
}


static void give_flash_sem(void)
{
    //ciss_set(CI_SS_FLASH_HOST_STATE,CI_SS_FLASH_IDLE);
    xSemaphoreGive(flash_ctl_xSemaphore);
}


/**
 * @brief Request control flash
 * 
 * @retval RETURN_OK Request successful
 * @retval RETURN_ERR Request failed
 */
int32_t requset_flash_ctl(void)
{
    wait_flash_sem();
    return 0;
}


/**
 * @brief Uncontrol flash
 * 
 * @retval RETURN_OK Released successfully
 * @retval RETURN_ERR Release failed
 */
int32_t release_flash_ctl(void)
{
    give_flash_sem();
    return RETURN_OK;
}


uint32_t xip_read_flash(uint8_t* buf,uint32_t addr,uint32_t size)
{
    uint32_t tmp;
    uint32_t end_addr = addr + size;
    //mprintf("addr:0x%x, size = %d\n",addr, size);
    uint32_t pre_num = addr & 3;
    if(pre_num)
    {
        tmp = *(uint32_t*)(addr & 0xFFFFFFFC);
        uint32_t real_size = 4 - pre_num;
        if(size < real_size)
        {
            real_size = size;
        }
        memcpy(buf,((uint8_t*)&tmp) + pre_num, real_size);
        addr += real_size;
        buf += real_size; 
    }

    int n = (end_addr - (uint32_t)addr)/4;

    for(int i = 0; i < n; i++)
    {
        *(uint32_t*)buf = *(uint32_t*)addr;
        buf += 4;
        addr += 4;
    }

    if(end_addr & 3)
    {
        tmp = *(uint32_t*)addr;
        memcpy(buf,(uint8_t*)&tmp,end_addr & 3);
    }

    return size;
}
/**
 * @brief Request to read flash
 * 
 * @param buf Data buff
 * @param addr Data address
 * @param size Data size
 * @retval RETURN_OK Read successfully
 * @retval RETURN_ERR Read failed
 */
int32_t post_read_flash(char *buf, uint32_t addr, uint32_t size)
{
    //wait_flash_sem();
    if(addr >= FLASH_CPU_READ_BASE_ADDR)
    {
        addr -= FLASH_CPU_READ_BASE_ADDR;
    }
    
    // wait_flash_sem();
    #if 0 //C101 bug has been fixed, you can use memcpy directly
    xip_read_flash(buf,FLASH_CPU_READ_BASE_ADDR+addr,size);
    #else
    memcpy(buf,(uint8_t*)(FLASH_CPU_READ_BASE_ADDR+addr), size);
    #endif
    // give_flash_sem();

    return RETURN_OK;
}


/**
 * @brief Request to write flash
 * 
 * @param buf Data buff
 * @param addr Data address
 * @param size Data size
 * @retval RETURN_OK Read successfully
 * @retval RETURN_ERR Read failed
 */
int32_t post_write_flash(char *buf, uint32_t addr, uint32_t size)
{
	int ret = RETURN_ERR;

    wait_flash_sem();
    vTaskSuspendAll();
    flash_config_to_normal();
    ret = flash_write(QSPI0,addr,(uint32_t)buf, size);
    flash_config_to_xip();
    xTaskResumeAll();
    give_flash_sem();

    return ret;
}


/**
 * @brief Request to erase flash
 * 
 * @param addr Data address
 * @param size Data size
 * @retval RETURN_OK Erase successful
 * @retval RETURN_ERR Erase failed
 */
int32_t post_erase_flash(uint32_t addr, uint32_t size)
{
	int ret = RETURN_ERR;
    wait_flash_sem();
    vTaskSuspendAll();
    flash_config_to_normal();
    ret = flash_erase(QSPI0,addr,size);
    flash_config_to_xip();
    xTaskResumeAll();
    give_flash_sem();

    return ret;
}


_NOINLINE_ int32_t post_read_flash_unique_id(uint8_t * dst_addr) 
{
    wait_flash_sem();
    ciss_set(CI_SS_FLASH_BNPU_STATE,CI_SS_FLASH_READ_UNIQUE_ID);
    //Write operation process
    vTaskSuspendAll();
    flash_config_to_normal();
    int32_t ret = spic_read_unique_id(QSPI0,(uint8_t*)dst_addr);
    flash_config_to_xip();
    xTaskResumeAll();
    give_flash_sem();
    return ret;
}


void flash_init_to_xip(void)
{
    scu_run_in_flash();
    flash_init(QSPI0);
    spic_xipconfig(QSPI0);
    // vTaskDelay(pdMS_TO_TICKS(10));
}


void flash_config_to_normal(void)
{
    // scu_run_not_in_flash();
    // flash_init(QSPI0);
    spic_prefetch_en(QSPI0,false);
}


void flash_config_to_xip(void)
{
    scu_run_in_flash();
    // flash_init(QSPI0);
    spic_xipconfig(QSPI0);
}

