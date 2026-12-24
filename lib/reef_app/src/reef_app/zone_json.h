#ifndef REEF_APP_ZONE_JSON_H
#define REEF_APP_ZONE_JSON_H

#include <stdbool.h>
#include <stddef.h>
#include "reef_app/controller.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Serialized by the same pure-C function used by the ESP8266 HTTP handler.
 * Writes a COMPLETE JSON document including both closing braces.
 * On failure the output must not be used as a response. */
bool reef_zones_status_json(const ReefController *app, char *output, size_t capacity);

#ifdef __cplusplus
}
#endif
#endif
