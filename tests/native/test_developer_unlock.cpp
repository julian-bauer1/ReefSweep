#include "../../src/platform/developer_unlock.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main() {
    ReefDeveloperUnlock gate;
    for (unsigned i=0;i<9;++i) assert(!gate.tap(i*100U));
    assert(gate.tap(900U));
    assert(gate.unlocked);
    ReefDeveloperUnlock expired;
    for (unsigned i=0;i<9;++i) assert(!expired.tap(i*250U));
    assert(!expired.tap(30000U)); // 10th after absolute deadline = new first
    for (unsigned i=0;i<8;++i) assert(!expired.tap(30001U+i*20U));
    assert(expired.tap(30200U));
    ReefDeveloperUnlock wrap;
    for (unsigned i=0;i<9;++i) assert(!wrap.tap(UINT32_MAX-100U+i*5U));
    assert(wrap.tap(10U)); // millis wraparound, still within 30 seconds
    puts("PASS: hidden ten-tap / 30s absolute window / wrap-safe");
    return 0;
}
