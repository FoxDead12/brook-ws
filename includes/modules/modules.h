#ifndef MODULES_H
#define MODULES_H

#include "http/http.h"
#include <stddef.h>

typedef struct {
  http_t *http;
} message_t;

/*
 *  The struct the module file will create to add them in hooks
 */

typedef enum {
  M_ON_SETUP,
  M_ON_EXECUTE,
  M_ON_CLOSE,
  M_COUNT,
} module_e;

typedef struct {
  const char *name;
  int (*hooks[M_COUNT])(message_t *message);
} module_t;

/*
 * Each connection will contain a s
 */
typedef struct {
  message_t context;
  module_t **modules; // point to a static array (for now the modules are static not dinamicly load in runtime)
  size_t current;
} pipeline_t;

/*
 * All "private" functions
 * */

/*
 * All "public" functions avaliable to project
 * */
int module_http_on_open(http_t *http);
int module_http_on_next(http_t *http);
int module_http_on_close(http_t *http);
int module_http_on_reset(http_t *http);

int module_pipeline_on_next(pipeline_t *pipeline, module_e hook);

int modules_setup(module_t **http_modules);

#endif // !MODULES_H
