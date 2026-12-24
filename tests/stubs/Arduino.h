#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>
#define INPUT 0
#define OUTPUT 1
#define HIGH 1
#define LOW 0
#define LED_BUILTIN 2
#define HEX 16
#define PROGMEM
using std::size_t;
class String {
    std::string value_;
public:
    String() {}
    String(const char *s):value_(s?s:""){}
    String(const std::string &s):value_(s){}
    String(unsigned long n, int=10):value_(std::to_string(n)){}
    String(unsigned int n, int=10):value_(std::to_string(n)){}
    String(int n, int=10):value_(std::to_string(n)){}
    size_t length() const{return value_.size();}
    char operator[](size_t n) const {return value_[n];}
    const char *c_str() const{return value_.c_str();}
    String substring(unsigned begin,unsigned end) const{return String(value_.substr(begin,end-begin));}
    bool startsWith(const char* p) const {return value_.rfind(p?p:"",0)==0;}
    bool endsWith(const char* p) const {
        std::string v=p?p:"";return value_.size()>=v.size() && value_.compare(value_.size()-v.size(),v.size(),v)==0;
    }
    friend String operator+(const String &a,const String &b) {return String(a.value_+b.value_);}
    bool operator==(const char* other) const {return value_ == (other?other:"");}
    operator std::string() const{return value_;}
};
inline unsigned long millis() {return 123;}
inline unsigned long micros() {return 4;}
inline void delay(unsigned long) {}
inline void delayMicroseconds(unsigned int) {}
inline void pinMode(int,int) {}
inline void digitalWrite(int,int) {}
inline void randomSeed(unsigned long){}
inline long random(long,long){return 1;}
class HardwareSerial {
public:
  void begin(unsigned long) {}
  int available() {return 0;}
  int read() {return -1;}
  void println() {}
  void println(const char*) {}
  void println(const String&) {}
  void println(int) {}
  void println(unsigned int) {}
  void println(unsigned long) {}
  template<class T> void println(const T&) {}
  void print(const char*) {}
  void print(const String&) {}
  void print(int) {}
  void print(unsigned int) {}
  void print(unsigned long) {}
  void print(float,int=2) {}
  void println(float,int=2) {}
};
extern HardwareSerial Serial;
class ESPClass {
public:
  unsigned long getFreeHeap() {return 1024;}
  String getResetReason() {return String("Power on");}
  uint32_t getFreeSketchSpace() {return 0x200000;}
  uint32_t getChipId() {return 0x123456;}
  unsigned long getCycleCount() {return 31;}
  void restart(){}
};
extern ESPClass ESP;

inline void configTime(const char*,const char*,const char*,const char*) {}
