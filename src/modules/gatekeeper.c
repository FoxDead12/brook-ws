#include "modules/gatekeeper.h"
#include "core/types.h"
#include "modules/modules.h"
#include <stdio.h>

int gatekeeper_on_setup(message_t *message) {

  printf("ohhhh my goood im in setup\n");

  return BROOK_OK;
}

int gatekeeper_on_execute(message_t *message) {

  return BROOK_OK;
  return http_finalize_success_request(message->http, 200, "Registo criado com sucesso!");

  // example simple throw a simple error if cliente has a body
  const char *m = "The route passe don\'t exist";
  http_finalize_error_request(message->http, 404, m);

  return BROOK_CLOSE;
}
