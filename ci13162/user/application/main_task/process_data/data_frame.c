#include <stddef.h>

#include "process.h"

#include "cJSON.h"
#include "m_uart.h"
#include "debugger.h"

#define DATA_FRAME_TX_LEN  160U

typedef struct
{
    char *buf;
    uint16_t size;
    uint16_t len;
    bool ok;
} frame_t;

/* ---------------- parse: line -> cmd, data ---------------- */

static bool json_u8(const cJSON *item, uint8_t *value)
{
    /* cJSON is built integer-only: a fraction or exponent fails the parse. */
    if (!cJSON_IsNumber(item) || (item->valueint < 0) || (item->valueint > UINT8_MAX))
    {
        return false;
    }
    *value = (uint8_t)item->valueint;
    return true;
}

bool data_frame_parse(const char *line, uint8_t *cmd, uint8_t *data, uint8_t *len)
{
    cJSON *root = cJSON_ParseWithOpts(line, NULL, true);
    const cJSON *data_item;
    int count;
    int i;

    if (!cJSON_IsObject(root) ||
        !json_u8(cJSON_GetObjectItemCaseSensitive(root, "cmd"), cmd))
    {
        cJSON_Delete(root);
        return false;
    }

    data_item = cJSON_GetObjectItemCaseSensitive(root, "data");
    count = cJSON_IsArray(data_item) ? cJSON_GetArraySize(data_item) : -1;
    if ((count < 0) || (count > (int)DATA_FRAME_MAX_DATA_LEN))
    {
        cJSON_Delete(root);
        return false;
    }
    for (i = 0; i < count; i++)
    {
        if (!json_u8(cJSON_GetArrayItem(data_item, i), &data[i]))
        {
            cJSON_Delete(root);
            return false;
        }
    }
    cJSON_Delete(root);

    *len = (uint8_t)count;
    return true;
}

/* ---------------- TX: build one frame, send it whole or not at all ---------------- */

static void put_char(frame_t *f, char c)
{
    if ((f->len + 1U) < f->size)
    {
        f->buf[f->len++] = c;
    }
    else
    {
        f->ok = false;
    }
}

static void put_text(frame_t *f, const char *text)
{
    while (*text != '\0')
    {
        put_char(f, *text++);
    }
}

static void put_u32(frame_t *f, uint32_t value)
{
    char digits[10];
    uint8_t count = 0;

    do
    {
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    while (count != 0U)
    {
        put_char(f, digits[--count]);
    }
}

static void frame_begin(frame_t *f, char *buf, uint16_t size, uint8_t cmd)
{
    f->buf = buf;
    f->size = size;
    f->len = 0;
    f->ok = true;
    put_text(f, "{\"cmd\":");
    put_u32(f, cmd);
    put_text(f, ",\"data\":[");
}

static void frame_end_send(frame_t *f)
{
    put_char(f, ']');
    put_text(f, "}\r\n");
    if (f->ok)
    {
        m_uart_send((const uint8_t *)f->buf, f->len);
    }
    else
    {
        DBG_DROP("DATA", "tx frame over %u B", (unsigned int)DATA_FRAME_TX_LEN);
    }
}

void data_frame_send(uint8_t cmd, const uint8_t *data, uint8_t len)
{
    char buf[DATA_FRAME_TX_LEN];
    frame_t f;
    uint8_t i;

    if ((data == NULL) && (len != 0U))
    {
        return;
    }
    frame_begin(&f, buf, sizeof(buf), cmd);
    for (i = 0; i < len; i++)
    {
        if (i != 0U)
        {
            put_char(&f, ',');
        }
        put_u32(&f, data[i]);
    }
    frame_end_send(&f);
}

void data_frame_send_value(uint8_t cmd, uint32_t value)
{
    char buf[DATA_FRAME_TX_LEN];
    frame_t f;

    frame_begin(&f, buf, sizeof(buf), cmd);
    put_u32(&f, value);
    frame_end_send(&f);
}
