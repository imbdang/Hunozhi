/**
 * @file ci13lc_iic.c
 * @brief CI13LCChip IIC module driver
 * @version 0.1
 * @date 2021-10-28
 * 
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 * 
 */
#include <stdint.h>
#include "ci13lc_iic.h"
#include "ci_log.h"
#include "ci_scu.h"

#define IIC_DIRVER_DBG           0

#define WAKE_UP                  0xacced
#define SLEEP                    0x0

#define RXDUFLIE                 (0x1 << 1)
#define TXDEPTIE                 (0x1 << 2)
#define SSTOPIE                  (0x1 << 4)
#define SLVADIE                  (0x1 << 6)

#define IIC_TRANSMIT             0x1
#define IIC_RECEIVE              0x0
#define IIC_TRANS_OVER           0x1
#define IIC_TRANS_ON             0x0


#define CR_STOP                  (0x1 << 3)
#define CR_START                 (0x1 << 4)
#define CR_IRQ_CLEAR             (0x7f)
#define SR_BUSY                  (0x1 << 15)
#define SR_ABITOR_LOST           (0x1 << 5)
#define SR_TRANS_ERR             (0x1 << 3)
#define SR_RXACK                 (0x1 << 14)
#define SR_IRQ_FLAG              (0x1 << 12)
#define CR_NACK                  (0x1 << 2)
#define CR_TB                    (0x1 << 0)
#define CR_WRITE                  0
#define CR_READ                   0
/**
 * @brief IICRegister structure
 */
typedef struct
{
    volatile unsigned int  SCLDIV;             /*!< offest:0x00 Function: SCL frequency division parameter registration */
    volatile unsigned int  SRHLD;              /*!< offest:0x04 Function: Start condition hold time */
    volatile unsigned int  DTHLD;              /*!< offest:0x08 Function: SDA Data time */
    volatile unsigned int  GLBCTRL;            /*!< offest:0x0c function: global control register */
    volatile unsigned int  CMD;                /*!< offest:0x10 function: command register */
    volatile unsigned int  INTEN;              /*!< offest:0x14 Function: Interrupt enable control register */
    volatile unsigned int  INTCLR;             /*!< offest:0x18 Function: Interrupt clear register */
    volatile unsigned int  SLVADR;             /*!< offest:0x1c function: Slave address register */
    volatile unsigned int  TXDR;               /*!< offest:0x20 Function: Send data register */
    volatile unsigned int  RXDR;               /*!< offest:0x24 Function: Receive data register */
    volatile unsigned int  TIMEOUT;            /*!< offest:0x28 function: timeout register */
    volatile unsigned int  STATUS;             /*!< offest:0x2c function: status register */
    volatile unsigned int  BUSMON;             /*!< offest:0x30 Function: Bus signal detection register */
    volatile unsigned int  INTSTAT;            /*!< offest:0x34 Function: */
}iic_register_t;

typedef struct
{
    volatile uint32_t is_master;          /* 0 is SLAVE 1 is MASTER */
    volatile uint32_t is_slave_recv;      /* -1 means not addressed, 0 means send, 1 means recv. */
    volatile int32_t  timeout;
    volatile int32_t  wait;
    volatile uint32_t errors;
    volatile uint32_t over;
    #if IIC_INTERFACE_ELSE
    master_send_cb_t master_send_cb;
    master_recv_cb_t master_recv_cb;
    slave_send_cb_t slave_send_cb;
    slave_recv_cb_t slave_recv_cb;
    #endif
} iic_status_t;

static iic_status_t iic0_status = {0};

static void delay_time(int32_t time)
{
    volatile int32_t loop;
    while(time--)
    {
        loop = 100;
        while(loop--);
    }
}

/**
 * @brief Blocking query data reception/sending
 * 
 * @param base IC number
 * @return int32_t Whether to wait until flag or timeout
 */
static int32_t iic_wait(iic_base_t base)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }
    

    int32_t ret = 0;

    while(((iic_p->STATUS) & SR_IRQ_FLAG) == 0)
    {
        //At 400K, a line of code must be added here
        delay_time(1);
    }

    iic_s->errors = iic_p->STATUS;
    if(iic_s->over == IIC_TRANS_OVER)
    {
        iic_s->errors &= ~SR_RXACK;
        iic_s->over = IIC_TRANS_ON;
    }  
    
    iic_s->errors &= (~SR_IRQ_FLAG);
    return ret;
}

/**
 * @brief Reset IIC bus
 * 
 * @param base IC number
 */
static void iic_reset(iic_base_t base)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_p->CMD = CR_STOP | CR_TB;     //A stop condition is generated and the command is valid
}


/**
 * @brief IICThe bus sends the start bit
 * 
 * @param base IC number
 */
