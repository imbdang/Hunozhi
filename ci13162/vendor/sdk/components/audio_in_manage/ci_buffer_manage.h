
#ifndef __CI_BUFFER_MANAGE_H
#define __CI_BUFFER_MANAGE_H

#include <stdint.h>


#define CHECK_BUFFER_SIZE   (0)


#ifdef __cplusplus
extern "C" {
#endif


typedef enum
{
    CI_PCM_BUFFER_ID = 0x66,
    CI_FE_BUFFER_ID = 0x77,
    CI_NN_OUT_BUFFER_ID = 0x88,
}ci_buffer_manage_id_t;


typedef struct 
{
    uint32_t buffer_start_addr;         //starting address of buffer
    uint32_t buffer_end_addr;
    int32_t buffer_size;                //buffer size
    int32_t valid_buffer_size;          //The current effective size of the buffer will always be accumulated (up to the size of the buffer) and will only be cleared when the buffer is reset.
    volatile int32_t w_r_diff_size;     //The difference between writing and reading data
    uint32_t write_ptr;                 //buffer write pointer
    uint32_t read_ptr;                  //buffer read pointer
    uint16_t write_frm_size;            //Frame size of writing buffer
    uint16_t read_frm_size;             //Read buffer frame size
    uint16_t ask_write_frm_num;         //Number of frames requested to be written
    uint16_t ask_read_frm_num;          //Number of frames requested to be read out
    ci_buffer_manage_id_t buffer_id;
    bool is_inited;                     //Has this buffer been initialized?
    bool is_writing;
    bool is_reading;
}buffer_manage_t;



typedef struct 
{
    uint32_t buffer_start_addr;         //starting address of buffer
    uint16_t write_frm_num;             //What is the number of frames to write to the buffer?
    uint16_t write_frm_size;            //Frame size of writing buffer
    uint16_t read_frm_size;             //Read buffer frame size
    ci_buffer_manage_id_t buffer_id;
}buffer_manage_init_t;


uint32_t ci_buffer_init(buffer_manage_t* buffer_info_p,buffer_manage_init_t* init_p);

uint32_t ci_buffer_get_write_ptr(buffer_manage_t* buffer_info_p,uint32_t src_addr,
                                uint16_t frm_num,bool is_cpy_to_buffer);
void ci_buffer_write_done(buffer_manage_t* buffer_info_p,bool is_judge_buffer_overflow);

uint32_t ci_buffer_get_read_ptr(buffer_manage_t* buffer_info_p,uint16_t frm_num,
                                bool is_cpy_to_buffer,uint32_t dst_addr);
void ci_buffer_read_done(buffer_manage_t* buffer_info_p);

void ci_buffer_read_ptr_back(buffer_manage_t* buffer_info_p,uint16_t frn_num);

void ci_buffer_state_reset(buffer_manage_t* buffer_info_p);

#ifdef __cplusplus
}
#endif

#endif
