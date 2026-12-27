#ifndef EVENTS_H
#define EVENTS_H
#include "core/timer.h"

/*
 * This is not a layer is a dependency, will be used in all server (connections, modules, protocols)
 * but the poll will use to run the events queue
 */

typedef struct {
  tim3r_t timer;
  void *ctx;
  int (*on_call)(void *ctx);
} event_t;

/*
 * All "private" functions
 * */

/*
 * All "public" functions avaliable to project
 * */
int events_setup(void);

#endif // EVENTS_H
