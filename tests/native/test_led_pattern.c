#include "reef/led_pattern.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    assert(reef_led_connected_illuminated(0U));
    assert(reef_led_connected_illuminated(2999U));
    assert(!reef_led_connected_illuminated(3000U));
    assert(!reef_led_connected_illuminated(3089U));
    assert(reef_led_connected_illuminated(3090U));
    assert(reef_led_connected_illuminated(5999U));
    assert(!reef_led_connected_illuminated(6000U));
    assert(reef_led_connected_illuminated(6090U));
    // Simulate uint32_t millis() wrapping while the station stays connected.
    const uint32_t joined_at = UINT32_MAX - 2000U;
    const uint32_t now = joined_at + 3000U;
    assert(!reef_led_connected_illuminated((uint32_t)(now - joined_at)));
    assert(reef_led_connected_illuminated((uint32_t)(now + 90U - joined_at)));
    puts("PASS: D1 mini LED stays blue while connected with a short OFF heartbeat every 3 s");
    return 0;
}
