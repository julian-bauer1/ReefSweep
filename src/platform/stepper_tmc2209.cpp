#include "../board/board_profile.h"
#if defined(REEFSWEEP_MOTOR_TMC2209)
#include "stepper_tmc2209.h"
#include "settings.h"
#include "reference_bridge.h"
#include "reef_motor/segment.h"
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <TMCStepper.h>
#include <reef_uart.h>
#include <math.h>

namespace {
using namespace reef_motor;
static_assert(F_CPU==80000000UL,"SG115 timer requires 80 MHz CPU");
constexpr uint32_t ENN=1U<<REEF_STEPPER_ENN_GPIO, STEP=1U<<REEF_STEPPER_STEP_GPIO;
constexpr uint8_t REEF_MICROSTEPS=16;
constexpr uint16_t REEF_CURRENT_MIN=250,REEF_CURRENT_MAX=250;
SoftwareSerial bus(REEF_TMC_UART_RX_GPIO,REEF_TMC_UART_TX_GPIO);
TMC2209Stepper driver(&bus,0.11f,0);
struct DriverReport {
    uint32_t ioin,status;
    uint8_t gstat;
    const char *stage;
    uint32_t start;
    bool valid;
} report{};
Reference ref;
TurnBridge bridge;
Policy initial_policy(){
    Policy p;p.interval_ms=3600000U;p.allow_left=true;p.allow_backoff=true;
    return p;
}
Policy policy=initial_policy();
const char *lastStop="NONE";
ReefServiceConfig config=reef_service_defaults();
bool trusted=false,fault=false,uart_ok=false,calibrating=false;
int32_t position=0,target=0;
uint16_t sg=0;
const char *state="NOT_REFERENCED";
uint32_t intervalUs=6666,lastPulse=0,lastHealth=0,lastKick=0;
volatile bool running=false,holding=false,high=false,expired=false,fast=false,seek=false;
volatile uint32_t sent=0,cap=0,halfTicks=0,holdStart=0,holdCycles=0,shift=0,early=0;
volatile uint32_t lastEdge=0,edgeBudget=0,sampled=0,heartbeat=0;
static inline __attribute__((always_inline)) void armHold(uint32_t ticks,uint32_t divider){
    shift=divider;
    holdCycles=ticks<<divider;
    holdStart=esp_get_cycle_count();
    holding=true;
    timer1_write(ticks);
}
volatile unsigned tripCode=0;
// Snapshot in ISR only. Print after the move, never from the timer.
volatile bool inSgRead=false, tripInRead=false;
volatile uint32_t readStartPulse=0, tripReadPulses=0, tripGap=0;
uint32_t maxReadUs=0, maxIdleUs=0, lastReadEnd=0;
bool haveRead=false;
static inline __attribute__((always_inline)) void trip(unsigned reason){
    GPOS=ENN;GPOC=STEP;
    tripInRead=inSgRead;
    tripGap=sent-sampled;
    tripReadPulses=inSgRead ? sent-readStartPulse : 0;
    tripCode=reason;expired=true;running=false;holding=false;
}
// Timer1 is the only STEP source during reference moves. No heap, UART or flash calls.
void IRAM_ATTR pulse_isr(){
    const uint32_t now=esp_get_cycle_count();
    if(holding){
        const uint32_t elapsed=now-holdStart;
        if(elapsed<holdCycles && holdCycles-elapsed>80000U){
            ++early;
            timer1_write((holdCycles-elapsed)>>shift);
        }else trip(1);
        return;
    }
    if(!running)return;
    if(uint32_t(now-heartbeat)>120000000U){trip(2);return;}
    if(uint32_t(now-lastEdge)>edgeBudget){trip(3);return;}
    if(fast && sent-sampled>40U){trip(4);return;}
    lastEdge=now;
    if(high){
        GPOC=STEP;high=false;
        if(sent==cap){
            running=false;
            if(seek)trip(5);
            else armHold(500000,4); // 100 ms to acknowledge a fixed move
            return;
        }
    }else{
        if(sent>=cap){trip(6);return;}
        if(fast){
            const unsigned k=sent>>4;
            halfTicks=k==0?6250:k==1?4166:k==2?3125:k==3?2500:2083;
        }
        GPOS=STEP;high=true;++sent;
    }
    timer1_write(halfTicks);
}
void halt(){
    const uint32_t ps=xt_rsil(15);
    timer1_disable();running=false;holding=false;high=false;
    GPOS=ENN;GPOC=STEP;
    xt_wsr_ps(ps);
}
bool holdTimer(bool contact){
    const uint32_t ps=xt_rsil(15);
    const bool ok=!expired && (contact ? running && sent<cap : holding && !running);
    if(ok){
        timer1_disable();running=false;high=false;GPOC=STEP;
        timer1_enable(TIM_DIV256,TIM_EDGE,TIM_SINGLE);
        armHold(937500,8);
    }
    xt_wsr_ps(ps);
    if(ok)lastKick=millis();
    return ok;
}
bool healthy() {
    report.stage = "DRV_STATUS";
    report.status = driver.DRV_STATUS();
    if (driver.CRCerror || !report.status || (report.status & 0x3fU)) return false;
    report.stage = "GSTAT";
    report.gstat = driver.GSTAT();
    if (driver.CRCerror || (report.gstat & 7U)) return false;
    report.stage = "OK";
    return true;
}

bool configure(uint8_t threshold, uint16_t current_ma) {
    halt();
    report = {0, 0, 0, "current", 0, false};
    if (current_ma < REEF_CURRENT_MIN || current_ma > REEF_CURRENT_MAX) return false;
    report.stage = "IOIN";
    report.ioin = driver.IOIN();
    if (driver.CRCerror || (report.ioin >> 24) != 0x21U) return false;
    report.stage = "ENN/STEP";
    if (!(report.ioin & 1U) || (report.ioin & 0x80U)) return false;
    // A power-on reset flag may be present before initialization.
    // Never clear a driver fault. Establish an explicitly clear reset
    // baseline *before* writing the motion configuration, then reject
    // any reset occurring during configuration or motion.
    report.stage = "GSTAT-before";
    report.gstat = driver.GSTAT();
    if (driver.CRCerror || (report.gstat & 6U)) return false;
    if (report.gstat & 1U) {
        report.stage = "GSTAT-clear-IFCNT";
        const uint8_t clear_before = driver.IFCNT();
        if (driver.CRCerror) return false;
        // TMCStepper 0.7.3 GSTAT(uint8_t) writes 0b111 regardless of
        // argument. We only call it after checking that fault bits are 0.
        driver.GSTAT(1);
        const uint8_t clear_after = driver.IFCNT();
        if (driver.CRCerror || (uint8_t)(clear_after-clear_before) != 1U) return false;
        report.stage = "GSTAT-clear-verify";
        report.gstat = driver.GSTAT();
        if (driver.CRCerror || (report.gstat & 7U)) return false;
    }
    report.stage = "IFCNT-before";
    const uint8_t before = driver.IFCNT();
    if (driver.CRCerror) return false;
    const uint16_t written = driver.bytesWritten;
    driver.begin();
    driver.pdn_disable(true);
    driver.I_scale_analog(false);
    driver.mstep_reg_select(true);
    driver.toff(4);
    driver.rms_current(current_ma);
    driver.microsteps(REEF_MICROSTEPS);
    driver.en_spreadCycle(false);
    driver.pwm_autoscale(true);
    driver.TPWMTHRS(0);
    driver.TCOOLTHRS(0xFFFFFU);
    driver.semin(0);
    driver.SGTHRS(threshold);
    driver.VACTUAL(0);  // STEP/DIR only, never automatic motion
    const uint16_t bytes = (uint16_t)(driver.bytesWritten - written);
    report.stage = "IFCNT-after";
    const uint8_t after = driver.IFCNT();
    if (driver.CRCerror || bytes != 17U * 8U || (uint8_t)(after - before) != 17U)
        return false;
    report.stage = "microsteps";
    if (driver.microsteps() != REEF_MICROSTEPS || driver.CRCerror) return false;
    return healthy();
}

unsigned recoveredSG=0;
const char *retryPhase="NONE";
void printDiagnostics(){
    Serial.print(" trip=");Serial.print(unsigned(tripCode));
    Serial.print(" sg_retry=");Serial.print(recoveredSG);
    Serial.print(" retry_phase=");Serial.print(retryPhase);
    Serial.print(" gap_steps=");Serial.print(unsigned(tripGap));
    Serial.print(" in_read=");Serial.print(unsigned(tripInRead));
    Serial.print(" read_steps=");Serial.print(unsigned(tripReadPulses));
    Serial.print(" max_read_us=");Serial.print(unsigned(maxReadUs));
    Serial.print(" max_idle_us=");Serial.println(unsigned(maxIdleUs));
}
bool clean(){return !driver.CRCerror && !reefStats.bad && reefStats.timeouts==recoveredSG;}
bool checkPins(bool positive,bool enabled){
    uint32_t pins=driver.IOIN();
    return clean() && pins>>24==0x21U && bool(pins&1U)!=enabled &&
           !(pins&0x80U) && bool(pins&0x200U)==positive;
}
void powerOff(){
    halt();trusted=false;target=position;
}
void fail(const char *why){
    powerOff();fault=true;lastStop=why;
    Serial.print("SG96 STOP cause=");Serial.print(why);
    Serial.print(" phase=");Serial.print(state);Serial.print(" ms=");Serial.print(millis());
    Serial.print(" drv=");Serial.print(report.status);Serial.print(" gstat=");Serial.print(unsigned(report.gstat));
    Serial.print(" crc=");Serial.print(unsigned(driver.CRCerror));Serial.print(" bad=");Serial.print(reefStats.bad);
    Serial.print(" timeout=");Serial.print(reefStats.timeouts);Serial.print(" sent=");Serial.print(unsigned(sent));printDiagnostics();
    state=why;
}
const char *phaseName(Phase p){
    switch(p){
    case Phase::ClearLeft:return "CLEAR_LEFT";
    case Phase::VerifyLeft:return "VERIFY_LEFT";
    case Phase::First:return "HOME_LEFT";
    case Phase::ReleaseRight:return "RELEASE_RIGHT";
    case Phase::Across:return "SEEK_RIGHT";
    case Phase::ReleaseLeft:return "RELEASE_LEFT";
    case Phase::Back:return "SEEK_LEFT";
    case Phase::Center:return "CENTER";
    case Phase::Approach:return "SLOW_APPROACH";
    case Phase::Touch:return "SG_TOUCH";
    case Phase::Return:return "SLOW_RETURN";
    default:return "IDLE";
    }
}
const char *failureName(){
    if(expired)return "WATCHDOG_OR_MISSED_SG";
    switch(ref.error()){
    case Error::Timeout:return "TIMEOUT";
    case Error::Early:return "EARLY_CONTACT";
    case Error::Geometry:return "GEOMETRY";
    case Error::Count:return "STEP_COUNT";
    case Error::Miss:return "NO_CONTACT";
    case Error::Stale:return "STALE";
    default:return "DRIVER_OR_UART";
    }
}
struct Hardware {
    Command leg{};
    bool start(const Command &c){
        leg=c;
        state=phaseName(c.phase);
        Serial.print("SG96 BEGIN ");Serial.print(state);Serial.print(" cap=");Serial.println(c.pulses);
        const bool first=c.phase==Phase::First,positive=c.pulses>0;
        const uint32_t count=uint32_t(positive?c.pulses:-c.pulses);
        const bool rapid=c.period_us==833;
        if(!count || count>3120 || running || expired || holding==first ||
           (!rapid && (c.period_us<11250 || c.period_us>1125000 || c.earliest)))return false;
        digitalWrite(REEF_STEPPER_DIR_GPIO,positive?HIGH:LOW);
        if(!healthy() || !checkPins(positive,!first) || driver.irun()!=7 || !clean())return false;
        if(first){
            // Arm cutoff before energising the first time.
            const uint32_t ps=xt_rsil(15);
            timer1_disable();timer1_enable(TIM_DIV256,TIM_EDGE,TIM_SINGLE);
            armHold(937500,8);GPOC=ENN;
            xt_wsr_ps(ps);
        }
        delay(first?150:5);
        if(!checkPins(positive,true))return false;
        const uint32_t ps=xt_rsil(15);
        if(!holding || expired){xt_wsr_ps(ps);return false;}
        timer1_disable();holding=false;high=false;sent=0;sampled=0;
        haveRead=false;
        cap=count;fast=rapid;seek=c.earliest!=0;
        halfTicks=rapid?6250:(c.period_us*5U+1U)/2U;
        edgeBudget=halfTicks*16U+4000000U;
        heartbeat=lastEdge=esp_get_cycle_count();
        running=true;
        timer1_enable(TIM_DIV16,TIM_EDGE,TIM_SINGLE);
        timer1_write(50);
        xt_wsr_ps(ps);
        return true;
    }
    bool poll(Completion &e){
        heartbeat=esp_get_cycle_count();
        bool hit=false;
        e={leg.token,sent,Outcome::DriverError,false,false,false};
        if(expired)return true;
        if(running && !fast && uint32_t(millis()-lastHealth)>=1000){
            lastHealth=millis();
            if(!healthy() || !clean())return true;
        }
        if(running && fast && sent>=16){
            const uint32_t first=sent;
            const unsigned before=reefStats.timeouts;
            const uint32_t startUs=micros();
            if(haveRead && startUs-lastReadEnd>maxIdleUs)maxIdleUs=startUs-lastReadEnd;
            readStartPulse=sent;
            inSgRead=true;
            sg=driver.SG_RESULT();
            inSgRead=false;
            lastReadEnd=micros();
            haveRead=true;
            if(lastReadEnd-startUs>maxReadUs)maxReadUs=lastReadEnd-startUs;
            // The library already retries once. Only credit a verified second
            // reply in this same SG read, once per explicit calibration.
            if(calibrating && !expired && running && !recoveredSG && before==0 &&
               reefStats.timeouts==1 && !reefStats.bad && !driver.CRCerror &&
               sg<=510 && !(sg&1U)){
                recoveredSG=1;
                retryPhase=phaseName(leg.phase);
            }
            if(!clean() || sg>510 || (sg&1U) || expired)return true;
            sampled=sent;
            // After a start on the stop the first 80 steps may have been lost.
            hit=running && first>=80 && sg==0 &&
                (leg.phase!=Phase::ClearLeft || first>=112);
        }
        if(running && !hit)return false;
        if(!holdTimer(hit))return true;
        if(!healthy() || !checkPins(leg.pulses>0,true) || expired || !holding)return true;
        e={leg.token,sent,hit?Outcome::SettledZero:Outcome::Limit,true,hit,true};
        Serial.print("SG115 ");Serial.print(state);Serial.print(" pulses=");Serial.print(unsigned(sent));
        Serial.print(" sg=");Serial.println(unsigned(sg));
        return true;
    }
    bool sync(int32_t pos){
        if(!holding || expired)return false;
        position=target=pos;return true;
    }
    void disable(){powerOff();}
};
Hardware hw;
Executor<Hardware> executor(hw);
void cancel(){
    executor.abort(ref);calibrating=false;state="NOT_REFERENCED";
}
bool initialize(void *){
    digitalWrite(REEF_STEPPER_ENN_GPIO,HIGH);
    pinMode(REEF_STEPPER_ENN_GPIO,OUTPUT);
    digitalWrite(REEF_STEPPER_STEP_GPIO,LOW);
    pinMode(REEF_STEPPER_STEP_GPIO,OUTPUT);
    pinMode(REEF_STEPPER_DIR_GPIO,OUTPUT);
    timer1_isr_init();timer1_attachInterrupt(pulse_isr);
    halt();bus.begin(19200);bus.enableIntTx(true);
    return true;
}
bool arm(void *,float angle){
    return trusted && holding && !expired && !fault && !ref.busy() &&
        isfinite(angle) && fabsf(angle-reef_stepper_estimated_deg())<1.0f;
}
void command(void*,float angle){
    if(!trusted || ref.busy() || fault)return;
    if(!isfinite(angle) || fabsf(angle)>reef_service_axis_max_deg(config) ||
       fabsf(angle)>157.5f){fail("OUT_OF_RANGE");return;}
    target=lroundf(angle*(3200.0f/360.0f));
}
void hold(void*){target=position;}
void release(void*){
    if(expired && !fault)fail("TIMER_EXPIRED");
    const char *why=state;cancel();if(fault)state=why;
    Serial.print("SG96 OFF ms=");Serial.print(millis());Serial.print(" state=");Serial.println(state);
}
ReefMotorCapabilities capabilities(void*){
    return {REEF_MOTOR_STEPPER,reef_service_axis_min_deg(config),
            reef_service_axis_max_deg(config),false,true,true};
}
ReefMotorFeedback feedback(void*){
    const bool valid=trusted && !expired && !fault;
    return {valid,reef_stepper_estimated_deg(),valid,fault || expired,int32_t(sg)};
}
bool reference(void*){return false;} // explicit commissioning only
}
ReefMotor reef_tmc2209_motor(){
    return {initialize,arm,command,hold,release,nullptr,nullptr,capabilities,feedback,reference};
}
bool reef_stepper_apply_parameters(const ReefServiceConfig &cfg){
    if(!reef_service_valid(cfg) || running || holding || ref.busy())return false;
    config=cfg;
    config.auto_home=false;
    return true;
}
bool reef_stepper_probe(){
    if(running || holding || ref.busy() || bridge.active())return false;
    inSgRead=false;tripInRead=false;tripGap=0;tripReadPulses=0;
    maxReadUs=0;maxIdleUs=0;haveRead=false;
    expired=false;tripCode=0;reefStats={};recoveredSG=0;retryPhase="NONE";
    uart_ok=configure(1,250) && clean();
    if(uart_ok){
        uint8_t before=driver.IFCNT();
        driver.IHOLD_IRUN(0x707U);
        uart_ok=uint8_t(driver.IFCNT()-before)==1 && clean() && driver.irun()==7 && clean();
    }
    fault=!uart_ok;
    state=uart_ok?"NOT_REFERENCED":"UART_CONFIG_FAILED";
    return uart_ok;
}
bool reef_stepper_begin_reference(bool from_here){
    if(config.steps_per_rev!=3200 || !reef_stepper_probe())return false;
    early=0;
    calibrating=from_here?ref.calibrate_from_here(millis()):ref.calibrate(millis(),true);
    if(calibrating)state="STARTING";
    return calibrating;
}
void reef_stepper_cancel_reference(){if(ref.busy() || bridge.active())cancel();}
bool reef_stepper_usb_jog(int16_t){return false;}
float reef_stepper_estimated_deg(){return float(position)*360.0f/3200.0f;}
void reef_stepper_set_velocity(float speed){
    if(!isfinite(speed))return;
    float pps=fabsf(speed)*3200.0f/360.0f;
    if(pps<150)pps=150;
    if(pps>1200)pps=1200;
    intervalUs=uint32_t(1000000.0f/pps);
}
ReefStepperReport reef_stepper_report(){
    return {uart_ok,ref.busy()||bridge.active(),trusted&&!expired,fault||expired,
            int32_t(sg),position,target,state};
}
bool reef_reference_fast(){return running && fast;}
unsigned reef_reference_span(){return unsigned(ref.span());}
unsigned reef_reference_early(){return early;}
int reef_reference_residual(){return ref.last_residual();}
unsigned reef_reference_minutes(){return policy.interval_ms/60000U;}
bool reef_reference_interval(unsigned minutes){
    return reef_reference_options(minutes,reef_reference_speed(),reef_reference_side());
}
unsigned reef_reference_speed(){return policy.slow_millideg_s/1000U;}
int reef_reference_side(){return policy.allow_right?1:-1;}
unsigned reef_uart_bad(){return reefStats.bad;}
unsigned reef_uart_timeouts(){return reefStats.timeouts;}
unsigned reef_drv_status(){return report.status;}
unsigned reef_gstat(){return report.gstat;}
const char *reef_last_stop(){return lastStop;}
unsigned reef_reference_remaining(){
    if(!policy.interval_ms || !trusted || ref.busy())return 0;
    const uint32_t elapsed=ref.elapsed(millis());
    return elapsed>=policy.interval_ms?0:(policy.interval_ms-elapsed+999)/1000;
}
bool reef_reference_options(unsigned minutes,unsigned speed,int side){
    if(minutes>1440 || !speed || speed>10 || (side!=-1 && side!=1) ||
       ref.busy() || bridge.active())return false;
    policy.interval_ms=minutes*60000U;
    policy.slow_millideg_s=speed*1000U;
    policy.allow_left=side<0;policy.allow_right=side>0;
    Serial.print("SG96 interval_min=");Serial.print(minutes);Serial.print(" side=");Serial.print(side);
    Serial.print(" max_deg_s=");Serial.println(speed);
    return true;
}

