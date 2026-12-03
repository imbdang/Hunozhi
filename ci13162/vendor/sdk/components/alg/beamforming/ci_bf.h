
#ifndef CI_BF_H
#define CI_BF_H

#define unit32_t     unsigned int

typedef struct
{
    //Initialization parameters
    int distance;               //Set microphone spacing
    int angle;                 //Set the angle of directional speech enhancement
    int freq;                 //Set the lowest frequency point when selecting channels
    int frame_wkup;          //Set the wake word speech segment frame length according to the wake word length
    int frame_rt;           //Set response time short frame length based on wake word recognition response time
    int wkup_result_thr;   //Set minimum wake word score
}bf_config_t;

#ifdef __cplusplus
extern "C" {
#endif
  
    /**
     * @brief  Get algorithm version information
     * @return int Version id, integer type, for example, returning 10000, indicating that the version number is 1.0.0;
     */
    int ci_bf_version( void );

    /**
     * @brief  Initialize the current algorithm module
     * @return void* If NULL is returned, it means the module creation failed, otherwise it means the creation was successful;
     */
    void* ci_bf_create(void* module_config);
	
    /**
     * @brief  bfalgorithm processing function
     * @param handle Module handle, the parameter is the return value from ci_bf_create(), leftbuff and rightbuff are the data of the left and right channels of the double wheat after processing by stft respectively; 
     * @return int   Returns 0 for success, otherwise for failure;
     */
    int ci_bf_deal( void *handle,float *leftbuff,float *rightbuff, float **fftout_data);

    /**
     * @brief  Get the output status after bf algorithm processing;
     * @return int, 0 represents the original audio data, 1 represents the bf processed data;
     */
    int get_bf_process_state(void);
  

   
  

#ifdef __cplusplus
}
#endif    

#endif