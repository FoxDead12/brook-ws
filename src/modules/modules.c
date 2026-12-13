#include "modules/modules.h"
#include "core/connection.h"
#include "core/logger.h"
#include "core/pool.h"
#include "core/types.h"
#include "http/http.h"
#include <stddef.h>
#include <stdio.h>

/*
 * Here is the Layer 4 MODULES where implemente scpeficic logic to ech message and protocol
 * */

// the pipelines each connection will use
static pool_t _pipelines_pool;

static pipeline_t _pipeline_http_setup;
static module_t **_default_http_modules;

/*
 * The open function to protocol HTTP
 * will transform in generic struct to modules
 * */
int module_http_on_open(http_t *http) {
  logger_debug("module_http_on_open: http=%p", (void *)http);

  // create a pipeline in http module context
  pipeline_t *pipeline = pool_acquire(&_pipelines_pool);

  if (pipeline == NULL) {
    return BROOK_ERROR;
  }

  logger_debug("module_http_on_open: prepare the modules pipeline=%p", (void *)pipeline);

  // set the pipeline
  pipeline->modules = _default_http_modules;
  pipeline->current = 0;
  pipeline->context = (message_t){
      .http = http,
  };

  // save in protocol
  http->modules_ctx = pipeline;

  return BROOK_OK;
}

int module_http_on_next(http_t *http) {
  logger_debug("module_http_on_next: http=%p", (void *)http);
  pipeline_t *pipeline = http->modules_ctx;
  return module_pipeline_on_next(pipeline, M_ON_EXECUTE);
}

int module_http_on_close(http_t *http) {
  logger_debug("module_http_on_close: http=%p", (void *)http);

  if (http->modules_ctx == NULL) {
    return BROOK_OK;
  }

  pool_release(&_pipelines_pool, http->modules_ctx);
  http->modules_ctx = NULL;

  return BROOK_OK;
}

int module_http_on_reset(http_t *http) {
  logger_debug("module_http_on_reset: http=%p", (void *)http);
  pipeline_t *pipeline = http->modules_ctx;
  pipeline->current = 0;
  return BROOK_OK;
}

/*
 * Will execute the pipeline logic
 */
int module_pipeline_on_next(pipeline_t *pipeline, module_e hook) {

  logger_debug("module_pipeline_on_next: pipeline=%p current=%d", (void *)pipeline, (int)pipeline->current);

  int index = pipeline->current;
  module_t *module = pipeline->modules[index];

  while (module != NULL) {
    logger_debug("module_pipeline_on_next: running module[%d]=%s", index, module->name ? module->name : "(null)");

    if (module->hooks[hook]) {
      int r = module->hooks[hook](&pipeline->context);
      if (r != BROOK_OK) {
        pipeline->current = index;
        return r;
      }
    }

    // go to next position of array
    module = pipeline->modules[++index];
  }

  // come here reset the current because all for run
  pipeline->current = 0;
  return BROOK_OK;
}

int modules_setup(module_t **http_modules) {

  // inicialize a module manager to max of connections in simultaneos in server
  int rs = pool_alloc(&_pipelines_pool, sizeof(pipeline_t), MAX_CONNS);

  if (rs == BROOK_ERROR) {
    return BROOK_ERROR;
  }

  _default_http_modules = http_modules;

  _pipeline_http_setup = (pipeline_t){
      .current = 0,
      .context = NULL,
      .modules = _default_http_modules,
  };

  // when this call append we assume all modules load will if need I/O actions will block, because at this level the server is not start the work so can be block
  return module_pipeline_on_next(&_pipeline_http_setup, M_ON_SETUP);
}
