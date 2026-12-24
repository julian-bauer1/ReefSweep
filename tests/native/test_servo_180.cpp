/* Execute the actual D1-mini PWM adapter with Arduino/Servo test stubs. */
#define REEFSWEEP_BOARD_D1_MINI 1
#include "../../src/platform/servo_arduino.cpp"
#include <cstdio>
#include <cstdlib>

static void check(bool yes, const char *msg) {
    if (!yes) { std::fprintf(stderr,"FAIL servo angle: %s\n",msg);std::exit(1); }
}
int main() {
    ReefMotor servo=reef_servo_motor();
    check(servo.initialize(servo.context),"initialized");
    check(servo.arm(servo.context,-90.0f),"accept -90 degrees");
    check(reef_servo_last_pulse_us()==1000,"-90 -> 1000us");
    servo.command_position_deg(servo.context,0.0f);
    check(reef_servo_last_pulse_us()==1500,"0 -> 1500us");
    servo.command_position_deg(servo.context,90.0f);
    check(reef_servo_last_pulse_us()==2000,"+90 -> 2000us");
    servo.command_position_deg(servo.context,90.5f);
    check(reef_servo_last_pulse_us()==2000,"reject beyond +90");
    servo.command_position_deg(servo.context,-90.5f);
    check(reef_servo_last_pulse_us()==2000,"reject beyond -90");
    servo.release(servo.context);
    check(servo.set_zero_offset_deg(servo.context,8.0f),"trim is configurable");
    check(!servo.arm(servo.context,90.0f),"trimmed +90 rejected: pulse beyond envelope");
    check(servo.arm(servo.context,82.0f),"trimmed 82 accepted");
    check(reef_servo_last_pulse_us()==2000,"trimmed 82 -> 2000us");
    std::puts("PASS: servo nominal full 180 degrees, PWM boundaries and trim guard");
}
