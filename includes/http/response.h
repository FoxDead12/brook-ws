#ifndef HTTP_RESPONSE_H
#define HTTP_RESPONSE_H

#include "http.h"

/*
 * All "public" functions avaliable to project
 * */
int http_finalize_static_error_request(http_t *http, http_code_e code);

#endif // !HTTP_RESPONSE_H
