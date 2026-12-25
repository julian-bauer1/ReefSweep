#include "network.h"
#include "settings.h"
#if defined(REEFSWEEP_MOTOR_TMC2209)
#include "stepper_tmc2209.h"
#endif
#include "../board/board_profile.h"
#include "reef/version.h"
#include "reef_app/zone_json.h"

#include <Arduino.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(REEFSWEEP_BOARD_D1_MINI)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <DNSServer.h>
#include <Updater.h>
// Firmware images are RSA/SHA-256 signed by the release process. The public
// verification key is generated locally from an operator-supplied PEM file.
// No key => OTA FAILS CLOSED (USB flashing still works).
#if defined(__has_include)
#  if __has_include("reef/ota_public_key_generated.h")
#    include "reef/ota_public_key_generated.h"
#    define REEF_OTA_HAS_PUBLIC_KEY 1
#  endif
#endif
#ifndef REEF_OTA_HAS_PUBLIC_KEY
#  define REEF_OTA_HAS_PUBLIC_KEY 0
#endif
#if REEF_OTA_HAS_PUBLIC_KEY
#  include <BearSSLHelpers.h>
#endif
#include "web_ui.h"
#include "ap_window.h"
#include "developer_unlock.h"

namespace {
ESP8266WebServer server(80);
DNSServer dns;
// ESP8266's cooperative execution stack is small. Large local HTTP JSON
// arrays in v0.5.1 could corrupt its stack canary during status polling.
// All HTTP handlers are synchronous on the Arduino loop, so reuse one
// global (BSS) response buffer rather than allocating 1.8-2.2 KiB per call.
constexpr size_t HTTP_JSON_CAP = 4096U;
char http_json_buffer[HTTP_JSON_CAP] = {};
char http_escape_buffer[200] = {};
ReefController *app = nullptr;
String host;
String access_point;
bool ap_active = false;
// A setup AP stays reachable while the first Wi-Fi setup is incomplete.
// After a successful STA join it is closed on explicit app confirmation,
// or after the normal setup window. Never strand an unconfigured device.
uint32_t ap_started_ms = 0;
uint32_t ap_close_due_ms = 0;
constexpr uint32_t AP_CONFIRM_CLOSE_DELAY_MS = 1500U;
constexpr uint32_t WIFI_JOIN_DELAY_MS = 1800U;
bool wifi_join_pending = false;
uint32_t wifi_join_due_ms = 0;
bool mdns_active = false;
// During onboarding, new credentials are held only in RAM until STA actually
// joins the requested SSID. A bad password must never destroy working settings.
String staged_wifi_ssid;
String staged_wifi_password;
bool wifi_provision_in_progress = false;
String wifi_join_error;
bool ntp_initialized = false;
uint32_t wifi_scan_last_start_ms=0U;
constexpr uint32_t WIFI_SCAN_THROTTLE_MS=12000U;

bool started_station_attempt = false;
uint32_t wifi_attempt_start_ms = 0;
uint32_t restart_due_ms = 0;
constexpr uint32_t WIFI_TIMEOUT_MS = 18000;
// Local prototype: no AP or web password. OTA requires explicit physical
// authorization from the USB serial console before an upload can start.
constexpr uint32_t OTA_UNLOCK_WINDOW_MS = 300000U; // 5 min, wrap-safe
bool ota_serial_unlocked = false;
// All OTA paths (web and Flutter) share this verifier and are locked if the
// public key was not compiled into the firmware. A private key NEVER lives here.
bool ota_signature_active = false;
#if REEF_OTA_HAS_PUBLIC_KEY
BearSSL::PublicKey ota_public_key(REEF_OTA_PUBLIC_KEY_PEM);
BearSSL::HashSHA256 ota_signature_hash;
BearSSL::SigningVerifier ota_signature_verifier(&ota_public_key);
#endif
uint32_t ota_unlocked_at_ms = 0U;
bool ota_window_open() {
    return ota_serial_unlocked &&
           (uint32_t)(millis() - ota_unlocked_at_ms) < OTA_UNLOCK_WINDOW_MS;
}
bool ota_ready() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if (reef_stepper_report().referencing || reef_stepper_report().referenced) return false;
#endif
    return ota_signature_active && ota_window_open() && !ap_active &&
           WiFi.status() == WL_CONNECTED && app != nullptr &&
           !app->armed && app->mode == REEF_MODE_STOPPED &&
           !reef_settings_autostart() && !reef_settings_save_pending() &&
           !reef_settings_save_failed();
}

uint32_t ota_max_image_bytes() {
    const uint32_t space = ESP.getFreeSketchSpace();
    return space <= 0x2000U ? 0U : (space - 0x1000U) & 0xFFFFF000U;
}

const char *ota_block_reason() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if (reef_stepper_report().referencing || reef_stepper_report().referenced) return "motor_enabled_or_homing";
#endif
    if (!ota_signature_active) return "signature_verifier_not_provisioned";
    if (!ota_window_open()) return "serial_unlock_required";
    if (ap_active) return "setup_ap_active";
    if (WiFi.status() != WL_CONNECTED) return "home_wifi_required";
    if (app == nullptr || app->armed || app->mode != REEF_MODE_STOPPED ||
        reef_settings_autostart()) return "motor_must_be_off";
    if (reef_settings_save_pending()) return "settings_save_pending";
    if (reef_settings_save_failed()) return "settings_save_failed";
    if (!ota_max_image_bytes()) return "insufficient_flash_space";
    return nullptr;
}

void json(int code, const char *data);
void error(int code, const char *message);

void firmware_info_handler() {
    const char *blocked = ota_block_reason();
    const uint32_t remaining = ota_window_open() ?
      (OTA_UNLOCK_WINDOW_MS - (uint32_t)(millis() - ota_unlocked_at_ms)) : 0U;
    const int written = snprintf(http_json_buffer, sizeof(http_json_buffer),
      "{\"ok\":true,\"board\":\"%s\",\"firmware\":\"%s\","
      "\"api_version\":%d,\"ota_protocol\":1,\"signature_required\":true,"
      "\"signing_key_installed\":%s,\"ota_ready\":%s,"
      "\"blocked_reason\":\"%s\",\"serial_unlock_remaining_ms\":%lu,"
      "\"max_upload_bytes\":%lu}",
      REEF_BOARD_ID, REEF_FIRMWARE_VERSION, REEF_API_VERSION,
      ota_signature_active ? "true" : "false", blocked == nullptr ? "true" : "false",
      blocked == nullptr ? "" : blocked, (unsigned long)remaining,
      (unsigned long)ota_max_image_bytes());
    if (written < 0 || (size_t)written >= sizeof(http_json_buffer)) {
        error(500, "firmware info buffer exceeded"); return;
    }
    json(200, http_json_buffer);
}
// ESP8266 AP+STA is a single-radio device: joining a WLAN on a different
// channel may momentarily drop clients of the setup AP. Never claim it cannot.
const char *wifi_state_name() {
    if (wifi_join_pending) return "queued";
    if (wifi_join_error.length() != 0) return wifi_join_error.c_str();
    if (WiFi.status() == WL_CONNECTED) return "connected";
    if (!reef_settings_has_wifi()) return "not_configured";
    if (!started_station_attempt) return "idle";
    if (WiFi.status() == WL_NO_SSID_AVAIL) return "ssid_not_found";
    if (WiFi.status() == WL_CONNECT_FAILED) return "auth_failed";
    if ((uint32_t)(millis() - wifi_attempt_start_ms) >= WIFI_TIMEOUT_MS)
        return "timeout";
    return "connecting";
}

void close_setup_ap() {
    if (!ap_active) return;
    dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    ap_active = false;
    ap_close_due_ms = 0;
    Serial.println("Setup AP closed; home WLAN stays online.");
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("ReefSweep remains available on home WLAN: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("WARNING: home WLAN disconnected after AP close; reboot to reopen setup AP.");
    }
}
// Signed image upload, available only after physical serial unlock, safe
// motor shutdown and a completed setup-AP handover.
bool update_started = false;
bool update_image_header_checked = false;
bool update_success = false;
bool update_failed = false;
const char *update_failure = "upload not started";


void json_escape(const char *src, char *dest, size_t size) {
    if (size == 0) return;
    size_t n = 0;
    for (const unsigned char *p = reinterpret_cast<const unsigned char*>(src);
         *p && n + 7 < size; ++p) {
        if (*p == '\"' || *p == '\\') {
            dest[n++] = '\\'; dest[n++] = static_cast<char>(*p);
        } else if (*p < 0x20) {
            const int count = snprintf(dest+n, size-n, "\\u%04x", (unsigned)*p);
            if (count > 0) n += static_cast<size_t>(count);
        } else {
            dest[n++] = static_cast<char>(*p);
        }
    }
    dest[n] = '\0';
}

void json(int code, const char *data) {
    server.sendHeader("Cache-Control", "no-store, max-age=0");
    server.send(code, "application/json; charset=utf-8", data);
}

void error(int code, const char *message) {
    char body[192];
    snprintf(body, sizeof(body), "{\"ok\":false,\"error\":\"%s\"}", message);
    json(code, body);
}

