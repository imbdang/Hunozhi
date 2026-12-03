// Output nlp_delayd time


#ifndef WAIT_NLP_NEXT_TIME
#define WAIT_NLP_NEXT_TIME               4   //Set the waiting time between two adjacent intentions. The number of gears is 0~6. The 7 gears are adjustable. The larger the value, the slower the response. If long words miss the intention, you can increase it appropriately.
#endif

#ifndef NLP_NEXT_DELAY_TIME
#define NLP_NEXT_DELAY_TIME              3   //Set the number of adjacent output timeout response time ranges from 0 to 6. The larger the value, the slower the response.
#endif

void nlp_timer_init(void);
void set_state_nlp_end(void);
void update_nlp_next_time(int wait_time);
int get_wait_time();


void nlp_delay_init(void);
void update_nlp_delay_time(int wait_time);
void set_nlp_delay_end(void);
int get_delay_time();