#include <Arduino.h>
#include <string.h>
#include <stdlib.h>

#include "board/board_profile.h"
#include "platform/motor_factory.h"
#if defined(REEFSWEEP_MOTOR_TMC2209)
#include "platform/stepper_tmc2209.h"
#endif
#include "platform/settings.h"
#include "platform/network.h"
#include "reef/version.h"
#include "reef/led_pattern.h"
#include "reef_app/cli.h"
#include "reef_app/controller.h"
#if defined(REEFSWEEP_BOARD_D1_MINI)
#include <ESP8266WiFi.h>
#endif

namespace {
ReefController controller = {};
#if defined(REEFSWEEP_MOTOR_TMC2209)
bool benchOffline=false, benchReady=false;
#else
constexpr bool benchOffline=false;
#endif
constexpr uint32_t SERVICE_PERIOD_MS = 20U;
constexpr uint32_t STATUS_PERIOD_MS = 5000U;
constexpr size_t LINE_CAP = 96U;
char serial_line[LINE_CAP];
size_t serial_count = 0U;
bool serial_overflow = false;
uint32_t last_service_ms = 0U;
uint32_t last_status_ms = 0U;
uint32_t last_checkpoint_ms = 0U;
bool initial_autostart_pending = false;
uint32_t initial_autostart_ready_ms = 0U;
constexpr uint32_t CHECKPOINT_INTERVAL_MS=3600000U; // <=24 flash writes/day
#if defined(REEFSWEEP_BOARD_D1_MINI)
bool led_was_wifi_connected = false;
uint32_t led_wifi_connected_at_ms = 0U;
#endif

bool ready = false;

uint32_t clock_millis(void *) { return millis(); }

bool serial_command_is(const char *line,const char *command) {
    while (*line==' ' || *line=='\t') ++line;
    const size_t n=strlen(command);
    return strncmp(line,command,n)==0 &&
        (line[n]==0 || line[n]==' ' || line[n]=='\t');
}
void handle_serial_command(const char *line) {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_stepper_report().referencing){
        if(!strcmp(line,"off") || !strcmp(line,"stop") || !strcmp(line,"homecancel") || !strcmp(line,"!")){
            reef_stepper_cancel_reference();reef_controller_off(&controller);
            Serial.println("SG115 ABORT");
        }else Serial.println("SG115 busy: off cancels");
        return;
    }
#endif
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(!strcmp(line,"bench offline")){
        if(controller.armed || controller.mode!=REEF_MODE_STOPPED || reef_stepper_report().referenced){
            Serial.println("ERR: motor must be OFF");return;
        }
        if(!benchOffline){
            benchOffline=true;
            WiFi.persistent(false);
            WiFi.setAutoReconnect(false);
            benchReady=WiFi.forceSleepBegin() && WiFi.getMode()==WIFI_OFF;
        }
        Serial.println(benchReady && WiFi.getMode()==WIFI_OFF ?
            "BENCH WIFI_OFF OK - USB only until reset" : "ERR: WiFi shutdown failed, reset required");
        return;
    }
    if(benchOffline){
        if(!strcmp(line,"net")){
            Serial.println(benchReady && WiFi.getMode()==WIFI_OFF ?
                "BENCH WIFI_OFF OK" : "ERR: reset required");return;
        }
        if(!strcmp(line,"home free")){
            if(!benchReady || WiFi.getMode()!=WIFI_OFF){Serial.println("ERR: reset required");return;}
        }else if(strcmp(line,"off") && strcmp(line,"status") && strcmp(line,"stop") &&
                 strcmp(line,"!") && strcmp(line,"homecancel")){
            Serial.println("BENCH: net, status, home free, off. Reset to exit.");return;
        }
    }
#endif
    if (strcmp(line, "save") == 0) {
        if (controller.mode==REEF_MODE_CALIBRATION) {
            Serial.println("ERR: finish calibration before saving");return;
        }
        const bool prepared=reef_settings_set_runtime(&controller.planner.config,
                                     &controller.planner.zones,controller.center_trim_deg);
        reef_settings_set_last_commanded_deg(controller.planner.commanded_deg);
        if (prepared) reef_settings_request_save();
        Serial.println(prepared ? "OK: flash save queued; motion continues" :
                                  "ERR: invalid runtime config");
        return;
    }
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if (strcmp(line,"stepdiag")==0) {
        const bool probe=reef_stepper_probe();
        ReefStepperReport d=reef_stepper_report();
        Serial.print(probe?"TMC UART OK, state=":"TMC UART FAIL, state=");
        Serial.print(d.state);
        Serial.print(" uart_ok="); Serial.print(d.uart_ok?"yes":"no");
        Serial.print(" fault="); Serial.println(d.fault?"yes":"no");
        return;
    }
    if (!strcmp(line,"home")){Serial.println("ERR: use home free or home centered");return;}
    if (!strcmp(line,"home centered") || !strcmp(line,"home free")) {
        if (controller.armed || controller.mode!=REEF_MODE_STOPPED) {Serial.println("ERR: motor must be OFF");return;}
        Serial.println(reef_stepper_begin_reference(!strcmp(line,"home free"))?"OK: homing started":"ERR: check UART, power and 3200 steps per rev");
        return;
    }
    if (strcmp(line,"homecancel")==0) {
        reef_stepper_cancel_reference();Serial.println("OK: homing aborted");return;
    }
    if (strncmp(line,"stepjog ",8)==0) {
        char *tail=nullptr;
        const long delta=strtol(line+8,&tail,10);
        const bool valid=tail!=line+8 && *tail==0 && delta>=-40 && delta<=40;
        Serial.println(valid && reef_stepper_usb_jog((int16_t)delta)?
            "OK: limited unreferenced USB jog":"ERR: unreferenced jog disabled in SG115");
        return;
    }
#endif
    if (strcmp(line, "ota") == 0) {
        reef_network_authorize_ota();
        return;
    }
    if (strcmp(line, "net") == 0) {
        Serial.print("Hostname: "); Serial.print(reef_network_hostname());
        Serial.println(".local");
        Serial.println("Web: no login (prototype); AP has no password while in setup mode");
        Serial.println("For initial WLAN use device AP and http://192.168.4.1/");
        reef_network_print_status();
        return;
    }
    const bool start_requested=strcmp(line,"start")==0 || strcmp(line,"sweep")==0;
    const bool manual_requested=strncmp(line,"manual ",7)==0;
    if ((start_requested || manual_requested) && !controller.armed) {
#if defined(REEFSWEEP_MOTOR_TMC2209)
        const float origin=reef_stepper_estimated_deg();
#else
        const float origin=reef_settings_last_commanded_deg();
#endif
        if (!reef_controller_arm_at(&controller,origin)) {
            Serial.println("ERR: motor cannot be armed");return;
        }
    }
    if (serial_command_is(line,"range") || serial_command_is(line,"speed")) {
        Serial.println("ERR: use shared zone plan for geometry and profile editor for individual zone speeds");return;
    }
    const bool geometry_tuning=false;
    const bool parameter_tuning=serial_command_is(line,"accel") || serial_command_is(line,"dwell");
    if ((geometry_tuning && !reef_settings_profile_geometry_editable()) ||
        (parameter_tuning && (reef_settings_profiles().schedule.enabled ||
                              reef_settings_profile_runtime().pending_profile))) {
        Serial.println("ERR: edit an explicit profile while schedule, pending change or partial zone mask is active");return;
    }
    static char reply[640]; // CLI reply is not recursive: keep off ESP8266 stack.
    reef_cli_execute(&controller, line, reply, sizeof(reply));
    if (reply[0] != '\0') Serial.println(reply);
    if (strncmp(reply,"OK:",3)==0) {
        if (geometry_tuning) (void)reef_settings_capture_profile(controller);
        if (parameter_tuning) (void)reef_settings_capture_profile_parameters(controller);
    }
    if (strncmp(reply,"OK:",3)==0 &&
        (start_requested || manual_requested || strcmp(line,"stop")==0 ||
         strcmp(line,"off")==0)) {
        reef_settings_set_autostart(controller.mode==REEF_MODE_AUTO);
        reef_settings_set_last_commanded_deg(controller.planner.commanded_deg);
        reef_settings_request_save();
    }
}

