#ifndef QUEUE_H
#define QUEUE_H

#include "core/pool.h"

typedef struct queue_node_s {
  struct queue_node_s *next;
} queue_node_t;

typedef struct {
  // struct to manage memory
  pool_t pool;

  // pointers of list
  queue_node_t *head;
  queue_node_t *tail;

  // a function used to make the order by in queue
  int (*on_compare)(void *a, void *b);

  size_t element_size;
} queue_t;

/*
 * All "private" functions
 * */

/*
 * All "public" functions avaliable to project
 * */
int queue_alloc(queue_t *queue, size_t size_of);
void *queue_push(queue_t *queue, const void *src);
int queue_pop(queue_t *queue, const void *dest);

#endif // !QUEUE_H