bool number(const char *name, float &result) {
    if (!server.hasArg(name)) return false;
    String text = server.arg(name);
    if (text.length() == 0 || text.length() > 24) return false;
    char *end = nullptr;
    const float value = strtof(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0' || !isfinite(value)) return false;
    result = value;
    return true;
}

bool integer(const char *name, uint32_t &result) {
    if (!server.hasArg(name)) return false;
    String text = server.arg(name);
    if (!text.length() || text.length() > 9) return false;
    for (size_t i = 0; i < text.length(); ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
    }
    const unsigned long value = strtoul(text.c_str(), nullptr, 10);
    result = static_cast<uint32_t>(value);
    return true;
}

void start_ap() {
    if (ap_active) return;
    WiFi.mode(WIFI_AP_STA);
    const bool started = WiFi.softAP(access_point.c_str());
    if (!started) {
        Serial.println("ERROR: unable to start ReefSweep configuration AP");
        return;
    }
    ap_active = true;
    ap_started_ms = millis();
    dns.start(53, "*", WiFi.softAPIP());
    Serial.print("AP SSID: "); Serial.println(access_point);
    Serial.print("Free heap after AP start: "); Serial.println(ESP.getFreeHeap());
    Serial.println("Setup AP security: OPEN (development only)");
    Serial.println("Web: no login; http://192.168.4.1/");
    Serial.println("Setup AP remains available until WiFi setup succeeds; then 10-minute timeout or app confirmation.");
}

void start_station(bool use_staged = false) {
    if (!use_staged && !reef_settings_has_wifi()) return;
    if (use_staged && staged_wifi_ssid.length() == 0) return;
    // Critical for provisioning: NEVER discard the setup AP when attempting
    // to join a newly configured network. Status/IP remain readable via AP.
    WiFi.mode(ap_active ? WIFI_AP_STA : WIFI_STA);
    WiFi.hostname(host.c_str());
    const char *ssid = use_staged ? staged_wifi_ssid.c_str() : reef_settings_wifi_ssid();
    const char *pass = use_staged ? staged_wifi_password.c_str() : reef_settings_wifi_pass();
    // Force a fresh association even when only the password changes for the
    // currently connected SSID; do not mistake an old session for new success.
    if (use_staged) WiFi.disconnect();
    WiFi.begin(ssid, pass);
    wifi_attempt_start_ms = millis();
    wifi_join_pending = false;
    wifi_join_due_ms = 0;
    started_station_attempt = true;
    Serial.print("Free heap before STA connect: "); Serial.println(ESP.getFreeHeap());
    Serial.print("Connecting to 2.4GHz WLAN: ");
    Serial.println(ssid); // NEVER print the password
}

void service_wifi_provisioning() {
    if (!wifi_provision_in_progress || wifi_join_pending) return;
    if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == staged_wifi_ssid.c_str()) {
        const bool saved = reef_settings_set_wifi(staged_wifi_ssid.c_str(),
                                                 staged_wifi_password.c_str());
        wifi_provision_in_progress = false;
        staged_wifi_password = String();
        staged_wifi_ssid = String();
        wifi_join_error = saved ? String() : String("save_failed");
        Serial.println(saved ? "WiFi provisioning confirmed and saved" :
                     "WiFi connected but EEPROM save FAILED");
        return;
    }
    if (WiFi.status() == WL_CONNECT_FAILED || WiFi.status() == WL_NO_SSID_AVAIL ||
        (uint32_t)(millis() - wifi_attempt_start_ms) >= WIFI_TIMEOUT_MS) {
        const char *reason = WiFi.status() == WL_CONNECT_FAILED ? "auth_failed" :
                             WiFi.status() == WL_NO_SSID_AVAIL ? "ssid_not_found" : "timeout";
        wifi_join_error = reason;
        wifi_provision_in_progress = false;
        staged_wifi_password = String();
        staged_wifi_ssid = String();
        WiFi.disconnect();
        if (reef_settings_has_wifi()) start_station(); // rollback to known credentials
        else started_station_attempt = false;
        Serial.print("WiFi provisioning failed; old credentials retained: ");
        Serial.println(reason);
    }
}

bool integer(const char *key, uint32_t &out);
// Developer unlock is a convenience gate, NOT network authentication.
// It resets at device restart and does not grant bypass of motor safety limits.
ReefDeveloperUnlock unlock_state;
bool &dev_active=unlock_state.unlocked;
bool service_developer_tap(uint32_t now) {
    return unlock_state.tap(now);
}

void service_reply() {
    const ReefServiceConfig &c=reef_settings_service_config();
#if defined(REEFSWEEP_MOTOR_TMC2209)
    const ReefStepperReport r=reef_stepper_report();
    const int written=snprintf(http_json_buffer,sizeof(http_json_buffer),
        "{\"ok\":true,\"supported\":true,\"developer_enabled\":%s,"
        "\"motor_kind\":2,\"auto_home\":%s,"
        "\"home_pps\":%u,\"motor_current_ma\":%u,\"steps_per_rev\":%u,"
        "\"home_max_steps\":%u,\"home_direction\":%d,\"sg_threshold\":%u,\"travel_deg\":%u,"
        "\"uart_ok\":%s,\"referencing\":%s,\"referenced\":%s,"
        "\"fault\":%s,\"sg_result\":%ld,\"driver_state\":\"%s\","
        "\"span\":%u,\"saved_span\":%u,\"residual\":%d,\"early\":%u,"
        "\"accel\":%.2f,\"dwell\":%lu,\"ref_speed\":%u,\"ref_side\":%d,\"due_s\":%u,\"last_stop\":\"%s\","
        "\"drv\":%u,\"gstat\":%u,\"uart_bad\":%u,\"uart_timeouts\":%u,"
        "\"steps\":%ld,\"target_steps\":%ld,\"limit_deg\":%.1f,\"home_free\":true,\"reference_minutes\":%u,\"save_pending\":%s}",
        dev_active?"true":"false","false",1200U,250U,3200U,3120U,-1,1U,
        (unsigned)c.travel_deg,r.uart_ok?"true":"false",r.referencing?"true":"false",
        r.referenced?"true":"false",r.fault?"true":"false",
        (long)r.sg_result,r.state,reef_reference_span(),unsigned(reef_saved_span()),
        reef_reference_residual(),reef_reference_early(),
        double(app->planner.config.accel_deg_s2),(unsigned long)app->planner.config.dwell_ms,
        reef_reference_speed(),reef_reference_side(),reef_reference_remaining(),reef_last_stop(),
        reef_drv_status(),reef_gstat(),reef_uart_bad(),reef_uart_timeouts(),
        (long)r.steps,(long)r.target_steps,(double)reef_service_axis_max_deg(c),reef_reference_minutes(),
        reef_settings_save_pending()?"true":"false");
#else
    const int written=snprintf(http_json_buffer,sizeof(http_json_buffer),
        "{\"ok\":true,\"supported\":true,\"developer_enabled\":%s,"
        "\"motor_kind\":1,\"auto_home\":false}",dev_active?"true":"false");
    (void)c;
#endif
    if (written<0 || (size_t)written>=sizeof(http_json_buffer))
        {error(500,"service response too long");return;}
    json(200,http_json_buffer);
}

void service_handler_get() {service_reply();}
void service_handler_post() {
    if(server.hasArg("device_id") && !(server.arg("device_id")==host.c_str())){
        error(409,"device changed");return;
    }
    const String cmd=server.arg("cmd");
    if (cmd=="tap") { (void)service_developer_tap(millis());service_reply();return; }
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(cmd=="cancel"){
        reef_stepper_cancel_reference();reef_controller_off(app);service_reply();return;
    }
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
    if(cmd=="interval"){
        uint32_t minutes,speed=reef_reference_speed();
        int side=reef_reference_side();
        if(server.hasArg("side")){
            const String v=server.arg("side");
            if(!(v=="1") && !(v=="-1")){error(422,"invalid side");return;}
            side=v=="1"?1:-1;
        }
        if(!integer("minutes",minutes) || minutes>1440 ||
           (server.hasArg("speed") && !integer("speed",speed)) ||
           !reef_reference_options(minutes,speed,side)){
            error(422,"minutes 0..1440, speed 1..10");return;
        }
        service_reply();return;
    }
    if (cmd=="home") {
        const bool from_here=server.arg("free_start")=="1";
        const bool centered=server.arg("centered")=="1";
        if (from_here==centered || app->armed || app->mode!=REEF_MODE_STOPPED ||
            !reef_stepper_begin_reference(from_here)){
            error(409,"Startart bestaetigen, Motor AUS, 3200 Pulse/U und UART pruefen");return;
        }
        service_reply();return;
    }
    if(cmd=="auto_home"){error(409,"explicit start required");return;}
    if (cmd=="save") {
        if (!reef_settings_save_service()) {error(500,"EEPROM service save failed");return;}
        service_reply();return;
    }
    if (cmd=="probe") {
        if (!dev_active || app->armed || !reef_stepper_probe())
            {error(409,"UART probe not available");return;}
        service_reply();return;
    }
    if (cmd=="apply") {
        if (!dev_active || app->armed || app->mode!=REEF_MODE_STOPPED ||
            reef_stepper_report().referencing) {error(403,"developer unlock and motor OFF required");return;}
        ReefServiceConfig next=reef_settings_service_config();
        uint32_t x;
        if (!integer("home_pps",x) || x>65535U) {error(422,"invalid homing speed");return;}
        next.home_pps=(uint16_t)x;
        if (!integer("motor_current_ma",x) || x>65535U) {error(422,"invalid motor current");return;}
        next.motor_current_ma=(uint16_t)x;
        if (!integer("steps_per_rev",x) || x>65535U) {error(422,"invalid steps/rev");return;}
        next.steps_per_rev=(uint16_t)x;
        if (!integer("home_max_steps",x) || x>65535U) {error(422,"invalid maximum homing steps");return;}
        next.home_max_steps=(uint16_t)x;
        if (!integer("sg_threshold",x) || x<1U || x>255U) {error(422,"invalid SG threshold (1..255)");return;}
        next.sg_threshold=(uint8_t)x;
        if (!integer("travel_deg",x) || x>65535U) {error(422,"invalid travel angle");return;}
        next.travel_deg=(uint16_t)x;
        const String direction=server.arg("home_direction");
        if (!(direction=="-1" || direction=="1")) {error(422,"invalid home direction");return;}
        next.home_direction=direction=="-1"?-1:1;
        if (next.steps_per_rev!=3200 || next.home_direction!=-1 || next.home_pps!=1200 ||
            next.motor_current_ma!=250 || next.home_max_steps!=3120 || next.sg_threshold!=1 ||
            (next.travel_deg>315 && next.travel_deg!=325) || !reef_service_valid(next)) {error(422,"unsafe service settings");return;}
        const float next_min=reef_service_axis_min_deg(next);
        const float next_max=reef_service_axis_max_deg(next);
        ReefMotionConfig next_motion=app->planner.config;
        next_motion.safety_min_deg=next_min;next_motion.safety_max_deg=next_max;
        if (!reef_motion_config_valid(&next_motion) ||
            !reef_zones_valid(&app->planner.zones,&next_motion) ||
            app->planner.commanded_deg<next_motion.left_deg ||
            app->planner.commanded_deg>next_motion.right_deg ||
            !reef_settings_apply_stepper_travel_bounds(next_min,next_max) ||
            !reef_motion_update_stopped(&app->planner,&next_motion) ||
            !reef_stepper_apply_parameters(next) ||
            !reef_settings_apply_service(next)) {
            error(422,"travel angle conflicts with current zone plan or service settings");return;
        }
        service_reply();return;
    }
#else
    if (cmd=="save" && dev_active) {service_reply();return;}
#endif
    error(404,"unknown service action or not supported for this motor");
}

