#include "core/events.h"
#include "core/queue.h"
#include "core/types.h"

static queue_t _events_qeue;

static int events_oder_by(void *a, void *b) {
  uint64_t time_a = ((event_t *)a)->timer.end_ns;
  uint64_t time_b = ((event_t *)b)->timer.end_ns;
  if (time_a < time_b)
    return -1;
  if (time_a > time_b)
    return 1;
  else
    return 0;
}

int events_setup(void) {

  // allocate in memory
  if (queue_alloc(&_events_qeue, sizeof(event_t)) == BROOK_ERROR) {
    return BROOK_ERROR;
  }

  // set the function to compare
  _events_qeue.on_compare = events_oder_by;

  return BROOK_OK;
}

int events_add() {
}
