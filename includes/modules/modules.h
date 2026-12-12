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
typedef struct {
  const char *name;
  int (*on_execute)(message_t *message);
  int (*on_close)(message_t *http);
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

int module_pipeline_on_next(pipeline_t *pipeline);

int modules_setup(module_t **http_modules);

#endif // !MODULES_H
