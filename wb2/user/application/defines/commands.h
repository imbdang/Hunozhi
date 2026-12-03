#ifndef _COMMANDS_H_
#define _COMMANDS_H_

/* ===================================================================
 *  MQTT / BLE app commands: {"<device type>":<mqtt_cmd_t>, ...}
 * =================================================================== */
typedef enum
{
    MQTT_CMD_BLE_DISCOVER     = 35,
    MQTT_CMD_BLE_AUTHEN       = 36,
    MQTT_CMD_GET_INFO         = 105,
    MQTT_CMD_REMOVE_DEVICE    = 123,
    MQTT_CMD_SET_WIFI         = 128,
    MQTT_CMD_SET_STATIC_IP    = 132,
    MQTT_CMD_BACKUP_DB        = 151,
    MQTT_CMD_VOLUME_SET       = 225,
    MQTT_CMD_VOLUME_GET       = 226,
    MQTT_CMD_CHANGE_DEVICE_ID = 322,
    MQTT_CMD_SET_MQTT_INFO    = 990,
} mqtt_cmd_t;

/* ===================================================================
 *  BLE config commands: {"cmd":<ble_cmd_t>, ...}
 * =================================================================== */
typedef enum
{
    BLE_CMD_CONFIG_STEP1 = 1,
    BLE_CMD_CONFIG_STEP2 = 3,
} ble_cmd_t;

#endif /* _COMMANDS_H_ */
