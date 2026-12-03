/**
  ******************************************************************************
  * @file    ci_doa.h
  * @version V1.0.0
  * @date    2019.07.09
  * @brief 
  ******************************************************************************
  **/
#ifndef CI_DOA_H
#define CI_DOA_H
#include "../ci_alg_malloc.h"
/**
 * @addtogroup doa
 * @{
 */

typedef struct
{
    //Initialization parameters
    int distance;
    int min_frebin;
    int max_frebin;
    int samplerate;
}doa_config_t;

#ifdef __cplusplus
extern "C" {
#endif


     /**
     * @brief  Get algorithm version information
     * 
     * @return int Version id, integer type, for example, returning 10000, indicating that the version number is 1.0.0;
     */
    int ci_doa_version( void );
    
    
    /**
     * @brief  Initialize the current algorithm module
     * 
     * @param distance    The distance between two microphones can only be the value in the doa_distance_e enumeration;<br>
     * @return void* If NULL is returned, it means the module creation failed, otherwise it means the creation was successful;
     */
    void* ci_doa_create( void* module_config);


    /**
    * @brief Release the current algorithm module
    * 
    * @param handle  Module handle, the parameter is the return value from ci_doa_create();
    * @return int    Returns 0 for success, otherwise for failure;
    */
    int ci_doa_free( void  *handle );


    int ci_doa_deal(void *handle,float **fft_in );


    /**
     * @brief   Reset this algorithm module to prepare for the next call to ci_doa_get();<br>
     *          We only call ci_doa_reset() once, and then call ci_doa_deal() many times,
     *          Until we can get the angle information from ci_doa_get()
     * 
     * @param handle  Module handle, the parameter is the return value from ci_doa_create(); 
     * @return int    Returning 0 indicates that the call is successful; returning other values indicates failure; 
     */
    int ci_doa_reset( void *handle );


    /**
     * @brief   Get the orientation result, which is the orientation result processed by ci_doa_deal() in consecutive multiple frames;
     *          Please use it together with ci_doa_reset();  
     * 
     * @param handle  Module handle, the parameter is the return value from ci_doa_create(); 
     * @return int    Returns -1, indicating that no angle information is output in the current frame; returns other values (0~180), indicating the angle information calculated in the current frame; 
     */
    int ci_doa_get( void *handle );


#ifdef __cplusplus
}
#endif

/** @} */

#endif /* CI_DOA_H */
