#ifndef HTTP_RESPONSE_H
#define HTTP_RESPONSE_H
#define ERR(status, msg) {status, msg, PROBLEM(status, msg), sizeof(PROBLEM(status, msg)) - 1}

#define PROBLEM(status, message) \
  "{\"message\":\"" message "\",\"status\":" #status "}"

#include "http.h"
#include <stdio.h>
#include <string.h>

/*
 * All "public" functions avaliable to project
 * */

static int _problem(char *buf, size_t n, int status, const char *detail) {
  return snprintf(buf, n, "{\"message\":\"%s\",\"status\":%d}", detail, status);
}

int http_finalize_success_request(http_t *http, int status_code, const char *message);
int http_finalize_error_request(http_t *http, int status_code, const char *message);
int http_finalize_static_error_request(http_t *http, http_code_e code);

#endif // !HTTP_RESPONSE_H
