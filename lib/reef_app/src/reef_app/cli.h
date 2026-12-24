#ifndef REEF_APP_CLI_H
#define REEF_APP_CLI_H

#include "reef_app/controller.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ASCII command in, single bounded ASCII reply out. Output is always NUL terminated. */
void reef_cli_execute(ReefController *app, const char *line,
                      char *reply, size_t reply_size);

#ifdef __cplusplus
}
#endif
#endif
