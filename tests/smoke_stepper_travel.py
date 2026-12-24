#!/usr/bin/env python3
"""Source contract for configurable 90..360 degree stepper travel."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
read=lambda r:(root/r).read_text(encoding='utf-8')
service_h=read('src/platform/service_profile.h')
service_c=read('src/platform/service_profile.cpp')
settings=read('src/platform/settings.cpp')
stepper=read('src/platform/stepper_tmc2209.cpp')
network=read('src/platform/network.cpp')
main=read('src/main.cpp')
controller=read('lib/reef_app/src/reef_app/controller.c')
arc=read('apps/reefsweep_flutter/lib/src/arc.dart')
dev=read('apps/reefsweep_flutter/lib/src/developer_options.dart')
web=read('src/platform/web_ui.h')
assert 'uint16_t travel_deg' in service_h
assert 'c.travel_deg >= 90U && c.travel_deg <= 360U' in service_c
assert 'reef_service_axis_min_deg' in service_c and 'reef_service_axis_max_deg' in service_c
assert 'v[1]=2U' in settings and 'service_write16(v,13,c.travel_deg)' in settings
assert 'v[1]>=2U ? service_read16(v,13) : uint16_t(180U)' in settings
assert 'reef_settings_apply_stepper_travel_bounds' in settings
assert 'motion_inside_motor_limits' in controller
assert 'caps.min_deg' in controller and 'caps.max_deg' in controller
assert 'reef_service_axis_min_deg(config)' in stepper and 'reef_service_axis_max_deg(config)' in stepper
assert main.index('reef_stepper_apply_parameters(reef_settings_service_config())') < main.index('reef_controller_initialize(&controller, &config, clock_source, motor)')
initialize_body=stepper[stepper.index('bool initialize(void *)'):stepper.index('bool arm(void *,float angle)')]
assert 'config=reef_service_defaults();' not in initialize_body
assert '"travel_deg"' in network and 'next.travel_deg=(uint16_t)x' in network
assert 'Mechanischer Verfahrwinkel (90–360°)' in dev
assert 'span * math.pi / 180' in arc and 'angle.clamp(low, high)' in arc
assert 'ReefArcEditor' in arc and 'hitRadius = math.max(48.0' in arc
assert 'handleRadius -= 10' in arc and 'handleRadius += 10' in arc
assert 'const safetyMin=Number(lastZones?.safety_min_deg ?? -90)' in web
assert 'zoneArcPath(safetyMin,safetyMax)' in web
print('PASS: configurable 90..360 degree stepper travel, persistence and dynamic Flutter/web arcs')
