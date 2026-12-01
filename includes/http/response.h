#ifndef HTTP_RESPONSE_H
#define HTTP_RESPONSE_H
#define ERR(status, msg) {status, msg, PROBLEM(status, msg), sizeof(PROBLEM(status, msg)) - 1}
#define PROBLEM(status, detail) \
  "{\"title\":\"" detail "\",\"status\":" #status "}"

#include "http.h"

/*
 * All "public" functions avaliable to project
 * */
int http_finalize_static_error_request(http_t *http, http_code_e code);

#endif // !HTTP_RESPONSE_H
