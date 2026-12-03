#include <stdio.h>
#include <FreeRTOS.h>
#include <task.h>
#include <lwip/sockets.h>
#include <lwip/netdb.h>
#include <lwip/tcp.h>
#include <lwip/err.h>
#include <cli.h>
#include <blog.h>
#include "errno.h"

#include "cJSON.h"
#include "system_typedef.h"
#include "aes_cbc128.h"
#include "base64.h"
#include "bl_sys.h"
#include "event_driven.h"
#include "hardware.h"
#include "m_mqtt.h"

#define HTTP_REQUEST_LEN 512
#define HTTP_RESP_LEN 700
#define MQTT_INFO_LEN 512
#define HTTP_FILE_REQUEST_LEN 128
#define HTTP_FILE_HEADER_LEN 512

static uint8_t g_req_get_mqtt_info = 0;
static uint32_t s_time_get = 0;
extern char s_device_id[64];
extern char *gs_dev_type[];
extern uint32_t device_type;
extern char key[16], iv[16];

extern bool save_mqtt_info(char *json);
extern void signal_post(m_signal_t sig);

void http_get(char *url, char *output)
{
    char request[HTTP_REQUEST_LEN];
    memset(request, 0, sizeof(request));
    sprintf(request,
            "GET %s HTTP/1.0\r\n"
            "Host: %s \r\n"
            "User-Agent: hunonic wb2\r\n"
            "\r\n",
            url, WEB_SERVER);

    const struct addrinfo hints = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
    };
    struct addrinfo *res;
    struct in_addr *addr;
    int s, r;

    int err = getaddrinfo(WEB_SERVER, WEB_PORT, &hints, &res);
    if (err != 0 || res == NULL)
    {
        os_trace("DNS lookup failed err=%d res=%p\r\n", err, res);
        return;
    }

    addr = &((struct sockaddr_in *)res->ai_addr)->sin_addr;
    os_trace("DNS lookup succeeded. IP=%s\r\n", inet_ntoa(*addr));

    s = socket(res->ai_family, res->ai_socktype, 0);
    if (s < 0)
    {
        os_trace("... Failed to allocate socket.\r\n");
        freeaddrinfo(res);
        return;
    }
    os_trace("... allocated socket\r\n");

    if (connect(s, res->ai_addr, res->ai_addrlen) != 0)
    {
        os_trace("... socket connect failed errno=%d", errno);
        close(s);
        freeaddrinfo(res);
        return;
    }
    os_trace("... connected\r\n");
    freeaddrinfo(res);

    if (write(s, request, strlen(request)) < 0)
    {
        os_trace("... socket send failed\r\n");
        close(s);
        return;
    }
    os_trace("... socket send success\r\n");

    struct timeval receiving_timeout;
    receiving_timeout.tv_sec = 5;
    receiving_timeout.tv_usec = 0;
    if (setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &receiving_timeout,
                   sizeof(receiving_timeout)) < 0)
    {
        os_trace("... failed to set socket receiving timeout\r\n");
        close(s);
        return;
    }
    os_trace("... set socket receiving timeout success\r\n");

    /* Read HTTP response */
    char recv_buf[HTTP_RESP_LEN];
    bzero(recv_buf, sizeof(recv_buf));
    do
    {
        r = read(s, recv_buf, sizeof(recv_buf) - 1);
    } while (r > 0);

    /* get raw data */
    char *raw_data = strstr(recv_buf, "\r\n\r\n");
    if (raw_data == NULL)
    {
        os_trace("raw data not found\r\n");
        close(s);
        return;
    }
    raw_data += 4;
    if (strlen(raw_data) >= HTTP_REQUEST_LEN)
    {
        os_trace("--------> %s response is limit[%d]\r\n", __func__, strlen(raw_data));
        close(s);
        return;
    }
    memcpy(output, raw_data, strlen(raw_data));

    close(s);
}

