include $(BL60X_SDK_PATH)/components/network/ble/ble_common.mk

# Component Makefile
#
## These include paths would be exported to project level
COMPONENT_ADD_INCLUDEDIRS := m_database \
                             m_led_stt \
                             m_mqtt \
                             m_wifi \
                             m_ble \
                             m_http \
                             m_event_driven \
                             m_ci13162

## not be exported to project level
COMPONENT_PRIV_INCLUDEDIRS :=

## This component's src
COMPONENT_SRCS := m_database/m_database.c \
                  m_database/flash_api.c \
                  m_database/easyflash_common.c \
                  m_led_stt/m_led_stt.c \
                  m_mqtt/m_mqtt_client_props.c \
                  m_mqtt/m_mqtt_client_method.c \
                  m_http/tcp_server.c \
                  m_http/m_http_client.c \
                  m_http/m_http_server.c \
                  m_http/m_http_services.c \
                  m_wifi/m_wifi_ap.c \
                  m_wifi/m_wifi_station.c \
                  m_wifi/m_wf_ap_config.c \
                  m_wifi/m_wf_ble_cfg.c \
                  m_wifi/m_wf_scan.c \
                  m_wifi/m_wifi.c \
                  m_ble/m_ble.c \
                  m_ble/my_ble.c \
                  m_event_driven/event_apconfig.c \
                  m_event_driven/event_smartconfig.c \
                  m_event_driven/event_device_active.c \
                  m_event_driven/event_driven.c \
                  m_ci13162/aiio_ci13162_uart.c

COMPONENT_OBJS := $(patsubst %.c,%.o, $(COMPONENT_SRCS))

COMPONENT_SRCDIRS := $(COMPONENT_ADD_INCLUDEDIRS)
