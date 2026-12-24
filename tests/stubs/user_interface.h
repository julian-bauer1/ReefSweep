#pragma once
#include <stdint.h>
inline uint32_t os_random(void) {
    static uint32_t state=0x4C3DA219U;
    state ^= state<<13U;state ^= state>>17U;state ^= state<<5U;
    return state;
}
