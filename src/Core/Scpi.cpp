#include "Scpi.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
bool Equal(const char* a,const char* b) {
    while(*a && *b) {
        if(toupper(static_cast<unsigned char>(*a++))!=toupper(static_cast<unsigned char>(*b++))) return false;
    }
    return *a==*b;
}
void Reply(char* out,size_t size,const char* text) {
    if(size) snprintf(out,size,"%s\n",text);
}
}
void Scpi::Error(int code,const char* message) {
    // V1 has one bounded pending error. Preserve the first until SYST:ERR?.
    if(!_error) {_error=code;_errorText=message;}
}
bool Scpi::Execute(const char* line,char* reply,size_t capacity) {
    if(!capacity) return false;
    reply[0]=0;
    if(!line) {Error(-113,"Undefined header");return false;}
    size_t length=0;
    while(length<LineCapacity && line[length]) ++length;
    if(length>=LineCapacity) {Error(-222,"Data out of range");return false;}
    char input[LineCapacity];memcpy(input,line,length+1);
    char* start=input;while(isspace(static_cast<unsigned char>(*start))) ++start;
    char* end=start+strlen(start);
    while(end>start && isspace(static_cast<unsigned char>(end[-1]))) *--end=0;
    if(Equal(start,"*IDN?")) {Reply(reply,capacity,"A-SMU,A-SMU,0,0.1");return true;}
    if(Equal(start,"SYST:ERR?") || Equal(start,"SYSTEM:ERROR?")) {
        snprintf(reply,capacity,"%d,\"%s\"\n",_error,_errorText);
        _error=0;_errorText="No error";return true;
    }
    const bool voltageQuery=Equal(start,"SOUR:VOLT?") || Equal(start,"SOURCE:VOLTAGE?");
    if(voltageQuery) {
        if(_system.GetSourceMode()!=SourceMode::Voltage) {Error(-221,"Settings conflict");return false;}
        snprintf(reply,capacity,"%.9g\n",static_cast<double>(_system.GetVoltageSourceValue()));return true;
    }
    if(Equal(start,"OUTP?") || Equal(start,"OUTPUT?")) {
        Reply(reply,capacity,_system.GetOutputOn()?"1":"0");return true;
    }
    char* value=nullptr;
    // Case-insensitive command header, with a mandatory space before data.
    char* space=start;while(*space && !isspace(static_cast<unsigned char>(*space))) ++space;
    if(*space) {
        *space++=0;
        if(Equal(start,"SOUR:VOLT") || Equal(start,"SOURCE:VOLTAGE")) value=space;
    }
    if(value) {
        if(_system.GetSourceMode()!=SourceMode::Voltage) {Error(-221,"Settings conflict");return false;}
        if(_system.IsSweepRunning()) {Error(-221,"Settings conflict");return false;}
        while(isspace(static_cast<unsigned char>(*value))) ++value;
        char* tail=nullptr;const double parsed=strtod(value,&tail);
        while(tail && isspace(static_cast<unsigned char>(*tail))) ++tail;
        if(tail==value || !tail || *tail || !isfinite(parsed) ||
           parsed<_system.GetVoltageSourceMin() || parsed>_system.GetVoltageSourceMax()) {
            Error(-222,"Data out of range");return false;
        }
        _system.SetVoltageSourceValue(static_cast<float>(parsed));return false;
    }
    Error(-113,"Undefined header");return false;
}
