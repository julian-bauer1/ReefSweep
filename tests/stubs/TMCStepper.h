#pragma once
#include <stdint.h>
#include "SoftwareSerial.h"
class TMC2209Stepper {
public:
  TMC2209Stepper(SoftwareSerial*,float,uint8_t) {}
  void begin() {}
  uint8_t test_connection(){return 0;}
  void pdn_disable(bool){}
  void I_scale_analog(bool){}
  void mstep_reg_select(bool){}
  void toff(uint8_t){}
  void rms_current(uint16_t){}
  void microsteps(uint8_t){}
  void en_spreadCycle(bool){}
  void pwm_autoscale(bool){}
  void TCOOLTHRS(uint32_t){}
  void SGTHRS(uint8_t){}
  void VACTUAL(uint32_t){}
  uint32_t TSTEP(){return 1000U;}
  uint16_t SG_RESULT(){return 500;}
  uint8_t IFCNT(){return 0;}
  uint32_t IOIN(){return 0x21000040UL;}
  uint8_t GSTAT(){return 0;}
  uint32_t DRV_STATUS(){return 0;}
};
