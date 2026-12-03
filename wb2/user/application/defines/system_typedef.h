#ifndef CJSON_KEYWORD_H__
#define CJSON_KEYWORD_H__

#include "app_config.h"
#include "debugger.h"
#include <stdint.h>

#define BRAND "Gavit"

#define CJSON_KEY_ACTION "action"
#define CJSON_KEY_ACT_ID "act_id"
#define CJSON_KEY_USER_ID "u"
#define CJSON_KEY_MAC_ADDRESS "mac"
#define CJSON_KEY_ID_DEVICE "id"
#define CJSON_KEY_IP "ip"
#define CJSON_KEY_SSID "ssid"
#define CJSON_KEY_PASS "pass"
#define CJSON_KEY_AES_KEY "key"
#define CJSON_KEY_AES_IV "iv"
#define CJSON_KEY_BACKUP "backup"
/* JSON KEY USE FOR CONFIGURATION PROCESSING */
#define CJSON_KEY_SERVER "server"
#define CJSON_KEY_S_PORT "port"
#define CJSON_KEY_S_USER "user"
#define CJSON_KEY_S_PASS "pass"
#define CJSON_KEY_TOPIC_PUB "pub"
#define CJSON_KEY_TOPIC_SUB "sub"

#define CJSON_KEY_AP_USER_ID "uid"
#define CJSON_KEY_TIMESTAMP "timestamp"

#define CJSON_KEY_OTP "otp"

#define DEFAULT_AES_KEY "0000000000000000"
#define DEFAULT_AES_IV "0000000000000000"

#define SIZEOF_ARRAY(array) (sizeof(array) / sizeof(array[0]))

typedef enum
{
    VOICEBOX = 0, // Hộp điều khiển giọng nói voiceboxv1
} device_type_t;

extern uint32_t device_type;
extern char *gs_dev_type[];

typedef enum
{
    SRC_ACTION_USER = 0,
    SRC_ACTION_DEVICE = 1,
} src_action_t;

typedef enum
{
    RESULT_SUCCESS = 1,
} result_t;

typedef enum
{
    LOW = 0,
    HIGH = !LOW,
} state_t;

typedef enum
{
    WIFI_IDLE = 0,
    WIFI_STATION,
    WIFI_SOFT_AP,
} m_wifi_mode_t;

typedef enum
{
    TRANSMIT_INVALID = 0,
    BLE_MSG,
    MQTT_MSG
} method_trasmit_t;

#define DATA_MAX_LEN 2048

typedef struct
{
    char data[DATA_MAX_LEN];
    uint32_t length;
    uint8_t method_trasmit;
} m_data_t;

#define BLE_DATA_MAX_LEN 256

typedef struct
{
    char data[BLE_DATA_MAX_LEN];
    uint32_t length;
    uint8_t method_trasmit;
} m_ble_data_t;

typedef enum
{
    M_WIFI_START = 0,
    M_WIFI_NOT_CFG,
    M_WIFI_DISCONNECT,
    M_WIFI_CONNECTED,
    M_WIFI_CONNECTING,
    M_WIFI_SMARTCONFIG,
    M_WIFI_WAIT_SMARTCONFIG_DONE,
    M_WIFI_APCONFIG,
    M_WIFI_WAIT_APCONFIG_DONE,
    M_WIFI_APCONFIG_DONE,
    M_WIFI_CONFIG_DONE,
    M_WIFI_WAIT_EVENT,
    M_WIFI_GET_MQTT,
    M_WIFI_CONN_MQTT,
    M_WIFI_MQTT_CONNECTING,
    M_WIFI_DEV_ACTIVE,
} m_state_t;

typedef enum
{
    SIG_NONE = 0,
    SIG_SMART_CFG,
    SIG_SMART_CFG_DONE,
    SIG_AP_CFG,
    SIG_AP_CFG_DONE,
    SIG_WIFI_DISCONNECT,
    SIG_WIFI_CONNECTED,
    SIG_MQTT_GOT_INFO,
    SIG_MQTT_GET_INFO_FAIL,
    SIG_MQTT_CONNECTED,
    SIG_MQTT_DISCONNECTED,
} m_signal_t;

typedef struct
{
    m_state_t context;
    m_signal_t signal;
    m_state_t next_state;
    void (*signal_handler_cb)(void *arg);
} m_state_transmit_t;

#define APP_BTN_HOLD_EVENT_5S (5000)
#define APP_BTN_HOLD_EVENT_15S (15000)

#endif /* CJSON_KEYWORD_H__ */