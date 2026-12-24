#ifndef REEF_LED_PATTERN_H
#define REEF_LED_PATTERN_H

#include <stdbool.h>
#include <stdint.h>

/* D1 mini: LED_BUILTIN on GPIO2 (D4) is active LOW.
 * The blue LED remains lit while associated to home WLAN, except for a
 * short OFF heartbeat every three seconds. Call from the main loop;
 * do not block timing-critical servo servicing with delays.
 */
#define REEF_LED_CONNECTED_PERIOD_MS 3000U
#define REEF_LED_CONNECTED_OFF_MS 90U

static inline bool reef_led_connected_illuminated(uint32_t milliseconds_since_join)
{
    if (milliseconds_since_join < REEF_LED_CONNECTED_PERIOD_MS)
        return true;
    return (milliseconds_since_join % REEF_LED_CONNECTED_PERIOD_MS)
            >= REEF_LED_CONNECTED_OFF_MS;
}

#endif