void process_serial() {
    unsigned processed = 0U;
    while (Serial.available() && processed++ < 64U) {
        const int incoming = Serial.read();
        if (incoming < 0) break;
        const char ch = (char)incoming;
        if (ch == '\r' || ch == '\n') {
            if (serial_overflow) {
                Serial.println("ERR: serial command too long");
            } else if (serial_count > 0U) {
                serial_line[serial_count] = '\0';
                handle_serial_command(serial_line);
            }
            serial_count = 0U;
            serial_overflow = false;
        } else if (!serial_overflow && ch >= ' ' && ch <= '~') {
            if (serial_count < LINE_CAP - 1U) serial_line[serial_count++] = ch;
            else serial_overflow = true;
        }
    }
}

void print_status() {
    Serial.print("mode="); Serial.print(reef_controller_mode_name(controller.mode));
    Serial.print(" armed="); Serial.print(controller.armed ? "yes" : "no");
    Serial.print(" pos_cmd_deg="); Serial.print(controller.planner.commanded_deg, 2);
#if defined(REEFSWEEP_MOTOR_TMC2209)
    const auto report=reef_stepper_report();
    Serial.print(" step_est=");Serial.print(report.steps);
    Serial.print(" step_target=");Serial.print(report.target_steps);
    Serial.print(" sg_state=");Serial.print(report.state);
    Serial.print(" ref_min=");Serial.print(reef_reference_minutes());
    Serial.print(" due_s=");Serial.print(reef_reference_remaining());
    Serial.print(" fault=");Serial.print(report.fault);
    Serial.print(" ref=");Serial.print(report.referenced);
    Serial.print(" last_stop=");Serial.print(reef_last_stop());
    Serial.print(" ms=");Serial.print(millis());
#endif
    Serial.print(" motor_diag="); Serial.print(reef_controller_motor_feedback(&controller).diagnostic_value);
    Serial.print(" heap="); Serial.println(ESP.getFreeHeap());
}
}

