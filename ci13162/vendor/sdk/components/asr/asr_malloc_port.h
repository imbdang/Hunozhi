/**
 * @file asr_decoder_port.h
 * @brief 
 * @version 0.1
 * @date 2019-06-19
 * 
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 * 
 */

#include "sdk_default_config.h"
#include "stdint.h"

#ifndef _ASR_DECODER_PORT_H_
#define _ASR_DECODER_PORT_H_


#ifdef __cplusplus
extern "C"
{
#endif    

extern void *decoder_port_malloc(int size);
extern void decoder_port_free(void *pp);

#ifdef __cplusplus
}
#endif

#endif
