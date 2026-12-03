#include "FreeRTOS.h"
#include "task.h"
#include "sdk_default_config.h"

#include "app_config.h"
#include "hardware.h"
#include "m_asr.h"
#include "task_list.h"

static void app_init_task(void *p_arg)
{
    (void)p_arg;
    m_asr_init();

    (void)task_list_start();

    vTaskDelete(NULL);
}

int main(void)
{
    hw_init();            
    hw_platform_init(); 

    xTaskCreate(app_init_task, "init task", 342, NULL, 4, NULL);
    vTaskStartScheduler();
    
    while (1) { }
}