char temp1[HTTP_REQUEST_LEN];
char temp2[HTTP_REQUEST_LEN];
uint8_t get_mqtt_info(void)
{
    uint8_t result = 0;

    memset(temp1, 0, sizeof(temp1));
    sprintf(temp1, "/HardwareAPI/getInfoMqtt.php?device_id=%s&type=%s&dev=%d",
            s_device_id, gs_dev_type[device_type], BUILD_TEST);

    memset(temp2, 0, sizeof(temp2));
    http_get(temp1, temp2);

#if DEBUG_ENABLE == 1
    os_trace("\r\noutput[%d][\r\n", strlen(temp2));
    for (int i = 0; i < strlen(temp2); i++)
    {
        os_trace("%c", temp2[i]);
        if (i == 300)
        {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
    os_trace("]\r\n");
#endif

    if (strlen(temp2) >= HTTP_REQUEST_LEN)
    {
        os_trace("%s output http get excceed length\r\n", __func__);
        return 0;
    }

    cJSON *js_Root;
    js_Root = cJSON_Parse(temp2);
    if (!js_Root)
    {
        return 0;
    }

    cJSON *jsGetObject = cJSON_GetObjectItem(js_Root, "data");
    if (!jsGetObject)
        goto json_parse_fail;

    memset(temp1, 0, sizeof(temp1));
    snprintf(temp1, sizeof(temp1), "%s", jsGetObject->valuestring);

    /* Decode base 64 */
    uint16_t base64_len;
    memset(temp2, 0, sizeof(temp2));
    base64_len = b64_decode((uint8_t *)temp1, strlen(temp1), (uint8_t *)temp2);

    /* Decode AES */
    size_t real_msg_len = 0;
    memset(temp1, 0, sizeof(temp1));
    aes_cbc128_init((uint8_t *)key, (uint8_t *)iv);
    if (aes_cbc128_decrypt((uint8_t *)temp2, base64_len, (uint8_t *)temp1, &real_msg_len) != AES_SUCCESS)
    {
        goto json_parse_fail;
    }

    /* {"server":"mqtt2.hunonicpro.com","port":"1883","user":"bestbug","pass":"bigbugdmm"} */
    save_mqtt_info(temp1);
    result = 1;

json_parse_fail:
    cJSON_Delete(js_Root);
    return result;
}

/* Connect to host:port and send "GET path HTTP/1.0". Return the socket, or -1.
 * host is an IPv4 address. No getaddrinfo(): lwIP holds one lookup result at a
 * time (MEMP_NUM_NETDB 1), and holding it across this blocking connect makes
 * the MQTT client's own lookup fail. */
static int http_file_request(const char *host, const char *port, const char *path)
{
    char request[HTTP_FILE_REQUEST_LEN];
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons((uint16_t)atoi(port)),
        .sin_addr.s_addr = inet_addr(host),
    };
    int s;

    snprintf(request, sizeof(request), "GET %s HTTP/1.0\r\nHost: %s\r\n\r\n", path, host);

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0)
    {
        os_trace("[HTTP] socket failed\r\n");
        return -1;
    }

    if (connect(s, (struct sockaddr *)&addr, sizeof(addr)) != 0)
    {
        os_trace("[HTTP] connect %s:%s failed errno=%d\r\n", host, port, errno);
        close(s);
        return -1;
    }

    if (write(s, request, strlen(request)) < 0)
    {
        os_trace("[HTTP] send request failed\r\n");
        close(s);
        return -1;
    }
    return s;
}

/* Read until the blank line that ends the HTTP header. Return the header
 * length (body starts there), or 0. *received counts every byte read. */
static size_t http_file_read_header(int s, char *buf, size_t buf_size, size_t *received)
{
    char *end;
    int r;

    *received = 0;
    while (*received < buf_size - 1)
    {
        r = read(s, buf + *received, buf_size - 1 - *received);
        if (r <= 0)
        {
            return 0;
        }
        *received += (size_t)r;
        buf[*received] = '\0';
        end = strstr(buf, "\r\n\r\n");
        if (end != NULL)
        {
            return (size_t)(end + 4 - buf);
        }
    }
    return 0;
}

