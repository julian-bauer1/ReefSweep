#pragma once
#include "Arduino.h"
constexpr int WIFI_OFF=0,WIFI_AP_STA=3,WIFI_STA=1,WL_CONNECTED=3,WL_NO_SSID_AVAIL=1,WL_CONNECT_FAILED=4,ENC_TYPE_NONE=7;
class IPAddress { public: String toString() const {return String("192.168.4.1");} };
class ESP8266WiFiClass {
public:
  bool forceSleepBegin(){return true;}
  int getMode() const{return WIFI_OFF;}
  int status() const{return WL_CONNECTED;}
  void mode(int){}
  void hostname(const char*){}
  void begin(const char*,const char*){}
  void disconnect(){}
  bool softAP(const char*){return true;}
  bool softAP(const char*,const char*){return true;}
  bool softAPdisconnect(bool){return true;}
  IPAddress localIP()const{return IPAddress();}
  IPAddress softAPIP()const{return IPAddress();}
  void persistent(bool){}
  void setAutoReconnect(bool){}
  int scanNetworks(bool,bool){return -1;}
  int scanComplete(){return -2;}
  void scanDelete(){}
  String SSID(int) const{return String("Example");}
  String SSID() const{return String("Example");}
  int RSSI(int) const{return -50;}
  int RSSI() const{return -55;}
  int softAPgetStationNum() const{return 1;}
  int encryptionType(int) const{return 4;}
};
extern ESP8266WiFiClass WiFi;
