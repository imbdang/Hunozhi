#ifndef _RESPONSE_H_
#define _RESPONSE_H_

/* Voice prompts played by id ([id]*.mp3 in voice.bin). */
typedef enum
{
    RESP_WAKE_1          =  1,   /* wake */
    RESP_BEEP            = 1000, /* volume changed by CMD_VOLUME */
} resp_id_t;

#endif /* _RESPONSE_H_ */
