#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
class EEPROMClass {
    size_t size_ = 0;
    uint8_t bytes_[4096] = {};
    uint8_t flash_[4096] = {};
    bool commit_ok_ = true;
    unsigned commits_ = 0;
public:
    void begin(size_t n){size_ = n;memcpy(bytes_,flash_,sizeof(bytes_));}
    size_t length() const {return size_;}
    template<class T> T &get(int offset,T &out){
        if(offset>=0 && (size_t)offset+sizeof(T)<=sizeof(bytes_))
            memcpy(&out,bytes_+offset,sizeof(T));
        return out;
    }
    template<class T> const T &put(int offset,const T &obj){
        if(offset>=0 && (size_t)offset+sizeof(T)<=sizeof(bytes_))
            memcpy(bytes_+offset,&obj,sizeof(T));
        return obj;
    }
    bool commit(){++commits_;if(!commit_ok_)return false;memcpy(flash_,bytes_,sizeof(flash_));return true;}
    void setCommitResult(bool ok){commit_ok_=ok;}
    unsigned commitCount() const{return commits_;}
    void seed(const void *src,size_t length){
        memset(bytes_,0,sizeof(bytes_));memset(flash_,0,sizeof(flash_));
        if(src && length<=sizeof(bytes_)){memcpy(bytes_,src,length);memcpy(flash_,src,length);}
    }
};
extern EEPROMClass EEPROM;
