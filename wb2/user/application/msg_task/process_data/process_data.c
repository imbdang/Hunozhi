#include "process_data.h"
#include "aiio_ci13162_uart.h"

#include <string.h>

#include "cJSON.h"
#include "base64.h"
#include "m_database.h"
#include "app_config.h"
#include "m_mqtt.h"
#include "system_typedef.h"
#include "m_ble.h"
#include "m_wf_ble_cfg.h"
#include "hardware.h"

#include "aes_cbc128.h"

#include <FreeRTOS.h>
#include <task.h>

#include "m_http_services.h"
#include "bl_sys.h"
#include "event_driven.h"
#include "flash_api.h"
#include "app_volume.h"
#include "commands.h"

char respond[512];
uint8_t last_reason_reset = 0;
extern char key[16], iv[16];
static int previous_otp;

static void app_startup_message(void);
static void app_get_info(cJSON *jsRoot);
static void app_set_wifi(cJSON *jsRoot);
static void app_set_static_ip(cJSON *jsRoot);
static void app_remove_device(cJSON *jsRoot);
static void app_backup_db(cJSON *jsRoot);
static void app_set_mqtt_info(cJSON *jsRoot);

// ble
static void ble_config_step1(cJSON *jsRoot);
static void ble_config_step2(cJSON *jsRoot);
static void app_ble_discover(cJSON *js_root);
static void app_ble_authen_connection(cJSON *js_root);

static void app_change_device_id(cJSON *js_root);

wswitch_handler_t array_handler[] = {
    {app_change_device_id, MQTT_CMD_CHANGE_DEVICE_ID},
    {app_set_mqtt_info, MQTT_CMD_SET_MQTT_INFO},
    {app_get_info, MQTT_CMD_GET_INFO},
    {app_remove_device, MQTT_CMD_REMOVE_DEVICE},
    {app_set_wifi, MQTT_CMD_SET_WIFI},
    {app_set_static_ip, MQTT_CMD_SET_STATIC_IP},
    {app_backup_db, MQTT_CMD_BACKUP_DB},

    {app_ble_discover, MQTT_CMD_BLE_DISCOVER},
    {app_ble_authen_connection, MQTT_CMD_BLE_AUTHEN},

    /* voicebox */
    {app_volume_set, MQTT_CMD_VOLUME_SET},
    {app_volume_get, MQTT_CMD_VOLUME_GET},
};

wswitch_handler_t array_ble_handler[] = {
    {ble_config_step1, BLE_CMD_CONFIG_STEP1},
    {ble_config_step2, BLE_CMD_CONFIG_STEP2},
};

void app_send_data(char *data, uint32_t length)
{
    m_mqtt_get_instance()._mqtt_publish(data, length);
    ble_send_data(data, length);
}

void app_send_offline_message(uint8_t src)
{
    memset(respond, 0, sizeof(respond));
    sprintf(respond, "{\"%s\":1000,\"offline\":\"device offline\", \"src\": %d}", gs_dev_type[device_type], src);
    m_mqtt_get_instance()._mqtt_publish_directly(respond, strlen(respond));
    vTaskDelay(pdMS_TO_TICKS(200));
}

static void app_startup_message(void)
{
    m_device_t app_databse = m_db_get_instance()->_m_device;
    static uint32_t num_send = 0;
    m_wifi_get_instance().wifi_sync_rssi_cb();
    /* respond server here */
    memset(respond, 0, sizeof(respond));

    uint8_t vol = 0;
    uint8_t mac_bt[6] = {0};
    int32_t vol_ret = aiio_ci13162_uart_get_volume(&vol);
    uint8_t vol_val = (vol_ret == 0) ? vol : 7U;
    m_ble_get_mac_addr(mac_bt);

    sprintf(respond,
            "{\"%s\":100,\"reason\":%lu,\"id\":\"%s\",\"ver\":%s,\"voice_ver\":%lu,"
            "\"ssid\":\"%s\",\"streng\":%d,\"ip\":\"%s\",\"vermqtt\":%lu,"
            "\"volume\":%u,"
            "\"mac_bt\":\"%02x:%02x:%02x:%02x:%02x:%02x\"}",
            gs_dev_type[device_type],
            num_send * 100U + last_reason_reset * 10U + (uint32_t)bl_sys_rstinfo_get_hun(),
            m_db_get_instance()->_get_dev_id(),
            FIRMWARE_VERSION,
            (unsigned long)aiio_ci13162_uart_get_voice_version(),
            app_databse._wifi_info->_ssid,
            app_databse._wifi_info->_rssi,
            app_databse._wifi_info->_ip,
            app_databse._mqtt_info->vermqtt,
            vol_val,
            mac_bt[0], mac_bt[1], mac_bt[2], mac_bt[3], mac_bt[4], mac_bt[5]);

    num_send++;

    m_mqtt_get_instance()._mqtt_publish(respond, strlen(respond));
}

