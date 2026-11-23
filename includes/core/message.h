

typedef struct {

  connection *con;
  int protokol;

} message_t;

typedef struct {
  conn_t *conn;
  enum { MSG_HTTP_REQ,
         MSG_WS_FRAME } kind;
  void *session; // filled by the session module
  meta_t meta;   // path, headers, ws opcode...
  buf_t body;
} msg_t;
