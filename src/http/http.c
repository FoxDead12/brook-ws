#include "http/http.h"
#include "core/buffer.h"
#include "core/connection.h"
#include "core/logger.h"
#include "core/pool.h"
#include "core/types.h"
#include "http/parser.h"
#include "http/response.h"
#include <stdio.h>
#include <string.h>

/*
 * Here is Layer 3 the protocol layer. here he will implemente the logic of the http protocol
 *
 * */
static pool_t _http_pool;
static http_dispatch_t *_default_module_dispatch;

/*
 * Entry point run when the connection is accept
 */
int http_on_open(connection_t *con) {

  // get from the pool a free http to handle the protocol logic
  http_t *http = pool_acquire(&_http_pool);

  // without memory the protocol can not work, the connection layer will undo the accept
  if (http == NULL) {
    logger_error("http_on_open: pool_acquire failed fd=%d", con->fd);
    return BROOK_ERROR;
  }

  // fill the struct
  http->con = con;
  http->http_dispatch = _default_module_dispatch;
  con->protocol_ctx = http;
  http_parser_reset(http); // reset the request memory

  // call the next layer to setup
  if (http->http_dispatch->on_open) {
    return http->http_dispatch->on_open(http);
  }

  return BROOK_OK;
}

/*
 * The connection TCP just read data
 */
int http_on_data(connection_t *con) {

  // convert the pointer intrepetation only
  http_t *http = con->protocol_ctx;

  // parser will handle the work
  int rc = http_parser_on_data(http);

  if (rc == BROOK_DONE) {
    // request was parsed
    if (http->http_dispatch->on_next) {
      return http->http_dispatch->on_next(http);
    }
  } else if (rc != BROOK_OK) {
    return http_finalize_static_error_request(http, rc);
  }

  return BROOK_OK;
}

/*
 * For now in HTTP if enter here, mean all data was send to client
 */
int http_on_write(connection_t *con) {

  // convert the pointer intrepetation only
  http_t *http = con->protocol_ctx;

  // keep alive is false
  if (http->req.headers_in.keep_alive == 0) {
    return BROOK_CLOSE;
  }

  http_parser_reset(http); // reset the request memory

  return BROOK_OK;
}

/*
 * When the connection close
 */
int http_on_close(connection_t *con) {

  // on_open can fail before the context exists
  if (con->protocol_ctx == NULL) {
    return BROOK_OK;
  }

  // give back to pool the memory used in protocol for conection
  pool_release(&_http_pool, con->protocol_ctx);
  con->protocol_ctx = NULL;

  return BROOK_OK;
}

int http_setup(http_dispatch_t *module_dispatch) {

  // create the default http memory allocation is equal to cons
  if (pool_alloc(&_http_pool, sizeof(http_t), MAX_CONNS) == BROOK_ERROR) {
    return BROOK_ERROR;
  }

  // set the default callbacks to modules dispatacher
  _default_module_dispatch = module_dispatch;

  return BROOK_OK;
}