// App identity contract: stable across DHCP changes and firmware updates.
// A user-facing alias is stored only in the app until device-side naming is added.
void device_handler() {
    const ReefMotorCapabilities capabilities = reef_controller_motor_capabilities(app);
    const int written = snprintf(http_json_buffer, sizeof(http_json_buffer),
        "{\"ok\":true,\"api_version\":1,\"api_minor\":4,\"device_id\":\"%s\","
        "\"device_name\":\"%s\",\"hostname\":\"%s\","
        "\"firmware\":\"%s\",\"board\":\"%s\","
        "\"motor_kind\":%d,\"motor_min_deg\":%.2f,\"motor_max_deg\":%.2f,"
        "\"capabilities\":{\"zones_max\":6,\"manual\":true,"
        "\"wifi_onboarding\":true,\"calibration\":%s,\"position_feedback\":%s,"
        "\"reference_required\":%s,\"can_hold\":%s,\"ota_serial_unlock\":true,"
        "\"service_parameters\":true,\"developer_mode\":true,"
        "\"smart_homing\":%s,\"tmc2209_diagnostics\":%s,\"live_position\":true,\"profiles\":true,\"schedule\":true,\"profiles_max\":4,\"schedule_max\":8,\"shared_zone_plan\":true}}",
        host.c_str(), host.c_str(), host.c_str(), REEF_FIRMWARE_VERSION, REEF_BOARD_ID,
        (int)capabilities.kind, (double)capabilities.min_deg,
        (double)capabilities.max_deg,
        (capabilities.kind == REEF_MOTOR_SERVO_POSITION &&
         app->motor.set_zero_offset_deg != nullptr) ? "true" : "false",
        capabilities.position_feedback ? "true" : "false",
        capabilities.reference_required ? "true" : "false",
        capabilities.can_hold ? "true" : "false",
        capabilities.kind==REEF_MOTOR_STEPPER?"true":"false",
        capabilities.kind==REEF_MOTOR_STEPPER?"true":"false");
    if (written < 0 || (size_t)written >= sizeof(http_json_buffer)) {
        error(500, "device info buffer exceeded");
        return;
    }
    json(200, http_json_buffer);
}

// The Android overview must not request the large diagnostics/configuration
// payload several times a second. A tiny, bounded JSON response avoids heap
// pressure and expensive WLAN/time/diagnostic queries in the motion loop.
// No motor commands, no storage reads, no EEPROM writes here.
void live_position_handler() {
    const float position = app->planner.commanded_deg;
    if (!isfinite(position)) { error(503, "position unavailable"); return; }
    unsigned flags=app->armed?1U:0U;
    long due=-1;
#if defined(REEFSWEEP_MOTOR_TMC2209)
    const ReefStepperReport sr=reef_stepper_report();
    flags|=(sr.referenced?2U:0U)|(sr.fault?4U:0U)|(sr.referencing?8U:0U)|
           (reef_reference_side()>0?16U:0U);
    if(reef_reference_minutes() && sr.referenced)due=long(reef_reference_remaining());
#endif
    char body[144];
    const int written = snprintf(body, sizeof(body),
        "{\"ok\":true,\"position_deg\":%.3f,\"active_profile\":%u,\"profile_revision\":%lu,\"m\":\"%s\",\"f\":%u,\"d\":%ld}", (double)position,
        (unsigned)reef_settings_profile_runtime().active_profile,
        (unsigned long)reef_settings_profile_runtime().revision,
        reef_controller_mode_name(app->mode),flags,due);
    if (written < 0 || (size_t)written >= sizeof(body)) {
        error(500, "live position buffer exceeded"); return;
    }
    json(200, body);
}

void status_handler() {
    char (&body)[HTTP_JSON_CAP] = http_json_buffer;
    const time_t epoch=time(nullptr);
    bool time_valid=epoch>1700000000;
    char local_time[36]={};
    if (time_valid) {
        struct tm tm_local={};
#if defined(_WIN32)
        // MinGW's Windows CRT does not provide POSIX localtime_r(). This
        // branch is used by native host checks, not by ESP8266 firmware.
        // Copy immediately because localtime() uses static storage.
        const struct tm *parts=localtime(&epoch);
        if (parts != nullptr) tm_local=*parts;
#else
        const struct tm *parts=localtime_r(&epoch,&tm_local);
#endif
        // Report valid wall-clock time only when conversion/formatting worked.
        time_valid=parts != nullptr &&
            strftime(local_time,sizeof(local_time),"%Y-%m-%d %H:%M:%S %Z",&tm_local) != 0U;
    }
    const ReefMotionConfig &c = app->planner.config;
    // MANUAL uses its own ramp controller; the sweep planner stays STOPPED.
    // Never claim the actuator is stopped while a manual target is in flight.
    const char *motion_label=reef_motion_state_name(app->planner.state);
    if (app->mode==REEF_MODE_MANUAL || app->mode==REEF_MODE_CALIBRATION)
        motion_label=fabsf(app->manual_target_deg-app->planner.commanded_deg)>0.02f
            ? "MOVING_TO_TARGET" : "HOLDING_TARGET";
    const ReefMotorCapabilities mc=reef_controller_motor_capabilities(app);
    const ReefMotorFeedback mf=reef_controller_motor_feedback(app);
    char measured_position[28]="null";
    if (mc.position_feedback && mf.position_valid && isfinite(mf.measured_position_deg)) {
        snprintf(measured_position,sizeof(measured_position),"%.3f",(double)mf.measured_position_deg);
    }
    const String ip = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() :
                                                     WiFi.softAPIP().toString();
    const bool station_ok = WiFi.status() == WL_CONNECTED;
    const char *net = station_ok ? (ap_active ? "AP+STA" : "STA") :
                      (ap_active ? "AP" : "CONNECTING");
    const char *connection = wifi_state_name();
    const String sta_ip = station_ok ? WiFi.localIP().toString() : String("");
    const String ap_ip = ap_active ? WiFi.softAPIP().toString() : String("");
    char (&ssid_json)[200] = http_escape_buffer;
    json_escape(reef_settings_has_wifi() ? reef_settings_wifi_ssid() : "",
                ssid_json, sizeof(ssid_json));
    const uint32_t ap_remaining = ap_active ?
        reef_setup_ap_remaining_ms(millis(), ap_started_ms) : 0U;
    const int written = snprintf(body, sizeof(body),
        "{\"ok\":true,\"api_version\":1,\"firmware\":\"%s\","
        "\"armed\":%s,\"mode\":\"%s\",\"motion_state\":\"%s\","
        "\"position_deg\":%.3f,\"position_measured\":%s,\"measured_position_deg\":%s,"
        "\"manual_target_deg\":%.3f,\"velocity_deg_s\":%.3f,"
        "\"pulse_us\":%d,\"motor_kind\":%d,\"motor_min_deg\":%.2f,\"motor_max_deg\":%.2f,\"motor_feedback_available\":%s,\"motor_referenced\":%s,\"motor_fault\":%s,\"feed_remaining_ms\":%lu,"
        "\"uptime_ms\":%lu,\"free_heap\":%lu,"
        "\"network_mode\":\"%s\",\"ip\":\"%s\","
        "\"sta_connected\":%s,\"sta_ip\":\"%s\","
        "\"ap_active\":%s,\"ap_ip\":\"%s\","
        "\"connection_state\":\"%s\",\"wifi_status_code\":%d,"
        "\"wifi_join_pending\":%s,\"wifi_attempt_elapsed_ms\":%lu,"
        "\"wifi_provisioning\":%s,\"wifi_join_error\":\"%s\","
        "\"ap_remaining_ms\":%lu,\"ap_window_ms\":%lu,\"ap_clients\":%d,"
        "\"ota_ready\":%s,\"ota_window_remaining_ms\":%lu,"
        "\"wifi_rssi_dbm\":%d,"
        "\"hostname\":\"%s\",\"wifi_ssid\":\"%s\","
        "\"zone_count\":%u,\"zone_index\":%d,\"calibration_settled\":%s,"
        "\"save_pending\":%s,\"save_failed\":%s,"
        "\"autostart\":%s,\"last_saved_position_deg\":%.2f,"
        "\"time_valid\":%s,\"local_time\":\"%s\",\"unix_time\":%lu,"
        "\"config\":{\"left_deg\":%.2f,\"right_deg\":%.2f,"
        "\"speed_deg_s\":%.2f,\"accel_deg_s2\":%.2f,\"dwell_ms\":%lu}}",
        REEF_FIRMWARE_VERSION, app->armed ? "true" : "false",
        reef_controller_mode_name(app->mode), motion_label,
        (double)app->planner.commanded_deg, (mc.position_feedback && mf.position_valid)?"true":"false", measured_position,
        (double)app->manual_target_deg,
        (double)(app->mode == REEF_MODE_MANUAL ? app->manual_velocity_deg_s :
                 app->planner.velocity_deg_s),
        mf.diagnostic_value, (int)mc.kind,(double)mc.min_deg,(double)mc.max_deg,
        (mc.position_feedback && mf.position_valid)?"true":"false",
        mf.referenced?"true":"false", mf.fault?"true":"false",
        (unsigned long)reef_controller_feed_remaining_ms(app),
        (unsigned long)millis(), (unsigned long)ESP.getFreeHeap(), net,
        ip.c_str(), station_ok ? "true" : "false", sta_ip.c_str(),
        ap_active ? "true" : "false", ap_ip.c_str(), connection,
        (int)WiFi.status(), wifi_join_pending ? "true" : "false",
        (unsigned long)(started_station_attempt ? (uint32_t)(millis()-wifi_attempt_start_ms) : 0U),
        wifi_provision_in_progress ? "true" : "false", wifi_join_error.c_str(),
        (unsigned long)ap_remaining,
        (unsigned long)REEF_SETUP_AP_WINDOW_MS,
        ap_active ? (int)WiFi.softAPgetStationNum() : 0,
        ota_ready() ? "true" : "false",
        (unsigned long)(ota_window_open() ?
            OTA_UNLOCK_WINDOW_MS - (uint32_t)(millis() - ota_unlocked_at_ms) : 0U),
        station_ok ? WiFi.RSSI() : 0,
        host.c_str(), ssid_json,
        (unsigned)app->planner.zones.count, reef_motion_current_zone(&app->planner),
        reef_controller_calibration_settled(app) ? "true" : "false",
        reef_settings_save_pending()?"true":"false",
        reef_settings_save_failed()?"true":"false",
        reef_settings_autostart()?"true":"false",
        (double)reef_settings_last_commanded_deg(),
        time_valid?"true":"false",local_time,
        (unsigned long)(time_valid?epoch:0),
        (double)c.left_deg, (double)c.right_deg,
        (double)c.speed_deg_s, (double)c.accel_deg_s2,
        (unsigned long)c.dwell_ms);
    if (written < 0 || static_cast<size_t>(written) >= sizeof(body)) {
        error(500, "status buffer exceeded"); return;
    }
    json(200, body);
}

