#ifndef QUEUE_H
#define QUEUE_H

#include "core/pool.h"

typedef struct queue_item_s {
  struct queue_item_s *next;
} queue_item_t;

typedef struct {
  pool_t *pool;
  queue_item_t *head;
  queue_item_t *tail;
  int (*on_compare)(void *a, void *b);
} queue_t;

#endif // !QUEUE_H
