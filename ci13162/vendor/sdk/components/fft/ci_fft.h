/**
 * @file ci_fft.h
 * @brief 
 * @version V1.0.0
 * @date 2019.07.09
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef CI_FFT_H
#define CI_FFT_H

#include "romlib_api.h"

/**
 * @addtogroup fft
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif


     /**
     * @brief  Get version information
     * 
     * @return int Version id, integer type, for example, returning 10000, indicating that the version number is 1.0.0;
     */
    int ci_fft_version( void );


    /**
     * @brief  FFTInitialization;<br>
     *         *_w512_s256_*: Indicates that the frame length is 512 and the frame shift is 256, *_wx_sy, similar
     *         It is not safe in a multi-tasking/threading environment. Users need to consider the mutual exclusion mechanism to ensure that
     *         The function will not be reentrant, and the FFT/IFFT function of this module can only be used after the function is initialized;<br>
     *         ci_software_fft_w256_s128_init() is currently not supported;
     *
     * @return int, please see the enumeration enum _retval for the return value.
     */
    int ci_software_fft_w512_s256_init( void );

    /**
     * @brief  FFTInitialization;<br>
     *         *_w512_s256_*: Indicates that the frame length is 512 and the frame shift is 256, *_wx_sy, similar
     *         It is not safe in a multi-tasking/threading environment. Users need to consider the mutual exclusion mechanism to ensure that
     *         The function will not be reentrant, and the FFT/IFFT function of this module can only be used after the function is initialized;<br>
     *         ci_software_fft_w256_s128_init() is currently not supported;
     *
     * @return int, please see the enumeration enum _retval for the return value.
     */
    int ci_software_fft_w400_s160_init( void );

    /**
     * @brief  FFTInitialization;<br>
     *         *_w512_s256_*: Indicates that the frame length is 512 and the frame shift is 256, *_wx_sy, similar
     *         It is not safe in a multi-tasking/threading environment. Users need to consider the mutual exclusion mechanism to ensure that
     *         The function will not be reentrant, and the FFT/IFFT function of this module can only be used after the function is initialized;<br>
     *         ci_software_fft_w256_s128_init() is currently not supported;
     *
     * @return int, please see the enumeration enum _retval for the return value.
     */
    int ci_software_fft_w256_s128_init( void );


    /**
     * @brief  FFTUninstall;<br>
     *         *_w512_s256_*: Indicates that the frame length is 512 and the frame shift is 256, *_wx_sy, similar
     *         It is not safe in multi-tasking/threading environment, users need to ensure that
     *         The function is not reentrant and is mutually exclusive with other interface functions of the module;<br>
     *         ci_software_fft_w256_s128_uninit(); is currently not supported.
     *
     * @return int, please see the enumeration enum _retval for the return value.
     */
    int ci_software_fft_w512_s256_uninit( void );

    /**
     * @brief  FFTUninstall;<br>
     *         *_w512_s256_*: Indicates that the frame length is 512 and the frame shift is 256, *_wx_sy, similar
     *         It is not safe in multi-tasking/threading environment, users need to ensure that
     *         The function is not reentrant and is mutually exclusive with other interface functions of the module;<br>
     *         ci_software_fft_w256_s128_uninit(); is currently not supported.
     *
     * @return int, please see the enumeration enum _retval for the return value.
     */
    int ci_software_fft_w400_s160_uninit( void );

    /**
     * @brief  FFTUninstall;<br>
     *         *_w512_s256_*: Indicates that the frame length is 512 and the frame shift is 256, *_wx_sy, similar
     *         It is not safe in multi-tasking/threading environment, users need to ensure that
     *         The function is not reentrant and is mutually exclusive with other interface functions of the module;<br>
     *         ci_software_fft_w256_s128_uninit(); is currently not supported.
     *
     * @return int, please see the enumeration enum _retval for the return value.
     */
    int ci_software_fft_w256_s128_uninit( void );


    /**
     * @brief  Software FFT module (note that this interface requires 2KB of stack space, and users must ensure that stack overflow does not occur)
     *         *_w512_s256_*: means the frame length is 512, the frame shift is 256, *_wx_sy, similar;<br>
     *         Currently not supported ci_software_fft_w256_s128();
     * 
     * @param audio_data  Input parameters, audio input data (PCM format, sampling point width is 16bit)<br>
     *                    For example, *_w512_s256, 512 sampling points;
     * @param window_data Input parameters, window data required by FFT, floating point type;<br>
     *                    For example, *_w512_s256, the required window data length is 512;
     * @param result      Output parameters, FFT output, complex format, 256 in total, complex0, complex1... complex255;<br>
     *                    The definition of complex numbers is typedef struct { float real; float image; } Complex;
     * @return int        Please see the enumeration enum _retval for the return value.
     */
    int ci_software_fft_w512_s256( const short *audio_data, const float *window_data, float *result );

    /**
     * @brief  Software FFT module (note that this interface requires 2KB of stack space, and users must ensure that stack overflow does not occur)
     *         *_w512_s256_*: means the frame length is 512, the frame shift is 256, *_wx_sy, similar;<br>
     *         Currently not supported ci_software_fft_w256_s128();
     * 
     * @param audio_data  Input parameters, audio input data (PCM format, sampling point width is 16bit)<br>
     *                    For example, *_w512_s256, 512 sampling points;
     * @param window_data Input parameters, window data required by FFT, floating point type;<br>
     *                    For example, *_w512_s256, the required window data length is 512;
     * @param result      Output parameters, FFT output, complex format, 256 in total, complex0, complex1... complex255;<br>
     *                    The definition of complex numbers is typedef struct { float real; float image; } Complex;
     * @return int        Please see the enumeration enum _retval for the return value.
     */
    int ci_software_fft_w400_s160( const short *audio_data, const float *window_data, float *result );  

    /**
     * @brief  Software FFT module (note that this interface requires 2KB of stack space, and users must ensure that stack overflow does not occur)
     *         *_w512_s256_*: means the frame length is 512, the frame shift is 256, *_wx_sy, similar;<br>
     *         Currently not supported ci_software_fft_w256_s128();
     * 
     * @param audio_data  Input parameters, audio input data (PCM format, sampling point width is 16bit)<br>
     *                    For example, *_w512_s256, 512 sampling points;
     * @param window_data Input parameters, window data required by FFT, floating point type;<br>
     *                    For example, *_w512_s256, the required window data length is 512;
     * @param result      Output parameters, FFT output, complex format, 256 in total, complex0, complex1... complex255;<br>
     *                    The definition of complex numbers is typedef struct { float real; float image; } Complex;
     * @return int        Please see the enumeration enum _retval for the return value.
     */  
    int ci_software_fft_w256_s128( const short *audio_data, const float *window_data, float *result );



    /**
     * @brief  SoftwareIFFT<br>
     *         *_w512_s256_*: means the frame length is 512, the frame shift is 256, *_wx_sy, similar;<br>
     *         ci_software_ifft_w256_s128(); is not supported at the moment.
     * 
     * @param fft    Input parameters, input to IFFT, plural format,<br>
     *               For example, *_w512_s256, 256 in total, complex0, complex1... complex255,
     *               The definition of complex numbers is typedef struct { float real; float image; } Complex;
     * @param result Output parameter, IFFT output, floating point format, for example, *_w512_s256, output 512 floating point numbers;
     * @return int   Please see the enumeration enum _retval for the return value.
     */
    int ci_software_ifft_w512_s256( const float *fft, float *result );

    /**
     * @brief  SoftwareIFFT<br>
     *         *_w512_s256_*: means the frame length is 512, the frame shift is 256, *_wx_sy, similar;<br>
     *         ci_software_ifft_w256_s128(); is not supported at the moment.
     * 
     * @param fft    Input parameters, input to IFFT, plural format,<br>
     *               For example, *_w512_s256, 256 in total, complex0, complex1... complex255,
     *               The definition of complex numbers is typedef struct { float real; float image; } Complex;
     * @param result Output parameter, IFFT output, floating point format, for example, *_w512_s256, output 512 floating point numbers;
     * @return int   Please see the enumeration enum _retval for the return value.
     */
    int ci_software_ifft_w400_s160( const float *fft, float *result );

    /**
     * @brief  SoftwareIFFT<br>
     *         *_w512_s256_*: means the frame length is 512, the frame shift is 256, *_wx_sy, similar;<br>
     *         ci_software_ifft_w256_s128(); is not supported at the moment.
     * 
     * @param fft    Input parameters, input to IFFT, plural format,<br>
     *               For example, *_w512_s256, 256 in total, complex0, complex1... complex255,
     *               The definition of complex numbers is typedef struct { float real; float image; } Complex;
     * @param result Output parameter, IFFT output, floating point format, for example, *_w512_s256, output 512 floating point numbers;
     * @return int   Please see the enumeration enum _retval for the return value.
     */
    int ci_software_ifft_w256_s128( const float *fft, float *result );

    int fft_dsp(float* fft_in,float *fft_out,int len);

    int ci_software_fft_w512( const short *audio_data, float *result );
    
    int ci_software_fft_init(riscv_rfft_fast_instance_f32 *S,int len);
	int ci_software_fft(riscv_rfft_fast_instance_f32 *S,float *in, float *result );
	int ci_software_ifft(riscv_rfft_fast_instance_f32 *S,float* fft, float* result);
   


#ifdef __cplusplus
}
#endif    
    
/** @} */

#endif /* CI_FFT_H */

