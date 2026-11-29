#include "modules/modules.h"
#include "core/connection.h"
#include "core/types.h"
#include "http/http.h"

/*
 * Here is the Layer 4 MODULES where implemente scpeficic logic to ech message and protocol
 * */

static pool_t _module_manager_pool;

/*
 * Will be called when a protocol receive a new message
 * */
int modules_on_open(http_request_t *req) {

  // inicialize the manager
  req->modules_ctx = pool_acquire(&_module_manager_pool);

  // set initial values
  module_manager_t *manager = req->modules_ctx;
  manager->protocol = req;

  // need define the callers of modules

  return BROOK_OK;
}

int module_on_next(module_manager_t *manager) {

  // execute module for module each time
  for (int i = 0; i < manager->count; i++) {
  }

  return BROOK_OK;
}

/*
 * Free the module manager
 * */
int modules_on_close(http_request_t *req) {

  // realease the manager after close
  pool_release(&_module_manager_pool, req->modules_ctx);

  return BROOK_OK;
}

int modules_setup() {

  // inicialize a module manager to max of connections in simultaneos in server
  int rs = pool_alloc(&_module_manager_pool, sizeof(module_manager_t), MAX_CONNS);
  if (rs == BROOK_ERROR) {
    return BROOK_ERROR;
  }

  return BROOK_OK;
}