static void iic_start(iic_base_t base)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    
    #if IIC_DIRVER_DBG
    ci_logdebug(LOG_IIC_DRIVER,"=== START\n");
    #endif

    iic_p->INTCLR = (0x1 << 4);
    iic_p->CMD = CR_START | CR_TB;

    iic_wait(base);    
}

/**
 * @brief iicBus sends stop bit
 * 
 * @param base IC number
 */
static void iic_stop(iic_base_t base)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }
    
    #if IIC_DIRVER_DBG
    ci_logdebug(LOG_IIC_DRIVER,"=== STOP\n");
    #endif

    iic_s->over = IIC_TRANS_OVER;
    iic_p->CMD = CR_STOP | CR_TB;
    iic_p->INTCLR = CR_IRQ_CLEAR;

    iic_wait(base);
}

/**
 * @brief iicSend addressing
 * 
 * @param base IC number
 * @param addr 7 bit address
 * @param flags Read and write flag
 */
static void iic_address(iic_base_t base, uint16_t addr, uint16_t flags)
{
    iic_register_t* iic_p = (iic_register_t*)base;

    uint8_t dst_addr = (uint8_t) ( (0x7f & addr) << 1 );
    if (flags & IIC_M_READ )
    {
        dst_addr |= 1;
    }

    iic_p->TXDR = dst_addr;
}

/**
 * @brief Data blocking sending
 * 
 * @param base IC number
 * @param lastbyte Is it end data?
 * @param receive Reading and writing direction
 * @param midbyte intermediate data
 */
static void iic_transfer_transmit(iic_base_t base, int32_t lastbyte, int32_t receive, int32_t midbyte)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    uint32_t cmd = 0;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    if(lastbyte)
    {
        iic_s->over = IIC_TRANS_OVER;
        if(receive == IIC_RECEIVE)
        {
            //iic_p->CMD = CR_READ | CR_IRQ_CLEAR | CR_NACK | CR_STOP ;
            cmd = CR_NACK | CR_TB;
        }
        else
        {
            //iic_p->CMD = CR_WRITE | CR_IRQ_CLEAR  | CR_NACK | CR_STOP ;
            cmd = CR_WRITE | CR_TB;
        }
        #if IIC_DIRVER_DBG
        ci_logdebug(LOG_IIC_DRIVER,"=== LASTBYTE\n");
        #endif
    }
    else if(midbyte)
    {
        if(receive == IIC_RECEIVE)
        {
            //iic_p->CMD = CR_READ | CR_IRQ_CLEAR  ;
            cmd = CR_READ | CR_TB;
        }
        else
        {
            //iic_p->CMD = CR_WRITE | CR_IRQ_CLEAR | CR_NACK ;
            cmd = CR_WRITE | CR_NACK | CR_TB;
        }
        #if IIC_DIRVER_DBG
        ci_logdebug(LOG_IIC_DRIVER,"=== MIDBYTE\n");
        #endif
    }
    
    iic_p->CMD = cmd;
    iic_p->INTCLR = CR_IRQ_CLEAR;

    iic_wait(base);
}

static uint8_t iic_transfer_receive(iic_base_t base, int32_t lastbyte, int32_t receive, int32_t midbyte)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    uint32_t cmd = 0;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    if(lastbyte)
    {
        iic_s->over = IIC_TRANS_OVER;
        if(receive == IIC_RECEIVE)
        {
            //iic_p->CMD = CR_READ | CR_IRQ_CLEAR | CR_NACK | CR_STOP ;
            cmd = CR_NACK | CR_TB;
        }
        else
        {
            //iic_p->CMD = CR_WRITE | CR_IRQ_CLEAR  | CR_NACK | CR_STOP ;
            cmd = CR_WRITE | CR_TB;
        }
        #if IIC_DIRVER_DBG
        ci_logdebug(LOG_IIC_DRIVER,"=== LASTBYTE\n");
        #endif
    }
    else if(midbyte)
    {
        if(receive == IIC_RECEIVE)
        {
            //iic_p->CMD = CR_READ | CR_IRQ_CLEAR  ;
            cmd = CR_READ | CR_TB;
        }
        else
        {
            //iic_p->CMD = CR_WRITE | CR_IRQ_CLEAR | CR_NACK ;
            cmd = CR_WRITE | CR_NACK | CR_TB;
        }
        #if IIC_DIRVER_DBG
        ci_logdebug(LOG_IIC_DRIVER,"=== MIDBYTE\n");
        #endif
    }
    
    iic_p->CMD = cmd;
    iic_p->INTCLR = CR_IRQ_CLEAR;
    
    iic_wait(base);
  
  	uint8_t ch = iic_p->RXDR;

    return ch;
}

/**
 * @brief iicBlock sending data
 * 
 * @param base IC number
 * @param buf Data buff
 * @param count Data format
 * @param last end flag
 * @param last_ack_flag Last data ack flag
 * @return int32_t Number of successfully sent
 */
