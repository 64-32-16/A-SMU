#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct NetworkSettings {
    bool dhcp=true;
    uint8_t ip[4]={};
    uint8_t mask[4]={255,255,255,0};
    uint8_t gateway[4]={};
    static uint32_t Number(const uint8_t* a) {
        return uint32_t(a[0])<<24|uint32_t(a[1])<<16|uint32_t(a[2])<<8|a[3];
    }
    static bool Parse(const char* text,uint8_t* out) {
        uint8_t value[4];const char* p=text;
        for(unsigned i=0;i<4;++i) {
            unsigned n=0,digits=0;
            while(*p>='0' && *p<='9') {n=n*10+(*p++-'0');if(++digits>3 || n>255) return false;}
            if(!digits) return false;
            value[i]=n;
            if(i<3) {if(*p++!='.') return false;} else if(*p) return false;
        }
        memcpy(out,value,4);return true;
    }
    static void Format(const uint8_t* a,char* text,unsigned capacity) {
        snprintf(text,capacity,"%u.%u.%u.%u",a[0],a[1],a[2],a[3]);
    }
    bool IsValid() const {
        if(dhcp) return true;
        const uint32_t address=Number(ip),m=Number(mask),g=Number(gateway),host=~m;
        if(!m || host<3 || (host&(host+1)) || ip[0]==0 || ip[0]==127 || ip[0]>=224 ||
           !(address&host) || (address&host)==host) return false;
        return !g || ((g&m)==(address&m) && g!=address && (g&host) &&
            (g&host)!=host && gateway[0]!=0 && gateway[0]!=127 && gateway[0]<224);
    }
};
