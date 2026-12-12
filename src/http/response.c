#include "http/response.h"
#include "core/buffer.h"
#include "core/connection.h"
#include "core/logger.h"
#include "core/types.h"
#include "http/http.h"
#include <stddef.h>
#include <stdio.h>

const http_error_t http_codes_errors[] = {
    [BROOK_HTTP_ERR_BAD_REQUEST] = ERR(400, "Malformed HTTP request"),
    [BROOK_HTTP_ERR_BAD_METHOD] = ERR(501, "Method not implemented"),
    [BROOK_HTTP_ERR_BAD_URL] = ERR(400, "Invalid URL"),
    [BROOK_HTTP_ERR_URL_TOO_LONG] = ERR(414, "URL too long"),
    [BROOK_HTTP_ERR_BAD_PARAMS] = ERR(400, "Invalid query string"),
    [BROOK_HTTP_ERR_BAD_VERSION] = ERR(400, "Invalid HTTP version"),
    [BROOK_HTTP_ERR_BAD_LINE_END] = ERR(400, "Invalid line ending"),
    [BROOK_HTTP_ERR_BAD_HEADER] = ERR(400, "Invalid header"),
    [BROOK_HTTP_ERR_BAD_CONTENT_LEN] = ERR(400, "Invalid Content-Length"),
    [BROOK_HTTP_ERR_HEADER_TOO_BIG] = ERR(431, "Header too big"),
};

/*
 * Type static functions
 * */

static const char *_http_reason(uint16_t status_code);

static size_t _set_status(char *buffer, size_t size, int status_code) {
  return snprintf(buffer, size, "HTTP/1.1 %u %s\r\n", status_code, _http_reason(status_code));
}

static size_t _set_content_length(char *buffer, size_t size, size_t len) {
  return snprintf(buffer, size, "Content-Length: %zu\r\n", len);
}

static size_t _set_content_type(char *buffer, size_t size, const char *content_type) {
  return snprintf(buffer, size, "Content-Type: %s\r\n", content_type);
}

static size_t _set_server(char *buffer, size_t size) {
  return snprintf(buffer, size, "Server: brook\r\n");
}

static size_t _set_connection(char *buffer, size_t size, int keep_alive) {
  const char *value = keep_alive ? "keep-alive" : "close";
  return snprintf(buffer, size, "Connection: %s\r\n", value);
}

static const char *_http_reason(uint16_t status_code) {
  switch (status_code) {
  case 200:
    return "OK";
  case 201:
    return "Created";
  case 204:
    return "No Content";
  case 301:
    return "Moved Permanently";
  case 302:
    return "Found";
  case 304:
    return "Not Modified";
  case 400:
    return "Bad Request";
  case 401:
    return "Unauthorized";
  case 403:
    return "Forbidden";
  case 404:
    return "Not Found";
  case 405:
    return "Method Not Allowed";
  case 408:
    return "Request Timeout";
  case 413:
    return "Payload Too Large";
  case 414:
    return "URI Too Long";
  case 431:
    return "Request Header Fields Too Large";
  case 500:
    return "Internal Server Error";
  case 501:
    return "Not Implemented";
  case 503:
    return "Service Unavailable";
  case 505:
    return "HTTP Version Not Supported";
  default:
    return "Unknown";
  }
}

int http_finalize_success_request(http_t *http, int status_code, const char *message) {
  static char body[1024];
  int len = _message(body, sizeof(body), status_code, message);
  return _http_response_generate_and_send(http, status_code, body, len);
}

int http_finalize_error_request(http_t *http, int status_code, const char *message) {
  http->req.headers_in.keep_alive = 0;
  static char body[1024];
  int len = _message(body, sizeof(body), status_code, message);
  return _http_response_generate_and_send(http, status_code, body, len);
}

int http_finalize_static_error_request(http_t *http, http_code_e code) {
  http->req.headers_in.keep_alive = 0;
  const http_error_t *e = &http_codes_errors[code];
  return _http_response_generate_and_send(http, e->status, e->body, e->body_len);
}

int _http_response_generate_and_send(http_t *http, int status, const char *body, size_t body_len) {

  chain_t *wbuffer = &http->con->wbuffer;

  // static variable only will exist one this variable por process
  static char buffer[1024];

  logger_debug("_http_response_generate_and_send: status_code: %d body: %.*s", status, body_len, body);

  // write the status line of http
  size_t b = _set_status(buffer, sizeof(buffer), status);
  if (chain_write(wbuffer, buffer, b) == BROOK_ERROR) {
    return BROOK_CLOSE;
  }

  // the content type of response
  b = _set_content_type(buffer, sizeof(buffer), "application/json");
  if (chain_write(wbuffer, buffer, b) == BROOK_ERROR) {
    return BROOK_CLOSE;
  }

  // the connection result keep alive or close
  b = _set_connection(buffer, sizeof(buffer), http->req.headers_in.keep_alive);
  if (chain_write(wbuffer, buffer, b) == BROOK_ERROR) {
    return BROOK_CLOSE;
  }

  // the server name
  b = _set_server(buffer, sizeof(buffer));
  if (chain_write(wbuffer, buffer, b) == BROOK_ERROR) {
    return BROOK_CLOSE;
  }

  // check if contain body to send
  if (body_len > 0) {

    // content length
    b = _set_content_length(buffer, sizeof(buffer), body_len);
    if (chain_write(wbuffer, buffer, b) == BROOK_ERROR) {
      return BROOK_CLOSE;
    }

    // end of header
    if (chain_write(wbuffer, "\r\n", 2) == BROOK_ERROR) {
      return BROOK_CLOSE;
    }

    // write the body
    if (chain_write(wbuffer, body, body_len) == BROOK_ERROR) {
      return BROOK_CLOSE;
    }
  } else {
    // end of header
    if (chain_write(wbuffer, "\r\n", 2) == BROOK_ERROR) {
      return BROOK_CLOSE;
    }
  }

  // only activate the event
  connection_start_write(http->con);

  // need be DONE because we assume the response is end of cicly if return OK is possible modules keep working and we dont want that
  return BROOK_DONE;
}