void setup() {
#if defined(REEFSWEEP_MOTOR_TMC2209)
    digitalWrite(REEF_STEPPER_ENN_GPIO,HIGH);
    pinMode(REEF_STEPPER_ENN_GPIO,OUTPUT);
#endif
    Serial.begin(115200);
    delay(250);
    Serial.println();
    Serial.println("========================================");
#if defined(REEFSWEEP_BOARD_D1_MINI)
    Serial.print("Reset reason: "); Serial.println(ESP.getResetReason());
    Serial.print("Free heap at startup: "); Serial.println(ESP.getFreeHeap());
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH); // Onboard blue LED is active-LOW.
#endif
    Serial.print("Project: "); Serial.println(REEF_PROJECT_NAME);
    Serial.print("Version: "); Serial.println(REEF_FIRMWARE_VERSION);
    Serial.print("Board:   "); Serial.println(REEF_BOARD_NAME);
#if defined(REEFSWEEP_MOTOR_TMC2209)
    Serial.println("Motor: TMC2209, UART D1(RX)/D2(TX), STEP D5, DIR D6, ENN D7");
    Serial.println("TMC UART diagnostics: type 'stepdiag' in the 115200 baud serial monitor");
    Serial.println("No automatic boot motion. After calibration: cyclic reference in AUTO, 60 min, left, max 5 deg/s.");
#else
    Serial.print("Servo signal GPIO: "); Serial.println(REEF_SERVO_GPIO);
#endif
#if !defined(REEFSWEEP_MOTOR_TMC2209)
    Serial.println("BOOT: first installation stays disarmed; after commissioning, automatic resume is available");
#endif

    ReefMotionConfig config = reef_motion_default_config();
    if (!reef_settings_begin(&config)) {
        Serial.println("FATAL: persistent storage initialization failed");
        return;
    }
#if defined(REEFSWEEP_MOTOR_TMC2209)
    /* The controller validates the persisted motion envelope against the motor
     * capabilities during initialization. Load the persisted stepper travel
     * first so a configured 270/360 degree axis does not temporarily report
     * the 180 degree defaults and fail boot before networking starts. */
    if (!reef_stepper_apply_parameters(reef_settings_service_config())) {
        Serial.println("FATAL: stepper service configuration invalid");
        return;
    }
#endif
    const ReefClock clock_source = {clock_millis, nullptr};
    const ReefMotor motor = reef_platform_motor();
    ready = reef_controller_initialize(&controller, &config, clock_source, motor);
#if !defined(REEFSWEEP_MOTOR_TMC2209)
    if (ready) ready=reef_controller_set_center_trim_off(&controller,
                                               reef_settings_center_trim_deg());
#endif
    /* Boot is disarmed; an active profile's span may exclude logical zero.
     * Loading valid zone metadata must not require the motor to be in that span. */
    if (ready) ready=reef_motion_set_zones_stopped(&controller.planner,
                                               reef_settings_zones());
    last_service_ms = millis();
    last_status_ms = last_service_ms;
    if (!ready) {
        Serial.println("FATAL: motor controller initialization failed");
        return;
    }
    reef_network_begin(&controller);
    reef_network_profile_tick();
#if defined(REEFSWEEP_MOTOR_TMC2209)
    // Never auto-resume a stepper sweep on boot: its absolute position is unknown.
    reef_settings_set_autostart(false);
    Serial.println("USB: bench offline disables WiFi until reset. Motor stays OFF.");
    Serial.println("SG115 OFF. Check both stops and clear path before home free.");
#else
    if (reef_settings_autostart()) {
        initial_autostart_pending=true;
        initial_autostart_ready_ms=millis()+1500U;
        Serial.println("BOOT: automatic sweep resume scheduled; verify mechanism is clear");
    }
#endif
    last_checkpoint_ms=millis();
    Serial.println("READY: serial 'help' / 'arm' / 'start' / 'manual -15' / 'save' / 'net' / 'ota'");
    Serial.println("WEB: phone connects to ReefSweep AP, or <hostname>.local on home WiFi");
    Serial.println("Motor arm may move the mechanism: verify safe hardware travel first!");
}

