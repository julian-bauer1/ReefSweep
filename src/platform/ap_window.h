#ifndef REEF_SETUP_AP_WINDOW_H
#define REEF_SETUP_AP_WINDOW_H
#include <stdint.h>
#include <stdbool.h>

// Monotonic millisecond counter, unsigned subtraction handles counter wrap.
#define REEF_SETUP_AP_WINDOW_MS 600000UL
static inline uint32_t reef_setup_ap_remaining_ms(uint32_t now_ms, uint32_t opened_ms) {
    const uint32_t elapsed = now_ms - opened_ms;
    return elapsed >= REEF_SETUP_AP_WINDOW_MS ? 0U :
           REEF_SETUP_AP_WINDOW_MS - elapsed;
}
// Keep a unit discoverable while onboarding is incomplete, even if the
// 10-minute grace period has elapsed. A successful STA connection and
// persisted credentials are mandatory before shutting down setup access.
static inline bool reef_setup_ap_should_close(uint32_t now_ms,
    uint32_t opened_ms, bool sta_connected, bool credentials_saved,
    bool provisioning_active, bool home_confirmed) {
    return sta_connected && credentials_saved && !provisioning_active &&
        (home_confirmed || reef_setup_ap_remaining_ms(now_ms,opened_ms)==0U);
}
#endif
