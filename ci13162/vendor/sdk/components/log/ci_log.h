/**
 * @file ci_log.h
 * @brief sdklogOutput component
 * This file is used to define the sdk log printing component and log printing level. Refer to Andriod Logcat which provides multiple printing functions.
 * Developers can define module names themselves and unify module printing level macros
 * 
 * @version 1.0
 * @date 2019-01-09
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef _CI_LOG_H_
#define _CI_LOG_H_

#include "ci_log_config.h"
#include "ci_assert.h"

#ifdef __cplusplus
 extern "C" {
#endif

/* 
 * This module uses a large number of ## overloads, which is considered a warning in MISR rule 19.12 because this overload is used multiple times in the standard
 * In standard c, the macro expansion order is UB behavior. The current test results in expansion processing in IAR8.3 and GCC8.2.X are correct, using c-stat
 * or pclint please note.
 */


extern int _printf(char* format,...);
extern void uart_log_int_handler(void);
extern void uart_log_int_mode_init(void);

#if USE_STD_PRINTF
#define LOG_DEBUG(fmt,...) printf(fmt,##__VA_ARGS__)
#else
#define LOG_DEBUG(fmt,...) _printf(fmt,##__VA_ARGS__)
#endif

#if CONFIG_CI_LOG_EN
/*need open SecureCRT ansi color*/
#define CI_LOG(debug, comlevel, message, args...)                                          \
    do {                                                                                   \
        if((debug)<=(comlevel)) {                                                          \
            if((debug) & (CI_LOG_ASSERT))LOG_DEBUG("\033[35m"message"\033[0m", ## args);   \
            if((debug) & (CI_LOG_ERROR))LOG_DEBUG("\033[31m"message"\033[0m", ## args);    \
            if((debug) & (CI_LOG_WARN))LOG_DEBUG("\033[33m"message"\033[0m", ## args);     \
            if((debug) & (CI_LOG_INFO))LOG_DEBUG(message, ## args);                        \
            if((debug) & (CI_LOG_DEBUG))LOG_DEBUG("\033[36m"message"\033[0m", ## args);    \
            if((debug) & (CI_LOG_VERBOSE))LOG_DEBUG("\033[32m"message"\033[0m", ## args);  \
        }                                                                                  \
    } while(0)
#else
#define CI_LOG(debug, message, args...)   do{}while(0)           
#endif


#if CONFIG_SMT_PRINTF_EN
    #if USE_STD_PRINTF
    #define _mprintf(fmt,...) printf(fmt,##__VA_ARGS__)
    #else
	#define _mprintf(fmt,...) _printf(fmt,##__VA_ARGS__)
    #endif
#else
	#define _mprintf(fmt,...) do{}while(0)
#endif

/*--------------------------------------------------------------*/
/* Additional user defined functions                            */
/*--------------------------------------------------------------*/
/**
 * @ingroup log
 * @{
 */
/** @brief Log printing--details */
#define ci_logverbose(comlevel, message, args...) CI_LOG(CI_LOG_VERBOSE, comlevel, message, ## args)
/** @brief Log printing--debugging */
#define ci_logdebug(comlevel, message, args...)   CI_LOG(CI_LOG_DEBUG, comlevel, message, ## args)
/** @brief Log printing--information */
#define ci_loginfo(comlevel, message, args...)    CI_LOG(CI_LOG_INFO, comlevel, message, ## args)
/** @brief Log printing--warning */
#define ci_logwarn(comlevel, message, args...)    CI_LOG(CI_LOG_WARN, comlevel, message, ## args)
/** @brief Log printing--error */
#define ci_logerr(comlevel, message, args...)     CI_LOG(CI_LOG_ERROR, comlevel, message, ## args)
/** @brief Log printing--assertion */
#define ci_logassert(comlevel, message, args...)  CI_LOG(CI_LOG_ASSERT, comlevel, message, ## args)
/** @} */       

#define mprintf(fmt, args...)                     _mprintf(fmt, ## args)

// Log module initialization
void ci_log_init(void);

#ifdef __cplusplus
}
#endif

#endif