bool append_format(char *buf, size_t capacity, size_t &used, const char *fmt, ...) {
    if (used >= capacity) return false;
    va_list ap;
    va_start(ap, fmt);
    const int w = vsnprintf(buf+used,capacity-used,fmt,ap);
    va_end(ap);
    if (w < 0 || static_cast<size_t>(w) >= capacity-used) return false;
    used += static_cast<size_t>(w);
    return true;
}

// Stable machine-readable commissioning state. Avoid guessing "wrong password"
// from timeout alone (radio/channel problems can look identical).
const char *wifi_join_phase() {
    if (wifi_join_pending) return "queued";
    if (wifi_provision_in_progress) return "connecting";
    if (wifi_join_error.length()) return "failed";
    if (WiFi.status() == WL_CONNECTED && reef_settings_has_wifi()) return "connected";
    return reef_settings_has_wifi() ? "idle" : "unconfigured";
}

// Small onboarding-specific response, independent of motor status updates.
// No WiFi password is ever returned over HTTP.
void wifi_status_handler() {
    const bool connected = WiFi.status() == WL_CONNECTED;
    const String local_interface_ip = server.client().localIP().toString();
    const String softap_ip = WiFi.softAPIP().toString();
    const bool via_ap = ap_active && local_interface_ip == softap_ip.c_str();
    const String sta_ip = connected ? WiFi.localIP().toString() : String("");
    const String ap_ip = ap_active ? WiFi.softAPIP().toString() : String("");
    const bool setup_busy = wifi_join_pending || wifi_provision_in_progress;
    const bool ap_waiting = ap_active &&
        (setup_busy || !connected || !reef_settings_has_wifi() ||
         wifi_join_error.length() != 0 ||
         !(WiFi.SSID() == reef_settings_wifi_ssid()));
    const uint32_t remaining = ap_active && !ap_waiting ?
        reef_setup_ap_remaining_ms(millis(), ap_started_ms) : 0U;
    char ssid_json[150];
    char actual_ssid_json[150];
    json_escape(reef_settings_has_wifi() ? reef_settings_wifi_ssid() : "",
                ssid_json, sizeof(ssid_json));
    json_escape(connected ? WiFi.SSID().c_str() : "",
                actual_ssid_json, sizeof(actual_ssid_json));
    const int written = snprintf(http_json_buffer, sizeof(http_json_buffer),
        "{\"ok\":true,\"device_id\":\"%s\",\"ap_active\":%s,"
        "\"ap_ip\":\"%s\",\"ap_ssid\":\"%s\",\"via_ap\":%s,"
        "\"ap_remaining_ms\":%lu,\"ap_waiting_for_setup\":%s,"
        "\"sta_connected\":%s,\"sta_ip\":\"%s\","
        "\"wifi_ssid\":\"%s\",\"sta_ssid\":\"%s\","
        "\"connection_state\":\"%s\","
        "\"wifi_join_phase\":\"%s\",\"wifi_status_code\":%d,"
        "\"wifi_join_pending\":%s,\"wifi_provisioning\":%s,"
        "\"wifi_join_error\":\"%s\"}",
        host.c_str(), ap_active ? "true" : "false", ap_ip.c_str(),
        access_point.c_str(), via_ap ? "true" : "false",
        (unsigned long)remaining, ap_waiting ? "true" : "false",
        connected ? "true" : "false", sta_ip.c_str(), ssid_json,
        actual_ssid_json, wifi_state_name(), wifi_join_phase(), (int)WiFi.status(),
        wifi_join_pending ? "true" : "false",
        wifi_provision_in_progress ? "true" : "false", wifi_join_error.c_str());
    if (written < 0 || (size_t)written >= sizeof(http_json_buffer)) {
        error(500, "wifi status buffer exceeded");return;
    }
    json(200, http_json_buffer);
}

// Called ONLY after the phone has found this same device over the home STA.
// Close asynchronously, after returning HTTP 200 to the Flutter client.
void wifi_confirm_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (!server.hasArg("device_id") || !(server.arg("device_id") == host.c_str())) {
        error(409, "device_id_mismatch"); return;
    }
    const bool via_sta = server.client().localIP().toString() ==
        WiFi.localIP().toString().c_str();
    if (!via_sta || WiFi.status() != WL_CONNECTED) {
        error(403, "confirm_requires_home_wlan"); return;
    }
    if (wifi_join_pending || wifi_provision_in_progress ||
        wifi_join_error.length() || !reef_settings_has_wifi() ||
        !(WiFi.SSID() == reef_settings_wifi_ssid())) {
        error(409, "wifi_not_confirmed"); return;
    }
    if (ap_active) ap_close_due_ms = millis() + AP_CONFIRM_CLOSE_DELAY_MS;
    json(200, "{\"ok\":true,\"confirmed\":true,\"ap_closing\":true}");
}

void wifi_scan_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    // Scan only outside an active join. The single-radio AP may briefly
    // lose clients while scanning / changing channel: browser must retry.
    if (wifi_join_pending ||
        (started_station_attempt && WiFi.status()!=WL_CONNECTED &&
         (uint32_t)(millis()-wifi_attempt_start_ms)<WIFI_TIMEOUT_MS)) {
        json(200,"{\"ok\":true,\"scanning\":false,\"paused\":true,\"networks\":[]}");
        return;
    }
    // Use async scanning: don't block the 20ms motion service loop.
    const int state=WiFi.scanComplete();
    const bool request=server.hasArg("refresh") && server.arg("refresh")=="1";
    const bool interval_ok=(wifi_scan_last_start_ms==0U ||
         (uint32_t)(millis()-wifi_scan_last_start_ms)>=WIFI_SCAN_THROTTLE_MS);
    if (state!=-1 && interval_ok && (request || state==-2)) {
        if (state>=0) WiFi.scanDelete();
        WiFi.scanNetworks(true,false);
        wifi_scan_last_start_ms=millis();
    }
    const int count=WiFi.scanComplete();
    if (count<0) {
        json(200,"{\"ok\":true,\"scanning\":true,\"networks\":[]}");
        return;
    }
    char (&body)[HTTP_JSON_CAP] = http_json_buffer;size_t used=0;
    if (!append_format(body,sizeof(body),used,
       "{\"ok\":true,\"scanning\":false,\"networks\":[")) {
        error(500,"scan buffer exceeded");return;
    }
    // Emit one entry per SSID / security type. Multiple Mesh APs may
    // advertise the same name; keep the strongest RSSI and count BSSIDs.
    // Use no large stack arrays (ESP8266 loop stack is limited).
    unsigned shown=0;
    for (int i=0;i<count && shown<12;++i) {
        const String ssid=WiFi.SSID(i);
        if (ssid.length()==0 || ssid.length()>32) continue;
        const bool is_open=WiFi.encryptionType(i)==ENC_TYPE_NONE;
        const int32_t rssi=WiFi.RSSI(i);
        unsigned aps=0;
        bool strongest=true;
        for (int j=0;j<count;++j) {
            if (!(WiFi.SSID(j)==ssid.c_str()) || (WiFi.encryptionType(j)==ENC_TYPE_NONE)!=is_open)
                continue;
            ++aps;
            if (WiFi.RSSI(j)>rssi || (WiFi.RSSI(j)==rssi && j<i)) strongest=false;
        }
        if (!strongest) continue;
        char (&name)[200] = http_escape_buffer;
        json_escape(ssid.c_str(),name,sizeof(name));
        if (!append_format(body,sizeof(body),used,
            "%s{\"ssid\":\"%s\",\"rssi\":%ld,\"open\":%s,\"aps\":%u}",
            shown?",":"",name,(long)rssi,is_open?"true":"false",aps)) break;
        ++shown;
    }
    if (!append_format(body,sizeof(body),used,"]}")) {
        error(500,"scan buffer exceeded");return;
    }
    json(200,body);
}

void zones_get_handler() {
    // The renderer is shared with native JSON contract tests. Never hand-edit
    // closing braces in a second copy of the HTTP schema.
    if (!reef_zones_status_json(app, http_json_buffer, sizeof(http_json_buffer))) {
        error(500,"zones serialization failed");return;
    }
    json(200,http_json_buffer);
}