static int32_t iic_sendbytes(iic_base_t base, const int8_t *buf, int32_t count, int32_t last, uint8_t *last_ack_flag)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    if(last_ack_flag != NULL)
    {
        *last_ack_flag = 0;
    }
    
    int32_t wrcount = 0;
    for (wrcount=0; wrcount<count; )
    {
        iic_p->TXDR = buf[wrcount];
        if ((wrcount==(count-1)) && last)
        {
            iic_transfer_transmit( base, last, IIC_TRANSMIT, 0);
            iic_stop(base);
        }
        else
        {
            iic_transfer_transmit( base, 0, IIC_TRANSMIT, 1);
        }
      
        ++wrcount;
        if(iic_s->errors & (SR_ABITOR_LOST|SR_TRANS_ERR|SR_RXACK))
        {
            if(iic_s->errors & SR_RXACK)
            {   
                #if IIC_DIRVER_DBG
                ci_logdebug(LOG_IIC_DRIVER,"=== NOT ACK received after SLA+R\n");
                #endif
                if(last_ack_flag != NULL)
                {
                    *last_ack_flag = 1; //NACK
                }
            }
            iic_stop(base);
            break;
        }
    }
    
    return (wrcount);
}

/**
 * @brief iicRead data
 * 
 * @param base IC number
 * @param buf Data buff
 * @param count Number of data
 * @param last end flag
 * @return uint32_t Number of data read
 */
static uint32_t iic_readbytes(iic_base_t base, int8_t *buf, int32_t count, int32_t last)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    int32_t i;

    /* increment number of bytes to read by one -- read dummy byte */
    for (i = 0; i <= count; i++)
    {
        if (i!=0)
        {
            /* set ACK to NAK for last received byte ICR[ACKNAK] = 1
            only if not a repeated start */

	        if ((i == count) && last) 
	        {
	            buf[i-1] = iic_transfer_receive( base, last, IIC_RECEIVE, 0);
	        }
	        else
	        {
	            buf[i-1] = iic_transfer_receive( base,0, IIC_RECEIVE, 1);
	        }
            #if IIC_DIRVER_DBG
            ci_logdebug(LOG_IIC_DRIVER,"rev---%d\n",buf[i-1]);
            #endif
        
            if(iic_s->errors & (SR_ABITOR_LOST|SR_TRANS_ERR|SR_RXACK))
            {            
                break;
            }
        }
        else
        {
            volatile int8_t temp = iic_p->RXDR; /*! dummy read */
        }
    }
    iic_stop(base);
    return (i - 1);
}

/**
 * @brief iicInitialize by query
 * 
 * @param base IC number
 * @param speed clock speed
 * @param slaveaddr If configured to 0, it is master mode, otherwise it is slave mode, and use this only as addr.
 * @param timeout timeout
 */
void iic_polling_init(iic_base_t base, uint32_t speed, uint32_t slaveaddr, IIC_TimeOut timeout)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    IRQn_Type irq = IIC0_IRQn;

    if(IIC0 == base)
    {
        iic_s = &iic0_status;
        irq = IIC0_IRQn;
    }

    eclic_irq_disable(irq);
    scu_set_device_gate((uint32_t)base,ENABLE);
    scu_set_device_reset((uint32_t)base);
    scu_set_device_reset_release((uint32_t)base);

    iic_s->errors = 0;
    iic_s->over = 0;
    
    iic_s->timeout = timeout;
    iic_s->wait = SLEEP;
    iic_p->SLVADR = slaveaddr;
    iic_p->TIMEOUT = timeout;

    uint32_t clock = get_apb_clk();
    uint32_t scldiv_l = (clock / (speed *1000)) / 2 -14;
    uint32_t scldiv_h = (scldiv_l << 16);
    uint32_t scldiv = (scldiv_l | scldiv_h);

    iic_p->INTCLR = 0xffffffff;
    if(slaveaddr == 0)
    {
        iic_p->GLBCTRL = 0x00040080;
        iic_p->GLBCTRL |= 0x3;
        iic_s->is_master = 1;
    }
    else
    {
        iic_p->GLBCTRL = 0x00040084;
        iic_p->GLBCTRL |= 0x2;
        iic_s->is_master = 0;
    }
    iic_s->is_slave_recv = -1;
    #if IIC_INTERFACE_ELSE
    iic_s->slave_recv_cb = NULL;
    iic_s->master_send_cb = NULL;
    iic_s->master_recv_cb = NULL;
    iic_s->slave_send_cb = NULL;
    #endif
    iic_p->SCLDIV = scldiv;
    iic_p->SRHLD = scldiv;
    
    uint32_t tmp = scldiv_l / 2;
    tmp = (tmp << 16) | (scldiv_l / 2);
    if(tmp)
    {
        iic_p->DTHLD = tmp;
    }
    else
    {
        iic_p->DTHLD = 0x00040004;
    }
    
    iic_p->INTCLR = 0xff;
    iic_p->INTEN = (RXDUFLIE |RXDUFLIE | TXDEPTIE | SSTOPIE | SLVADIE | (0x1<<0));
    //iic_p->CMD = CR_STOP | CR_TB;
}

