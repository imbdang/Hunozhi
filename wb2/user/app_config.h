#ifndef _USER_CONFIG_H_
#define _USER_CONFIG_H_

#include <stdio.h>
#include <stdlib.h>
#include <blog.h>

/* 1: os_trace log on UART0 TX GPIO16 (third_party/debugger) */
#define DEBUG_ENABLE 1
#define AIIO_WDT_TIMEOUT_MS 60000U

/* config for type of device, that will be used to parse json message */
#define EXTRAS 1514
#define FIRMWARE_VERSION "261103"
#define FIRMWARE_VERSION_NUMBER 240702

#ifndef BUILD_TEST
#define BUILD_TEST 0 // 1 dev, 0 release
#endif

/* Info server: plain HTTP GET that returns the MQTT broker (host, port, user, pass) */
#define WEB_SERVER "infoserver.hunonicpro.com"
#define WEB_PORT "80"

/* Audio file server: plain HTTP GET of an MP3 played by the CI13162 (UART cmd 30/31/32) */
#define AUDIO_SERVER "192.168.9.105"
#define AUDIO_PORT "8000"
#define AUDIO_PATH "/test.mp3"
#define AUDIO_FILE_MAX_SIZE (64U * 1024U)

#endif /*_USER_CONFIG_H_*/
