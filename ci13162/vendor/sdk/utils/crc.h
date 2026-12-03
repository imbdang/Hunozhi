#ifndef __CRC_H__
#define __CRC_H__

#include <stdint.h>

/**
 * @brief Calculate the 8-bit CRC check value of the given data.
 * 
 * @param pre_crc The previously calculated CRC value. If it is the first batch of data, this value is 0.
 * @param data    Unsigned char pointer, pointing to the data that needs to calculate the CRC check value.
 * @param length  The length of the data required to calculate the CRC check value.
 * @return unsigned char The calculated CRC check value.
 */
extern uint8_t crc8(uint8_t pre_crc, const uint8_t * data, uint32_t length);

/**
 * @brief Calculate the 16-bit CRC check value of the given data. The data format is CCITT standard (initial value 0x0000, low bit first, high bit last, the result is XORed with 0x0000).
 * 
 * @param pre_crc The previously calculated CRC value. If it is the first batch of data, this value is 0.
 * @param data    Unsigned char pointer, pointing to the data that needs to calculate the CRC check value.
 * @param length  The length of the data required to calculate the CRC check value.
 * @return unsigned short The calculated CRC check value.
 */
extern uint16_t crc16_ccitt(uint16_t pre_crc, const uint8_t * data, uint32_t length);

/**
 * @brief Calculate the 32-bit CRC check value of the given data.
 * 
 * @param pre_crc The previously calculated CRC value. If it is the first batch of data, this value is 0.
 * @param data    Unsigned char pointer, pointing to the data that needs to calculate the CRC check value.
 * @param length  The length of the data required to calculate the CRC check value.
 * @return unsigned long The calculated CRC check value.
 */
extern uint32_t crc32(uint32_t pre_crc, const uint8_t * data, uint32_t length);


#endif