/* Content-Length of a "200" reply, or 0. header must be NUL-terminated. */
static uint32_t http_file_content_length(const char *header)
{
    const char *field;

    if ((strncmp(header, "HTTP/1.", 7) != 0) || (strncmp(header + 8, " 200", 4) != 0))
    {
        return 0;
    }
    field = strstr(header, "Content-Length:");
    if (field == NULL)
    {
        return 0;
    }
    return (uint32_t)strtoul(field + 15, NULL, 10);
}

/* Read the rest of the body until it holds size bytes. Return the bytes held. */
static uint32_t http_file_read_body(int s, uint8_t *file, uint32_t held, uint32_t size)
{
    int r;

    while (held < size)
    {
        r = read(s, file + held, size - held);
        if (r <= 0)
        {
            break;
        }
        held += (uint32_t)r;
    }
    return held;
}

/* Allocate the file buffer and fill it: the body bytes already read with the
 * header first, then the rest from the socket. Return NULL if incomplete. */
static uint8_t *http_file_download_body(int s, const char *body, size_t body_len, uint32_t size)
{
    uint8_t *file;
    uint32_t held;

    os_trace("[HTTP] free heap %d, allocating %lu bytes\r\n",
             xPortGetFreeHeapSize(), (unsigned long)size);
    file = pvPortMalloc(size);
    if (file == NULL)
    {
        os_trace("[HTTP] allocation failed\r\n");
        return NULL;
    }

    held = (body_len < size) ? (uint32_t)body_len : size;
    memcpy(file, body, held);
    held = http_file_read_body(s, file, held, size);
    if (held < size)
    {
        os_trace("[HTTP] download incomplete: %lu of %lu bytes\r\n",
                 (unsigned long)held, (unsigned long)size);
        vPortFree(file);
        return NULL;
    }
    return file;
}

uint8_t *http_get_file(const char *host, const char *port, const char *path,
                       uint32_t max_size, uint32_t *size)
{
    char header[HTTP_FILE_HEADER_LEN];
    size_t header_len;
    size_t received;
    uint32_t length;
    uint8_t *file = NULL;
    int s;

    s = http_file_request(host, port, path);
    if (s < 0)
    {
        return NULL;
    }

    header_len = http_file_read_header(s, header, sizeof(header), &received);
    if (header_len == 0)
    {
        os_trace("[HTTP] no complete header\r\n");
        close(s);
        return NULL;
    }

    /* End the header string inside the blank line, before the binary body. */
    header[header_len - 2] = '\0';
    length = http_file_content_length(header);
    if ((length == 0) || (length > max_size))
    {
        os_trace("[HTTP] reply \"%.15s\" size %lu (max %lu) rejected\r\n",
                 header, (unsigned long)length, (unsigned long)max_size);
    }
    else
    {
        file = http_file_download_body(s, header + header_len, received - header_len, length);
        *size = length;
    }

    close(s);
    return file;
}

void request_get_mqtt_info(void)
{
    os_trace("%s\r\n", __func__);
    g_req_get_mqtt_info = 1;
}

void http_client_loop(void)
{
    if (g_req_get_mqtt_info)
    {
        if (sys_get_tick_ms() - s_time_get < 3000)
        {
            return;
        }

        g_req_get_mqtt_info = 0;
        if (get_mqtt_info() == 0)
        {
            os_trace("%s:%d: Get MQTT Info Fail \r\n", __func__, __LINE__);
            signal_post(SIG_MQTT_GET_INFO_FAIL);
            s_time_get = sys_get_tick_ms();
        }
        else
        {
            os_trace("%s:%d: sig_mqtt_got_info success \r\n", __func__, __LINE__);
            m_mqtt_get_instance()._mqtt_stop();
            signal_post(SIG_MQTT_GOT_INFO);
            s_time_get = 0;
        }
    }
}