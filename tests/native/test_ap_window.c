#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../../src/platform/ap_window.h"

int main(void) {
    const uint32_t boot=325U;
    assert(reef_setup_ap_remaining_ms(boot,boot)==600000UL);
    assert(reef_setup_ap_remaining_ms(boot+20000U,boot)==580000UL);
    assert(reef_setup_ap_remaining_ms(boot+599999U,boot)==1U);
    assert(reef_setup_ap_remaining_ms(boot+600000U,boot)==0U);
    assert(reef_setup_ap_remaining_ms(boot+950000U,boot)==0U);
    const uint32_t around_wrap=UINT32_MAX-100U;
    assert(reef_setup_ap_remaining_ms(around_wrap,around_wrap)==600000UL);
    assert(reef_setup_ap_remaining_ms(around_wrap+500000UL,around_wrap)==100000UL);
    assert(reef_setup_ap_remaining_ms(around_wrap+600000UL,around_wrap)==0U);
    // Wrong password / offline network must NEVER end setup access.
    assert(!reef_setup_ap_should_close(boot+700000U, boot, false, false, false, false));
    assert(!reef_setup_ap_should_close(boot+700000U, boot, false, true, false, false));
    assert(!reef_setup_ap_should_close(boot+700000U, boot, true, true, true, false));
    assert(!reef_setup_ap_should_close(boot+500000U, boot, true, true, false, false));
    // App confirmation can close early; no confirmation closes on timeout.
    assert(reef_setup_ap_should_close(boot+500000U, boot, true, true, false, true));
    assert(reef_setup_ap_should_close(boot+600000U, boot, true, true, false, false));
    puts("PASS: AP timeout and confirmed-close safety, including rollover");
    return 0;
}