void calibration_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    error(409,"use SG115 service");return;
#endif
    const ReefMotorCapabilities caps = reef_controller_motor_capabilities(app);
    if (caps.kind != REEF_MOTOR_SERVO_POSITION ||
        app->motor.set_zero_offset_deg == nullptr) {
        error(409, "calibration is not available for this motor driver"); return;
    }
    const String cmd=server.arg("cmd");
    bool ok=false;
    if (cmd=="begin") {
        if (app->mode==REEF_MODE_STOPPED && !app->armed) {
            if (!reef_controller_arm_at(app,reef_settings_last_commanded_deg())) {
                error(409,"servo not available for calibration");return;
            }
        }
        ok=reef_controller_calibration_begin(app);
        if (ok) {
            /* A calibration session is not safe for boot-time auto-resume. */
            reef_settings_set_autostart(false);
            reef_settings_set_last_commanded_deg(app->planner.commanded_deg);
            reef_settings_request_save();
        }
    }
    else if (cmd=="jog") {
        float delta;
        ok=number("delta",delta) && reef_controller_calibration_jog(app,delta);
    } else if (cmd=="center") ok=reef_controller_calibration_capture_center(app);
    else if (cmd=="left") ok=reef_controller_calibration_capture_left(app);
    else if (cmd=="right") ok=reef_controller_calibration_capture_right(app);
    else if (cmd=="finish") {
        ok=reef_controller_calibration_finish(app);
        if (ok) reef_settings_reconcile_calibration(*app);
    }
    else if (cmd=="abort" && app->mode==REEF_MODE_CALIBRATION) {
        reef_controller_calibration_abort(app);ok=true;
    }
    if (!ok) {error(422,"invalid calibration step or position not settled");return;}
    json(200,"{\"ok\":true}");
}

/* One-to-six zone parser. The atomic POST is the only zoning endpoint. */
bool parse_zones(ReefZoneConfig &zones) {
    uint32_t count;
    if (!integer("count",count) || count>REEF_MAX_ZONES || count<1U) return false;
    zones=reef_zones_empty();
    zones.count=static_cast<uint8_t>(count);
    for (unsigned i=0;i<count;++i) {
        const String name=String("speed")+String(i+1U);
        if (!number(name.c_str(),zones.speed_deg_s[i])) return false;
        if (i+1U<count) {
            const String b=String("boundary")+String(i+1U);
            const String d=String("pause")+String(i+1U);
            if (!number(b.c_str(),zones.boundary_deg[i]) ||
                !integer(d.c_str(),zones.boundary_pause_ms[i])) return false;
        }
    }
    return true;
}