void loop() {
    if (!ready) {
        delay(50);
        return;
    }
    process_serial();
    const uint32_t now = millis();
#if defined(REEFSWEEP_MOTOR_TMC2209)
    if(reef_reference_service(controller)){
        if(!benchOffline && !reef_reference_fast())reef_network_loop();
        delay(0);
        return;
    }
#endif
    if ((uint32_t)(now - last_service_ms) >= SERVICE_PERIOD_MS) {
        last_service_ms = now;
        if(!benchOffline)reef_network_profile_tick();
        reef_controller_service(&controller);
#if defined(REEFSWEEP_MOTOR_TMC2209)
        if (controller.mode == REEF_MODE_AUTO)
            reef_stepper_set_velocity(controller.planner.velocity_deg_s);
        else if (controller.mode == REEF_MODE_MANUAL)
            reef_stepper_set_velocity(controller.manual_velocity_deg_s);
#endif
    }
#if defined(REEFSWEEP_MOTOR_TMC2209)
    reef_stepper_service(micros(),now);
    if(reef_stepper_report().fault && controller.armed)reef_controller_off(&controller);
#endif
    if (initial_autostart_pending && (int32_t)(now-initial_autostart_ready_ms)>=0) {
        initial_autostart_pending=false;
        // User may have pressed OFF/STOP in the meantime. Never override that.
        if (reef_settings_autostart() && !controller.armed &&
            controller.mode==REEF_MODE_STOPPED) {
            const float position=reef_settings_last_commanded_deg();
            if (reef_controller_arm_at(&controller,position) && reef_controller_start(&controller))
                Serial.println("BOOT: sweep resumed from last checkpointed PWM COMMAND angle");
            else {
                Serial.println("BOOT: auto resume failed; motor remains stopped");
                reef_settings_set_autostart(false);
                reef_settings_request_save();
            }
        }
    }
    const bool holding=(controller.mode==REEF_MODE_STOPPED ||
          controller.mode==REEF_MODE_FEED ||
          controller.planner.state==REEF_MOTION_HOLDING_LEFT ||
          controller.planner.state==REEF_MOTION_HOLDING_RIGHT ||
          controller.planner.state==REEF_MOTION_HOLDING_ZONE ||
          (controller.mode==REEF_MODE_MANUAL &&
           controller.manual_velocity_deg_s==0.0f));
    if (reef_settings_autostart() && controller.mode==REEF_MODE_AUTO &&
        (uint32_t)(now-last_checkpoint_ms)>=CHECKPOINT_INTERVAL_MS) {
        last_checkpoint_ms=now;
        reef_settings_set_last_commanded_deg(controller.planner.commanded_deg);
        reef_settings_request_save();
    }
    reef_settings_service(holding);
    if(!benchOffline)reef_network_loop();
#if defined(REEFSWEEP_BOARD_D1_MINI)
    // Active LOW on D4/GPIO2. Connected: blue ON, with a 90-ms OFF pulse
    // every 3 seconds (heartbeat). AP-only: existing slow blink.
    // No delay: servo service and WiFi polling retain their timing.
    const bool wifi_connected = !benchOffline && WiFi.status() == WL_CONNECTED;
    if (wifi_connected) {
        if (!led_was_wifi_connected) led_wifi_connected_at_ms = now;
        led_was_wifi_connected = true;
        const uint32_t connected_elapsed = (uint32_t)(now - led_wifi_connected_at_ms);
        digitalWrite(LED_BUILTIN,
                     reef_led_connected_illuminated(connected_elapsed) ? LOW : HIGH);
    } else {
        led_was_wifi_connected = false;
        if (!benchOffline && reef_network_ap_active())
            digitalWrite(LED_BUILTIN, ((now / 500U) & 1U) ? LOW : HIGH);
        else digitalWrite(LED_BUILTIN, HIGH);
    }
#endif
#if defined(REEFSWEEP_MOTOR_TMC2209)
    static bool oldArmed=false;
    static int oldMode=-1;
    if(oldArmed!=controller.armed || oldMode!=int(controller.mode)){
        oldArmed=controller.armed;oldMode=int(controller.mode);
        print_status();last_status_ms=now;
    }
    if ((controller.armed || reef_stepper_report().fault) &&
#else
    if ((controller.mode != REEF_MODE_STOPPED) &&
#endif
        (uint32_t)(now - last_status_ms) >= STATUS_PERIOD_MS) {
        last_status_ms = now;
        print_status();
    }
#if defined(REEFSWEEP_MOTOR_TMC2209)
    // High-frequency STEP service needs a cooperative loop without an imposed
    // 1-ms sleep. delay(0) still yields to ESP8266 WiFi and watchdog; actual
    // pulse jitter MUST be measured on hardware before enabling a mechanism.
    delay(0);
#else
    delay(1); // Keep the proven servo behavior unchanged.
#endif
}
