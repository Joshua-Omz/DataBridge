#include "exchange.h"
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  char *data;
  size_t len;
} ResponseBuffer;

static size_t write_callback(void *contents, size_t size, size_t nmemb,
                             void *userp) {
  size_t total = size * nmemb;
  ResponseBuffer *buf = (ResponseBuffer *)userp;

  char *ptr = realloc(buf->data, buf->len + total + 1);
  if (ptr == NULL) {
    return 0;
  }

  buf->data = ptr;
  memcpy(buf->data + buf->len, contents, total);
  buf->len += total;
  buf->data[buf->len] = '\0';
  return total;
}

int exchange_init(void) {
  return (curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK) ? 0 : 1;
}

void exchange_cleanup(void) { curl_global_cleanup(); }

int exchange_post(const char *url, const char *payload,
                  const char *content_type, ExchangeResult *result) {
  if (result == NULL) {
    return 1;
  }
  memset(result, 0, sizeof(*result));

  if (url == NULL || url[0] == '\0' || payload == NULL) {
    snprintf(result->error_msg, sizeof(result->error_msg),
             "Invalid URL or payload");
    return 1;
  }

  CURL *curl = curl_easy_init();
  if (curl == NULL) {
    snprintf(result->error_msg, sizeof(result->error_msg),
             "curl_easy_init() failed");
    return 1;
  }

  struct curl_slist *headers = NULL;
  if (content_type != NULL && content_type[0] != '\0') {
    char ct_header[128];
    snprintf(ct_header, sizeof(ct_header), "Content-Type: %s", content_type);
    headers = curl_slist_append(headers, ct_header);
    if (headers == NULL) {
      snprintf(result->error_msg, sizeof(result->error_msg),
               "Failed to allocate HTTP headers");
      curl_easy_cleanup(curl);
      return 1;
    }
  }

  ResponseBuffer resp = {malloc(1), 0};
  if (resp.data == NULL) {
    snprintf(result->error_msg, sizeof(result->error_msg),
             "Out of memory allocating response buffer");
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    return 1;
  }
  resp.data[0] = '\0';

  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_POST, 1L);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload);
  curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)strlen(payload));
  if (headers != NULL) {
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
  }
  curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
  curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
  curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp);

  CURLcode res = curl_easy_perform(curl);

  double total_secs = 0.0;
  if (curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME, &total_secs) == CURLE_OK) {
    result->elapsed_ms = (long)(total_secs * 1000.0);
  }

  if (res != CURLE_OK) {
    snprintf(result->error_msg, sizeof(result->error_msg), "%s",
             curl_easy_strerror(res));
    free(resp.data);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    return 1;
  }

  curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &result->http_status);
  result->response_body = resp.data;

  curl_slist_free_all(headers);
  curl_easy_cleanup(curl);

  if (result->http_status < 200 || result->http_status >= 300) {
    snprintf(result->error_msg, sizeof(result->error_msg),
             "Unexpected HTTP status %ld", result->http_status);
    return 1;
  }

  return 0;
}

void exchange_result_free(ExchangeResult *result) {
  if (result == NULL) {
    return;
  }
  free(result->response_body);
  result->response_body = NULL;
  result->http_status = 0;
  result->elapsed_ms = 0;
  result->error_msg[0] = '\0';
}
