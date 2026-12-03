/**
 * @file i2c_protocol_module.h
 * @brief CI13LCChip IIC communication protocol module header file
 * @version 0.1
 * @date 2019-11-9
 * 
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef _I2C_PROTOCOL_MODULE_
#define _I2C_PROTOCOL_MODULE_

#ifdef __cplusplus
extern "C"
{
#endif

/*-----------------------------------------------------------------------------
                            include
-----------------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "command_info.h"
#include "ci_iic.h"
#include "system_msg_deal.h"

/*-----------------------------------------------------------------------------
                            define
-----------------------------------------------------------------------------*/ 
#define  IIC_PROTOCOL_CMD_ID       1             /* 1: The IIC protocol of command word ID is enabled by default. */
#define  IIC_PROTOCOL_SEC_ID       0             /* 0: The IIC protocol of semantic ID is turned off by default. */

#define  IIC_PROTOCOL_DEBUG        0             /* Printing is turned off by default */

#define  IIC_WAKEUP_WORD_CMDID     0x01          /* Wake word command word ID: 1 byte*/
#define  IIC_WAKEUP_WORD_SECID     0x01e05501    /* Wake word semantic ID: 4 bytes*/

#if IIC_PROTOCOL_CMD_ID
#define  IIC_SEND_CMDID_LEN        3       /* The number of command word id data sent from slave to master*/
#define  I2C_RECV_STATUS_CMDID     0x02    /* Receive command word ID*/
#define  IIC_RECV_CMDID_LEN        4       /* The command word id sent by the master to the slave reports the number of data*/
#endif

#if IIC_PROTOCOL_SEC_ID
#define  IIC_SEND_SECID_LEN        6       /* The number of semantic ID data sent from slave to master*/
#define  I2C_RECV_STATUS_SECID     0x03    /* Receive semantic ID*/
#define  IIC_RECV_SECID_LEN        7       /* The number of semantic id broadcast data sent by the master to the slave*/
#endif

#define  I2C_RECV_STATUS_REG       0x01    /* Receive register address*/
#define  I2C_RECV_STATUS_CHECK_SUM 0x04    /* Receive checksum*/
#define  I2C_RECV_STATUS_END       0x05    /* Receive data tail*/

/*-----------------------------------------------------------------------------
                            extern
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
                        struct / enum / union
-----------------------------------------------------------------------------*/
#if IIC_PROTOCOL_CMD_ID 
typedef enum 
{
    I2C_REG_CMDID      = 0x02,     /* Request the register address of the command word ID */
    I2C_REG_PLAY_CMDID = 0x03,     /* Use the command word ID to play the register address of Audio */
}i2c_cmdid_reg_t;

/* command word id message */
#pragma pack(1)
typedef struct
{
    uint8_t reg;                   /*Register address*/
    uint8_t cmd_id;                /*Command word ID: 8 bits*/
    uint8_t check_sum;             /*Checksum: reg accumulates cmd_id*/
    uint8_t end;                   /*Data tail: 0x5a*/
}i2c_cmdid_msg_t;
#pragma pack()
#endif /*#if IIC_PROTOCOL_CMD_ID*/

#if IIC_PROTOCOL_SEC_ID
typedef enum 
{
    I2C_REG_SECID      = 0x04,     /* Request the register address of the semantic ID */
    I2C_REG_PLAY_SECID = 0x05,     /* Play the register address of Audio with semantic ID */
}i2c_secid_reg_t;

/* semantic id message */
#pragma pack(1)
typedef struct        
{   
    uint8_t reg;                   /*Register address*/
    uint8_t sec_id[4];             /*Semantic ID: 32 bits*/
    uint8_t check_sum;             /*Checksum: reg accumulates each byte of the semantic ID*/
    uint8_t end;                   /*Data tail: 0x5a*/
}i2c_secid_msg_t;
#pragma pack()
#endif /*#if IIC_PROTOCOL_SEC_ID*/

#pragma pack(1)
typedef struct        
{   
    union
    {
         #if IIC_PROTOCOL_CMD_ID 
         i2c_cmdid_msg_t  cmdid_msg;
         #endif
         
         #if IIC_PROTOCOL_SEC_ID
         i2c_secid_msg_t  secid_msg;
         #endif
    };
}sys_msg_i2c_data_t;
#pragma pack()

/*-----------------------------------------------------------------------------
                        function declare
-----------------------------------------------------------------------------*/
void i2c_communicate_init(void);
void i2c_sleep_deal();
void i2c_product_send_msg(cmd_handle_t cmd_handle);
uint32_t userapp_deal_i2c_msg(sys_msg_t *msg);
uint32_t i2c_send_data(volatile uint8_t *reg, uint8_t *data);
uint32_t i2c_recv_secid_packet(uint8_t data);
uint32_t i2c_recv_cmdid_packet(uint8_t data);


#ifdef __cplusplus
}
#endif


#endif
