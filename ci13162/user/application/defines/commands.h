#ifndef _COMMANDS_H_
#define _COMMANDS_H_

/* ===================================================================
 *  Voice commands: 命令词ID in cmd_info sheet <0>cmd
 * =================================================================== */
typedef enum
{
    /* Wake words. They are handled by the application wake path. */
    CMD_HAY_HU_NO_NICH              = 1,
    CMD_XIN_CHAO_HU_NO_NICH         = 2,
    CMD_HAY_HU_NO                   = 3,
    CMD_XIN_CHAO_HU_NO              = 4,
    CMD_HU_NO_OI                    = 5,
    CMD_HU_NO_NICH_OI               = 6,
} cmd_id_t;

/* ===================================================================
 *  UART0 commands: {"cmd":<command_type_t>,"data":[...]}
 * =================================================================== */
typedef enum
{
    CMD_RESET         = 0,
    CMD_VER           = 3,
    CMD_VOLUME        = 8,
    CMD_VOLUME_INFO   = 9,      /* [level, result, muted] */
    CMD_VOLUME_GET    = 11,
    CMD_WAKE          = 22,     /* chip: [cmd_id 1..6] a wake word was heard */
    CMD_AUDIO_START   = 30,     /* MCU: [s0..s3] mp3 size, u32 LE; chip pulls and plays it */
    CMD_AUDIO_REQ     = 31,     /* chip: [n0,n1] u16 LE 1..1024; MCU replies n raw bytes, no frame */
    CMD_AUDIO_END     = 32,     /* chip: [] all bytes received and playback finished */
    CMD_LOG           = 205,    /* MCU: [] or [0/1]          chip: [on], state on the log wire (PA2) */
} command_type_t;

/* CMD_VOLUME data: [1..7] level, [8] mute, [9] unmute */
typedef enum
{
    VOLUME_ACTION_MUTE   = 8,
    VOLUME_ACTION_UNMUTE = 9,
} volume_action_t;

typedef enum
{
    VOLUME_RESULT_REJECTED = 0,
    VOLUME_RESULT_ACCEPTED = 1,
} volume_result_t;

#endif /* _COMMANDS_H_ */
