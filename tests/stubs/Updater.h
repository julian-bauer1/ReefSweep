#pragma once
#include <stddef.h>
#include <stdint.h>
#define U_FLASH 0
#define UPDATE_ERROR_SIGN 12
class UpdateClass {
public:
    bool begin(size_t,int){return true;}
    size_t write(uint8_t*,size_t n){return n;}
    bool end(bool=false){return true;}
    int getError() const {return 0;}
    void installSignature(void*,void*) {}
};
extern UpdateClass Update;
