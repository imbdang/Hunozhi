
#ifndef __CWSL_MANAGE_H__
#define __CWSL_MANAGE_H__


#include "stdio.h"
#include "string.h"

#include "ci13lc_system.h"

// #define CWSL_MAX_TPL_NUM 32 //Maximum number of templates


// Command part of speech enumeration type definition
typedef enum{
    CMD_WORD = 0,                       // command word
    WAKEUP_WORD,                        // wake word
    ALL_WORD,                           // all words learned
}cwsl_word_type_t;

// Learning result enumeration definition
typedef enum
{
    CWSL_RECORD_SUCCESSED,              // Study successfully
    CWSL_RECORD_FAILED,                 // learning failure
    CWSL_REG_FINISHED,                  // Study completed
    CWSL_REG_ABORT,                     // Exit learning
    CWSL_NOT_ENOUGH_FRAME,              // Not enough frames    
    CWSL_REG_INVALID_DATA,              // Invalid data
    CWSL_RECORD_FAILED_BY_DEFAULTCMD,     // Learning failed, conflicting with default instructions
}cwsl_reg_result_t;

// cwsl_manage module current status enumeration definition
typedef enum
{
    CWSL_STA_IDLE,          // idle state
    CWSL_STA_RECOGNIZATION, // Identification status
    CWSL_STA_REG_TEMPLATE,  // learning status
    CWSL_STA_DEL_TEMPLATE,  // delete status
} cwsl_manage_status_t;


typedef enum
{
    CWSL_REG_1_TIMES = 1, // Learn to say it again
    CWSL_REG_2_TIMES,     // Learn to say it twice
    CWSL_REG_3_TIMES,     // Learn to say it three times
} cwsl_manage_reg_time_t;

typedef struct{
    //uint8_t reg_distance; // Learning distance threshold. During learning, if the distance between the two recorded templates is less than this value, the learning is considered successful.              
    //uint8_t rec_distance; // Recognition distance threshold. During recognition, if the distance between the recorded audio feature data and any learned template is less than this value, the recognition is considered successful.
    //uint8_t head_match_distance; // Maximum distance of matching head, default value is (rec_max_distance + 25)
    uint8_t tpl_min_word_length;        // The minimum number of words for the self-learning template, the default is 2 words, and the minimum number of words for the template can be set to 2~5 words.
    uint8_t wait_time;                  // Waiting time, in milliseconds, default value is 200.
    uint8_t sg_reg_times;               // When learning, each word needs to be said several times. The default is 1 time. It can be set to 1, 2, 3.
    uint8_t wakeup_threshold;           // The threshold of the learned wake-up word. The smaller the value, the more sensitive it is. The default value is 35;
    uint8_t cmdword_threshold;           // The threshold of the learned command words. The smaller the value, the more sensitive it is. The default value is 35;
    uint8_t reg_2times_flow_v2;          // When learning, say the logic twice and the second version of the process. Compare the follow-up with the first time. If it is consistent, the learning is successful. If it is inconsistent, it can be said up to 3 times.
    uint8_t reg_vad_level; //When learning, select the sensitivity of vad, 0 low sensitivity, to reduce noise interference on learning, the voice needs to be louder; 1 high sensitivity, the voice can be quieter
}cwsl_init_parameter_t;

void cwsl_set_vad_alc_config(int cmd);

void cwsl_init();

int cwsl_recognize_start(cwsl_word_type_t word_type);

int cwsl_recognize_stop();

int cwsl_reg_word(uint32_t cmd_id, uint16_t group_id, cwsl_word_type_t word_type);

int cwsl_exit_reg_word();

void cwsl_set_reg_restart_flag(void);

int cwsl_reg_restart();

int cwsl_reg_record_start();

int cwsl_reg_record_stop();

int cwsl_reg_check_other_asrcmd(uint32_t cmd_id,int valid);

// cwsl_manage module reset, called when the system exits the wake-up state
int cwsl_manage_reset();

// Get the upper limit of cwsl template size (BYTE)
int cwsl_get_max_tpl_size();

// Get the current status of cwsl_manage module
cwsl_manage_status_t cwsl_get_status(void);
// Remove wake word
// cmd_id: Specify the command word ID, -1 is a wildcard (delete all templates that meet other conditions)
// group_id: Specify the group number, -1 is a wildcard (delete all templates that meet other conditions)
// word_type: specifies whether to wake up the word, -1 is a wildcard (delete all templates that meet other conditions)
int cwsl_delete_word(uint32_t cmd_id, uint16_t group_id, cwsl_word_type_t word_type);

//In the learning state, send a message to delete the specified template.
int cwsl_delete_word_when_reg(uint32_t cmd_id, uint16_t group_id, cwsl_word_type_t word_type);

// Set the distance threshold for learning and recognition
// reg_max_distance: Learning distance threshold. During learning, if the distance between any two templates among the three recorded templates is less than this value, the learning is considered successful.
// rec_max_distance: Recognition distance threshold. During recognition, if the distance between the recorded audio feature data and any learned template is less than this value, the recognition is considered successful.
void cwsl_set_distance_threshold(uint8_t reg_max_distance, uint8_t rec_max_distance);

//Set learning command words to modify id information
void cwsl_set_wordinfo(uint32_t cmd_id,uint16_t group_id,cwsl_word_type_t wordtype);

///////////////The application layer does not use the following interfaces///////////////////////////////////
int send_nn_start_msg_to_cwsl();

int send_nn_out_msg_to_cwsl(short * data, short data_length);

int send_nn_end_msg_to_cwsl(int *data, int data_length);





#endif //__CWSL_MANAGE_H__

