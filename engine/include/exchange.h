#ifndef EXCHANGE_H
#define EXCHANGE_H

typedef struct {
  long http_status;
  long elapsed_ms;
  char *response_body;
  char error_msg[256];
} ExchangeResult;

/* Initializes and tears down underlying HTTP client state. */
int exchange_init(void);
void exchange_cleanup(void);

/*
 * Sends payload via HTTP POST to url with the given Content-Type using libcurl.
 * Enforces connect/total timeouts and TLS peer/host verification for HTTPS.
 * Populates result->http_status, result->elapsed_ms, result->response_body
 * (heap-allocated), and result->error_msg on failure.
 * Caller must call exchange_result_free(result).
 * Returns 0 on HTTP 2xx success, or non-zero on failure.
 */
int exchange_post(const char *url, const char *payload,
                  const char *content_type, ExchangeResult *result);

/* Frees dynamically allocated fields in ExchangeResult. */
void exchange_result_free(ExchangeResult *result);

#endif
