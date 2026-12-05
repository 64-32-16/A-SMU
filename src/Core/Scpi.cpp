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
    const bool sweeping=_system.IsSweepRunning();
    const bool activeVoltage=sweeping?_system.GetSweepSettings().voltageMode:
        _system.GetSourceMode()==SourceMode::Voltage;
    if(Equal(start,"SOUR:FUNC?") || Equal(start,"SOURCE:FUNCTION?")) {
        Reply(reply,capacity,activeVoltage?"VOLT":"CURR");return true;
    }
    const bool measureVoltage=Equal(start,"MEAS:VOLT?") || Equal(start,"MEASURE:VOLTAGE?");
    const bool measureCurrent=Equal(start,"MEAS:CURR?") || Equal(start,"MEASURE:CURRENT?");
    if(measureVoltage || measureCurrent || Equal(start,"READ?")) {
        // Core 0 owns this record: voltage, current and status share one snapshot.
        const auto sample=_system.GetMeasurement();
        const bool invalid=!sample.HasValidPair();
        char voltage[24],current[24];
        if(sample.HasValidVoltage()) snprintf(voltage,sizeof(voltage),"%.9g",double(sample.Voltage));
        else strcpy(voltage,"NAN");
        if(sample.HasValidCurrent()) snprintf(current,sizeof(current),"%.9g",double(sample.Current));
        else strcpy(current,"NAN");
        if(measureVoltage || measureCurrent) Reply(reply,capacity,measureVoltage?voltage:current);
        else {
            const unsigned status=((sample.Flags&Hardware::OutputOn)?1u:0u) |
                ((sample.Flags&Hardware::VoltageOverrange)?2u:0u) |
                ((sample.Flags&Hardware::CurrentOverrange)?4u:0u) | (invalid?8u:0u) |
                (!sample.HasValidVoltage()?16u:0u) | (!sample.HasValidCurrent()?32u:0u) |
                ((sample.Flags&Hardware::OutputSettling)?64u:0u);
            snprintf(reply,capacity,"%s,%s,%u\n",voltage,current,status);
        }
        return true;
    }
    if(Equal(start,"OUTP?") || Equal(start,"OUTPUT?")) {
        Reply(reply,capacity,_system.GetOutputOn()?"1":"0");return true;
    }
    // Separate data and query suffix once; all setting paths share validation.
    char* value=start;while(*value && !isspace(static_cast<unsigned char>(*value))) ++value;
    if(*value) {*value++=0;while(isspace(static_cast<unsigned char>(*value))) ++value;}
    const size_t headerLength=strlen(start);
    const bool query=headerLength && start[headerLength-1]=='?';
    if(query) start[headerLength-1]=0;
    if(query && *value) {Error(EventCode::DataOutOfRange);return false;}
    if(Equal(start,"OUTP") || Equal(start,"OUTPUT")) {
        if(Equal(value,"OFF") || Equal(value,"0")) _system.SetOutputOn(false);
        else if(Equal(value,"ON") || Equal(value,"1")) {
            if(sweeping || !_system.HasHardwareBackend() || !_system.CanEnableOutput()) Error(EventCode::SettingsConflict);
            else _system.SetOutputOn(true);
        } else Error(EventCode::DataOutOfRange);
        return false;
    }
    if(Equal(start,"OUTP:OFF:MODE") || Equal(start,"OUTPUT:OFF:MODE")) {
        if(query) {Reply(reply,capacity,_system.GetOutputOffStateText());return true;}
        if(sweeping) Error(EventCode::SettingsConflict);
        else if(Equal(value,"ZERO")) _system.SetOutputOffState(OutputOffState::Zero);
        else if(Equal(value,"Z_HIGH")) _system.SetOutputOffState(OutputOffState::ZHigh);
        else if(Equal(value,"RELAY_OFF")) _system.SetOutputOffState(OutputOffState::RelayOff);
        else Error(EventCode::DataOutOfRange);
        return false;
    }
    if(Equal(start,"SIM:EXT:CURR")) {
        if(query) {snprintf(reply,capacity,"%.9g\n",_system.GetSimulationSettings().externalCurrent);return true;}
        char* tail=nullptr;const double amps=strtod(value,&tail);
        while(tail && isspace(static_cast<unsigned char>(*tail))) ++tail;
        if(sweeping) Error(EventCode::SettingsConflict);
        else if(tail==value || !tail || *tail || !_system.SetSimulationExternalCurrent(amps)) Error(EventCode::DataOutOfRange);
        return false;
    }
    if(Equal(start,"SOUR:FUNC") || Equal(start,"SOURCE:FUNCTION")) {
        if(sweeping) Error(EventCode::SettingsConflict);
        else if(Equal(value,"VOLT") || Equal(value,"VOLTAGE")) _system.SetSourceMode(SourceMode::Voltage);
        else if(Equal(value,"CURR") || Equal(value,"CURRENT")) _system.SetSourceMode(SourceMode::Current);
        else Error(EventCode::DataOutOfRange);
        return false;
    }
    const bool voltage=Equal(start,"SOUR:VOLT") || Equal(start,"SOURCE:VOLTAGE");
    const bool current=Equal(start,"SOUR:CURR") || Equal(start,"SOURCE:CURRENT");
    const bool ilim=Equal(start,"SOUR:VOLT:ILIM") || Equal(start,"SOURCE:VOLTAGE:ILIM");
    const bool vlim=Equal(start,"SOUR:CURR:VLIM") || Equal(start,"SOURCE:CURRENT:VLIM");
    const bool vrange=Equal(start,"SOUR:VOLT:RANG") || Equal(start,"SOURCE:VOLTAGE:RANGE");
    const bool irange=Equal(start,"SOUR:CURR:RANG") || Equal(start,"SOURCE:CURRENT:RANGE");
    if(!(voltage || current || ilim || vlim || vrange || irange)) {
        Error(EventCode::UndefinedHeader);return false;
    }
    if((!vrange && !irange && activeVoltage!=(voltage || ilim)) || (!query && sweeping)) {
        Error(EventCode::SettingsConflict);return false;
    }
    if(query) {
        const float result=vrange?_system.GetActiveVoltageRangeMax():
            irange?_system.GetActiveCurrentRangeMax():
            ilim?_system.GetCurrentLimitValue():vlim?_system.GetVoltageLimitValue():
            sweeping?_system.GetSweepProgress().setpoint:
            voltage?_system.GetVoltageSourceValue():_system.GetCurrentSourceValue();
        snprintf(reply,capacity,"%.9g\n",double(result));return true;
    }
    char* tail=nullptr;const double parsed=strtod(value,&tail);
    while(tail && isspace(static_cast<unsigned char>(*tail))) ++tail;
    if(tail==value || !tail || *tail || !isfinite(parsed)) {
        Error(EventCode::DataOutOfRange);return false;
    }
    if(vrange || irange) {
        // Compare in the system's float representation, never round to another range.
        const unsigned count=vrange?SystemClass::VoltageRangeCount:SystemClass::CurrentRangeCount;
        for(unsigned i=0;i<count;++i) {
            if(vrange) {
                const auto range=SystemClass::GetVoltageRangeAt(i);
                if(parsed>0 && float(parsed)==_system.GetVoltageRangeMax(range) && _system.IsVoltageRangeAvailable(range)) {
                    _system.SetVoltageRangeMode(RangeMode::Manual);_system.SetVoltageRange(range);return false;
                }
            } else {
                const auto range=SystemClass::GetCurrentRangeAt(i);
                if(parsed>0 && float(parsed)==_system.GetCurrentRangeMax(range) && _system.IsCurrentRangeAvailable(range)) {
                    _system.SetCurrentRangeMode(RangeMode::Manual);_system.SetCurrentRange(range);return false;
                }
            }
        }
        Error(EventCode::DataOutOfRange);return false;
    }
    const float minimum=ilim?_system.GetCurrentLimitMin():vlim?_system.GetVoltageLimitMin():
        voltage?_system.GetVoltageSourceMin():_system.GetCurrentSourceMin();
    const float maximum=ilim?_system.GetCurrentLimitMax():vlim?_system.GetVoltageLimitMax():
        voltage?_system.GetVoltageSourceMax():_system.GetCurrentSourceMax();
    if(parsed<minimum || parsed>maximum) {Error(EventCode::DataOutOfRange);return false;}
    if(ilim) _system.SetCurrentLimitValue(float(parsed));
    else if(vlim) _system.SetVoltageLimitValue(float(parsed));
    else if(voltage) _system.SetVoltageSourceValue(float(parsed));
    else _system.SetCurrentSourceValue(float(parsed));
    return false;
}
