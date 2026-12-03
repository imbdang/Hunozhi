#ifndef __HTTP_CLIENT_H__
#define __HTTP_CLIENT_H__

void http_get(char *url, char* output);
uint8_t get_mqtt_info(void);
void request_get_mqtt_info(void);
void http_client_loop(void);

/* Plain HTTP/1.0 GET of a binary file into a heap buffer (pvPortMalloc).
 * host is an IPv4 address ("192.168.9.105"), not a name.
 * Return the buffer (free it with vPortFree) and its size in *size, or NULL
 * when the reply is not 200, its Content-Length is 0 or above max_size, or
 * the body does not complete. Blocks on the network: call from a task. */
uint8_t *http_get_file(const char *host, const char *port, const char *path,
                       uint32_t max_size, uint32_t *size);

#endif