/* Profiles are low-frequency configuration endpoints, never the live payload. */
void profile_clock(bool &valid,uint16_t &minute,char *display=nullptr,size_t capacity=0U) {
    const time_t epoch=time(nullptr);
    valid=epoch>1700000000;
    minute=0U;
    if (!valid) return;
    struct tm parts={};
#if defined(_WIN32)
    const struct tm *converted=localtime(&epoch);
    if (converted) parts=*converted;
#else
    const struct tm *converted=localtime_r(&epoch,&parts);
#endif
    valid=converted!=nullptr && parts.tm_hour>=0 && parts.tm_hour<24 &&
          parts.tm_min>=0 && parts.tm_min<60;
    if (!valid) return;
    minute=(uint16_t)(parts.tm_hour*60+parts.tm_min);
    if (display && capacity) strftime(display,capacity,"%Y-%m-%d %H:%M:%S %Z",&parts);
}
void profile_tick() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing)return;
#endif
    if (!app) return;
    bool valid;uint16_t minute;
    profile_clock(valid,minute);
    reef_profiles_service(&reef_settings_profiles(),&reef_settings_profile_runtime(),
                           app,valid,minute);
}
bool append_schedule(char *body,size_t capacity,size_t &used,const ReefDailySchedule &s) {
    if (!append_format(body,capacity,used,"\"enabled\":%s,\"entries\":[",s.enabled?"true":"false")) return false;
    for (unsigned i=0;i<s.count;++i) {
        const ReefScheduleEntry &e=s.entries[i];
        if (!append_format(body,capacity,used,
            "%s{\"start_minute\":%u,\"end_minute\":%u,\"profile_id\":%u}",
            i?",":"",(unsigned)e.start_minute,(unsigned)e.end_minute,(unsigned)e.profile_id)) return false;
    }
    return append_format(body,capacity,used,"]");
}
void profiles_get_handler(bool with_profiles) {
    profile_tick();
    const ReefProfileSet &set=reef_settings_profiles();
    const ReefProfileRuntime &r=reef_settings_profile_runtime();
    size_t used=0U;char *body=http_json_buffer;
    bool ok=append_format(body,HTTP_JSON_CAP,used,
        "{\"ok\":true,\"active_profile\":%u,\"selected_profile\":%u,\"pending_profile\":%u,"
        "\"revision\":%lu,\"time_valid\":%s,\"local_minute\":%d,\"timezone\":\"Europe/Berlin\","
        "\"safety_min_deg\":%.3f,\"safety_max_deg\":%.3f,\"save_pending\":%s,\"save_failed\":%s,",
        (unsigned)r.active_profile,(unsigned)set.selected_profile,(unsigned)r.pending_profile,
        (unsigned long)r.revision,r.time_valid?"true":"false",(int)r.local_minute,
        (double)app->planner.config.safety_min_deg,(double)app->planner.config.safety_max_deg,
        reef_settings_save_pending()?"true":"false",reef_settings_save_failed()?"true":"false");
    if (with_profiles) {
        const ReefZonePlan &plan=set.zone_plan;
        ok=ok && append_format(body,HTTP_JSON_CAP,used,
            "\"shared_zone_plan\":true,\"plan_revision\":%lu,\"review_mask\":%u,"
            "\"zone_plan\":{\"left_deg\":%.3f,\"right_deg\":%.3f,\"count\":%u,\"boundaries\":[",
            (unsigned long)set.plan_revision,(unsigned)set.review_mask,
            (double)plan.left_deg,(double)plan.right_deg,(unsigned)plan.count);
        for (unsigned i=0;i+1U<plan.count && ok;++i)
            ok=append_format(body,HTTP_JSON_CAP,used,"%s%.3f",i?",":"",(double)plan.boundary_deg[i]);
        ok=ok && append_format(body,HTTP_JSON_CAP,used,"],\"zone_icon_ids\":[");
        for (unsigned i=0;i<REEF_MAX_ZONES && ok;++i)
            ok=append_format(body,HTTP_JSON_CAP,used,"%s%u",i?",":"",(unsigned)plan.icon_ids[i]);
        ok=ok && append_format(body,HTTP_JSON_CAP,used,"]},\"profiles\":[");
        for (unsigned i=0;i<REEF_MAX_PROFILES && ok;++i) {
            const ReefRotationProfile &p=set.profiles[i];
            json_escape(p.name,http_escape_buffer,sizeof(http_escape_buffer));
            ok=append_format(body,HTTP_JSON_CAP,used,
                "%s{\"id\":%u,\"configured\":%s,\"name\":\"%s\",\"icon_id\":%u,\"zone_icon_ids\":[",
                i?",":"",i+1U,p.configured?"true":"false",http_escape_buffer,(unsigned)p.icon_id);
            for (unsigned j=0;j<REEF_MAX_ZONES && ok;++j)
                ok=append_format(body,HTTP_JSON_CAP,used,"%s%u",j?",":"",(unsigned)p.zone_icon_ids[j]);
            ok=ok && append_format(body,HTTP_JSON_CAP,used,"],\"review_required\":%s",
                (set.review_mask&(1U<<i))?"true":"false");
            if (p.configured) {
                ok=ok && append_format(body,HTTP_JSON_CAP,used,
                    ",\"active_mask\":%u,\"motion\":{\"left_deg\":%.3f,\"right_deg\":%.3f,"
                    "\"speed_deg_s\":%.3f,\"accel_deg_s2\":%.3f,\"dwell_ms\":%lu},"
                    "\"zones\":{\"count\":%u,\"boundaries\":[",(unsigned)p.active_mask,
                    (double)p.motion.left_deg,(double)p.motion.right_deg,
                    (double)p.motion.speed_deg_s,(double)p.motion.accel_deg_s2,
                    (unsigned long)p.motion.dwell_ms,(unsigned)p.zones.count);
                for (unsigned j=0;j+1U<p.zones.count && ok;++j)
                    ok=append_format(body,HTTP_JSON_CAP,used,"%s%.3f",j?",":"",(double)p.zones.boundary_deg[j]);
                ok=ok && append_format(body,HTTP_JSON_CAP,used,"],\"speeds\":[");
                for (unsigned j=0;j<p.zones.count && ok;++j)
                    ok=append_format(body,HTTP_JSON_CAP,used,"%s%.3f",j?",":"",(double)p.zones.speed_deg_s[j]);
                ok=ok && append_format(body,HTTP_JSON_CAP,used,"],\"pauses\":[");
                for (unsigned j=0;j+1U<p.zones.count && ok;++j)
                    ok=append_format(body,HTTP_JSON_CAP,used,"%s%lu",j?",":"",(unsigned long)p.zones.boundary_pause_ms[j]);
                ok=ok && append_format(body,HTTP_JSON_CAP,used,"]}");
            }
            ok=ok && append_format(body,HTTP_JSON_CAP,used,"}");
        }
        ok=ok && append_format(body,HTTP_JSON_CAP,used,"],\"schedule\":{");
    }
    ok=ok && append_schedule(body,HTTP_JSON_CAP,used,set.schedule);
    ok=ok && append_format(body,HTTP_JSON_CAP,used,with_profiles?"}}":"}");
    if (!ok) {error(500,"profiles serialization exceeded buffer");return;}
    json(200,body);
}
/* Global scratch candidate keeps the ESP8266 loop stack bounded. HTTP is serial. */
ReefProfileSet profile_candidate;
void profiles_post_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (app->mode==REEF_MODE_CALIBRATION) {error(409,"finish calibration before editing profiles");return;}
    uint32_t id,configured;
    if (!integer("id",id) || id<1U || id>REEF_MAX_PROFILES ||
        !integer("configured",configured) || configured>1U) {error(400,"invalid profile slot");return;}
    profile_candidate=reef_settings_profiles();
    ReefRotationProfile &p=profile_candidate.profiles[id-1U];
    uint32_t plan_revision;
    if (server.hasArg("plan_revision") &&
        (!integer("plan_revision",plan_revision) || plan_revision!=profile_candidate.plan_revision)) {
        error(409,"zone plan changed; reload profiles before saving");return;
    }
    if (configured && (profile_candidate.review_mask&(1U<<(id-1U)))) {
        uint32_t confirmed;
        if (!server.hasArg("plan_revision") || !integer("review_confirmed",confirmed) || confirmed!=1U) {
            error(409,"review migrated zone assignments and confirm before saving");return;
        }
    }
    if (!configured) {
        /* Deleting a profile is an explicit configuration operation. Keep at
         * least one runnable slot, select a deterministic fallback and discard
         * a schedule that references the removed slot instead of hiding the
         * delete action behind runtime state. */
        uint8_t fallback=0U;
        for (unsigned i=0;i<REEF_MAX_PROFILES;++i)
            if (i+1U!=id && profile_candidate.profiles[i].configured) {fallback=(uint8_t)(i+1U);break;}
        if (!fallback) {error(409,"at least one configured profile must remain");return;}
        bool schedule_uses=false;
        for (unsigned i=0;i<profile_candidate.schedule.count;++i)
            schedule_uses=schedule_uses || profile_candidate.schedule.entries[i].profile_id==id;
        if (schedule_uses) memset(&profile_candidate.schedule,0,sizeof(profile_candidate.schedule));
        if (profile_candidate.selected_profile==id) profile_candidate.selected_profile=fallback;
        p.configured=0U;p.active_mask=1U;p.icon_id=0U;
        memset(p.name,0,sizeof(p.name));
        (void)snprintf(p.name,sizeof(p.name),"Profil %u",(unsigned)id);
    } else {
        const String name=server.arg("name");uint32_t mask;
        if (!server.hasArg("name") || name.length()==0U || name.length()>=sizeof(p.name) ||
            strlen(name.c_str())!=name.length() ||
            !number("left",p.motion.left_deg) || !number("right",p.motion.right_deg) ||
            !number("accel",p.motion.accel_deg_s2) ||
            !integer("dwell",p.motion.dwell_ms) || !parse_zones(p.zones) ||
            !integer("active_mask",mask) || mask>63U) {error(400,"incomplete or invalid profile");return;}
        memset(p.name,0,sizeof(p.name));memcpy(p.name,name.c_str(),name.length());
        p.configured=1U;p.active_mask=(uint8_t)mask;
        /* Keep legacy clients compatible, but never let scalar speed override zones. */
        p.motion.speed_deg_s=p.zones.speed_deg_s[0];
        uint32_t icon;
        if (server.hasArg("icon_id")) {
            if (!integer("icon_id",icon) || icon>=REEF_PROFILE_ICON_COUNT) {error(400,"invalid profile icon");return;}
            p.icon_id=(uint8_t)icon;
        }
        for (unsigned i=0;i<REEF_MAX_ZONES;++i) {
            const String key=String("zone_icon")+String(i+1U);
            if (server.hasArg(key.c_str())) {
                if (!integer(key.c_str(),icon) || icon>=REEF_PROFILE_ICON_COUNT) {error(400,"invalid zone icon");return;}
                p.zone_icon_ids[i]=(uint8_t)icon;
            }
        }
        p.motion.schema_version=REEF_MOTION_SCHEMA_VERSION;
        p.motion.safety_min_deg=app->planner.config.safety_min_deg;
        p.motion.safety_max_deg=app->planner.config.safety_max_deg;
        if (!reef_profile_valid(&p,p.motion.safety_min_deg,p.motion.safety_max_deg)) {
            error(422,"invalid profile: active zones must be adjacent and inside calibrated limits");return;
        }
    }
    const ReefZonePlan &plan=profile_candidate.zone_plan;
    /* JSON displays angles with 3 decimals. Accept ONLY that rounding envelope,
     * then restore the exact canonical values rather than storing rounded copies. */
    bool matches=p.zones.count==plan.count && fabsf(p.motion.left_deg-plan.left_deg)<=0.00051f &&
        fabsf(p.motion.right_deg-plan.right_deg)<=0.00051f &&
        memcmp(p.zone_icon_ids,plan.icon_ids,sizeof(plan.icon_ids))==0;
    for (unsigned i=0;i+1U<p.zones.count && matches;++i)
        matches=fabsf(p.zones.boundary_deg[i]-plan.boundary_deg[i])<=0.00051f;
    if (!matches) {error(409,"zone geometry and symbols are shared; edit the common zone plan");return;}
    p.motion.left_deg=plan.left_deg;p.motion.right_deg=plan.right_deg;
    memcpy(p.zones.boundary_deg,plan.boundary_deg,sizeof(plan.boundary_deg));
    profile_candidate.review_mask&=(uint8_t)~(1U<<(id-1U));
    if (!reef_settings_set_profiles(profile_candidate)) {error(422,"invalid profile configuration");return;}
    profile_tick();
    json(202,"{\"ok\":true,\"pending\":true}");
}
void zone_plan_post_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (app->mode==REEF_MODE_CALIBRATION) {error(409,"finish calibration before editing zone plan");return;}
    uint32_t revision,count,confirmed;
    if (!integer("plan_revision",revision) || !integer("confirmed",confirmed) || confirmed!=1U ||
        !integer("count",count) || count<1U || count>REEF_MAX_ZONES) {
        error(400,"zone plan requires revision, confirmation and 1..6 zones");return;
    }
    profile_candidate=reef_settings_profiles();
    if (revision!=profile_candidate.plan_revision) {error(409,"zone plan changed; reload before saving");return;}
    ReefZonePlan plan={};plan.count=(uint8_t)count;
    if (!number("left",plan.left_deg) || !number("right",plan.right_deg)) {error(400,"invalid zone plan limits");return;}
    for (unsigned i=0;i<REEF_MAX_ZONES;++i) {
        uint32_t icon;const String key=String("zone_icon")+String(i+1U);
        if (!integer(key.c_str(),icon) || icon>=REEF_PROFILE_ICON_COUNT) {error(400,"invalid shared zone icon");return;}
        plan.icon_ids[i]=(uint8_t)icon;
        if (i+1U<count) {
            const String boundary=String("boundary")+String(i+1U);
            if (!number(boundary.c_str(),plan.boundary_deg[i])) {error(400,"invalid shared zone boundary");return;}
        }
    }
    if (!reef_profiles_change_plan(&profile_candidate,&plan,
            app->planner.config.safety_min_deg,app->planner.config.safety_max_deg) ||
        !reef_settings_set_profiles(profile_candidate)) {
        error(422,"invalid zone plan or last active zone of a profile removed; adjust profiles first");return;
    }
    profile_tick();json(202,"{\"ok\":true,\"pending\":true}");
}
void profile_select_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (app->mode==REEF_MODE_CALIBRATION) {error(409,"finish calibration before selecting a profile");return;}
    uint32_t id;
    if (!integer("id",id) || id<1U || id>REEF_MAX_PROFILES ||
        !reef_settings_profiles().profiles[id-1U].configured) {error(422,"profile is not configured");return;}
    profile_candidate=reef_settings_profiles();
    profile_candidate.selected_profile=(uint8_t)id;profile_candidate.schedule.enabled=0U;
    if (!reef_settings_set_profiles(profile_candidate)) {error(422,"invalid profile selection");return;}
    profile_tick();
    json(202,"{\"ok\":true,\"pending\":true}");
}
void schedule_post_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (app->mode==REEF_MODE_CALIBRATION) {error(409,"finish calibration before editing schedule");return;}
    uint32_t enabled,count;
    if (!integer("enabled",enabled) || enabled>1U || !integer("count",count) ||
        count>REEF_MAX_SCHEDULE_ENTRIES) {error(400,"invalid schedule header");return;}
    profile_candidate=reef_settings_profiles();
    ReefDailySchedule &s=profile_candidate.schedule;
    memset(&s,0,sizeof(s));s.enabled=(uint8_t)enabled;s.count=(uint8_t)count;
    for (unsigned i=0;i<count;++i) {
        uint32_t start,end,id;
        const String a=String("start")+String(i),b=String("end")+String(i),c=String("profile")+String(i);
        if (!integer(a.c_str(),start) || !integer(b.c_str(),end) || !integer(c.c_str(),id) ||
            start>=1440U || end>=1440U || id<1U || id>REEF_MAX_PROFILES) {
            error(400,"invalid schedule entry");return;
        }
        s.entries[i].start_minute=(uint16_t)start;s.entries[i].end_minute=(uint16_t)end;
        s.entries[i].profile_id=(uint8_t)id;
    }
    if (!reef_settings_set_profiles(profile_candidate)) {
        error(422,"schedule overlaps, references an unconfigured profile, or does not cover 24 hours");return;
    }
    profile_tick();
    json(202,"{\"ok\":true,\"pending\":true}");
}

