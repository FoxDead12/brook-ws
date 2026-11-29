#ifndef MODULES_H
#define MODULES_H

#include "core/connection.h"
#include "http/http.h"
#include <stddef.h>

typedef struct {
  void *ctx;
  const char *name;
  int (*on_execute)(http_t *http);
  int (*on_close)(http_t *http);
} module_t;

typedef struct {
  // protocol reference value (http_request_t)
  void *protocol;

  // pointer to modules to execute
  module_t *modules;
  size_t count;
  size_t current;
} module_manager_t;

/*
 * All "private" functions
 * */

/*
 * All "public" functions avaliable to project
 * */

#endif // !MODULES_H
