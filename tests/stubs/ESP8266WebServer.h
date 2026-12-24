#pragma once
#include "Arduino.h"
#include "ESP8266WiFi.h"
enum HTTPMethod {HTTP_GET,HTTP_POST};
enum HTTPUploadStatus {UPLOAD_FILE_START,UPLOAD_FILE_WRITE,UPLOAD_FILE_END,UPLOAD_FILE_ABORTED};
struct HTTPUpload {HTTPUploadStatus status=UPLOAD_FILE_START;String filename;String name;unsigned currentSize=0;uint8_t buf[2048]={};};
class ESP8266WebServer {
public:
    explicit ESP8266WebServer(int){}
    bool authenticate(const char*,const char*) {return true;}
    void requestAuthentication(){}
    template<class Callback> void on(const char*,HTTPMethod,Callback) {}
    template<class Callback, class Callback2> void on(const char*,HTTPMethod,Callback,Callback2) {}
    class StubClient { public: IPAddress localIP() const {return IPAddress();} };
    StubClient client() const{return StubClient();}
    HTTPUpload& upload(){static HTTPUpload u;return u;}
    template<class Callback> void onNotFound(Callback){}
    bool hasArg(const char*)const{return true;}
    String arg(const char*)const{return String("1");}
    HTTPMethod method()const{return HTTP_GET;}
    void send(int,const char*,const char*){}
    void send(int,const char*,const String&){}
    void send_P(int,const char*,const char*){}
    void sendHeader(const char*,const char*,bool=false){}
    void begin(){}
    void handleClient(){}
};
