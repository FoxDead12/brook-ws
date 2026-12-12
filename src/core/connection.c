#include "core/connection.h"
#include "core/buffer.h"
#include "core/logger.h"
#include "core/poll.h"
#include "core/pool.h"
#include "core/types.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/*
 * Here is the Layer 2. Here we are in connection level, the con will controll is state and
 * if necessary the poll slot of con.
 */
// allocate the buffers space in memory
static pool_t _buffers_pool;

// the connections manager will store the active conns in memory
static connection_manager_t _connections;

// the default callbacks to a protocol
static protocol_t *_default_protocol;

// the necessary of listner when socket receive connections
static listner_t _listener;
static poll_handlers_t _listner_handler = {
    .on_read = connection_accept,
};

/*
 * On each new connection enter here
 */
int connection_accept(void *ctx) {
  (void)ctx;

  // firts get a slot to a new connection
  connection_t *con = _connection_acquire();

  // the connections are full ignore event another process catch
  if (con == NULL) {
    logger_debug("connection_accept: no free slot (max=%d), ignoring event", MAX_CONNS);
    _lister_stop_accept();
    return BROOK_DONE;
  }

  // accept a new connection for this process manager
  struct sockaddr_in address;
  socklen_t len = sizeof(address);
  int fd = accept(_listener.fd, (struct sockaddr *)&address, &len);

  // check if realy the process the something
  if (fd == -1) {
    logger_debug("connection_accept: accept() failed (errno=%d: %s)", errno, strerror(errno));
    _connection_release(con);
    return BROOK_DONE;
  }

  // set socket was non blocking
  if (fcntl(fd, F_SETFL, O_NONBLOCK) == -1) {
    logger_debug("connection_accept: fcntl(O_NONBLOCK) failed fd=%d (errno=%d: %s)", fd, errno, strerror(errno));
    close(fd);
    _connection_release(con);
    return BROOK_DONE;
  }

  // add file descritor to event poll
  int rc = poll_add(fd, (poll_handlers_t){
                            .ctx = con,
                            .on_read = connection_on_read,
                            .on_write = connection_on_write,
                            .on_close = connection_on_close,
                        });

  // the poll don't accept the new fd
  if (rc == BROOK_ERROR) {
    logger_debug("connection_accept: poll rejected fd=%d, closing", fd);
    close(fd);
    _connection_release(con);
    return BROOK_DONE;
  }

  // create the connection
  *con = (connection_t){
      .fd = fd,
      .port = ntohs(address.sin_port),
      .protocol = _default_protocol,
      .protocol_ctx = NULL,
  };
  inet_ntop(AF_INET, &address.sin_addr, con->ip, INET_ADDRSTRLEN);

  // create the chainst to connection
  chain_setup(&con->rbuffer, &_buffers_pool);
  chain_setup(&con->wbuffer, &_buffers_pool);

  logger_debug("connection_accept: new connection fd=%d from %s:%d (free=%zu)", fd, con->ip, con->port, _connections.free_count);

  // call the protocol
  if (con->protocol->on_open) {
    rc = con->protocol->on_open(con);

    // check if ok or not
    // TODO: here probably if error append need undu everething because poll will not manage this
    if (rc != BROOK_OK) {
      return rc;
    }
  }

  return BROOK_OK;
}

/*
 * The down layer notify we have data to read
 */
int connection_on_read(void *ctx) {
  connection_t *con = (connection_t *)ctx;
  logger_debug("connection_on_read: fd=%d %s:%d", con->fd, con->ip, con->port);

  // read data from OS socket file
  buffer_t *buffer = chain_acquire(&con->rbuffer);

  // no memory to keep the data, we can not serve this connection
  if (buffer == NULL) {
    logger_error("connection_on_read: no buffer available fd=%d, closing", con->fd);
    return BROOK_CLOSE;
  }

  // chain_acquire only returns buffers with free space, append after the data already stored
  ssize_t n = read(con->fd, buffer->data + buffer->len, BUFFER_SIZE - buffer->len);

  // check if error append
  if (n == 0) {
    logger_debug("connection_on_read: read() failed fd=%d bytes=0, closing", con->fd);
    return BROOK_CLOSE;
  } else if (n == -1) {

    // if error is of this type we will try again
    if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
      return BROOK_DONE;
    }

    logger_debug("connection_on_read: read() failed fd=%d (errno=%d: %s), closing", con->fd, errno, strerror(errno));
    return BROOK_CLOSE;
  }

  // set the buffers read
  chain_commit(&con->rbuffer, n);

  // now pass the work to protocol
  if (con->protocol->on_data) {
    // now pass the work to up layer
    int rc = con->protocol->on_data(con);

    // check if ok or not
    if (rc != BROOK_OK) {
      return rc;
    }
  }

  return BROOK_OK;
}

/*
 * The down layer notify event to write
 */
