/**
 * @file ci_task_monitor.c
 * @brief  System monitoring components
 *
 * Responsible for monitoring and controlling every task added to the monitoring queue to prevent any abnormalities in the task.
 * Avoid losses caused by exceptions not being handled in a timely manner.
 *
 * @version 0.1
 * @date 2019-04-02
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#include "ci_task_monitor.h"

/*The number of monitoring tasks, the maximum is 23*/
#define MONITOR_TAST_MAX_COUNT (23)/* Range: 0 - 23 Set reasonably according to actual situation*/
/*Monitoring cycle (unit: MS)*/
#define MONITOR_PERIOD (1000)

typedef struct
{
    uint8_t state;
    uint8_t id;
    uint8_t flag;
    uint8_t priority;
    uint32_t time;
    uint32_t last_time;
    TaskHandle_t handle;
}monitor_t;

static monitor_t join_monitor_list[MONITOR_TAST_MAX_COUNT];
static uint8_t join_monitor_count = 0;
static EventGroupHandle_t eventgroup = NULL;

typedef void (*func)(void);
func iwdg_callback = NULL;

/**
 * @brief Monitoring event group creation function
 *
 * @param call_back Callback function before system exception reset
 */
void monitor_creat(void (*call_back)(void))
{
    /*Create event flag group*/
    eventgroup = xEventGroupCreate();
    if(NULL == eventgroup)
    {
        /*Event flag group creation failed*/
        ci_logdebug(LOG_SYS_MONITOR,"xEventGroupCreate Failed\n");
    }
    ci_logdebug(LOG_SYS_MONITOR,"xEventGroupCreate Success\n");
    iwdg_callback = call_back;
}

/**
 * @brief Add the task to the monitoring queue
 *
 * @param id Monitoring ID assigned to the task
 * @param time_ms The maximum time interval for each reporting of running status
 * @param handle Task handle (used to adjust task priority)
 */
void join_monitor(uint8_t* id,uint32_t time_ms, TaskHandle_t handle)
{
    if(join_monitor_count > MONITOR_TAST_MAX_COUNT)
    {
        ci_logdebug(LOG_SYS_MONITOR,"已经达到监控任务的最大个数.\n");
        CI_ASSERT(0,"已经达到监控任务的最大个数.\n");
    }
    for(int i = 0;i < join_monitor_count;i++)
    {
        if(0 == join_monitor_list[i].state)
        {
            *id = join_monitor_list[i].id;
            join_monitor_list[i].state = 1;
            join_monitor_list[i].flag = 0;
            join_monitor_list[i].time = time_ms;
            join_monitor_list[i].handle = handle;
            return;
        }
    }
    /*Give the task number added to the monitoring a certain bit corresponding to the event group.*/
    *id = join_monitor_count;
    /* Save task properties */
    join_monitor_list[join_monitor_count].state = 1;
    join_monitor_list[join_monitor_count].flag = 0;
    join_monitor_list[join_monitor_count].id = join_monitor_count;
    join_monitor_list[join_monitor_count].time = time_ms;
    join_monitor_list[join_monitor_count].handle = handle;
    /*Prepare the next number to join the monitoring task*/
    join_monitor_count++;
    ci_logdebug(LOG_SYS_MONITOR,"已经监控 %d 个任务.\n",join_monitor_count);
}

/**
 * @brief Task exits monitoring queue
 *
 * @param id Monitoring ID assigned to the task
 */
void exit_monitor(uint8_t id)
{
    join_monitor_list[id].state = 0;
}

/**
 * @brief Monitored task status reporting function
 *
 * @param id Monitoring ID of the task
 */
void task_alive(uint8_t id)
{
    xEventGroupSetBits(eventgroup, (0x1 << id));
}

/**
 * @brief Monitoring task function
 *
 * @param pvparameters Task parameters
 */