/* Atomic zone update: new limits and all zone speeds/boundaries validate together. */
void geometry_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (!reef_settings_profile_geometry_editable()) {
        error(409,"edit the explicit profile while schedule, pending change or a partial active zone mask is in use");return;
    }
    if (app->mode==REEF_MODE_CALIBRATION) {
        error(409,"finish calibration before retuning the active sweep");return;
    }
    ReefMotionConfig candidate=app->planner.config;
    ReefZoneConfig zones=reef_zones_empty();
    if (!parse_zones(zones) || !number("left",candidate.left_deg) ||
        !number("right",candidate.right_deg)) {
        error(400,"invalid zone geometry, speeds, boundaries or pauses");return;
    }
    // The first zone is the canonical baseline speed; no parallel speed field.
    candidate.speed_deg_s=zones.speed_deg_s[0];
    if (!reef_motion_config_valid(&candidate) ||
        !reef_zones_valid(&zones,&candidate)) {
        error(422,"invalid geometry: zones must be ordered, at least 1 deg wide, within sweep, and never overlap");return;
    }
    const ReefZonePlan &plan=reef_settings_profiles().zone_plan;
    bool same=zones.count==plan.count && candidate.left_deg==plan.left_deg && candidate.right_deg==plan.right_deg;
    for (unsigned i=0;i+1U<zones.count && same;++i) same=zones.boundary_deg[i]==plan.boundary_deg[i];
    if (!same) {error(409,"zone geometry is shared; edit the common zone plan");return;}
    if (!reef_controller_apply_zones(app,&candidate,&zones)) {
        error(422,"unsafe live change: current position must remain inside the new sweep and calibrated limits remain fixed");return;
    }
    (void)reef_settings_capture_profile(*app);
    json(200,"{\"ok\":true}");
}

void action_handler() {
    const String cmd = server.arg("cmd");
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){
        if(cmd=="off" || cmd=="stop"){
            reef_stepper_cancel_reference();reef_controller_off(app);json(200,"{\"ok\":true}");
        }else error(409,"reference active");
        return;
    }
#endif
    if (cmd == "start") {
        if (!app->armed && !reef_controller_arm_at(app,
#if defined(REEFSWEEP_MOTOR_TMC2209)
            reef_stepper_estimated_deg()
#else
            reef_settings_last_commanded_deg()
#endif
        )) {
            error(409,"motor not ready or not referenced");return;
        }
        if (!reef_controller_start(app)) {error(409,"already running or calibration active");return;}
        reef_settings_set_autostart(true);
        reef_settings_set_last_commanded_deg(app->planner.commanded_deg);
        reef_settings_request_save();
    } else if (cmd == "stop") {
        reef_controller_stop(app);
        reef_settings_set_autostart(false);
        reef_settings_set_last_commanded_deg(app->planner.commanded_deg);
        reef_settings_request_save();
    } else if (cmd == "off") {
#if defined(REEFSWEEP_MOTOR_TMC2209)
        reef_stepper_cancel_reference();
#endif
        reef_controller_off(app);
        reef_settings_set_autostart(false);
        reef_settings_set_last_commanded_deg(app->planner.commanded_deg);
        reef_settings_request_save();
    } else if (cmd == "manual") {
        float target;
        if (!number("angle", target)) {error(422,"invalid target angle");return;}
        if (!app->armed && !reef_controller_arm_at(app,
#if defined(REEFSWEEP_MOTOR_TMC2209)
            reef_stepper_estimated_deg()
#else
            reef_settings_last_commanded_deg()
#endif
        )) {
            error(409,"motor not ready or not referenced");return;
        }
        if (!reef_controller_manual_move(app, target)) {
            error(422, "angle outside calibrated limits");return;
        }
        reef_settings_set_autostart(false);
        reef_settings_request_save();
    } else if (cmd == "feed") {
        uint32_t seconds;
        if (!integer("seconds", seconds) || seconds == 0U || seconds > 1800U ||
            !reef_controller_feed_pause(app, seconds * 1000UL)) {
            error(422, "start sweep first; feed duration 1..1800s");return;
        }
    } else {
        error(400, "unknown action");return;
    }
    json(200, "{\"ok\":true}");
}

void config_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (reef_settings_profiles().schedule.enabled || reef_settings_profile_runtime().pending_profile) {
        error(409,"edit the explicit profile while schedule is enabled or a profile change is pending");return;
    }
    if (app->mode==REEF_MODE_CALIBRATION) {
        error(409,"calibration active");return;
    }
    ReefMotionConfig c=app->planner.config;
    if(!number("accel",c.accel_deg_s2)||!integer("dwell",c.dwell_ms)) {
        error(422,"invalid acceleration or endpoint dwell");return;
    }
    if(!reef_controller_set_config(app,&c)) {
        error(422,"unsafe live parameter change");return;
    }
    (void)reef_settings_capture_profile_parameters(*app);
    json(200,"{\"ok\":true}");
}

void save_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (app->mode==REEF_MODE_CALIBRATION) {error(409,"finish calibration before saving");return;}
    if (!reef_settings_set_runtime(&app->planner.config,&app->planner.zones,
                                   app->center_trim_deg)) {
        error(422, "invalid runtime config");return;
    }
    reef_settings_set_last_commanded_deg(app->planner.commanded_deg);
    reef_settings_request_save();
    json(202, "{\"ok\":true,\"pending\":true}");
}

void boot_mode_handler() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    const String value=server.arg("auto");
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if (value=="1") {error(409,"stepper requires explicit calibration");return;}
#endif
    if (!(value=="0") && !(value=="1")) {error(422,"auto must be 0 or 1");return;}
    reef_settings_set_autostart(value=="1");
    reef_settings_set_last_commanded_deg(app->planner.commanded_deg);
    reef_settings_request_save();
    json(202,"{\"ok\":true,\"pending\":true}");
}

void wifi_handler() {
    if(server.hasArg("device_id") && !(server.arg("device_id")==host.c_str())){
        error(409,"device changed");return;
    }
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    const String ssid = server.arg("ssid");
    const String password = server.arg("password");
    if (!server.hasArg("ssid") || !server.hasArg("password") ||
        ssid.length() == 0 || ssid.length() > 32 ||
        password.length() > 64 || (password.length() > 0 && password.length() < 8) ||
        strlen(ssid.c_str()) != ssid.length() ||
        strlen(password.c_str()) != password.length()) {
        error(422, "SSID 1..32 and password 8..64 (or open network)");return;
    }
    // Wi-Fi changes are staged in RAM. Only persist after a verified STA join.
    // This keeps the old working WLAN if a password is mistyped.
    staged_wifi_ssid = ssid;
    staged_wifi_password = password;
    // A user who started setup close to the old timeout must not lose AP.
    ap_started_ms = millis();
    ap_close_due_ms = 0;
    wifi_join_error = String();
    wifi_provision_in_progress = true;
    // Respond first! WiFi.begin() may move the AP to the home WLAN channel
    // and disconnect Android before the HTTP response was delivered.
    wifi_join_pending = true;
    wifi_join_due_ms = millis() + WIFI_JOIN_DELAY_MS;
    started_station_attempt = false;
    Serial.println("WLAN credentials staged; join queued after HTTP response (1.8 seconds)");
    json(202, "{\"ok\":true,\"connecting\":true,\"join_delay_ms\":1800,\"ap_may_disconnect\":true}");
}

void wifi_reset_handler() {
    if(server.hasArg("device_id") && !(server.arg("device_id")==host.c_str())){
        error(409,"device changed");return;
    }
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){error(409,"reference active");return;}
#endif
    if (app->armed || app->mode != REEF_MODE_STOPPED) {
        error(409, "motor OFF required before network reset");return;
    }
    wifi_provision_in_progress = false;
    wifi_join_pending = false;
    staged_wifi_password = String();
    staged_wifi_ssid = String();
    wifi_join_error = String();
    if (!reef_settings_clear_wifi()) {error(500, "flash write failed");return;}
    json(200, "{\"ok\":true,\"restarting\":true}");
    restart_due_ms = millis() + 1800U;
}

// Signed LAN OTA: RSA/SHA-256 signature is checked by the ESP8266 updater.
// Requires physical USB approval, a stopped/disarmed motor and no setup AP.
// No endpoint is accessible from the Internet. Anti-rollback/secure boot not
// provided by the ESP8266, see docs/OTA_UPDATES.md.
void firmware_upload_handler() {
    HTTPUpload &upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
        update_started = false;
        update_image_header_checked=false;
        update_success = false;
        update_failed = false;
        update_failure = "update refused";
        const char *blocked = ota_block_reason();
        if (blocked != nullptr) {
            update_failed = true;
            update_failure = blocked;
            return;
        }
        // The file name is just an early board check. Authenticity is enforced
        // by Update's built-in RSA/SHA-256 verifier at Update.end(true).
        if (!upload.filename.startsWith("reefsweep-d1-mini-v") ||
            !upload.filename.endsWith("-signed.bin") ||
            upload.filename.length() > 80U) {
            update_failed = true;
            update_failure = "expected reefsweep-d1-mini-v*-signed.bin";
            return;
        }
        const uint32_t max_size = ota_max_image_bytes();
        if (!Update.begin(max_size, U_FLASH)) {
            update_failed = true;
            update_failure = "OTA begin failed";
            return;
        }
        update_started = true;
        Serial.println("OTA: firmware upload started (servo off)");
    } else if (upload.status == UPLOAD_FILE_WRITE && update_started && !update_failed) {
        // ESP8266 ROM image header is 0xE9. Sanity only, not a signature.
        if (!update_image_header_checked) {
            update_image_header_checked=true;
            if (upload.currentSize==0 || upload.buf[0]!=0xE9U) {
                update_failed=true;
                update_failure="not an ESP8266 application image";
                Update.end();
                return;
            }
        }
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            update_failed = true;
            update_failure = "flash write failed";
            Update.end();
        }
    } else if (upload.status == UPLOAD_FILE_END && update_started && !update_failed) {
        if (Update.end(true)) {
            update_success = true;
            ota_serial_unlocked = false; // one-shot authorization
            Serial.println("OTA: staged successfully; reboot pending");
        } else {
            update_failed = true;
            update_failure = Update.getError() == UPDATE_ERROR_SIGN ?
                "firmware_signature_invalid" : "firmware_validation_failed";
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED && update_started) {
        Update.end();
        update_failed = true;
        update_failure = "upload aborted";
    }
}

