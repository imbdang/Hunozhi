/**
 * @file ci_dereverb.h
 * @brief 
 * @version V1.0.0
 * @date 2021.01.04
 * 
 * @copyright Copyright (c) 2021 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef CI_DEREVERB_H
#define CI_DEREVERB_H

/**
 * @addtogroup dereverb
 * @{
 */

/*! Down reverberation starting frequency*/  
#define START_HZ      (0)
/*! Decrease reverberation cutoff frequency*/  
#define END_HZ        (8000)                       

typedef struct
{
    //Initialization parameters
    float startHz;
    float endHz;
}dereverb_config_t;


#ifdef __cplusplus
extern "C" {
#endif
    /**
     * @brief  Get the current version number
     * 
     * @return int, version number id, for example, 10000 means 1.00.00;
     */
    int ci_dereverb_version( void );

    /**
     * @brief        Initialization module
     * 
     * @return int   Not equal to NULL: initialization successful, other: initialization exception exists 
     */
    void* ci_dereverb_create(void* module_config);
	
	/**
     * @brief        Output frequency
     *
     * @return int   None
     */
	 
    /**
     * @brief        Reverberation reduction operation
     *
     * @return int   Not equal to 0: operation failed, others: normal operation
     */
    int ci_dereverb_deal(void* handle, float** fft_in, float** fft_out);




#ifdef __cplusplus
}
#endif


#endif