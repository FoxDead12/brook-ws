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

static module_t gatekeeper = {
    .on_execute = NULL,
    .on_close = NULL,
    .name = "Gatekeeper",
};
static module_t session = {
    .on_execute = NULL,
    .on_close = NULL,
    .name = "Session",
};
static module_t jobs = {
    .on_execute = NULL,
    .on_close = NULL,
    .name = "Jobs",
};

static module_t *const _default_http_modules[] = {&gatekeeper, &session, &jobs, NULL};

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
  pipeline->modules = _default_http_modules[0];
  pipeline->capacity = sizeof(_default_http_modules) / sizeof(_default_http_modules[0]);
  pipeline->current = 0;

  // save in protocol
  http->modules_ctx = pipeline;

  return BROOK_OK;
}

int module_http_on_next(http_t *http) {
  logger_debug("module_http_on_next: http=%p", (void *)http);
  pipeline_t *pipeline = http->modules_ctx;
  return module_pipeline_on_next(pipeline);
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

/*
 * Will execute the pipeline logic
 */
int module_pipeline_on_next(pipeline_t *pipeline) {
  logger_debug("module_pipeline_on_next: pipeline=%p current=%d", (void *)pipeline, (int)pipeline->current);

  for (size_t i = pipeline->current; i < pipeline->capacity; i++) {
    // get the module will run now
    module_t *module = &pipeline->modules[i];

    logger_debug("module_pipeline_on_next: running module[%d]=%s", i, module->name ? module->name : "(null)");

    if (module == NULL) {
      pipeline->current = 0;
      break;
    }

    // execute the function hook
    if (module->on_execute) {
      int r = module->on_execute(pipeline->context);

      // finish cicle if not OK
      if (r != BROOK_OK) {
        pipeline->current = i;
        return r;
      }
    }
  }

  return BROOK_OK;
}

int modules_setup(void) {

  // inicialize a module manager to max of connections in simultaneos in server
  int rs = pool_alloc(&_pipelines_pool, sizeof(pipeline_t), MAX_CONNS);

  if (rs == BROOK_ERROR) {
    return BROOK_ERROR;
  }

  return BROOK_OK;
}