/**
 * @brief iic master query mode to send data
 * 
 * @param base IC number
 * @param addr Target slave address
 * @param buf Data buff to be sent
 * @param count The number of data to be sent
 * @param last_ack_flag It is used to return the data after sending it. It is best to receive ack or nack at one time.
 * @return int32_t The number of successfully sent (the last nack received here will be recorded)
 */
int32_t iic_master_polling_send(iic_base_t base, uint16_t addr, const char *buf, int32_t count, uint8_t *last_ack_flag)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    int32_t timeout = iic_s->timeout;

    while ((iic_p->STATUS& SR_BUSY) && timeout--)
    {
        delay_time(10);
    }
    if (iic_p->STATUS & SR_BUSY)
    {
        return -2;
    }

    iic_address(base,addr,IIC_M_WRITE);
    iic_start(base);
    if(iic_s->errors & SR_ABITOR_LOST)
    {
        iic_stop(base);
        return -2;   
    }
    if(iic_s->errors & SR_TRANS_ERR)
    {
        iic_stop(base);
        return -2;  
    }

    if(iic_s->errors & SR_RXACK)
    {
        iic_stop(base);
        return -2;  
    }

    int32_t retval = iic_sendbytes(base, (int8_t *)buf, count, 1, last_ack_flag);
    return retval;  
}

/**
 * @brief iic master query reception
 * 
 * @param base IC number
 * @param addr Target slave address
 * @param buf data storage buff
 * @param count The number of data to be received
 * @return int32_t Number of data successfully received
 */
int32_t iic_master_polling_recv(iic_base_t base, uint16_t addr, char *buf, int32_t count)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    int32_t timeout = iic_s->timeout;

    while ((iic_p->STATUS& SR_BUSY) && timeout--)
    {
        delay_time(10);
    }
    if (iic_p->STATUS & SR_BUSY)
    {
        return -2;
    }

    iic_address(base,addr,IIC_M_READ);
    iic_start(base);
    if(iic_s->errors & SR_ABITOR_LOST)
    {
        iic_stop(base);
        return -2;   
    }
    if(iic_s->errors & SR_TRANS_ERR)
    {
        iic_stop(base);
        return -2;  
    }

    if(iic_s->errors & SR_RXACK)
    {
        iic_stop(base);
        return -2;  
    }

    int32_t retval = iic_readbytes(base, (int8_t *)buf, count, 1);
    return retval;  
}

#if IIC_INTERFACE_ELSE

/**
 * @brief iicInitialize with interrupt
 * 
 * @param base IC number
 * @param speed clock speed
 * @param slaveaddr If configured to 0, it is master mode, otherwise it is slave mode, and use this only as addr.
 * @param timeout timeout
 */
void iic_interrupt_init(iic_base_t base, uint32_t speed, uint32_t slaveaddr, IIC_TimeOut timeout)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    IRQn_Type irq = IIC0_IRQn;

    if(IIC0 == base)
    {
        iic_s = &iic0_status;
        irq = IIC0_IRQn;
    }

    scu_set_device_gate((uint32_t)base,ENABLE);
    scu_set_device_reset((uint32_t)base);
    scu_set_device_reset_release((uint32_t)base);
   

    iic_s->errors = 0;
    iic_s->over = 0;
    
    iic_s->timeout = timeout;
    iic_s->wait = SLEEP;
    iic_p->SLVADR = slaveaddr;
    iic_p->TIMEOUT = timeout;

    uint32_t clock = get_apb_clk();
    uint32_t scldiv_l = (clock / (speed *1000)) / 2 -11;
    uint32_t scldiv_h = (scldiv_l << 16);
    uint32_t scldiv = (scldiv_l | scldiv_h);

    iic_p->INTCLR = 0xffffffff;
    if(slaveaddr == 0)
    {
        iic_p->GLBCTRL = 0x00040080;
        iic_p->GLBCTRL |= 0x3;
        iic_s->is_master = 1;
    }
    else
    {
        iic_p->GLBCTRL = 0x00040084;
        iic_p->GLBCTRL |= 0x2;
        iic_s->is_master = 0;
    }
    iic_s->is_slave_recv = -1;
    iic_s->slave_recv_cb = NULL;
    iic_s->master_send_cb = NULL;
    iic_s->master_recv_cb = NULL;
    iic_s->slave_send_cb = NULL;

    iic_p->SCLDIV = scldiv;
    iic_p->SRHLD = scldiv;
    
    uint32_t tmp = scldiv_l / 2;
    tmp = (tmp << 16) | (scldiv_l / 2);
    if(tmp)
    {
        iic_p->DTHLD = tmp;
    }
    else
    {
        iic_p->DTHLD = 0x00040004;
    }
    
    iic_p->INTCLR = 0x7f;
    iic_p->INTEN = (RXDUFLIE | TXDEPTIE | SSTOPIE | SLVADIE | (0x1<<0));
    eclic_clear_pending(irq);
    eclic_irq_enable(irq);
}

