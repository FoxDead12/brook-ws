#include "core/timer.h"
#include "core/types.h"
#include <stddef.h>
#include <stdint.h>
#include <time.h>

uint64_t timer_seconds_to_ns(uint32_t seconds) {
  return seconds * 1000000000ULL;
}

uint64_t timer_ns_to_milliseconds(uint64_t ns) {
  return ns / 1000000ULL;
}

uint64_t _current_time_ns(void) {
  struct timespec time;

  // get the current time in monotonic
  clock_gettime(CLOCK_MONOTONIC, &time);

  return timer_seconds_to_ns(time.tv_sec) + time.tv_nsec;
}

int timer_arm(timer_t *timer, uint64_t timeout_ns) {

  timer->timeout_ns = timeout_ns;
  timer->start_ns = _current_time_ns();
  timer->end_ns = timer->start_ns + timeout_ns;

  return BROOK_OK;
}

int timer_dismar(timer_t *timer) {

  timer->timeout_ns = 0;
  timer->start_ns = 0;
  timer->end_ns = 0;

  return BROOK_OK;
}
