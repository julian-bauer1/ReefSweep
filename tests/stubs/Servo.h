#pragma once
#include <stdint.h>
class Servo {
public:
  bool attached() {return true;}
  void detach() {}
  uint8_t attach(int,uint16_t,uint16_t,int) {return 1;}
  void writeMicroseconds(int) {}
};
