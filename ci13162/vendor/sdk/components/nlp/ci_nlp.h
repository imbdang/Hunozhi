#ifndef __CI_NLP_H__
#define __CI_NLP_H__
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "asr_process_callback_decoder.h"
#include "ci_log.h"
#include "system_msg_deal.h"

#define NLP_LOG 0    //1. NLP related printing information 0 Close
#define NLP_ENABLE 1 //nlp function enabled 1 enabled 0 disabled
#define MAX_SIL_CFD -315
#define MIN_CNT_1 10
#define MIN_CNT_2 5
#define MIN_CNT_L 10
#define NLP_BUFFER_MAX 36          //The maximum length of the received recognition result text
#define NLP_SAVE_STR_MAX_NUM 10     //Number of strings saved
#define NLP_TOURN_OFF_FUNC_INDEX 3 //Shutdown function index
#define NLP_TEMP_BUF_MAX_LEN 100   //NLP temporary data processing length

typedef enum
{
    NLP_STATE_OK,
    NLP_ERR_COMMON,
    NLP_ERR_PARAM_INIT,
} NlpStatus_t;

typedef struct{
    char* intent[4];  
    int scores[4];
    uint8_t flag; 
    uint8_t intent_count; 
}nlp_data_t;

typedef struct
{
    sys_msg_type_t msg_type;
    uint32_t flag;
}nlp_msg_t;

typedef struct
{
    uint8_t nlpPrintEnable;                  //nlp intermediate print result switch
    uint8_t nlpAsrOutMaxNum;                 //asr output maximum number
    uint16_t nlpAsrCmdMaxLen;                //asr maximum length of each word
    char **pNlpAsrOutAllCmds;                //Save all words output by ASR
    char **pNlpAsrAviableCmds;               //asr outputs valid words in the median value
    char *pNlpCmdAviableIndex;               //valid index
    uint8_t *pNlpCmdOut;                     //The number of times each command word is output
    int *pNlpCmdCfd;                         //Score each command word
    int *pNlpCmdWordsStartFrames;            //Decoding start frame for each word
    int *pNlpCmdWordsFramesLen;              //Decoding frame length for each word

    uint32_t pNlpCwslSemanticId;             //Self-learning entry unified semantic ID
    uint8_t *pNlpCmdNodeConfidenceNum;       //The number of confidence points for each word node
    uint16_t pNlpAviableCmdConnectStrMaxLen; //Maximum length of valid word splicing
    char *pNlpAviableCmdConnectStr;
    uint16_t pNlpSplitCmdMaxLen; //Maximum length of each word after splitting
    char **pNlpCmdSplitStr;      //The effective word string after segmentation after the conjunction word

    char **pNlpSpecialCmdParam1;
    uint8_t pNlpSpecialCmdParam1Len;

    char **pNlpSpecialCmdParam4;
    uint8_t pNlpSpecialCmdParam4Len;

    char **pNlpSpecialCmdParam5;
    uint8_t pNlpSpecialCmdParam5Len;

    char **pNlpSpecialCmdParam5_val;

    char **pNlpSpecialCmdParam6;
    uint8_t pNlpSpecialCmdParam6Len;

    void (*nlp_result_out_func)(nlp_data_t , short , int []);
    void (*nlp_intents_sort_func)(nlp_data_t *);
    
} NlpParamTypedef;

int getResult();
int set_intent_output(char *cmd_detail, short flag, int score);

int asr_result_callback_nlp(char *cmd, int cfd, int decoded_frames, short sli_cfd, short path_node_cfd, short start_frame, short frame_len);
int nlp_callback();
int asr_count_words_to_nlp(char *cmd, int cfd, int decoded_frames, short sli_cfd, short path_node_cfd, short start_frame, short frame_len);
void clean_nlp_keywords();
void nlp_param_set(NlpParamTypedef *pNlpParam);
void ci_sprintf(char *dst, const char *str1, const char *str2, int dst_len);
int nlp_msg_deal(sys_msg_t *msg);

#endif //__CI_NLP_H__