extern char temp1[512];
extern char temp2[512];
extern bool save_mqtt_info(char *json);
static void app_set_mqtt_info(cJSON *js_Root)
{
    uint8_t result = 0;
    cJSON *jsType;
    uint32_t type = 990;

    if (!js_Root)
    {
        return;
    }

    jsType = cJSON_GetObjectItem(js_Root, gs_dev_type[device_type]);
    if (jsType == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    type = jsType->valueint;

    cJSON *jsGetObject = cJSON_GetObjectItem(js_Root, "data");
    if (!jsGetObject)
    {
        os_trace("Get JSON data message fail\n");
        goto RESPONSE;
    }
    memset(temp1, 0, sizeof(temp1));
    snprintf(temp1, sizeof(temp1), "%s", jsGetObject->valuestring);

    /* Decode base64: @temp1: input-data, @temp2: output-data */
    uint16_t base64_len;
    memset(temp2, 0, sizeof(temp2));
    base64_len = b64_decode((uint8_t *)temp1, strlen(temp1), (uint8_t *)temp2);

    /* Decode AES:  @temp2: input-data, @temp1: output-data */
    size_t real_msg_len = 0;
    memset(temp1, 0, sizeof(temp1));
    aes_cbc128_init((uint8_t *)key, (uint8_t *)iv);
    if (aes_cbc128_decrypt((uint8_t *)temp2, base64_len, (uint8_t *)temp1, &real_msg_len) != AES_SUCCESS)
    {
        goto RESPONSE;
    }

    /* save */
    printf("mqtt_info[%d]: [%s]\r\n", strlen(temp1), temp1);
    if (save_mqtt_info(temp1))
    {
        result = 1;
    }

RESPONSE:
    /* respond server here */
    memset(respond, 0, sizeof(respond));
    sprintf(respond, "{\"%s\":%ld, \"result\":%d}", gs_dev_type[device_type], type, result);
    m_mqtt_get_instance()._mqtt_publish(respond, strlen(respond));
}

/* 105 */
static void app_get_info(cJSON *jsRoot)
{
    uint32_t type = 0;

    cJSON *jsType = cJSON_GetObjectItem(jsRoot, gs_dev_type[device_type]);
    if (jsType == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        return;
    }
    type = jsType->valueint;

    /* respond server here */
    m_device_t app_databse = m_db_get_instance()->_m_device;

    m_wifi_get_instance().wifi_sync_rssi_cb();

    /* respond server here */
    memset(respond, 0, sizeof(respond));

    uint8_t vol = 0;
    uint8_t mac_bt[6] = {0};
    int32_t vol_ret = aiio_ci13162_uart_get_volume(&vol);
    uint8_t vol_val = (vol_ret == 0) ? vol : 7U;
    m_ble_get_mac_addr(mac_bt);

    sprintf(respond,
            "{\"%s\":%ld,\"u\":0,\"id\":\"%s\",\"ver\":%s,\"voice_ver\":%lu,"
            "\"extras\":%d,\"ssid\":\"%s\",\"streng\":%d,\"ip\":\"%s\","
            "\"volume\":%u,"
            "\"mac_bt\":\"%02x:%02x:%02x:%02x:%02x:%02x\"}",
            gs_dev_type[device_type], (long)type,
            m_db_get_instance()->_get_dev_id(), FIRMWARE_VERSION,
            (unsigned long)aiio_ci13162_uart_get_voice_version(), EXTRAS,
            app_databse._wifi_info->_ssid,
            app_databse._wifi_info->_rssi,
            app_databse._wifi_info->_ip,
            vol_val,
            mac_bt[0], mac_bt[1], mac_bt[2], mac_bt[3], mac_bt[4], mac_bt[5]);

    app_send_data(respond, strlen(respond));
}

/* {"TYPE":128, "ssid":"Wifi Name", "pass":"Wifi Password", "u":uid} */
static void app_set_wifi(cJSON *jsRoot)
{
    uint8_t result = 0;
    cJSON *jsType, *jsU, *jsSsid, *jsPass;
    uint32_t type = 0, uid = 0;
    char *ssid = NULL, *pass = NULL;

    jsType = cJSON_GetObjectItem(jsRoot, gs_dev_type[device_type]);
    if (jsType == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    type = jsType->valueint;

    jsU = cJSON_GetObjectItem(jsRoot, CJSON_KEY_USER_ID);
    if (jsU == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    uid = jsU->valueint;

    jsSsid = cJSON_GetObjectItem(jsRoot, CJSON_KEY_SSID);
    if (jsSsid == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    ssid = jsSsid->valuestring;

    jsPass = cJSON_GetObjectItem(jsRoot, CJSON_KEY_PASS);
    if (jsPass == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    pass = jsPass->valuestring;

    /* implement */
    m_wifi_get_instance().wifi_change_wifi_cb(ssid, pass);
    m_db_get_instance()->_request_sync_db(BIT_FLAG_SYNC_WIFI);

RESPONSE:
    /* respond server here */
    memset(respond, 0, sizeof(respond));
    sprintf(respond,
            "{\"%s\":%ld, \"ssid\":\"%s\", \"pass\":\"%s\", \"u\": %ld, "
            "\"result\": %d}",
            gs_dev_type[device_type], type, ssid, pass, uid, result);
    m_mqtt_get_instance()._mqtt_publish(respond, strlen(respond));
}

/* {"TYPE":132, "ip":"192.168.1.100"} */
static void app_set_static_ip(cJSON *jsRoot)
{
    uint8_t result = 0;
    cJSON *jsType, *jsU, *jsIp;
    uint32_t type = 0, uid = 0;
    char *ip = "";

    jsType = cJSON_GetObjectItem(jsRoot, gs_dev_type[device_type]);
    if (jsType == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    type = jsType->valueint;

    jsU = cJSON_GetObjectItem(jsRoot, CJSON_KEY_USER_ID);
    if (jsU == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    uid = jsU->valueint;

    jsIp = cJSON_GetObjectItem(jsRoot, CJSON_KEY_IP);
    if (jsIp == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    ip = jsIp->valuestring;

    /* implement here */
    result = 1;

RESPONSE:
    /* respond server here */
    memset(respond, 0, sizeof(respond));
    sprintf(respond, "{\"%s\":%ld, \"u\": %ld, \"ip\":\"%s\", \"result\": %d}",
            gs_dev_type[device_type], type, uid, ip, result);
    m_mqtt_get_instance()._mqtt_publish(respond, strlen(respond));
}

/* {"TYPE":123, "u":uid} */
static void app_remove_device(cJSON *jsRoot)
{
    uint8_t result = 0;
    cJSON *jsType, *jsU;
    uint32_t type = 0, uid = 0;

    jsType = cJSON_GetObjectItem(jsRoot, gs_dev_type[device_type]);
    if (jsType == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    type = jsType->valueint;

    jsU = cJSON_GetObjectItem(jsRoot, CJSON_KEY_USER_ID);
    if (jsU == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    uid = jsU->valueint;

    /* implement here */
    app_send_offline_message(2);
    /* factory reset database */
    m_db_get_instance()->_reset_db_cb();
    m_wifi_get_instance().start_smart_config_cb();
    result = 1;

RESPONSE:
    /* respond server here */
    memset(respond, 0, sizeof(respond));
    sprintf(respond, "{\"%s\":%ld, \"u\":%ld, \"result\": %d}",
            gs_dev_type[device_type], type, uid, result);
    m_mqtt_get_instance()._mqtt_publish(respond, strlen(respond));
}

/* {"TYPE":151, "u":uid, “backup”: 1} */
static void app_backup_db(cJSON *jsRoot)
{
    uint8_t result = 0;
    cJSON *jsType, *jsU, *jsBackup;
    uint32_t type = 0, uid = 0, backup = 0;

    os_trace("Back up database handler\n");

    jsType = cJSON_GetObjectItem(jsRoot, gs_dev_type[device_type]);
    if (jsType == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    type = jsType->valueint;

    jsU = cJSON_GetObjectItem(jsRoot, CJSON_KEY_USER_ID);
    if (jsU == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    uid = jsU->valueint;

    jsBackup = cJSON_GetObjectItem(jsRoot, CJSON_KEY_BACKUP);
    if (jsBackup == NULL)
    {
        os_trace("Get JSON type mqtt message fail\n");
        goto RESPONSE;
    }
    backup = jsBackup->valueint;

    /* implement here */
    m_db_get_instance()->_backup_db_cb();

    result = 1;

RESPONSE:
    /* respond server here */
    memset(respond, 0, sizeof(respond));
    sprintf(respond, "{\"%s\":%ld, \"u\":%ld, \"backupt\": %ld, \"result\":%d}",
            gs_dev_type[device_type], type, uid, backup, result);
    m_mqtt_get_instance()._mqtt_publish(respond, strlen(respond));
}

/*
    @jsRoot: will be NULL, not required
*/
static void ble_config_step1(cJSON *jsRoot)
{
    m_ble_config_step1();
}

/* {"cmd":3,"pub":"u/15/HUN167291413297wswitch2vN1/1673509108/ok",
    "sub":"u/15/HUN167291413297wswitch2vN1/1673509108",
    "ssid":"RD HUNONIC 1","pass":"66668888"} */
static void ble_config_step2(cJSON *jsRoot)
{
    ble_cfg_parse_data(jsRoot);

    m_ble_config_step2();
}

/* 35 */
void app_ble_discover(cJSON *js_root)
{
    /* check online */
    if (dev_is_doing_config())
    {
        return;
    }
    uint32_t cmd = 35;
    uint32_t uid = 0;
    cJSON *js_val = NULL;

    js_val = cJSON_GetObjectItem(js_root, CJSON_KEY_USER_ID);
    if (js_val == NULL)
    {
        os_trace("get uid fail \r\n");
        return;
    }
    uid = js_val->valueint;

    /* generate OTP with 6 digit */
    previous_otp = rand() % 1000000;
    os_trace(" otp generated: %d\r\n", previous_otp);

    memset(respond, 0, sizeof(respond));
    sprintf(respond, "{\"%s\":%ld, \"u\":%ld, \"otp\": %d}",
            gs_dev_type[device_type], cmd, uid, previous_otp);

    ble_send_data(respond, strlen(respond));
}

/* 36 */
void app_ble_authen_connection(cJSON *js_root)
{
    uint32_t cmd = 36;
    uint32_t uid = 0;
    int opt = 0;
    cJSON *js_val = NULL;

    js_val = cJSON_GetObjectItem(js_root, CJSON_KEY_USER_ID);
    if (js_val == NULL)
    {
        os_trace("get uid fail \r\n");
        return;
    }
    uid = js_val->valueint;

    js_val = cJSON_GetObjectItem(js_root, CJSON_KEY_OTP);
    if (js_val == NULL)
    {
        os_trace("get opt fail \r\n");
        return;
    }
    opt = js_val->valueint;

    /* compare OTP */
    if (previous_otp != opt)
    {
        os_trace("wrong otp \r\n");
        return;
    }

    memset(respond, 0, sizeof(respond));
    sprintf(respond, "{\"%s\":%ld, \"u\":%ld, \"otp\": %d}",
            gs_dev_type[device_type], cmd, uid, previous_otp);

    ble_send_data(respond, strlen(respond));
}

void app_change_device_id(cJSON *js_root)
{
    cJSON *js_val = NULL;
    char *dev_id_str = NULL;

    js_val = cJSON_GetObjectItem(js_root, "dev_id");
    if (js_val == NULL)
    {
        os_trace("get device id fail \r\n");
        return;
    }
    dev_id_str = js_val->valuestring;

    flash_write_device_id((void *)(dev_id_str), strlen(dev_id_str));
}

void process_data_dispatch(cJSON *jsRoot)
{
    char *root_type = NULL;
    cJSON *jsType = NULL;

    root_type = gs_dev_type[device_type];
    jsType = cJSON_GetObjectItem(jsRoot, root_type);
    if (jsType == NULL)
    {
        root_type = "cmd";
        jsType = cJSON_GetObjectItem(jsRoot, root_type);
        if (jsType == NULL)
        {
            os_trace("Parse JSON get type fail '%s'\n", root_type);
            return;
        }
        uint32_t cmd = jsType->valueint;
        uint32_t arr_size = sizeof(array_ble_handler) / sizeof(array_ble_handler[0]);
        os_trace("arr_size_ble: %lu\r\n", arr_size);
        for (uint32_t i = 0; i < arr_size; i++)
        {
            if (array_ble_handler[i]._cmd_number == cmd)
            {
                os_trace("_cmd_number: %ld\r\n", cmd);
                array_ble_handler[i]._handler(jsRoot);
                break;
            }
        }
    }
    else
    {
        uint32_t cmd = jsType->valueint;
        uint32_t arr_size = sizeof(array_handler) / sizeof(array_handler[0]);
        os_trace("arr_size_mqtt: %lu\r\n", arr_size);
        for (uint32_t i = 0; i < arr_size; i++)
        {
            if (array_handler[i]._cmd_number == cmd)
            {
                os_trace("_cmd_number: %ld\r\n", cmd);
                array_handler[i]._handler(jsRoot);
                break;
            }
        }
    }
}

void process_data_init(void)
{
    m_mqtt_command_startup_register_handler(app_startup_message);
}
