/**
 * @file i2c_protocol_module.c
 * @brief CI13LCChip IIC communication protocol program
 * @version 0.1
 * @date 2020-07-20
 * 
 * @copyright Copyright (c) 2020  Chipintelli Technology Co., Ltd.
 * 
 */
/*-----------------------------------------------------------------------------
                            header
-----------------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include "i2c_protocol_module.h"
#include "ci_iic.h"
#include "system_msg_deal.h"
#include "command_info.h"
#include "prompt_player.h"
#include "ci_log.h"
#include "sdk_default_config.h"
#include "romlib_api.h"

/* The IIC communication protocol can only be implemented when this macro is turned on. */
#if MSG_USE_I2C_EN

/*-----------------------------------------------------------------------------
                            define
-----------------------------------------------------------------------------*/


/*-----------------------------------------------------------------------------
                            extern
-----------------------------------------------------------------------------*/
extern void set_state_enter_wakeup(uint32_t exit_wakup_ms);      /* Set exit wake-up time */

/*-----------------------------------------------------------------------------
                        struct / enum / union
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
                            global
-----------------------------------------------------------------------------*/

#if IIC_PROTOCOL_CMD_ID
uint8_t send_cmdid_packet[IIC_SEND_CMDID_LEN] = {0};    /*Store the command word ID packet sent by the slave to the master: cmd_id, check_sum, end */
uint8_t cmdid_msg_t[3] = {0};          /*Stores a temporarily calculated value*/
i2c_cmdid_msg_t  recv_cmdid_packet;    /*Store the command word ID packet sent by the master to the slave: reg, cmd_id, check_sum, end */
#endif 

#if IIC_PROTOCOL_SEC_ID
uint32_t secid_count = 0;              /*Number of bytes to receive semantic ID*/
uint8_t send_secid_packet[IIC_SEND_SECID_LEN] = {0};    /*Store the semantic ID packet sent by the slave to the master: sec_id[4], check_sum, end */
uint8_t secid_msg_t[6] = {0};          /*Stores a temporarily calculated value*/
i2c_secid_msg_t  recv_secid_packet;    /*Store the semantic ID packet sent by the master to the slave: reg, sec_id[4], check_sum, end */
#endif 

volatile uint32_t send_count = 0;      /*Used to count the number of reply data*/
uint8_t IIC_END_DATA = 0x5a;           /*End of packet*/
volatile uint8_t i2c_recv_status = I2C_RECV_STATUS_REG;  /*Initial data reception status flag*/

uint8_t i2c0_reg = 0xFF;               /* When IICx is used as salve, the communication protocol register address */
static uint32_t i2c0_recv_count;              /* When IICx is used as salve, the number of data received */

/*-----------------------------------------------------------------------------
                            declare
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
                            function
-----------------------------------------------------------------------------*/

/**
 * @brief Send a message to the system for processing
 *
 * @param *msg: IIC system message
 */
