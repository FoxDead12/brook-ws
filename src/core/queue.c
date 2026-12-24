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

int queue_push(queue_t *queue, void *item) {

  queue_item_t *queue_item = item;

  return BROOK_OK;
}
