#ifndef TIMER_H
#define TIMER_H
#include "core/poll.h"
#include <stdint.h>
#include <time.h>

typedef struct {
  uint64_t timeout_ns;
  uint64_t start_ns;
  uint64_t end_ns;
} timer_t;

#endif // !TIMER_H
