#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#include "debugger.h"

static debugger_write_t s_write = NULL;
static volatile bool s_on = true;

void debugger_init(debugger_write_t write)
{
    s_write = write;
}

void debugger_set_on(bool on)
{
    s_on = on;
}

bool debugger_is_on(void)
{
    return s_on;
}

/* "[tag]", then "[dir]" if any. Each name is cut so the prefix leaves room. */
static uint16_t debugger_prefix(char *buf, const char *tag, const char *dir)
{
    uint16_t n = 0;
    uint16_t i;

    buf[n++] = '[';
    for (i = 0; (tag[i] != '\0') && (i < 16U); i++)
    {
        buf[n++] = tag[i];
    }
    buf[n++] = ']';
    if (dir != NULL)
    {
        buf[n++] = '[';
        for (i = 0; (dir[i] != '\0') && (i < 8U); i++)
        {
            buf[n++] = dir[i];
        }
        buf[n++] = ']';
    }
    return n;
}

static void debugger_end(char *buf, uint16_t n)
{
    buf[n++] = '\r';
    buf[n++] = '\n';
    s_write(buf, n);
}

void debugger_print(const char *tag, const char *dir, const char *format, ...)
{
    char buf[DEBUGGER_LINE_MAX + 3U];   /* text, CR, LF, NUL */
    va_list args;
    uint16_t n;
    int written;

    if (!s_on || (s_write == NULL) || (tag == NULL) || (format == NULL))
    {
        return;
    }
    n = debugger_prefix(buf, tag, dir);
    va_start(args, format);
    written = vsnprintf(&buf[n], (size_t)(DEBUGGER_LINE_MAX + 1U - n), format, args);
    va_end(args);
    if (written < 0)
    {
        return;
    }
    n = (((uint32_t)n + (uint32_t)written) > DEBUGGER_LINE_MAX) ? (uint16_t)DEBUGGER_LINE_MAX
                                                               : (uint16_t)(n + written);
    debugger_end(buf, n);
}

/* No printf: safe on a small stack. CR/LF are dropped, other control bytes
 * show as '.'. */
void debugger_line(const char *tag, const char *dir, const char *text, uint16_t len)
{
    char buf[DEBUGGER_LINE_MAX + 3U];
    uint16_t n;
    uint16_t i;

    if (!s_on || (s_write == NULL) || (tag == NULL) || (text == NULL))
    {
        return;
    }
    n = debugger_prefix(buf, tag, dir);
    buf[n++] = ' ';
    for (i = 0; (i < len) && (n < DEBUGGER_LINE_MAX); i++)
    {
        char c = text[i];

        if ((c == '\r') || (c == '\n'))
        {
            continue;
        }
        buf[n++] = ((c < ' ') || (c > '~')) ? '.' : c;
    }
    debugger_end(buf, n);
}