// Called before planner ticks. During calibration and maintenance the
// executor owns STEP exclusively. No profile time is consumed on return.
bool reef_reference_service(ReefController &app){
    const uint32_t now=millis();
    if(bridge.active() && (!ref.busy() || app.mode!=REEF_MODE_AUTO || !app.armed)){
        bridge.abort(app,ref);executor.abort(ref);return true;
    }
    if(!ref.busy() && trusted && !expired && !fault && position==target){
        if(bridge.begin(app,ref,policy,now,position,true)){
            Serial.print("SG96 REFERENCE outside profile, start_steps=");Serial.println(position);
        }
    }
    if(!ref.busy())return false;
    if(bridge.active()){
        bridge.service(app,ref,now);
        if(!bridge.active()){
            executor.abort(ref);fail(expired?"REF_TIMER_EXPIRED":"REF_ABORT");return true;
        }
    }
    if(expired || !executor.service(ref,now)){
        const char *why=failureName();
        const char *failedPhase=state;
        executor.abort(ref);bridge.abort(app,ref);reef_controller_off(&app);
        state=failedPhase;fail(why);Serial.print("SG115 FAIL ");Serial.println(why);return true;
    }
    if(ref.phase()==Phase::Ready){
        trusted=true;state="READY_HOLD";lastHealth=millis();
        if(calibrating){
            calibrating=false;
            if(config.travel_deg==325 && (ref.span()<2889 || ref.span()>3020)){
                reef_controller_off(&app);fail("SPAN_MISMATCH");return true;
            }
            if(!reef_save_span(uint16_t(ref.span())) || !reef_controller_arm_at(&app,0)){
                reef_controller_off(&app);fail("SAVE_OR_ARM_FAILED");return true;
            }
            reef_settings_set_last_commanded_deg(0);
        }else bridge.service(app,ref,millis());
        Serial.print("SG115 READY span=");Serial.print(ref.span());
        Serial.print(" residual=");Serial.print(ref.last_residual());printDiagnostics();
    }
    return true;
}
void reef_stepper_service(uint32_t nowUs,uint32_t now){
    if(!trusted || ref.busy())return;
    if(expired || !holding){fail("HOLD_WATCHDOG");return;}
    if(uint32_t(now-lastKick)>=900 && !holdTimer(false)){fail("HOLD_LOST");return;}
    if(uint32_t(now-lastHealth)>=1000){
        lastHealth=now;
        if(!healthy() || !clean() || !holding){
            const bool badBus=driver.CRCerror || !clean();
            if(badBus)uart_ok=false;
            fail(expired?"HOLD_WATCHDOG":badBus?"UART_HEALTH":
                 report.gstat?"GSTAT_FAULT":"DRV_STATUS_FAULT");return;
        }
    }
    if(target==position || uint32_t(nowUs-lastPulse)<intervalUs)return;
    const int dir=target>position?1:-1;
    digitalWrite(REEF_STEPPER_DIR_GPIO,dir>0?HIGH:LOW);
    delayMicroseconds(3);
    const uint32_t ps=xt_rsil(15);
    if(holding && !expired){
        GPOS=STEP;
        delayMicroseconds(4);
        GPOC=STEP;
        position+=dir;
    }
    xt_wsr_ps(ps);
    lastPulse=micros();
}
#endif
