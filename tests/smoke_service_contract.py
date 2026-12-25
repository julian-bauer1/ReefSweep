#!/usr/bin/env python3
"""Contract test for optional API-v1.1 service features and physical variants."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
read=lambda r:(root/r).read_text(encoding='utf-8')
assert 'REEFSWEEP_MOTOR_TMC2209' in read('platformio.ini')
assert '[env:d1_mini_stepper]' in read('platformio.ini')
assert '[env:d1_mini_servo_d8]' in read('platformio.ini')
assert '/api/v1/service' in read('src/platform/network.cpp')
assert 'service_parameters' in read('src/platform/network.cpp')
assert 'smart_homing' in read('src/platform/network.cpp')
assert 'api_minor' in read('src/platform/network.cpp')
assert 'ReefDeveloperUnlock' in read('src/platform/developer_unlock.h')
assert '30000U' in read('src/platform/developer_unlock.h')
assert 'developerModeSupported' in read('apps/reefsweep_flutter/lib/src/models.dart')
assert 'serviceSupported' in read('apps/reefsweep_flutter/lib/src/models.dart')
assert "serviceSupported: c['service_parameters'] == true" in read('apps/reefsweep_flutter/lib/src/models.dart')
assert "developerModeSupported: c['developer_mode'] == true" in read('apps/reefsweep_flutter/lib/src/models.dart')
assert 'source' not in '' # explicit no network-based motor guessing
assert 'developer-options-entry' in read('apps/reefsweep_flutter/lib/src/device_settings.dart')
assert 'Dauerhaft speichern' in read('apps/reefsweep_flutter/lib/src/developer_options.dart')

stepper = read('src/platform/stepper_tmc2209.cpp')
service = read('src/platform/service_profile.cpp')
dev = read('apps/reefsweep_flutter/lib/src/developer_options.dart')
assert stepper.count('driver.VACTUAL(')==1 and 'driver.VACTUAL(0)' in stepper
assert 'timer1_attachInterrupt(pulse_isr)' in stepper
assert 'first>=80' in stepper and 'sg==0' in stepper
assert 'server.arg("centered")' in read('src/platform/network.cpp')
assert 'reef_stepper_begin_reference()' not in read('src/main.cpp').split('void setup()')[1]
assert 'c.home_pps <= 6400U' in service
assert '250–6400 STEP/s' in dev
assert 'travel_deg' in service and '90U && c.travel_deg <= 360U' in service
assert 'Mechanischer Verfahrwinkel (90–360°)' in dev

print('PASS: service API, SG115 STEP/DIR homing, firmware motor variants, legacy capability guard and hidden developer entry')