/**
 * @brief iic Master mode interrupts sending registration and starts
 * 
 * @param base IC number
 * @param addr Target slave address
 * @param master_send_cb Send callback function, the user needs to implement this function. When the sending starts, the interrupt will call it to obtain the sending data and notification sending status.
 * @return int32_t 0: Start sending successfully Others: Start sending abnormally
 */
int32_t iic_master_interrupt_send(iic_base_t base, uint16_t addr, master_send_cb_t master_send_cb)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    iic_s->master_send_cb = master_send_cb;

    int32_t timeout = iic_s->timeout;

    while ((iic_p->STATUS& SR_BUSY) && timeout--)
    {
        delay_time(10);
    }
    if (iic_p->STATUS & SR_BUSY)
    {
        return -2;
    }

    iic_address(base,addr,IIC_M_WRITE);

    iic_p->INTCLR = (0x1 << 4);
    iic_p->CMD = CR_START | CR_TB;
    
    return 0;
}

/**
 * @brief iic Master receives registration and starts in interrupt mode
 * 
 * @param base IC number
 * @param addr Target slave address
 * @param master_recv_cb The callback function for receiving data requires the user to implement the function. This function will send each received byte and obtain the information whether to continue sending.
 * @return int32_t 0: Start receiving successfully Others: Start receiving abnormally 
 */
int32_t iic_master_interrupt_recv(iic_base_t base, uint16_t addr, master_recv_cb_t master_recv_cb)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    iic_s->master_recv_cb = master_recv_cb;

    int32_t timeout = iic_s->timeout;

    while ((iic_p->STATUS& SR_BUSY) && timeout--)
    {
        delay_time(10);
    }
    if (iic_p->STATUS & SR_BUSY)
    {
        return -2;
    }

    iic_address(base,addr,IIC_M_READ);

    iic_p->INTCLR = (0x1 << 4);
    iic_p->CMD = CR_START | CR_TB;
    
    return 0;
}

/**
 * @brief iic Slave query mode sent
 * 
 * @param base IC number
 * @param buf Data buff to be sent
 * @param count Number of data to be sent
 * @param last_ack_flag The last ack received was sent
 * @return int32_t The number of successfully sent (the last nack received here will be recorded)
 */
int32_t iic_slave_polling_send(iic_base_t base, const char *buf, int32_t count, uint8_t *last_ack_flag)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    
    if(last_ack_flag != NULL)
    {
        *last_ack_flag = 0;
    }

    int32_t timeout = iic_s->timeout;

    while((((iic_p->STATUS) & (1<<6)) == 0)&& timeout--)  //Wait for the bus to be found by the master
    {
        delay_time(200);
    }
    if (((iic_p->STATUS) & (1<<6)) == 0)
    {
        return -2;
    }

    iic_p->INTCLR |= (1<<6);
    if((iic_p->STATUS) & (1<<2)){
        iic_p->INTCLR |= (1<<2);
    }
    iic_p->TXDR = buf[0];
    iic_p->CMD = CR_WRITE | CR_TB;

    int send_num = 0;
    for (;;) 
    {
        while(((iic_p->STATUS) & ((1<<2)|(1<<4))) == 0) 
        {
            //delay_time(200);
        }

        uint32_t status = iic_p->STATUS;

        if(status & (1<<2))//Send to 1 byte data
        {
            iic_p->INTCLR |= (1<<2);
            send_num++;
            if(status & (1<<14))
            {
                iic_p->CMD = CR_WRITE | CR_STOP | CR_TB;
                if(last_ack_flag != NULL)
                {
                    *last_ack_flag = 1; //NACK
                }
                break;
            }
            else
            {
                if(send_num <= count)
                {
                    iic_p->TXDR = buf[send_num];
                    iic_p->CMD = CR_WRITE | CR_TB;
                }
                else
                {
                    //All data collected
                    iic_p->CMD = CR_WRITE | CR_TB | CR_NACK;
                    break;
                }
            }
        }
        
        if(status & (1<<4)) //Stop signal received
        {
            iic_p->INTCLR |= (1<<4);
            iic_p->CMD = CR_STOP | CR_TB;
            return send_num;
        }
    }
    
    while(((iic_p->STATUS) & (1<<4)) == 0) 
    {
        //delay_time(200);
    }
    iic_p->INTCLR |= (1<<4);
    iic_p->CMD = CR_TB;
    return send_num;
}

/**
 * @brief iic Slave interrupt mode sends registration (passive start)
 * 
 * @param base IC number
 * @param slave_send_cb Interrupt sending callback function, which needs to be written by the user. This function will request the data to be sent and notify the sending ack and interrupt status.
 * @return int32_t 0: Registration successful Others: Registration abnormal 
 */
