#include "core/queue.h"
#include "core/connection.h"
#include "core/logger.h"
#include "core/pool.h"
#include "core/types.h"
#include <stddef.h>

int queue_alloc(queue_t *queue, size_t size_of) {

  *queue = (queue_t){
      .pool = NULL,
      .head = NULL,
      .tail = NULL,
      .on_compare = NULL,
  };

  // we assume a good start is 1024 prealocated items
  // the pool will prealocate each item of queue in memory and when is necessary to use will add to queue
  size_t size = sizeof(queue_item_t) + size_of;
  int amount = 1024;
  int rc = pool_alloc(queue->pool, size, amount);

  if (rc != BROOK_OK) {
    return rc;
  }

  logger_debug("queue_alloc: ok (body=%zu, item_size=%zu, prealloc=%d)", size_of, size, amount);

  return BROOK_OK;
}

int queue_push(queue_t *queue, void *i) {

  if (queue == NULL || i == NULL || queue->on_compare == NULL) {
    return BROOK_ERROR;
  }

  queue_item_t *item = (queue_item_t *)i;
  item->next = NULL;

  if (queue->head == NULL) {
    queue->head = item;
    queue->tail = item;
    item->next = NULL;
    return BROOK_OK;
  }

  // check the first element of queue
  queue_item_t *previous = NULL;
  queue_item_t *current = queue->head;

  // will move the pointer to find the position to insert the item
  while (current != NULL && queue->on_compare(current, item) < 0) {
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

  return BROOK_OK;
}

int queue_pop(queue_t *queue, void *i) {

  if (queue == NULL || i == NULL) {
    return BROOK_ERROR;
  }

  queue_item_t *previous = NULL;
  queue_item_t *current = queue->head;
  queue_item_t *item = (queue_item_t *)i;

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

  logger_debug("queue_pop: ok (item=%p)", (void *)item);

  return BROOK_OK;
}
