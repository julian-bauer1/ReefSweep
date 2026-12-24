#pragma once
#include <stdint.h>

/* First tap starts an absolute 30-second window, never sliding. No user-visible
 * progress. The state belongs in device RAM and vanishes at every restart. */
struct ReefDeveloperUnlock {
    uint8_t taps;
    uint32_t first_tap_ms;
    bool unlocked;
    ReefDeveloperUnlock():taps(0U),first_tap_ms(0U),unlocked(false){}
    bool tap(uint32_t now) {
        if (unlocked) return true;
        if (taps==0U || (uint32_t)(now-first_tap_ms)>=30000U) {
            taps=0U;first_tap_ms=now;
        }
        if (++taps==10U) {unlocked=true;taps=0U;}
        return unlocked;
    }
};
