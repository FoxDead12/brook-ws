#ifndef GATEKEEPER_H
#define GATEKEEPER_H

#include "core/types.h"
#include "http/response.h"
#include "modules/modules.h"

int gatekeeper_on_setup(message_t *message);
int gatekeeper_on_execute(message_t *message_t);

#endif // !GATEKEEPER_H