static uint32_t i2c_port_send_packet_rev_msg(sys_msg_i2c_data_t *msg)
{
    sys_msg_t send_msg;
    BaseType_t xResult;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    send_msg.msg_type = SYS_MSG_TYPE_I2C;                             
    memcpy((uint8_t *)(&send_msg.msg_data), msg, sizeof(sys_msg_i2c_data_t));
    
    xResult = send_msg_to_sys_task(&send_msg, sizeof(send_msg),&xHigherPriorityTaskWoken);

    if((xResult != pdFAIL)&&(pdTRUE == xHigherPriorityTaskWoken))
    {
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
    return xHigherPriorityTaskWoken;
}

/**
 * @brief IICProtocol broadcast callback function
 *
 * @param cmd_handle : command word handle
 */
static void i2c_play_voice_callback(cmd_handle_t cmd_handle)
{
}

/**
 * @brief Generate a cmd_id data packet with verification and send it to the master
 *
 * @param cmd_handle : command word handle
 */
#if IIC_PROTOCOL_CMD_ID
static uint32_t i2c_product_send_cmdid_msg(cmd_handle_t cmd_handle)
{
    uint8_t cmd_id = cmd_info_get_command_id(cmd_handle);
    
    cmdid_msg_t[0] = cmd_id;    /*Only supports non-zero IDs*/
    cmdid_msg_t[1] = ( I2C_REG_CMDID + cmdid_msg_t[0] );   
    cmdid_msg_t[2] = IIC_END_DATA;
    
    #if IIC_PROTOCOL_DEBUG
    ci_loginfo(CI_LOG_DEBUG,"[*i2c product cmdid_msg*] : cmd_id-[%0.2x],check_sum-[%0.2x],end-[%0.2x]\n\n",
               cmdid_msg_t[0],cmdid_msg_t[1],cmdid_msg_t[2]);
    #endif
    
    return RETURN_OK;
}

/**
 * @brief Receive command word ID packet with verification
 *
 * @param data : Bytes received
 */
uint32_t i2c_recv_cmdid_packet(uint8_t data)
{
    switch(i2c_recv_status)
    {
        /*Receive register address*/
        case I2C_RECV_STATUS_REG:
        {          
             if(data == I2C_REG_PLAY_CMDID)
             {
                 recv_cmdid_packet.reg = I2C_REG_PLAY_CMDID;          
                 i2c_recv_status = I2C_RECV_STATUS_CMDID;
             }
             else
             {
                 i2c_recv_status = I2C_RECV_STATUS_REG;
             } 
             break;
        }
        /*Receive command word ID*/
        case I2C_RECV_STATUS_CMDID:
        {           
             if(data != 0x00)
             {
                recv_cmdid_packet.cmd_id = data;
                i2c_recv_status = I2C_RECV_STATUS_CHECK_SUM;
             }
             else
             {
                i2c_recv_status = I2C_RECV_STATUS_REG;
             }
             break;  
        }
        /*Receive checksum*/
        case I2C_RECV_STATUS_CHECK_SUM:
        {       
             recv_cmdid_packet.check_sum = data;
             i2c_recv_status = I2C_RECV_STATUS_END;
             break;
        }
        /*Receive data tail*/
        case I2C_RECV_STATUS_END:
        {          
             if(data == IIC_END_DATA)
             {
                i2c_recv_status = I2C_RECV_STATUS_REG;
                
                /*After receiving the correct data replied by the master, the sent data cache needs to be cleared.*/
                #if IIC_PROTOCOL_SEC_ID
                memset(send_secid_packet, 0, sizeof(send_secid_packet));
                #endif
                memset(send_cmdid_packet, 0, sizeof(send_cmdid_packet));
                
                recv_cmdid_packet.end = data;
                sys_msg_i2c_data_t i2c_msg;
                memcpy((uint8_t *)(&i2c_msg.cmdid_msg), &recv_cmdid_packet, sizeof(i2c_cmdid_msg_t));
                i2c_port_send_packet_rev_msg(&i2c_msg);
             }
             else
             {
                i2c_recv_status = I2C_RECV_STATUS_REG;
             }
             break; 
        } 
        default :
             i2c_recv_status = I2C_RECV_STATUS_REG;
             break;
    }

    return RETURN_OK;
}

/**
 * @brief Handle received cmd_id message
 * 
 * @param msg : news
 * 
 */
static uint32_t i2c_deal_cmdid_msg(sys_msg_i2c_data_t *i2c_msg)
{
    i2c_cmdid_msg_t msg ;

    memcpy((uint8_t *)(&msg), &(i2c_msg->cmdid_msg), sizeof(i2c_cmdid_msg_t));

    #if IIC_PROTOCOL_DEBUG
    ci_loginfo(CI_LOG_DEBUG,"[*i2c_deal_cmdid_msg*]: reg-[%0.2x], cmd_id-[%d], check_sum-[%0.2x], end-[%0.2x]\n\n",
                                                     msg.reg,   msg.cmd_id,   msg.check_sum,   msg.end);
    #endif
    
    if((PLAY_ENTER_WAKEUP_EN == 0) && (PLAY_OTHER_CMD_EN == 0))    /*If active broadcasting is blocked, passive broadcasting will be performed here.*/
    {
        if((msg.cmd_id == IIC_WAKEUP_WORD_CMDID) || (msg.cmd_id == 0xd0))   /*Wake word arrives*/
        {
            enter_wakeup_deal(EXIT_WAKEUP_TIME ,INVALID_HANDLE);
            msg.cmd_id = IIC_WAKEUP_WORD_CMDID;   /*Uniformly use id [1] to broadcast wake-up words*/
        }
        else  /*other words come*/
        {
        set_state_enter_wakeup(EXIT_WAKEUP_TIME);
        }
        
        prompt_play_by_cmd_id(msg.cmd_id, -1, i2c_play_voice_callback,true);
        ci_loginfo(CI_LOG_DEBUG,"i2c协议[命令词ID]被动播报成功！\n");
    }
    else
    {
        ci_loginfo(CI_LOG_DEBUG,"i2c协议[命令词ID]被动播报失败！！！请修改user_config.h屏蔽唤醒词、命令词的主动播报！！！\n");
    }

    return RETURN_OK;     
}
#endif /*#if IIC_PROTOCOL_CMD_ID*/

/**
 * @brief Generate a semantic_id data packet with verification and send it to the master
 *
 * @param cmd_handle : command word handle
 */
#if IIC_PROTOCOL_SEC_ID
static uint32_t i2c_product_send_secid_msg(cmd_handle_t cmd_handle)
{
    uint32_t sec_id = cmd_info_get_semantic_id(cmd_handle); 
    
    secid_msg_t[0] = (uint8_t)sec_id;     /*Only supports non-zero IDs*/
    secid_msg_t[1] = (uint8_t)(sec_id >> 8); 
    secid_msg_t[2] = (uint8_t)(sec_id >> 16); 
    secid_msg_t[3] = (uint8_t)(sec_id >> 24 ); 
    secid_msg_t[4] = (I2C_REG_SECID + secid_msg_t[0] + secid_msg_t[1] + secid_msg_t[2] + secid_msg_t[3]);
    secid_msg_t[5] = IIC_END_DATA;  
    
    #if IIC_PROTOCOL_DEBUG
    ci_loginfo(CI_LOG_DEBUG,"[*i2c product secid_msg*]: sec_id-[%0.2x%0.2x%0.2x%0.2x],check_sum-[%0.2x],end-[%0.2x]\n\n",
               secid_msg_t[3],secid_msg_t[2],secid_msg_t[1],secid_msg_t[0],secid_msg_t[4],secid_msg_t[5]);
    #endif
    
    return RETURN_OK;
}

/**
 * @brief Receive semantic ID packets with verification
 *
 * @param data : Bytes received
 */
uint32_t i2c_recv_secid_packet(uint8_t data)
{
    switch(i2c_recv_status)
    {
        /*Receive register address*/
        case I2C_RECV_STATUS_REG:
        {        
             if(data == I2C_REG_PLAY_SECID)
             {
                 recv_secid_packet.reg = data;
                 secid_count = 0;
                 i2c_recv_status = I2C_RECV_STATUS_SECID;
             }
             else
             {
                 i2c_recv_status = I2C_RECV_STATUS_REG;
             }
             break;
        }
        /*Receive semantic ID*/
        case I2C_RECV_STATUS_SECID:
        {       
             if(data != 0x00)      /*Currently only non-all-0 semantic IDs are supported.*/
             {
                recv_secid_packet.sec_id[secid_count++] = data;
                if(secid_count == 4)
                {
                    secid_count = 0;
                    i2c_recv_status = I2C_RECV_STATUS_CHECK_SUM; 
                } 
             }
             else
             {
                i2c_recv_status = I2C_RECV_STATUS_REG;
             }
             break;  
        }
        /*Receive checksum*/
        case I2C_RECV_STATUS_CHECK_SUM:
        {               
             recv_secid_packet.check_sum = data;
             i2c_recv_status = I2C_RECV_STATUS_END;  
             break;
        }  
        /*Receive data tail*/
        case I2C_RECV_STATUS_END:
        {            
             if(data == IIC_END_DATA)
             {
                i2c_recv_status = I2C_RECV_STATUS_REG;
                
                /*After receiving the correct data replied by the master, the sent data cache needs to be cleared.*/
                #if IIC_PROTOCOL_CMD_ID
                memset(send_cmdid_packet, 0, sizeof(send_cmdid_packet));
                #endif
                memset(send_secid_packet, 0, sizeof(send_secid_packet));
                
                recv_secid_packet.end = data;
                sys_msg_i2c_data_t i2c_msg;
                memcpy((uint8_t *)(&i2c_msg.secid_msg), &recv_secid_packet, sizeof(i2c_secid_msg_t));
                i2c_port_send_packet_rev_msg(&i2c_msg);
             }
             else
             {
                i2c_recv_status = I2C_RECV_STATUS_REG;
             }
             break;  
        }
        default :
             i2c_recv_status = I2C_RECV_STATUS_REG;
             break;
    }

    return RETURN_OK;
}

/**
 * @brief Process the received semantic_id message
 * 
 * @param msg : i2c message
 * 
 */
static uint32_t i2c_deal_secid_msg(sys_msg_i2c_data_t *i2c_msg)
{
    i2c_secid_msg_t msg ; 
    uint32_t sec_id;

    memcpy((uint8_t *)(&msg), &(i2c_msg->secid_msg), sizeof(i2c_secid_msg_t));

    sec_id  = *((uint32_t *)(&msg.sec_id[0]));    
    
    #if IIC_PROTOCOL_DEBUG
    ci_loginfo(CI_LOG_DEBUG,"[*i2c_deal_secid_msg*]: reg-[%0.2x], sec_id-[%0.2x%0.2x%0.2x%0.2x], check_sum-[%0.2x], end-[%0.2x]\n\n",
               msg.reg, msg.sec_id[3], msg.sec_id[2], msg.sec_id[1], msg.sec_id[0], msg.check_sum, msg.end);
    #endif
    
    if((PLAY_ENTER_WAKEUP_EN == 0) && (PLAY_OTHER_CMD_EN == 0))    /*If active broadcasting is blocked, passive broadcasting will be performed.*/
    {
        if(sec_id == IIC_WAKEUP_WORD_SECID)   /*Wake word arrives*/
        {
            enter_wakeup_deal(EXIT_WAKEUP_TIME ,INVALID_HANDLE);
        }
        else  /*other words come*/
        {
            set_state_enter_wakeup(EXIT_WAKEUP_TIME);
        }
        
        prompt_play_by_semantic_id(sec_id, -1, i2c_play_voice_callback,true);
        
        ci_loginfo(CI_LOG_DEBUG,"i2c协议[语义ID]被动播报成功！\n");
    }
    else
    {
        ci_loginfo(CI_LOG_DEBUG,"i2c协议[语义ID]被动播报失败！！！请修改user_config.h屏蔽唤醒词、命令词的主动播报！！！\n");
    }

    return RETURN_OK;     
}
#endif /*#if IIC_PROTOCOL_SEC_ID*/

/**
 * @brief When used as a salve, reply data to the master in the interrupt.
 *
 * @param I2Cx : IIC number is used to address the register
 * @param reg : Communication protocol register address
 */
uint32_t i2c_send_data(volatile uint8_t *reg, uint8_t *data)
{
    switch(*reg){
        /*Send command word id information to master*/
        #if IIC_PROTOCOL_CMD_ID
        case I2C_REG_CMDID:
            *data = send_cmdid_packet[send_count++];
            if(send_count == IIC_SEND_CMDID_LEN)
            {
                send_count = 0;
            }
            break;
        #endif

        /*Send semantic id information to master*/
        #if IIC_PROTOCOL_SEC_ID
        case I2C_REG_SECID:
        	*data = send_secid_packet[send_count++];
            if(send_count == IIC_SEND_SECID_LEN)
            {
                send_count = 0;
            }
            break;
        #endif

        /*Unsupported register address, reply 00*/
        default :
        {
        	*data = 0x00;
            break;
        }  
    }

    return RETURN_OK;
}


/**
 * @brief Processing system messages for IIC communication
 */
uint32_t userapp_deal_i2c_msg(sys_msg_t *msg)
{
    sys_msg_i2c_data_t *i2c_msg = (sys_msg_i2c_data_t *)msg->msg_data;
    uint8_t reg = *((uint8_t *)msg->msg_data);
    
    switch(reg)
    {
        /*Passive broadcast using command word ID*/
        #if IIC_PROTOCOL_CMD_ID
        case I2C_REG_PLAY_CMDID:  
            i2c_deal_cmdid_msg(i2c_msg);
            break;
        #endif
        
        /*Passive broadcasting with semantic ID*/
        #if IIC_PROTOCOL_SEC_ID
        case I2C_REG_PLAY_SECID:  
            i2c_deal_secid_msg(i2c_msg);
            break;
        #endif

        default:
            break;
    }
    
    return RETURN_OK; 
}

/**
 * @brief After exiting wake-up, clear the data packets sent to the master
 */
void i2c_sleep_deal()
{
    #if IIC_PROTOCOL_CMD_ID
    memset(send_cmdid_packet, 0, sizeof(send_cmdid_packet));
    #endif
    
    #if IIC_PROTOCOL_SEC_ID
    memset(send_secid_packet, 0, sizeof(send_secid_packet));
    #endif
}

/**
 * @brief Store the calculated value in the send cache
 */
void i2c_save_send_msg(void)
{
    #if IIC_PROTOCOL_CMD_ID
    memcpy((uint8_t *)(send_cmdid_packet), cmdid_msg_t, sizeof(send_cmdid_packet));
    #endif
    
    #if IIC_PROTOCOL_SEC_ID
    memcpy((uint8_t *)(send_secid_packet), secid_msg_t, sizeof(send_secid_packet));
    #endif
}

/**
 * @brief Generate data packets sent to the master
 * 
 * @param cmd_handle : command word handle
 */
void i2c_product_send_msg(cmd_handle_t cmd_handle)
{
    #if IIC_PROTOCOL_CMD_ID
    i2c_product_send_cmdid_msg(cmd_handle);
    #endif
    
    #if IIC_PROTOCOL_SEC_ID    
    i2c_product_send_secid_msg(cmd_handle);
    #endif
    
    i2c_save_send_msg();
}

/**
 * @brief slaveReceive callback function
 * 
 * @param data : data
 * @param stop : Is there a stop?
 */
bool i2c_slave_recv_callback(char data, bool stop)
{
    if(!stop)
    {
        if(i2c0_recv_count == 0)       /*The first byte is the register address*/
        {
            i2c0_reg = data;    /*Read data from receive register*/
            i2c_recv_status = I2C_RECV_STATUS_REG;
            send_count = 0;
        }

        #if IIC_PROTOCOL_CMD_ID
        if(i2c0_reg == I2C_REG_PLAY_CMDID)
        {
            i2c_recv_cmdid_packet(data);  /*Receive command ID broadcast message*/
            i2c0_recv_count ++;              /*Count of received data*/
        }
        #endif

        #if IIC_PROTOCOL_SEC_ID
        if(i2c0_reg == I2C_REG_PLAY_SECID)
        {
            i2c_recv_secid_packet(data);  /*Receive semantic ID broadcast message*/
            i2c0_recv_count ++;              /*Count of received data*/
        }
        #endif
        return true;
    }
    else
    {
        send_count = 0;
        i2c_recv_status = I2C_RECV_STATUS_REG; 
        i2c0_recv_count = 0;
        i2c0_reg = 0xFF;
        return false;
    }
}

/**
 * @brief slaveSend callback function
 * 
 * @param data : data pointer
 * @param state : sending status
 * @param previous_ack : current ack
 */
bool i2c_slave_send_callback(char *data, IIC_SendStateType state, IIC_AckType previous_ack)
{
    if(previous_ack != IIC_ACKTYPE_ERR){
        //mprintf("previous_ack %d\n",previous_ack);
    }
    if(state == IIC_SENDSTATE_OK)  //Normal status
    {
        i2c_send_data(&i2c0_reg,data);
        return true;
    }
    else if(state == IIC_SENDSTATE_STOP)
    {
        //This delivery will be stopped
        send_count = 0;
        i2c_recv_status = I2C_RECV_STATUS_REG; 
        i2c0_recv_count = 0;
        i2c0_reg = 0xFF;
        return true;
    }
    else
    {
        return true;
    }
}

/**
 * @brief IICCommunication protocol initialization, pins, modes
 */
void i2c_communicate_init(void)
{
    /*Pin initialization*/
    pad_config_for_i2c();
    /*IIC is initialized to SLAVE mode, 7-bit device address 0x64*/
    iic_interrupt_init(IIC0,100,0x64,SHORT_TIME_OUT);
    /*Register interrupt sending function*/
    iic_slave_interrupt_send(IIC0,i2c_slave_send_callback);
    /*Register interrupt receiving function*/
    iic_slave_interrupt_recv(IIC0,i2c_slave_recv_callback);
}

#endif   /* #if MSG_USE_I2C_EN */

