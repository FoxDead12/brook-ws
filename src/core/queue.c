#include "core/queue.h"
#include "core/connection.h"
#include "core/logger.h"
#include "core/pool.h"
#include "core/types.h"
#include <_time.h>
#include <netinet/in.h>
#include <stddef.h>
#include <string.h>

int queue_alloc(queue_t *queue, size_t size_of) {

  *queue = (queue_t){
      .pool = {0},
      .head = NULL,
      .tail = NULL,
      .on_compare = NULL,
      .element_size = size_of,
  };

  // we assume a good start is 1024 prealocated items
  // the pool will prealocate each item of queue in memory and when is necessary to use will add to queue
  size_t size = sizeof(queue_node_t) + size_of;
  int amount = 1024;
  int rc = pool_alloc(&queue->pool, size, amount);

  if (rc != BROOK_OK) {
    return rc;
  }

  logger_debug("queue_alloc: ok (body=%zu, item_size=%zu, prealloc=%d)", size_of, size, amount);

  return BROOK_OK;
}

void *queue_push(queue_t *queue, const void *src) {

  if (queue == NULL || src == NULL || queue->on_compare == NULL) {
    return NULL;
  }

  // we receive a pointer to a static object in stack we need copy to ouwer queue
  queue_node_t *item = pool_acquire(&queue->pool);

  if (item == NULL) {
    return NULL;
  }

  item->next = NULL;

  // here is where the struct start
  void *data = (item + 1);

  // will copy the memory will pass from the stack to heap
  // the function assume the current void* i is the same size of queue
  memcpy(data, src, queue->element_size);

  if (queue->head == NULL) {
    queue->head = item;
    queue->tail = item;
    item->next = NULL;
    return data;
  }

  // check the first element of queue
  queue_node_t *previous = NULL;
  queue_node_t *current = queue->head;

  void *data_current = (current + 1);
  void *data_item = (item + 1);

  // will move the pointer to find the position to insert the item
  while (current != NULL && queue->on_compare(data_current, data_item) < 0) {
    previous = current;
    current = current->next;
  }

  // assume the new item
  item->next = current;

  // is the first element in queue just add
  if (previous == NULL) {
    queue->head = item;
  } else {
    // make the previous point to new item and new item will point to current
    previous->next = item;
  }

  // if current is null is because the new item is the last in queue
  if (current == NULL) {
    queue->tail = item;
  }

  logger_debug("queue_push: ok (item=%p, position=%s)", (void *)item, previous == NULL ? "head" : (current == NULL ? "tail" : "middle"));

  return data;
}

int queue_pop(queue_t *queue, const void *dest) {

  if (queue == NULL || dest == NULL) {
    return BROOK_ERROR;
  }

  queue_node_t *previous = NULL;
  queue_node_t *current = queue->head;

  // we receive the data pointer now convert to queue node
  queue_node_t *item = (queue_node_t *)dest - 1;

  // will iterate the queue to find the indicate ite
  // // will iterate the queue to find the indicate itemm
  while (current != NULL && current != item) {
    previous = current;
    current = current->next;
  }

  if (current == NULL) {
    return BROOK_ERROR;
  }

  if (previous == NULL) {
    queue->head = current->next;
  } else {
    previous->next = current->next;
  }

  if (current == queue->tail) {
    queue->tail = previous;
  }

  // clean the item removed from queue
  current->next = NULL;

  pool_release(&queue->pool, item);

  logger_debug("queue_pop: ok (item=%p)", (void *)item);

  return BROOK_OK;
}