void firmware_complete_handler() {
    if (ap_active) {
        error(403, "OTA disabled while open setup AP is active");
        return;
    }
    if (!update_success || update_failed || !update_started) {
        error(422, update_failure);
        return;
    }
    json(200, "{\"ok\":true,\"restarting\":true}");
    restart_due_ms = millis() + 1800U;
}
}
#endif

void reef_network_begin(ReefController *controller) {
#if defined(REEFSWEEP_BOARD_D1_MINI)
    app = controller;
#if REEF_OTA_HAS_PUBLIC_KEY
    // The RSA-2048 signing key is board-specific. Never allow OTA when it
    // cannot be parsed, even if the serial operator enabled the OTA window.
    ota_signature_active = ota_public_key.isRSA() &&
        ota_public_key.getRSA() != nullptr && ota_public_key.getRSA()->nlen == 256U;
    if (ota_signature_active) {
        Update.installSignature(&ota_signature_hash, &ota_signature_verifier);
        Serial.println("OTA: RSA-2048/SHA-256 firmware signature enforcement ON");
    } else {
        Serial.println("OTA: invalid signing public key; OTA disabled");
    }
#else
    Serial.println("OTA: no release signing key compiled; OTA disabled (USB flash only)");
#endif
    char hostname[28];
    snprintf(hostname, sizeof(hostname), "reefsweep-%06x", ESP.getChipId());
    host = hostname;
    access_point = String("ReefSweep-") + String(ESP.getChipId(), HEX);
    Serial.println();
    Serial.println("Web access: no login (development only)");
    server.on("/", HTTP_GET, []() {
        server.sendHeader("Cache-Control", "no-store");
        server.send_P(200, "text/html; charset=utf-8", REEF_INDEX_HTML);
    });
    // Both URLs serve one PROGMEM page; the browser chooses the view by path.
    server.on("/debug", HTTP_GET, []() {
        server.sendHeader("Cache-Control", "no-store");
        server.send_P(200, "text/html; charset=utf-8", REEF_INDEX_HTML);
    });
    server.on("/api/v1/device", HTTP_GET, []() { device_handler(); });
    server.on("/api/v1/service", HTTP_GET, []() {service_handler_get();});
    server.on("/api/v1/service", HTTP_POST, []() {service_handler_post();});
    server.on("/api/v1/status", HTTP_GET, []() { status_handler(); });
    server.on("/api/v1/live", HTTP_GET, []() { live_position_handler(); });
    server.on("/api/v1/profiles", HTTP_GET, []() { profiles_get_handler(true); });
    server.on("/api/v1/profiles", HTTP_POST, []() { profiles_post_handler(); });
    server.on("/api/v1/zone-plan", HTTP_GET, []() { profiles_get_handler(true); });
    server.on("/api/v1/zone-plan", HTTP_POST, []() { zone_plan_post_handler(); });
    server.on("/api/v1/profiles/select", HTTP_POST, []() { profile_select_handler(); });
    server.on("/api/v1/schedule", HTTP_GET, []() { profiles_get_handler(false); });
    server.on("/api/v1/schedule", HTTP_POST, []() { schedule_post_handler(); });
    server.on("/api/v1/zones", HTTP_GET, []() { zones_get_handler(); });
    server.on("/api/v1/calibration", HTTP_POST, []() { calibration_handler(); });
    server.on("/api/v1/zones", HTTP_POST, []() { geometry_handler(); });
    server.on("/api/v1/action", HTTP_POST, []() { action_handler(); });
    server.on("/api/v1/config", HTTP_POST, []() { config_handler(); });
    server.on("/api/v1/save", HTTP_POST, []() { save_handler(); });
    server.on("/api/v1/wifi/scan", HTTP_GET, []() { wifi_scan_handler(); });
    server.on("/api/v1/wifi/status", HTTP_GET, []() { wifi_status_handler(); });
    server.on("/api/v1/wifi/confirm", HTTP_POST, []() { wifi_confirm_handler(); });
    server.on("/api/v1/boot", HTTP_POST, []() { boot_mode_handler(); });
    server.on("/api/v1/wifi", HTTP_POST, []() { wifi_handler(); });
    server.on("/api/v1/wifi/reset", HTTP_POST, []() { wifi_reset_handler(); });
    server.on("/api/v1/firmware/info", HTTP_GET, []() { firmware_info_handler(); });
    server.on("/api/v1/firmware", HTTP_POST, [](){firmware_complete_handler();},
              firmware_upload_handler);
    server.onNotFound([]() {
        if (ap_active && server.method() == HTTP_GET) {
            server.sendHeader("Location", "http://192.168.4.1/", true);
            server.send(302, "text/plain", "Open ReefSweep setup");
        } else {
            error(404, "not found");
        }
    });
    server.begin();
    WiFi.persistent(false); // Never write WiFi credentials outside our settings storage.
    WiFi.setAutoReconnect(true);
    // Setup AP starts on every boot. When no home WLAN is reachable, keep
    // onboarding possible; close only after a confirmed LAN join / timeout.
    start_ap();
    if (reef_settings_has_wifi()) start_station();
#else
    (void)controller;
    Serial.println("Network: C3 reference build, transport not implemented yet");
#endif
}

void reef_network_loop(void) {
#if defined(REEFSWEEP_BOARD_D1_MINI)
    server.handleClient();
    if (ap_active) dns.processNextRequest();
    if (wifi_join_pending && (int32_t)(millis()-wifi_join_due_ms)>=0) {
        start_station(true);
        Serial.println("WLAN join started. ESP8266 AP channel may change; reconnect phone to ReefSweep AP if necessary.");
    }
    service_wifi_provisioning();
    if (WiFi.status()!=WL_CONNECTED) ntp_initialized=false;
    if (WiFi.status()!=WL_CONNECTED && mdns_active) {
        MDNS.close();
        mdns_active = false;
    }
    if (WiFi.status()==WL_CONNECTED && !ntp_initialized) {
        // Germany DST, NTP via FritzBox with public fallbacks.
        // Only the wall clock uses SNTP; motor uses monotonic millis().
        configTime("CET-1CEST,M3.5.0/2,M10.5.0/3",
                   "fritz.box","pool.ntp.org","time.google.com");
        ntp_initialized=true;
        Serial.println("NTP: syncing via fritz.box / pool.ntp.org");
    }
    if (WiFi.status() == WL_CONNECTED && !mdns_active) {
        if (MDNS.begin(host.c_str())) {
            MDNS.addService("http", "tcp", 80);
            MDNS.addService("reefsweep", "tcp", 80);
            mdns_active = true;
        }
        Serial.print("WLAN online: http://"); Serial.println(host + ".local/");
        Serial.print("Assigned home WLAN IP: "); Serial.println(WiFi.localIP());
        if (ap_active) {
            Serial.println("Setup AP: http://192.168.4.1/ (closes on app confirmation or after home WiFi timeout)");
        }
    }
    const bool confirmed_due = ap_close_due_ms != 0U &&
        (int32_t)(millis() - ap_close_due_ms) >= 0;
    if (ap_active && reef_setup_ap_should_close(
        millis(), ap_started_ms, WiFi.status()==WL_CONNECTED,
        reef_settings_has_wifi() && wifi_join_error.length()==0 &&
        (WiFi.SSID() == reef_settings_wifi_ssid()),
        wifi_join_pending || wifi_provision_in_progress, confirmed_due)) {
        close_setup_ap();
    }
    if (mdns_active) MDNS.update();
    if (restart_due_ms && (int32_t)(millis() - restart_due_ms) >= 0) {
        ESP.restart();
    }
#endif
}

const char *reef_network_hostname(void) {
#if defined(REEFSWEEP_BOARD_D1_MINI)
    return host.c_str();
#else
    return "reefsweep-c3-stub";
#endif
}

void reef_network_authorize_ota(void) {
#if defined(REEFSWEEP_BOARD_D1_MINI)
    if (app == nullptr || app->armed || app->mode != REEF_MODE_STOPPED) {
        Serial.println("OTA denied: first stop movement and use 'off' to disable the servo");
        return;
    }
    if (!ota_signature_active) {
        Serial.println("OTA denied: no valid release signing public key compiled into firmware");
        return;
    }
    if (reef_settings_autostart() || reef_settings_save_pending() ||
        reef_settings_save_failed()) {
        Serial.println("OTA denied: disable autostart with 'off' and wait for settings to save");
        return;
    }
    ota_serial_unlocked = true;
    ota_unlocked_at_ms = millis();
    Serial.println("OTA unlocked for 5 minutes (one upload) via USB serial.");
    if (ap_active) {
        Serial.println("OTA still blocked while setup AP is active; finish WiFi onboarding first.");
    }
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("OTA still blocked until connected to home WiFi.");
    }
    Serial.println("Open the home-network /debug page after setup AP is off.");
#else
    Serial.println("OTA is not available on this board");
#endif
}

void reef_network_print_status(void) {
#if defined(REEFSWEEP_BOARD_D1_MINI)
    Serial.print("Connection: ");
    Serial.println(wifi_state_name());
    Serial.print("ESP8266 WiFi status code: "); Serial.println((int)WiFi.status());
    Serial.print("Configured SSID: "); Serial.println(reef_settings_wifi_ssid());
    Serial.print("Home WLAN IP: "); Serial.println(
        WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("not assigned"));
    Serial.print("Setup AP: "); Serial.println(ap_active ? "ACTIVE (192.168.4.1)" : "OFF");
    Serial.print("AP remaining seconds: ");
    Serial.println((unsigned long)(ap_active ?
       (reef_setup_ap_remaining_ms(millis(),ap_started_ms)+999U)/1000U : 0U));
    Serial.print("Web URL: http://"); Serial.print(host); Serial.println(".local/");
#endif
}

bool reef_network_ap_active(void) {
#if defined(REEFSWEEP_BOARD_D1_MINI)
    return ap_active;
#else
    return false;
#endif
}

void reef_network_profile_tick(void) {
#if defined(REEFSWEEP_BOARD_D1_MINI)
    profile_tick();
#endif
}
