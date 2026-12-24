#pragma once
// In-process HTTP transport for exercising the production route handlers.
// All parsing, validation, profile selection and JSON formatting remain real.
#include "Arduino.h"
#include "ESP8266WiFi.h"
#include <functional>
#include <map>
#include <string>
#include <utility>
enum HTTPMethod {HTTP_GET,HTTP_POST};
enum HTTPUploadStatus {UPLOAD_FILE_START,UPLOAD_FILE_WRITE,UPLOAD_FILE_END,UPLOAD_FILE_ABORTED};
struct HTTPUpload {HTTPUploadStatus status=UPLOAD_FILE_START;String filename;String name;unsigned currentSize=0;uint8_t buf[2048]={};};
class ESP8266WebServer {
    std::map<std::pair<std::string,HTTPMethod>,std::function<void()> > routes_;
    std::function<void()> missing_;
    std::map<std::string,std::string> arguments_;
    HTTPMethod method_=HTTP_GET;
public:
    int response_code=0;
    std::string response_body;
    std::string response_type;
    explicit ESP8266WebServer(int){}
    bool authenticate(const char*,const char*){return true;}
    void requestAuthentication(){}
    template<class Callback> void on(const char *path,HTTPMethod method,Callback callback){routes_[{path,method}]=callback;}
    template<class Callback,class Upload> void on(const char *path,HTTPMethod method,Callback callback,Upload){on(path,method,callback);}
    template<class Callback> void onNotFound(Callback callback){missing_=callback;}
    class StubClient {public: IPAddress localIP()const{return IPAddress();}};
    StubClient client()const{return StubClient();}
    HTTPUpload &upload(){static HTTPUpload value;return value;}
    bool hasArg(const char *name)const{return arguments_.count(name)!=0;}
    String arg(const char *name)const{auto item=arguments_.find(name);return item==arguments_.end()?String():String(item->second);}
    HTTPMethod method()const{return method_;}
    void send(int code,const char *type,const char *body){response_code=code;response_type=type;response_body=body;}
    void send(int code,const char *type,const String &body){send(code,type,body.c_str());}
    void send_P(int code,const char *type,const char *body){send(code,type,body);}
    void sendHeader(const char*,const char*,bool=false){}
    void begin(){}
    void handleClient(){}
    void request(const char *path,HTTPMethod method,const std::map<std::string,std::string> &args={}){
        arguments_=args;method_=method;response_code=0;response_body.clear();
        auto route=routes_.find({path,method});
        if(route!=routes_.end())route->second();else if(missing_)missing_();
    }
};
