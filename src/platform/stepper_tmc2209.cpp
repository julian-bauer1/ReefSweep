#include "../board/board_profile.h"
#if defined(REEFSWEEP_MOTOR_TMC2209)
#include "stepper_tmc2209.h"
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <TMCStepper.h>
#include <math.h>
#include <stdlib.h>

namespace {
constexpr float RSENSE_OHM = 0.11f;  // confirm sense resistor on selected board
constexpr uint8_t ADDRESS=0;        // MS1, MS2 tied to GND; set solder jumpers
constexpr uint8_t MICROSTEPS=16;
constexpr uint32_t UART_BAUD=19200;
constexpr uint32_t STEP_HIGH_US=4;
constexpr int32_t MAX_SAFETY_STEPS=8000;
constexpr uint16_t HOMING_START_PPS=400U;
constexpr uint16_t HOMING_RAMP_STEP_PPS=400U;
constexpr uint32_t HOMING_RAMP_INTERVAL_MS=25U;
constexpr uint32_t HOMING_SG_SAMPLE_MS=30U;
constexpr uint32_t HOMING_LOG_INTERVAL_MS=210U;
// VACTUAL uses the internal 1/256 microstep timebase. ReefSweep configures
// the driver for 1/16 external STEP resolution, therefore one configured
// STEP corresponds to 16 internal microsteps. The internal oscillator
// produces approximately 0.715 internal microsteps/s per VACTUAL LSB.
constexpr float VACTUAL_HZ_PER_LSB=0.715f;
SoftwareSerial uart(REEF_TMC_UART_RX_GPIO, REEF_TMC_UART_TX_GPIO);
TMC2209Stepper driver(&uart, RSENSE_OHM, ADDRESS);
bool uart_ok=false, referenced=false, fault=false, homing=false, enabled=false;
int32_t position_steps=0, target_steps=0;
uint32_t last_step_us=0, start_home_ms=0, last_diag_ms=0;
uint32_t last_homing_ramp_ms=0, last_home_motion_us=0;
uint16_t sg_result=0;
uint32_t home_steps=0, jog_used=0;
uint16_t homing_command_pps=0;
uint64_t homing_step_integral=0;
uint8_t low_samples=0, free_samples=0;
bool saw_free=false, jog_active=false;
uint16_t sg_min=0xFFFFU, sg_max=0U;
uint32_t last_homing_log_ms=0;
uint32_t step_interval_us=3000;
const char *state="NOT_REFERENCED";
ReefServiceConfig config=reef_service_defaults();

void log_uart_result(const char *context, uint8_t result) {
    Serial.print("TMC2209 UART [");
    Serial.print(context);
    Serial.print("]: test_connection=");
    Serial.print(result);
    Serial.println(result==0 ? " -> RESPONSE OK" : " -> NO VALID RESPONSE");
}
void log_uart_registers(const char *context) {
    Serial.print("TMC2209 UART [");
    Serial.print(context);
    Serial.print("]: IFCNT=");
    Serial.print(driver.IFCNT());
    Serial.print(" IOIN=0x");
    Serial.print(driver.IOIN(), HEX);
    Serial.print(" GSTAT=0x");
    Serial.print(driver.GSTAT(), HEX);
    Serial.print(" DRV_STATUS=0x");
    Serial.println(driver.DRV_STATUS(), HEX);
}

int32_t round_steps(float deg) {
    return (int32_t)lroundf(deg * ((float)config.steps_per_rev / 360.0f));
}

uint32_t pps_to_vactual(uint16_t pps, int direction) {
    const float internal_usteps_s=(float)pps*(256.0f/(float)MICROSTEPS);
    int32_t raw=(int32_t)lroundf(internal_usteps_s/VACTUAL_HZ_PER_LSB);
    if (direction<0) raw=-raw;
    return (uint32_t)raw;
}
void set_internal_homing_velocity(uint16_t pps) {
    homing_command_pps=pps;
    driver.VACTUAL(pps_to_vactual(pps,config.home_direction));
}
void stop_internal_homing_velocity() {
    driver.VACTUAL(0U);
    homing_command_pps=0U;
}
void disable_motor() {
    digitalWrite(REEF_STEPPER_ENN_GPIO,HIGH);
    enabled=false;
}
void enable_motor() {
    digitalWrite(REEF_STEPPER_ENN_GPIO,LOW);
    enabled=true;
}
void fail(const char *why) {
    if (homing && uart_ok) stop_internal_homing_velocity();
    disable_motor();
    homing=false;
    jog_active=false;
    referenced=false;
    fault=true;
    target_steps=position_steps;
    state=why;
}
void emit_step(int direction) {
    digitalWrite(REEF_STEPPER_DIR_GPIO,direction>0?HIGH:LOW);
    // DIR setup time before rising STEP, pulse length >= TMC2209 requirements.
    delayMicroseconds(3);
    digitalWrite(REEF_STEPPER_STEP_GPIO,HIGH);
    delayMicroseconds(STEP_HIGH_US);
    digitalWrite(REEF_STEPPER_STEP_GPIO,LOW);
    if (homing) ++home_steps;
    else position_steps+=direction;
}
bool read_uart() {
    const uint8_t result=driver.test_connection();
    if (result!=0) {
        log_uart_result("runtime", result);
        uart_ok=false;
        fail("UART_LOST");
        return false;
    }
    uart_ok=true;
    return true;
}
bool configure() {
    disable_motor();
    Serial.print("TMC2209 UART: probing RX=D1/GPIO");
    Serial.print(REEF_TMC_UART_RX_GPIO);
    Serial.print(" TX=D2/GPIO");
    Serial.print(REEF_TMC_UART_TX_GPIO);
    Serial.print(" baud=");
    Serial.print(UART_BAUD);
    Serial.print(" address=");
    Serial.println(ADDRESS);
    driver.begin();
    const uint8_t initial_result=driver.test_connection();
    log_uart_result("before-config", initial_result);
    if (initial_result!=0) {
        uart_ok=false;
        state="UART_UNAVAILABLE";
        return false;
    }
    log_uart_registers("before-config");
    driver.VACTUAL(0U); // STEP/DIR is the normal ReefSweep motion mode.
    driver.pdn_disable(true);
    driver.I_scale_analog(false);
    driver.mstep_reg_select(true);
    driver.toff(4);
    driver.rms_current(config.motor_current_ma);
    driver.microsteps(MICROSTEPS);
    driver.en_spreadCycle(false); // StallGuard4 requires stealthChop
    driver.pwm_autoscale(true);
    driver.TCOOLTHRS(0xFFFFFU);
    driver.SGTHRS(config.sg_threshold);
    const uint8_t final_result=driver.test_connection();
    uart_ok=final_result==0;
    log_uart_result("after-config", final_result);
    if (uart_ok) log_uart_registers("after-config");
    state=uart_ok?"NOT_REFERENCED":"UART_UNAVAILABLE";
    return uart_ok;
}
bool initialize(void *) {
    // Set inactive ENN output *before* any UART/STEP activity.
    digitalWrite(REEF_STEPPER_ENN_GPIO,HIGH);
    pinMode(REEF_STEPPER_ENN_GPIO,OUTPUT);
    digitalWrite(REEF_STEPPER_STEP_GPIO,LOW);
    pinMode(REEF_STEPPER_STEP_GPIO,OUTPUT);
    digitalWrite(REEF_STEPPER_DIR_GPIO,LOW);
    pinMode(REEF_STEPPER_DIR_GPIO,OUTPUT);
    uart.begin(UART_BAUD);
    uart_ok=referenced=fault=homing=enabled=jog_active=false;
    position_steps=target_steps=0;
    jog_used=0; sg_result=0;home_steps=0;
    /* config may already contain the persisted service parameters loaded
     * before controller initialization. Do not overwrite them with 180 degree
     * defaults here; that would make the capability check reject 270/360 degree
     * installations at every reboot. */
    last_step_us=micros();
    state="NOT_REFERENCED";
    // No motor power required at boot; probe manually or during homing.
    Serial.println("TMC2209 UART: diagnostic probe available via serial command 'stepdiag'");
    return true;
}
bool arm(void *,float angle) {
    if (!referenced || homing || fault || !uart_ok || !isfinite(angle)) return false;
    if (fabsf(angle-((float)position_steps*360.0f/config.steps_per_rev))>1.0f) return false;
    target_steps=position_steps;
    enable_motor();
    return true;
}
void position(void *,float angle) {
    if (!enabled || !referenced || homing || fault || !isfinite(angle)) return;
    if (angle<reef_service_axis_min_deg(config) || angle>reef_service_axis_max_deg(config)) {
        fail("OUT_OF_RANGE");return;
    }
    target_steps=round_steps(angle);
}
void hold(void *) {target_steps=position_steps;}
void release(void *) {target_steps=position_steps; disable_motor();}
ReefMotorCapabilities capabilities(void *) {
    ReefMotorCapabilities c={REEF_MOTOR_STEPPER,reef_service_axis_min_deg(config),
                             reef_service_axis_max_deg(config),false,true,true};
    return c;
}
ReefMotorFeedback feedback(void *) {
    // position_valid denotes trusted logical coordinates after referencing;
    // capabilities.position_feedback remains false (NO physical encoder).
    ReefMotorFeedback f={referenced, (float)position_steps*360.0f/config.steps_per_rev,
                         referenced,fault,(int32_t)sg_result};
    return f;
}
bool reference(void *) {return reef_stepper_begin_reference();}
} // namespace

