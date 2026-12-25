#include <Arduino.h>
#include <EEPROM.h>
#include <cassert>
#include <cstring>
#include <cstdio>
#include "platform/settings.h"
HardwareSerial Serial;
ESPClass ESP;
EEPROMClass EEPROM;

int main(){
    ReefMotionConfig c{};
    assert(reef_settings_begin(&c));
    assert(c.safety_min_deg==-157.5f && c.safety_max_deg==157.5f);
    assert(reef_settings_service_config().travel_deg==325);
    assert(reef_settings_set_wifi("fixture","dummy-password"));
    assert(reef_settings_apply_stepper_travel_bounds(-90,90));
    assert(reef_settings_save());
    assert(reef_settings_begin(&c));
    assert(c.safety_min_deg==-157.5f && c.safety_max_deg==157.5f);
    assert(!strcmp(reef_settings_wifi_ssid(),"fixture"));
    assert(reef_settings_apply_stepper_travel_bounds(-90,90));
    auto legacy=reef_service_defaults();legacy.travel_deg=180;
    assert(reef_settings_apply_service(legacy) && reef_settings_save_service());
    assert(reef_settings_begin(&c));
    assert(c.safety_min_deg==-90 && c.safety_max_deg==90);
    assert(!strcmp(reef_settings_wifi_ssid(),"fixture"));
    puts("PASS 325 degree default, implicit 180 migration, explicit limits and WLAN retained");
}
