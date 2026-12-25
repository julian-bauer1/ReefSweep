#pragma once
#include "reef_core/motion_planner.h"
#include "service_profile.h"
#include "reef_app/profiles.h"
#include <stdbool.h>
/* Single pre-release persistence format. Older prototype records are reset. */
bool reef_settings_begin(ReefMotionConfig *loaded);
bool reef_settings_set_runtime(const ReefMotionConfig *motion,
                               const ReefZoneConfig *zones,float center_trim_deg);
const ReefZoneConfig *reef_settings_zones(void);
float reef_settings_center_trim_deg(void);
bool reef_settings_save(void);
bool reef_settings_set_wifi(const char *ssid,const char *pass);
bool reef_settings_clear_wifi(void);
const char *reef_settings_wifi_ssid(void);
const char *reef_settings_wifi_pass(void);
bool reef_settings_has_wifi(void);
bool reef_settings_autostart(void);
float reef_settings_last_commanded_deg(void);
void reef_settings_set_autostart(bool enabled);
void reef_settings_set_last_commanded_deg(float degrees);
bool reef_settings_request_save(void);
void reef_settings_service(bool suitable_moment);
bool reef_settings_save_pending(void);
bool reef_settings_save_failed(void);

/* Service runtime changes are NOT persisted by ordinary motion/WiFi saves.
 * Persist only through explicit reef_settings_save_service(). */
const ReefServiceConfig &reef_settings_service_config(void);
bool reef_settings_apply_service(const ReefServiceConfig &next);
bool reef_settings_apply_stepper_travel_bounds(float min_deg,float max_deg);
bool reef_settings_save_service(void);

/* Profile extension lives after the byte-identical legacy settings record. */
const ReefProfileSet &reef_settings_profiles(void);
bool reef_settings_set_profiles(const ReefProfileSet &next);
ReefProfileRuntime &reef_settings_profile_runtime(void);
/* Save a legacy geometry edit into the currently active full profile. */
bool reef_settings_capture_profile(const ReefController &controller);
/* Called after completed calibration: preserve still-valid profiles, invalidate
 * those outside the new calibrated range and disable their schedule. */
void reef_settings_reconcile_calibration(const ReefController &controller);

bool reef_settings_capture_profile_parameters(const ReefController &controller);

bool reef_settings_profile_geometry_editable(void);

uint16_t reef_saved_span();
bool reef_save_span(uint16_t pulses);