int32_t iic_slave_interrupt_send(iic_base_t base, slave_send_cb_t slave_send_cb)
{
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    
    iic_s->slave_send_cb = slave_send_cb;
    return 0;
}

/**
 * @brief iic Slave mode query mode reception
 * 
 * @param base IC number
 * @param buf Data buff to be received
 * @param count The number of data to be received
 * @return int32_t The number of successfully received data
 */
int32_t iic_slave_polling_recv(iic_base_t base, char *buf, int32_t count)
{
    bool skip = false;
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    int32_t timeout = iic_s->timeout;
    while((((iic_p->STATUS) & (1<<6)) == 0)&& timeout--)  //Wait for the bus to be found by the master
    {
        delay_time(200);
    }
    if (((iic_p->STATUS) & (1<<6)) == 0)
    {
        return -2;
    }

    iic_p->INTCLR |= (1<<6);
    iic_p->CMD = CR_TB;

    int recv_num = 0;
    for (;;) 
    {
        while(((iic_p->STATUS) & ((1<<1)|(1<<4))) == 0) 
        {
            //delay_time(200);
        }

        uint32_t status = iic_p->STATUS;
        if(status & (1<<1))//1 byte data received
        {
            iic_p->INTCLR |= (1<<1);

         
            if(skip)
            {
                 char dummy = iic_p->RXDR;
            }
            else
            {
                buf[recv_num] = iic_p->RXDR;
                #if IIC_DIRVER_DBG
                ci_logdebug(LOG_IIC_DRIVER,"recv---%d\n",buf[recv_num]);
                #endif
                recv_num++;
            }
            if(recv_num == count)
            {
                iic_p->CMD = CR_READ | CR_TB | CR_NACK;
                skip = true;
            }
            else
            {
                iic_p->CMD = CR_READ | CR_TB;
            }
        }
        
        if(status & (1<<4)) //Stop signal received
        {
            iic_p->INTCLR |= (1<<4);
            iic_p->CMD = CR_STOP | CR_TB;
            return recv_num;
        }
    }
}

/**
 * @brief iic Slave interrupt mode receives registration (passive start)
 * 
 * @param base IC number
 * @param slave_recv_cb The data receiving callback function needs to be implemented by the user. This function will pass in the received data and obtain the status of whether to continue receiving.
 * @return int32_t 0: Registration successful Others: Registration abnormal 
 */
int32_t iic_slave_interrupt_recv(iic_base_t base, slave_recv_cb_t slave_recv_cb)
{
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    iic_s->slave_recv_cb = slave_recv_cb;
    
    return 0;
}

#endif

int32_t iic_master_multi_transmission(iic_base_t base, uint16_t addr, multi_transmission_msg *msg, int msg_count)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }


    if(msg_count > 0)
    {
        int32_t timeout = iic_s->timeout;

        while ((iic_p->STATUS& SR_BUSY) && timeout--)
        {
            delay_time(10);
        }
        if (iic_p->STATUS & SR_BUSY)
        {
            return -2;
        }

        for(int i = 0; i < msg_count; i++)
        {
            char* buf = msg[i].buf;
            int count = msg[i].size;
            iic_multi_transmission_type type = msg[i].flag;
            int last = 0;
            if(i == msg_count-1)
            {
                last = 1;
            }
 
            iic_address(base,addr,type);
            iic_start(base);
            if((iic_s->errors & SR_ABITOR_LOST)||(iic_s->errors & SR_TRANS_ERR)||(iic_s->errors & SR_RXACK))
            {
                iic_stop(base);
                return i;   
            }
            if(type == IIC_M_WRITE)
            {
                msg[i].write_size = iic_sendbytes(base, (int8_t *)buf, count, last, NULL);
                if(msg[i].write_size != count)
                {
                    return i;
                }
            }
            else
            {
                msg[i].read_size = iic_readbytes(base, (int8_t *)buf, count, last);
                if(msg[i].read_size != count)
                {
                    return i;
                }
            }
        }
    }
    
    return msg_count;
}

/**
 * @brief iicInterrupt unified processing function
 * 
 * @param base IC number
 */