ReefMotor reef_tmc2209_motor(void) {
    ReefMotor m={initialize,arm,position,hold,release,nullptr,nullptr,
                 capabilities,feedback,reference};
    return m;
}
bool reef_stepper_probe(void) {
    if (enabled || homing) return false;
    fault=false;
    if (!configure()) {fault=true;return false;}
    fault=false;
    return true;
}
bool reef_stepper_apply_parameters(const ReefServiceConfig &cfg) {
    if (!reef_service_valid(cfg) || enabled || homing) return false;
    config=cfg;
    uart_ok=false; // forces fresh TMC UART init and write on next action
    referenced=false; // scaling/threshold may have changed
    state="NOT_REFERENCED";
    return true;
}
bool reef_stepper_begin_reference(void) {
    if (homing || enabled || !reef_service_valid(config) || config.sg_threshold==0) return false;
    if (!reef_stepper_probe()) return false;
    home_steps=0; low_samples=0; free_samples=0; saw_free=false; jog_active=false;
    sg_min=0xFFFFU; sg_max=0U; last_homing_log_ms=0;
    homing_step_integral=0U;
    start_home_ms=millis(); last_diag_ms=start_home_ms; last_homing_ramp_ms=start_home_ms;
    last_home_motion_us=micros();
    referenced=false;
    homing=true;
    state="HOMING";
    enable_motor();
    const uint16_t start_pps=config.home_pps<HOMING_START_PPS?config.home_pps:HOMING_START_PPS;
    set_internal_homing_velocity(start_pps);
    Serial.print("TMC2209 HOMING: VACTUAL generator start target_pps=");
    Serial.print(config.home_pps);
    Serial.print(" start_pps=");
    Serial.print(start_pps);
    Serial.print(" vactual=");
    Serial.println((int32_t)pps_to_vactual(start_pps,config.home_direction));
    return true;
}
void reef_stepper_cancel_reference(void) {
    if (!homing && !jog_active) return;
    if (homing && uart_ok) stop_internal_homing_velocity();
    disable_motor();
    homing=jog_active=false;
    referenced=false;
    state="REFERENCE_ABORTED";
}
bool reef_stepper_usb_jog(int16_t signed_steps) {
    if (homing || enabled || signed_steps==0 || signed_steps < -40 || signed_steps>40 ||
        jog_used+(uint32_t)abs(signed_steps)>160U) return false;
    if (!reef_stepper_probe()) return false;
    jog_used+=(uint32_t)abs(signed_steps);
    jog_active=true;
    target_steps=position_steps+signed_steps;
    last_step_us=micros();
    step_interval_us=4000U;
    state="USB_JOG";
    enable_motor();
    // Still NOT referenced after the jog; normal app motion remains blocked.
    return true;
}
void reef_stepper_set_velocity(float speed_deg_s) {
    if (homing || !isfinite(speed_deg_s)) return;
    float pps=fabsf(speed_deg_s)*(float)config.steps_per_rev/360.0f;
    if (pps<150.0f) pps=150.0f;
    if (pps>1200.0f) pps=1200.0f;
    step_interval_us=(uint32_t)(1000000.0f/pps);
}
void reef_stepper_service(uint32_t now_us,uint32_t now_ms) {
    if (!enabled) return;
    if (homing) {
        // VACTUAL owns the homing velocity. Account commanded travel from the
        // actual ramp command rather than from ESP loop iterations.
        const uint32_t dt_us=(uint32_t)(now_us-last_home_motion_us);
        last_home_motion_us=now_us;
        homing_step_integral+=(uint64_t)homing_command_pps*(uint64_t)dt_us;
        home_steps=(uint32_t)(homing_step_integral/1000000ULL);

        if ((uint32_t)(now_ms-last_homing_ramp_ms)>=HOMING_RAMP_INTERVAL_MS &&
            homing_command_pps<config.home_pps) {
            last_homing_ramp_ms=now_ms;
            uint32_t next=(uint32_t)homing_command_pps+HOMING_RAMP_STEP_PPS;
            if (next>config.home_pps) next=config.home_pps;
            set_internal_homing_velocity((uint16_t)next);
        }

        if ((uint32_t)(now_ms-start_home_ms)>30000U ||
            home_steps>=config.home_max_steps || home_steps>=MAX_SAFETY_STEPS) {
            Serial.print("TMC2209 HOMING FAIL: steps=");
            Serial.print(home_steps);
            Serial.print(" command_pps=");
            Serial.print(homing_command_pps);
            Serial.print(" last_SG=");
            Serial.print(sg_result);
            Serial.print(" SG_min=");
            Serial.print(sg_min==0xFFFFU?0U:sg_min);
            Serial.print(" SG_max=");
            Serial.print(sg_max);
            Serial.print(" limit=");
            Serial.print((uint16_t)(2U*config.sg_threshold));
            Serial.print(" saw_free=");
            Serial.println(saw_free?"yes":"no");
            fail(saw_free?"HOMING_TIMEOUT_OR_TRAVEL":"SG_THRESHOLD_NO_FREE_MARGIN");return;
        }

        if ((uint32_t)(now_ms-last_diag_ms)>=HOMING_SG_SAMPLE_MS) {
            last_diag_ms=now_ms;
            if (!read_uart()) return;
            sg_result=driver.SG_RESULT();
            if (sg_result < sg_min) sg_min=sg_result;
            if (sg_result > sg_max) sg_max=sg_result;
            const uint16_t stall_limit=(uint16_t)(2U*config.sg_threshold);

            // StallGuard4: lower SG_RESULT means higher load. First establish
            // a short run of valid unloaded samples. Three low samples then
            // require roughly 90 ms of sustained overload at the 30 ms sample
            // interval, rejecting isolated low readings without holding the
            // motor against the stop for hundreds of milliseconds.
            if (home_steps>40U && sg_result>stall_limit) {
                if (free_samples<3U) ++free_samples;
                if (free_samples>=3U) saw_free=true;
            } else if (!saw_free) {
                free_samples=0U;
            }

            if (saw_free && home_steps>80U && sg_result<=stall_limit) {
                if (++low_samples>=3U) {
                    Serial.print("TMC2209 HOMING: stall accepted steps=");
                    Serial.print(home_steps);
                    Serial.print(" command_pps=");
                    Serial.print(homing_command_pps);
                    Serial.print(" SG_RESULT=");
                    Serial.print(sg_result);
                    Serial.print(" limit=");
                    Serial.print(stall_limit);
                    Serial.print(" min=");
                    Serial.print(sg_min);
                    Serial.print(" max=");
                    Serial.println(sg_max);
                    stop_internal_homing_velocity();
                    disable_motor();
                    homing=false; fault=false; referenced=true;
                    position_steps=round_steps(config.home_direction<0?
                        reef_service_axis_min_deg(config):reef_service_axis_max_deg(config));
                    target_steps=position_steps;
                    state="REFERENCED";
                    return;
                }
            } else {
                low_samples=0U;
            }

            if ((uint32_t)(now_ms-last_homing_log_ms)>=HOMING_LOG_INTERVAL_MS) {
                last_homing_log_ms=now_ms;
                Serial.print("TMC2209 HOMING: steps=");
                Serial.print(home_steps);
                Serial.print(" command_pps=");
                Serial.print(homing_command_pps);
                Serial.print(" SG_RESULT=");
                Serial.print(sg_result);
                Serial.print(" limit=");
                Serial.print(stall_limit);
                Serial.print(" free=");
                Serial.print(saw_free?"yes":"no");
                Serial.print(" min=");
                Serial.print(sg_min);
                Serial.print(" max=");
                Serial.print(sg_max);
                Serial.print(" TSTEP=");
                Serial.println(driver.TSTEP());
            }
        }
        return; // internal TMC2209 pulse generator owns homing motion
    }

    if (!jog_active && (!referenced || fault)) {
        disable_motor();return;
    }
    // Cooperative STEP/DIR scheduler remains the normal ReefSweep motion path.
    // Overdue pulses are NOT blasted out in bursts after WiFi activity.
    if ((uint32_t)(now_us-last_step_us) < step_interval_us) return;
    last_step_us=now_us;
    if (position_steps!=target_steps) {
        emit_step(target_steps>position_steps?1:-1);
    } else if (jog_active) {
        jog_active=false;disable_motor();state="NOT_REFERENCED";
    }
}
ReefStepperReport reef_stepper_report(void) {
    ReefStepperReport r={uart_ok,homing,referenced,fault,sg_result,
                         position_steps,target_steps,state};
    return r;
}
float reef_stepper_estimated_deg(void) {
    return (float)position_steps*360.0f/config.steps_per_rev;
}

#endif // REEFSWEEP_MOTOR_TMC2209