int connection_on_write(void *ctx) {
  connection_t *con = (connection_t *)ctx;
  logger_debug("connection_on_write: fd=%d %s:%d", con->fd, con->ip, con->port);

  chain_t *wbuffer = &con->wbuffer;

  // now will write to max of kernel
  while (wbuffer->head) {

    buffer_t *buffer = wbuffer->head;
    ssize_t pending = buffer->len - buffer->pos;

    // weee send to socket
    ssize_t n = write(con->fd, buffer->data + buffer->pos, pending);

    if (n < 0) {
      if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
        poll_add_events(con->fd, POLLOUT);
        return BROOK_DONE;
      } else {
        return BROOK_CLOSE;
      }
    }

    logger_debug("connection_on_write: fd=%d wrote=%zd pending=%zu", con->fd, n, pending);

    // free the chain if buffer was all consumer
    chain_consume(wbuffer, n);

    if (n < pending) {
      connection_start_write(con);
      return BROOK_DONE;
    }
  }

  connection_stop_write(con);

  if (con->protocol->on_write) {
    return con->protocol->on_write(con);
  }

  return BROOK_OK;
}

/*
 * The down event indicate the fd close
 */
int connection_on_close(void *ctx) {
  connection_t *con = (connection_t *)ctx;
  int fd = con->fd;

  logger_debug("connection_on_close: closing fd=%d %s:%d", con->fd, con->ip, con->port);

  if (con->protocol->on_close) {
    con->protocol->on_close(con);
  }

  chain_free(&con->rbuffer);
  chain_free(&con->wbuffer);

  // remove the fd from poll event
  poll_remove(fd);

  // close socket
  close(fd);

  // free the connection struct give to list
  _connection_release(con);

  // make the polling start again if was stoped
  _listner_start_accept();

  return BROOK_OK;
}

/*
 * the process wil call this method is the initial setup for connection layer
 * will define the defaults and start the necessary memory
 */
int connection_setup(int fd, protocol_t *protocol) {

  assert(fd >= 0);
  assert(protocol != NULL);

  logger_debug("connection_setup: listener fd=%d, max connections=%d", fd, MAX_CONNS);

  // allocate the default memory
  {
    // allocate in memory +/- 1Mb for the buffers in start
    int rs = pool_alloc(&_buffers_pool, sizeof(buffer_t), 256);
    if (rs == BROOK_ERROR) {
      return BROOK_ERROR;
    }
  }

  // setup the connections manager memory
  {
    memset(&_connections, 0, sizeof(connection_manager_t));
    for (int i = 0; i < MAX_CONNS; i++) {
      _connections.free[i] = &_connections.connections[i];
      _connections.free_count++;
    }
  }

  // setup the listner
  {
    _listener.fd = fd;
    _listener.accepting = 1;

    // add the listner to event poll
    int rc = poll_add(fd, _listner_handler);

    // check if event poll accept
    if (rc == BROOK_ERROR) {
      logger_debug("connection_setup: poll_add failed for listener fd=%d", fd);
      return BROOK_ERROR;
    }

    logger_debug("connection_setup: listener registered at fd=%d", fd);
  }

  // protocol default
  {
    _default_protocol = protocol;
  }

  return BROOK_OK;
}

/*
 * We get a free slot to get a connection struct to work
 * and make the necessary changes
 */
connection_t *_connection_acquire(void) {
  // check if we have a free spaces to add a con
  if (_connections.free_count == 0) {
    return NULL;
  }
  connection_t *con = _connections.free[--_connections.free_count];
  logger_debug("_connection_acquire: slot acquired (free=%zu)", _connections.free_count);
  return con;
}

/*
 * We return a used con to the free queue/list
 * to be possible be reused
 */
void _connection_release(connection_t *con) {
  assert(con != NULL);
  assert(_connections.free_count < MAX_CONNS);

  // we reset the struct to don't pass data to next
  memset(con, 0, sizeof(connection_t));
  _connections.free[_connections.free_count++] = con;

  logger_debug("_connection_release: slot released (free=%zu)", _connections.free_count);
}

/*
 * Listner stop receive events of accept
 */
void _lister_stop_accept(void) {
  if (_listener.accepting == 0)
    return;

  _listener.accepting = 0;
  poll_remove_events(_listener.fd, POLLIN);
}

/*
 * Listner start receive events of accept
 */
void _listner_start_accept(void) {
  if (_listener.accepting == 1)
    return;

  _listener.accepting = 1;
  poll_add_events(_listener.fd, POLLIN);
}

/*
 * Make the connection stop receive events of read
 */
void connection_stop_read(connection_t *con) {
  poll_remove_events(con->fd, POLLIN);
}

/*
 * Make the connection stop receive events of read
 */
void connection_start_read(connection_t *con) {
  poll_add_events(con->fd, POLLIN);
}

void connection_stop_write(connection_t *con) {
  poll_remove_events(con->fd, POLLOUT);
}

void connection_start_write(connection_t *con) {
  poll_add_events(con->fd, POLLOUT);
}
