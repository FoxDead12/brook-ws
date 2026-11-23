#ifndef MODULES_H
#define MODULES_H

typedef struct {
  conn_t *conn;
  enum { MSG_HTTP_REQ,
         MSG_WS_FRAME } kind;
  void *session; // filled by the session module
  meta_t meta;   // path, headers, ws opcode...
  buf_t body;
} msg_t;

typedef struct {
  int (*on_execute)(http_t *http);
  int (*on_close)(http_t *http);
} module_t;

typedef struct {
  module_t *modules[MODULES_MAX];
  size_t count;
} module_manager_t;

#endif // !MODULES_H
