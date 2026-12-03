/**
 * @file ci13lc_core_misc.c
 * @brief Other kernel-related drivers
 * @version 1.0
 * @date 2019-11-21
 * 
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 * 
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ci_core_misc.h"
#include "ci_core_timer.h"

#include "ci_core_eclic.h"

/**
 * @brief Get the number of instructions executed by the kernel
 * @note The mcountinhibit counting function needs to be enabled. This function is generally used for debugging.
 * 
 * @return uint64_t Number of instructions executed
 */
uint64_t get_instret_value(void)
{
    while (1)
    {
        uint32_t hi = read_csr(0xb82);
        uint32_t lo = read_csr(0xb02);
        if (hi == read_csr(0xb82))
        {
            return ((uint64_t)hi << 32) | lo;
        }
    }
}


/**
 * @brief Get the number of kernel execution clock cycles
 * @note The mcycle counting function needs to be enabled. This function is generally used for debugging.
 * 
 * @return uint64_t Number of execution clock cycles
 */
uint64_t get_cycle_value(void)
{
    while (1)
    {
        uint32_t hi = read_csr(0xb80);
        uint32_t lo = read_csr(0xb00);
        if (hi == read_csr(0xb80))
        {
            return ((uint64_t)hi << 32) | lo;
        }
    }
}


/**
 * @brief Check if currently in interrupt/exception state
 * 
 * @retval 0 Not in interrupt/exception state
 * @retval 1 In interrupt/exception state
 */
int32_t check_curr_trap(void)
{
	uint32_t csr_msubm = read_csr(0x7c4);//msubm
	if(csr_msubm & (0x3 << 6))
	{
		return 1;
	}
	else
	{
		return 0;
	}
}
