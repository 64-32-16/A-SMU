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
void Scpi::Error(EventCode code) {
    _system.LogEvent(code);
    // V1 has one bounded pending error. Preserve the first until SYST:ERR?.
    if(_error==EventCode::None) _error=code;
}
bool Scpi::Execute(const char* line,char* reply,size_t capacity) {
    if(!capacity) return false;
    reply[0]=0;
    if(!line) {Error(EventCode::UndefinedHeader);return false;}
    size_t length=0;
    while(length<LineCapacity && line[length]) ++length;
    if(length>=LineCapacity) {Error(EventCode::DataOutOfRange);return false;}
    char input[LineCapacity];memcpy(input,line,length+1);
    char* start=input;while(isspace(static_cast<unsigned char>(*start))) ++start;
    char* end=start+strlen(start);
    while(end>start && isspace(static_cast<unsigned char>(end[-1]))) *--end=0;
    if(Equal(start,"*IDN?")) {Reply(reply,capacity,"A-SMU,A-SMU,0,0.1");return true;}
    if(Equal(start,"SYST:ERR?") || Equal(start,"SYSTEM:ERROR?")) {
        snprintf(reply,capacity,"%d,\"%s\"\n",int(_error),GetEventDefinition(_error).text);
        _error=EventCode::None;return true;
    }
    if(Equal(start,"SOUR:FUNC?") || Equal(start,"SOURCE:FUNCTION?")) {
        Reply(reply,capacity,(_system.IsSweepRunning()?_system.GetSweepSettings().voltageMode:
            _system.GetSourceMode()==SourceMode::Voltage)?"VOLT":"CURR");return true;
    }
    const bool voltageQuery=Equal(start,"SOUR:VOLT?") || Equal(start,"SOURCE:VOLTAGE?");
    const bool currentQuery=Equal(start,"SOUR:CURR?") || Equal(start,"SOURCE:CURRENT?");
    if(voltageQuery || currentQuery) {
        const bool sweeping=_system.IsSweepRunning();
        const bool activeVoltage=sweeping?_system.GetSweepSettings().voltageMode:
            _system.GetSourceMode()==SourceMode::Voltage;
        if(activeVoltage!=voltageQuery) {Error(EventCode::SettingsConflict);return false;}
        const float value=sweeping?_system.GetSweepProgress().setpoint:
            (voltageQuery?_system.GetVoltageSourceValue():_system.GetCurrentSourceValue());
        snprintf(reply,capacity,"%.9g\n",static_cast<double>(value));return true;
    }
    if(Equal(start,"OUTP?") || Equal(start,"OUTPUT?")) {
        Reply(reply,capacity,_system.GetOutputOn()?"1":"0");return true;
    }
    char* value=nullptr;
    bool current=false,function=false;
    // Case-insensitive command header, with a mandatory space before data.
    char* space=start;while(*space && !isspace(static_cast<unsigned char>(*space))) ++space;
    if(*space) {
        *space++=0;
        if(Equal(start,"SOUR:VOLT") || Equal(start,"SOURCE:VOLTAGE")) value=space;
        else if(Equal(start,"SOUR:CURR") || Equal(start,"SOURCE:CURRENT")) {value=space;current=true;}
        else if(Equal(start,"SOUR:FUNC") || Equal(start,"SOURCE:FUNCTION")) {value=space;function=true;}
    }
    if(value) {
        while(isspace(static_cast<unsigned char>(*value))) ++value;
        if(function) {
            if(_system.IsSweepRunning()) {Error(EventCode::SettingsConflict);return false;}
            if(Equal(value,"VOLT") || Equal(value,"VOLTAGE")) _system.SetSourceMode(SourceMode::Voltage);
            else if(Equal(value,"CURR") || Equal(value,"CURRENT")) _system.SetSourceMode(SourceMode::Current);
            else Error(EventCode::DataOutOfRange);
            return false;
        }
        if(_system.GetSourceMode()!=(current?SourceMode::Current:SourceMode::Voltage) || _system.IsSweepRunning()) {
            Error(EventCode::SettingsConflict);return false;
        }
        char* tail=nullptr;const double parsed=strtod(value,&tail);
        while(tail && isspace(static_cast<unsigned char>(*tail))) ++tail;
        if(tail==value || !tail || *tail || !isfinite(parsed) ||
           parsed<(current?_system.GetCurrentSourceMin():_system.GetVoltageSourceMin()) ||
           parsed>(current?_system.GetCurrentSourceMax():_system.GetVoltageSourceMax())) {
            Error(EventCode::DataOutOfRange);return false;
        }
        if(current) _system.SetCurrentSourceValue(static_cast<float>(parsed));
        else _system.SetVoltageSourceValue(static_cast<float>(parsed));
        return false;
    }
    Error(EventCode::UndefinedHeader);return false;
}