void task_monitor(void *pvparameters)
{
    /* Count all significant bits of event group */
    uint32_t bit_all;
    EventBits_t bit_rev;
    /* Turn on the IWDG clock */
    //scu_set_device_gate(HAL_IWDG_BASE,ENABLE);
    /* Open the reset configuration of IWDG */
    //Scu_Iwdg_RstSys_Config();
    /* Configure IWDG and start */
    iwdg_init_t init;
    init.irq = iwdg_irqen_enable;
    init.res = iwdg_resen_enable;
    init.count = (2 * MONITOR_PERIOD) * ((get_ipcore_clk()/0x10)/1000);/* The IWDG clock is divided by 16 from IPCORE: 164000000 / 16; configure two seconds here*/
    iwdg_init(IWDG,init);
    iwdg_open(IWDG);
    ci_logdebug(LOG_SYS_MONITOR,"IWDG init ok.\n");

    for(;;)
    {
        bit_all = (((uint32_t)0x1)<<(join_monitor_count+1)) - 1;
        /* Wait for all tasks to send event flags */
        bit_rev = xEventGroupWaitBits(eventgroup,/* event flag group handle */
                                      bit_all,/* Wait for TASK_BIT_ALL to be set */
                                      pdTRUE,/* TASK_BIT_ALL is cleared before exiting*/
                                      pdTRUE,/* Wait for TASK_BIT_ALL to be set*/
                                      pdMS_TO_TICKS(MONITOR_PERIOD));/* Wait delay time */
        xEventGroupClearBits(eventgroup,bit_all);
        /*Monitoring tasks are normal, feed the dog*/
        iwdg_feed(IWDG);
        ci_logdebug(LOG_SYS_MONITOR,"IWDG feed ok.\n");
        /* Determine whether the task of feeding the dog is normal */
        for (int i = 0; i < join_monitor_count; i++)
        {
            if(join_monitor_list[i].state)
            {
                /* Has this bit been set? */
                if((bit_rev & (0x1 << join_monitor_list[i].id)) != (0x1 << join_monitor_list[i].id))
                {
                    join_monitor_list[i].last_time += MONITOR_PERIOD;
                    if(join_monitor_list[i].last_time >= join_monitor_list[i].time)
                    {
                        ci_logdebug(LOG_SYS_MONITOR,"task flag is :%d\n",join_monitor_list[i].flag);
                        if(join_monitor_list[i].flag == 0)
                        {
                            ci_logdebug(LOG_SYS_MONITOR,"task id is :%d\n",join_monitor_list[i].id);
                            if(join_monitor_list[i].handle != NULL)
                            {
                                ci_logdebug(LOG_SYS_MONITOR,"调整任务优先级\n");
                                /*Store task priority*/
                                join_monitor_list[i].priority = uxTaskPriorityGet(join_monitor_list[i].handle);
                                if(configMAX_PRIORITIES >= (join_monitor_list[i].priority + 1))
                                {
                                    /*Temporarily modify task priority*/
                                    vTaskPrioritySet(join_monitor_list[i].handle,join_monitor_list[i].priority + 1);
                                }
                            }

                            ci_logdebug(LOG_SYS_MONITOR,"task handle is :0x%x\n",join_monitor_list[i].handle );

                            join_monitor_list[i].last_time = 0;
                            join_monitor_list[i].flag = 1;
                        }
                        else
                        {
                            ci_loginfo(LOG_SYS_MONITOR,"task id is :%d\n",join_monitor_list[i].id);
                            if(NULL != iwdg_callback)
                            {
                                iwdg_callback();
                            }
                            ci_loginfo(LOG_SYS_MONITOR,"System Rst\n");
                            /* Task died, reset the system */
                            //Scu_SoftwareRst_System();
                            UartPollingSenddone((UART_TypeDef*)CONFIG_CI_LOG_UART);
                            dpmu_software_reset_system_config();
                            while(1);
                        }
                    }
                }
                else
                {
                    ci_logdebug(LOG_SYS_MONITOR,"%d:该bit已经被设置\n",join_monitor_list[i].id);
                    join_monitor_list[i].last_time = 0;
                    if(join_monitor_list[i].flag == 1)
                    {
                        ci_logdebug(LOG_SYS_MONITOR,"task id is :%d\n",join_monitor_list[i].id);
                        if(join_monitor_list[i].handle)
                        {
                            ci_logdebug(LOG_SYS_MONITOR,"还原任务优先级\n");
                            /*Restore task priority*/
                            vTaskPrioritySet(join_monitor_list[i].handle, join_monitor_list[i].priority);
                        }
                        join_monitor_list[i].flag = 0;
                    }
                }
            }
        }
    }
}