void IIC_IRQHandler(iic_base_t base)
{
    iic_register_t* iic_p = (iic_register_t*)base;
    iic_status_t *iic_s = &iic0_status;
    if(IIC0 == base)
    {
        iic_s = &iic0_status;
    }

    uint32_t intstat = iic_p->INTSTAT;
    uint32_t status = iic_p->STATUS;
    #if IIC_DIRVER_DBG
    ci_logdebug(LOG_IIC_DRIVER,"intstat 0x%x status 0x%x\n",intstat,status);
    #endif

    /* Handle exceptions */
    if(intstat & (1<<0))  //Timeout
    {
        iic_p->INTCLR |= (1<<0);
        iic_p->CMD = CR_STOP | CR_TB;
    }
    if(intstat & (1<<3))  //bus error
    {
        iic_p->INTCLR |= (1<<3);
        iic_p->CMD = CR_STOP | CR_TB;
    }
    if(intstat & (1<<5))  //bus arbitration lost
    {
        iic_p->INTCLR |= (1<<5);
        iic_p->CMD = CR_STOP | CR_TB;
    }
    /*if((status & 0x1ff) == 0)  
    {
        iic_p->INTCLR |= 0x1ff;
    }*/

    if(iic_s->is_master == 0)
    {
        if(intstat & (1<<6))  //The bus is found by the master
        {
            if((status & (1<<13)) == 0)
            {
                iic_s->is_slave_recv = 1;
            }
            else
            {
                iic_s->is_slave_recv = 0;
            }
        }
        
        if(iic_s->is_slave_recv == 1)
        {
            if(intstat & (1<<6))  //The bus is found by the master
            {
                iic_p->INTCLR |= (1<<6);
                
                if(intstat & (1<<2))
                {
                    iic_p->INTCLR |= (1<<2);
                }
                iic_p->CMD = CR_TB;
            }
            else if(intstat & (1<<1)) //1 byte data received
            {
                iic_p->INTCLR |= (1<<1);

                bool will_continue = false;
                #if IIC_INTERFACE_ELSE
                if(iic_s->slave_recv_cb != NULL)
                {
                    will_continue = iic_s->slave_recv_cb(iic_p->RXDR,false);
                }
                #endif
                if(!will_continue) 
                {
                    iic_p->CMD = CR_READ | CR_TB | CR_NACK;
                }
                else
                {
                    iic_p->CMD = CR_READ | CR_TB;
                }
            }
            else if(intstat & (1<<4)) //Stop signal received
            {
                iic_p->INTCLR |= (1<<4);
                #if IIC_INTERFACE_ELSE
                if(iic_s->slave_recv_cb != NULL)
                {
                    iic_s->slave_recv_cb(0,true);
                }
                #endif
                iic_p->CMD = CR_STOP | CR_TB;
                iic_s->is_slave_recv = -1;
            }
        }
        else if(iic_s->is_slave_recv == 0)
        {
            if(intstat & (1<<6))  //The bus is found by the master
            {
                iic_p->INTCLR |= (1<<6);
                if(intstat & (1<<2))
                {
                    iic_p->INTCLR |= (1<<2);
                }
                #if IIC_INTERFACE_ELSE
                char data = 0;
                if(iic_s->slave_send_cb != NULL)
                {
                    if(iic_s->slave_send_cb(&data, IIC_SENDSTATE_OK, IIC_ACKTYPE_ERR))
                    {
                        iic_p->TXDR = data;
                        iic_p->CMD = CR_WRITE | CR_TB;
                    }
                    else
                    {
                        iic_p->CMD = CR_WRITE | CR_TB | CR_NACK;
                    }
                }
                #endif
            }
            else if(intstat & (1<<2)) //Send 1 byte of data
            {
                iic_p->INTCLR |= (1<<2);
                #if IIC_INTERFACE_ELSE
                char data = 0;
                if(iic_s->slave_send_cb != NULL)
                {
                    if(iic_s->slave_send_cb(&data, IIC_SENDSTATE_OK, (IIC_AckType)((status & (1<<14))>>14)))
                    {
                        iic_p->TXDR = data;
                        iic_p->CMD = CR_WRITE | CR_TB;
                    }
                    else
                    {
                        iic_p->CMD = CR_WRITE | CR_TB | CR_NACK;
                    }
                }
                else
                #endif
                {
                    iic_p->CMD = CR_WRITE | CR_TB | CR_NACK;
                }
            }
            else if(intstat & (1<<4)) //Stop signal received
            {
                iic_p->INTCLR |= (1<<4);
                iic_p->CMD = CR_STOP | CR_TB;
                #if IIC_INTERFACE_ELSE
                if(iic_s->slave_send_cb != NULL)
                {
                    iic_s->slave_send_cb(NULL, IIC_SENDSTATE_STOP, IIC_ACKTYPE_ERR);
                }
                #endif
                iic_s->is_slave_recv = -1;
            }
        }
        else
        {
            iic_p->INTCLR = 0x7f;
        }
    }
    else
    {
        #if IIC_INTERFACE_ELSE
        if(iic_s->master_send_cb != NULL)
        {
            if(intstat & (1<<2))  //Successfully sent 1byte data
            {
                iic_p->INTCLR |= (1<<2);
                if(status & (1<<14))  // NACK received
                {
                    iic_p->CMD = CR_STOP | CR_TB;
                    if(iic_s->master_send_cb != NULL)
                    {
                        iic_s->master_send_cb(NULL, IIC_SENDSTATE_NOTIFY, (IIC_AckType)((status & (1<<14))>>14));
                    }
                }
                else
                {
                    char txdata = 0;
                    bool vaild_data = false;
                    if(iic_s->master_send_cb != NULL)
                    {
                        vaild_data = iic_s->master_send_cb(&txdata, IIC_SENDSTATE_OK, (IIC_AckType)((status & (1<<14))>>14));
                    }
                    if(vaild_data)
                    {
                        iic_p->TXDR = txdata;
                        iic_p->CMD = CR_WRITE | CR_TB;
                    }
                    else
                    {
                        iic_p->CMD = CR_STOP | CR_TB;
                    }
                }
            }
            else if(intstat & (1<<4)) //Stop signal received
            {
                iic_p->INTCLR |= (1<<4);
                iic_p->CMD = CR_STOP | CR_TB;
                if(iic_s->master_send_cb != NULL)
                {
                    iic_s->master_send_cb(NULL, IIC_SENDSTATE_STOP, IIC_ACKTYPE_ERR);
                }
            }
        }
        else if (iic_s->master_recv_cb != NULL)
        {
            if(intstat & (1<<2))  //Send to 1 byte address 
            {
                iic_p->INTCLR = (1 << 2);
                iic_p->CMD = CR_READ | CR_TB;
            }
            else if(intstat & (1<<1))  //1 byte data received
            {
                iic_p->INTCLR = (1 << 1);
                if(status & (1<<14))
                {
                    iic_p->CMD = CR_STOP | CR_READ | CR_TB;
                }
                else
                {
                    bool will_continue = false;
                    if(iic_s->master_recv_cb != NULL)
                    {
                        will_continue = iic_s->master_recv_cb(iic_p->RXDR,false);
                    }
                    if(!will_continue) 
                    {
                        iic_p->CMD = CR_READ | CR_TB | CR_NACK;
                    }
                    else
                    {
                        iic_p->CMD = CR_READ | CR_TB;
                    }
                }
            }
            else if(intstat & (1<<4)) //Stop signal received
            {
                iic_p->INTCLR |= (1<<4);
                iic_p->CMD = CR_STOP | CR_TB;
                if(iic_s->master_recv_cb != NULL)
                {
                    iic_s->master_recv_cb(iic_p->RXDR,true);
                }
            }
        }
        else
        #endif
        {
            iic_p->INTCLR = 0x7f;
        }
    }
}


