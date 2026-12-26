#include "core/events.h"
#include "core/queue.h"
#include "core/types.h"

static queue_t _events_qeue;

int events_setup(void) {

  // allocate in memory
  if (queue_alloc(&_events_qeue, sizeof(event_t)) == BROOK_ERROR) {
    return BROOK_ERROR;
  }

  return BROOK_OK;
}
