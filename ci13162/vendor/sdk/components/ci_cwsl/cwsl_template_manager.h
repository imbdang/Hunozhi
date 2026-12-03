#ifndef __CWSL_TEMPLATE_MANAGER_H__
#define __CWSL_TEMPLATE_MANAGER_H__

#include "cwsl_manage.h"

#pragma pack(push)
#pragma pack(4)
typedef struct
{
    cwsl_word_type_t word_type;             // Whether to wake up the word
    uint8_t group_id;                       // Template group number
    uint16_t size;                          // Number of feature frames saved
    uint32_t cmd_id;                        // ASR command word ID corresponding to the template
}tpl_info_t;
#pragma pack(pop)

uint32_t cwsl_tm_init(uint32_t max_tpl_number, uint32_t max_tpl_size);

uint32_t cwsl_tm_del_by_index(uint16_t index);

int cwsl_tm_get_tpl_index(uint16_t group_id, uint32_t cmd_id);

uint32_t cwsl_tm_get_tpl_cmd_id_by_index(int index);

uint32_t cwsl_tm_del_by_cmd_id(uint16_t group, uint32_t cmd_id, cwsl_word_type_t word_type);


// Get the index numbers of all templates and return the number of templates
// index_buffer: BUFFER used to save the template index number.
// buffer_length: the maximum length of index_buffer
// group: -1
// word_type: ALL_WORD
// Return value: Number of valid templates
int cwsl_tm_get_words_index(uint8_t * index_buffer, int buffer_length, uint16_t group, cwsl_word_type_t word_type);


int cwsl_tm_get_reg_tpl_number(cwsl_word_type_t word_type);

int cwsl_tm_get_left_tpl_number();

int cwsl_tm_get_max_tpl_number();




#endif  //__CWSL_TEMPLATE_MANAGER_H__