void IIC0_IRQHandler(void){
    IIC_IRQHandler(IIC0);
}


/***************************************** Compatible with old driver interfaces **************************************************/
/**
 * @brief I2C Send data
 *
 * @param client : Corresponding SLAVE device attributes of I2C transmission data
 * @param buf : Send data buffer pointer
 * @param count : Number of data bytes sent
 *
 * @return int32_t : count Number of data bytes successfully sent, -1 for timeout, -2 for error
 */
int32_t i2c_master_only_send(char slave_ic_address, const char *buf, int32_t count)
{
    int32_t ret = -1;
    iic_base_t base = IIC0;

    multi_transmission_msg msg = {
        .buf = (char *)buf,
        .size = count,
        .flag = IIC_M_WRITE,
    };
    ret = iic_master_multi_transmission(base,slave_ic_address,&msg,1);
    return ret;
}


/**
 * @brief I2C Send and receive data
 *
 * @param client : Corresponding SLAVE device attributes of I2C transmission data
 * @param buf : Send/receive data buffer pointer
 * @param send_len : Number of data bytes sent
 * @param rev_len : Number of data bytes received
 *
 * @return int32_t : rev_len Number of received data, -2 error
 */
int32_t i2c_master_send_recv(char slave_ic_address, char *buf, int32_t send_len, int32_t rev_len)
{
    int32_t ret = -1;
    iic_base_t base = IIC0;

    multi_transmission_msg msg[2] = {
        {
            .buf = buf,
            .size = send_len,
            .flag = IIC_M_WRITE,
        },
        {
            .buf = buf,
            .size = rev_len,
            .flag = IIC_M_READ,
        }
    };
    ret = iic_master_multi_transmission(base,slave_ic_address,msg,2);
    return ret;
}


/**
 * @brief I2C receive data
 *
 * @param client : Corresponding SLAVE device attributes of I2C transmission data
 * @param buf : Send/receive data buffer pointer
 * @param send_len : Number of data bytes sent
 * @param rev_len : Number of data bytes received
 *
 * @return int32_t : rev_len Number of received data, -2 error
 */
int32_t i2c_master_only_recv(char slave_ic_address, char *buf, int32_t rev_len)
{
    int32_t ret = -1;
    iic_base_t base = IIC0;

    multi_transmission_msg msg = {
        .buf = buf,
        .size = rev_len,
        .flag = IIC_M_READ,
    };
    ret = iic_master_multi_transmission(base,slave_ic_address,&msg,1);
    return ret;
}
