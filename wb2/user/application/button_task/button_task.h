#ifndef _BUTTON_TASK_H_
#define _BUTTON_TASK_H_

/* need call from main at start-up */
void button_task_init(void);

/* task entry, started by task_list_create(TASK_ID_BUTTON) */
void button_scan_task(void *param);

#endif /* _BUTTON_TASK_H_ */
