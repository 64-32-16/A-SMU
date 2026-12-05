#include <assert.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include "Core/Scpi.h"
#include "Core/ScpiLine.h"
int main() {
    SystemClass system;Scpi scpi(system);char reply[Scpi::ReplyCapacity];
    assert(!system.IsRemoteConnected() && !strcmp(system.GetControlStatusText(),"LOCAL"));
    system.SetScpiClientConnected(true);
    assert(system.IsRemoteConnected() && !strcmp(system.GetControlStatusText(),"REMOTE"));
    assert(system.GetSourceMode()==SourceMode::Voltage);
    system.SetScpiClientConnected(false);
    assert(!strcmp(system.GetControlStatusText(),"LOCAL"));
    assert(scpi.Execute("*IDN?",reply,sizeof(reply)) && strstr(reply,"A-SMU"));
    assert(scpi.Execute("OUTP?",reply,sizeof(reply)) && !strcmp(reply,"0\n"));
    assert(!scpi.Execute("sour:volt 2.5",reply,sizeof(reply)));
    assert(scpi.Execute("SOURCE:VOLTAGE?",reply,sizeof(reply)) && !strcmp(reply,"2.5\n"));
    assert(!scpi.Execute("SOUR:VOLT 6",reply,sizeof(reply)));
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-222,\"Data out of range\"\n"));
    system.SetSourceMode(SourceMode::Current);
    assert(!scpi.Execute("SOUR:VOLT 1",reply,sizeof(reply)));
    assert(!scpi.Execute("SOUR:VOLT?",reply,sizeof(reply)));
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-221,\"Settings conflict\"\n"));
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"0,\"No error\"\n"));
    system.SetSourceMode(SourceMode::Voltage);
    assert(scpi.Execute("SOUR:VOLT?",reply,sizeof(reply)) && !strcmp(reply,"2.5\n"));
    ScpiLine stream(scpi);const char* commands="SOUR:VOLT -1\r\nSOUR:VOLT?\n";
    unsigned answers=0;
    for(const char* p=commands;*p;++p) if(stream.Feed(*p,reply,sizeof(reply))) {++answers;assert(!strcmp(reply,"-1\n"));}
    assert(answers==1 && system.GetVoltageSourceValue()==-1);
    assert(!scpi.Execute("NOPE",reply,sizeof(reply)));
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-113,\"Undefined header\"\n"));
    assert(scpi.Execute("SOUR:FUNC?",reply,sizeof(reply)) && !strcmp(reply,"VOLT\n"));
    assert(!scpi.Execute("SOUR:CURR?",reply,sizeof(reply)));
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-221,\"Settings conflict\"\n"));
    const float priorCurrent=system.GetCurrentSetpoint();
    assert(!scpi.Execute("SOUR:CURR 0.0005",reply,sizeof(reply)) && system.GetCurrentSetpoint()==priorCurrent);
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-221,\"Settings conflict\"\n"));
    assert(!scpi.Execute("source:function current",reply,sizeof(reply)));
    assert(scpi.Execute("SOUR:FUNC?",reply,sizeof(reply)) && !strcmp(reply,"CURR\n"));
    assert(system.GetVoltageSetpoint()==-1 && system.GetCurrentSetpoint()==-fabsf(priorCurrent));
    system.SetCurrentRange(CurrentRange::Range1mA);
    assert(!scpi.Execute("SOUR:CURR -5E-4",reply,sizeof(reply)));
    assert(scpi.Execute("SOURCE:CURRENT?",reply,sizeof(reply)) && fabs(atof(reply)+0.0005)<1e-9);
    assert(!scpi.Execute("SOUR:CURR 1",reply,sizeof(reply)));
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-222,\"Data out of range\"\n"));
    assert(!scpi.Execute("SOUR:CURR NaN",reply,sizeof(reply)));
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-222,\"Data out of range\"\n"));
    assert(system.GetCurrentSetpoint()==float(-0.0005));
    assert(!scpi.Execute("SOUR:FUNC invalid",reply,sizeof(reply)) && system.GetSourceMode()==SourceMode::Current);
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-222,\"Data out of range\"\n"));
    assert(!scpi.Execute("SOUR:FUNC VOLT",reply,sizeof(reply)));
    assert(system.GetSourceMode()==SourceMode::Voltage && system.GetVoltageSetpoint()==-1);
    assert(system.GetCurrentSetpoint()==float(-0.0005));
    system.SetSimulationEnabled(true);assert(system.StartSweep());
    assert(scpi.Execute("OUTP?",reply,sizeof(reply)) && !strcmp(reply,"1\n"));
    assert(scpi.Execute("SOUR:FUNC?",reply,sizeof(reply)) && !strcmp(reply,"VOLT\n"));
    assert(scpi.Execute("SOUR:VOLT?",reply,sizeof(reply)) && !strcmp(reply,"0\n"));
    assert(!scpi.Execute("SOUR:FUNC CURR",reply,sizeof(reply)) && system.GetSourceMode()==SourceMode::Voltage);
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-221,\"Settings conflict\"\n"));
    system.AbortSweep();
    assert(scpi.Execute("OUTP?",reply,sizeof(reply)) && !strcmp(reply,"0\n"));
    SweepSettings currentSweep=system.GetSweepSettings();currentSweep.voltageMode=false;
    currentSweep.start=0;currentSweep.end=.0005f;
    assert(system.SetSweepSettings(currentSweep) && system.StartSweep());
    assert(scpi.Execute("SOUR:FUNC?",reply,sizeof(reply)) && !strcmp(reply,"CURR\n"));
    assert(scpi.Execute("SOUR:CURR?",reply,sizeof(reply)) && !strcmp(reply,"0\n"));
    assert(!scpi.Execute("SOUR:VOLT?",reply,sizeof(reply)));
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-221,\"Settings conflict\"\n"));
    system.AbortSweep();
    // Extension: shared limits, mode restrictions and range transactions.
    SystemClass ext;Scpi commandsExt(ext);
    const char* lastCommand="";
    auto write=[&](const char* command) {lastCommand=command;assert(!commandsExt.Execute(command,reply,sizeof(reply)));};
    auto query=[&](const char* command) {assert(commandsExt.Execute(command,reply,sizeof(reply)));};
    auto error=[&](const char* prefix) {query("SYST:ERR?");if(strncmp(reply,prefix,strlen(prefix))) fprintf(stderr,"After %s: expected %s, got %s",lastCommand,prefix,reply);assert(!strncmp(reply,prefix,strlen(prefix)));};
    query("READ?");assert(!strcmp(reply,"NAN,NAN,56\n"));
    query("MEAS:VOLT?");assert(!strcmp(reply,"NAN\n"));
    write("OUTP ON");error("-221,");
    write("SOUR:VOLT:ILIM 0.02");error("0,");
    assert(ext.GetCurrentLimitValue()==0.02f);
    query("SOURCE:VOLTAGE:ILIM?");assert(fabs(atof(reply)-.02)<1e-8);
    write("SOUR:VOLT:ILIM -0.01");error("-222,");
    write("SOUR:VOLT:ILIM NAN");error("-222,");
    write("SOUR:VOLT:ILIM 1.1");error("-222,");
    write("SOUR:CURR:VLIM 3");error("-221,");
    write("SOUR:FUNC CURR");
    write("SOUR:VOLT:ILIM?");error("-221,");
    write("SOURCE:CURRENT:VLIM 3");error("0,");
    query("SOUR:CURR:VLIM?");assert(atof(reply)==3);
    write("SOUR:CURR:VLIM -1");error("-222,");
    ext.SetVoltageRangeMode(RangeMode::Auto);
    write("SOURCE:VOLTAGE:RANGE 30");error("0,");
    assert(ext.GetVoltageRangeMode()==RangeMode::Manual);
    query("SOUR:VOLT:RANG?");assert(atof(reply)==30);
    write("SOUR:CURR:RANG 0.1");error("0,");
    query("SOURCE:CURRENT:RANGE?");assert(fabs(atof(reply)-.1)<1e-8);
    write("SOUR:CURR:RANG 0.05");error("-222,");
    write("SOUR:VOLT:RANG INF");error("-222,");
    assert(ext.GetCurrentRange()==CurrentRange::Range100mA);
    write("SOUR:VOLT:RANG 5");
    assert(ext.SetVoltageRangeAvailable(VoltageRange::Range30V,false));
    write("SOUR:VOLT:RANG 30");error("-222,");
    ext.SetVoltageRangeAvailable(VoltageRange::Range30V,true);
    write("SOUR:FUNC VOLT");write("SOUR:VOLT:RANG 30");write("SOUR:VOLT 20");
    write("SOUR:VOLT:RANG 5");assert(ext.GetVoltageSetpoint()==0);
    write("SOUR:CURR:RANG 0.001");assert(ext.GetCurrentLimitValue()==0);
    write("SOUR:VOLT 2");ext.SetSimulationEnabled(true);ext.ExecuteAt(100);
    query("READ?");double u=0,a=0;unsigned status=0;
    assert(sscanf(reply,"%lf,%lf,%u",&u,&a,&status)==3);
    assert(fabs(u-ext.GetMeasurement().Voltage)<1e-6 && fabs(a-ext.GetMeasurement().Current)<1e-8);
    assert(status==unsigned(ext.GetMeasurement().Flags));
    query("MEASURE:VOLTAGE?");assert(fabs(atof(reply)-u)<1e-6);
    query("MEASURE:CURRENT?");assert(fabs(atof(reply)-a)<1e-8);
    write("OUTPUT OFF");ext.Execute();query("OUTP?");assert(!strcmp(reply,"0\n"));
    write("OUTP 1");ext.Execute();query("OUTP?");assert(!strcmp(reply,"1\n"));
    write("OUTP invalid");error("-222,");
    ext.SetCurrentRangeMode(RangeMode::Auto);
    SweepSettings sweep=ext.GetSweepSettings();sweep.voltageMode=false;sweep.start=0;sweep.end=.01f;
    assert(ext.SetSweepSettings(sweep) && ext.StartSweep());
    query("SOUR:CURR:VLIM?");assert(atof(reply)==2);
    query("SOUR:CURR:RANG?");assert(float(atof(reply))==ext.GetActiveCurrentRangeMax());
    write("SOUR:VOLT:ILIM?");error("-221,");
    const char* blocked[]={"SOUR:CURR:VLIM 1","SOUR:VOLT:RANG 30","SOUR:CURR:RANG 0.1","SOUR:CURR 0.001","OUTP ON"};
    for(const char* command:blocked) {write(command);error("-221,");assert(ext.IsSweepRunning());}
    write("OUTP OFF");assert(!ext.IsSweepRunning() && !ext.GetOutputOn());error("0,");
    ext.SetSimulationEnabled(false);query("READ?");assert(!strcmp(reply,"NAN,NAN,56\n"));
    // A manual current range also bounds the current limit.
    SystemClass narrowRange;Scpi narrowScpi(narrowRange);
    assert(!narrowScpi.Execute("SOUR:CURR:RANG 0.001",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SOUR:CURR:RANG?",reply,sizeof(reply)) &&
           fabs(atof(reply)-0.001)<1e-8);
    assert(narrowRange.GetCurrentRangeMode()==RangeMode::Manual);
    assert(!narrowScpi.Execute("SOUR:VOLT:ILIM 0.1",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
           !strcmp(reply,"-222,\"Data out of range\"\n"));
    assert(narrowScpi.Execute("SOUR:VOLT:ILIM?",reply,sizeof(reply)) && atof(reply)==0);
    assert(narrowRange.GetCurrentRange()==CurrentRange::Range1mA);
    assert(!narrowScpi.Execute("SOUR:VOLT:ILIM 0.001",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SOUR:VOLT:ILIM?",reply,sizeof(reply)) &&
           fabs(atof(reply)-0.001)<1e-8);
    assert(narrowScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
           !strcmp(reply,"0,\"No error\"\n"));
    assert(!narrowScpi.Execute("SOUR:VOLT:ILIM 1.01",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
           !strcmp(reply,"-222,\"Data out of range\"\n"));
    assert(narrowRange.GetCurrentLimitValue()==float(0.001));
    const char* invalidLimits[]={"SOUR:VOLT:ILIM -0.001","SOUR:VOLT:ILIM NAN",
                                 "SOUR:VOLT:ILIM INF","SOUR:VOLT:ILIM nonsense"};
    for(const char* command:invalidLimits) {
        assert(!narrowScpi.Execute(command,reply,sizeof(reply)));
        assert(narrowScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
               !strcmp(reply,"-222,\"Data out of range\"\n"));
        assert(narrowRange.GetCurrentLimitValue()==float(0.001));
    }
    assert(!narrowScpi.Execute("SOUR:VOLT:ILIM 0.001001",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
           !strcmp(reply,"-222,\"Data out of range\"\n"));
    assert(!narrowScpi.Execute("SOUR:VOLT:ILIM 0",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SOUR:VOLT:ILIM?",reply,sizeof(reply)) && atof(reply)==0);
    assert(!narrowScpi.Execute("SOUR:VOLT:ILIM 0.001",reply,sizeof(reply)));
    assert(!narrowScpi.Execute("SOUR:CURR:RANG 0.00001",reply,sizeof(reply)));
    assert(narrowRange.GetCurrentRange()==CurrentRange::Range10uA);
    assert(narrowRange.GetCurrentLimitValue()==0);
    assert(!narrowScpi.Execute("SOUR:FUNC CURR",reply,sizeof(reply)));
    assert(!narrowScpi.Execute("SOUR:VOLT:ILIM 0.001",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
           !strcmp(reply,"-221,\"Settings conflict\"\n"));
    assert(narrowScpi.Execute("SOUR:CURR?",reply,sizeof(reply)) && atof(reply)==0);
    assert(!narrowScpi.Execute("SOUR:CURR 0.1",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
           !strcmp(reply,"-222,\"Data out of range\"\n"));
    assert(!narrowScpi.Execute("SOUR:FUNC VOLT",reply,sizeof(reply)));
    assert(!narrowScpi.Execute("SOUR:CURR:RANG 0.1",reply,sizeof(reply)));
    assert(!narrowScpi.Execute("SOUR:VOLT:ILIM 0.1",reply,sizeof(reply)));
    assert(narrowScpi.Execute("SOUR:VOLT:ILIM?",reply,sizeof(reply)) &&
           fabs(atof(reply)-0.1)<1e-8);
    // The voltage limit follows the same manual-range rule in Current mode.
    SystemClass voltageLimit;Scpi voltageScpi(voltageLimit);
    assert(!voltageScpi.Execute("SOUR:FUNC CURR",reply,sizeof(reply)));
    assert(!voltageScpi.Execute("SOUR:VOLT:RANG 5",reply,sizeof(reply)));
    assert(!voltageScpi.Execute("SOUR:CURR:VLIM 10",reply,sizeof(reply)));
    assert(voltageScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
           !strcmp(reply,"-222,\"Data out of range\"\n"));
    assert(voltageScpi.Execute("SOUR:CURR:VLIM?",reply,sizeof(reply)) && atof(reply)==0);
    assert(!voltageScpi.Execute("SOUR:CURR:VLIM 5",reply,sizeof(reply)));
    assert(voltageScpi.Execute("SOUR:CURR:VLIM?",reply,sizeof(reply)) && atof(reply)==5);
    assert(voltageScpi.Execute("SYST:ERR?",reply,sizeof(reply)) &&
           !strcmp(reply,"0,\"No error\"\n"));
    assert(!voltageScpi.Execute("SOUR:VOLT:RANG 30",reply,sizeof(reply)));
    assert(!voltageScpi.Execute("SOUR:CURR:VLIM 10",reply,sizeof(reply)));
    assert(voltageScpi.Execute("SOUR:CURR:VLIM?",reply,sizeof(reply)) && atof(reply)==10);
    assert(!voltageScpi.Execute("SOUR:VOLT:RANG 5",reply,sizeof(reply)));
    assert(voltageScpi.Execute("SOUR:CURR:VLIM?",reply,sizeof(reply)) && atof(reply)==0);
    // Event history wraps independently of the single pending SCPI error.
    EventLog history;
    history.Add(EventCode::Started,0);assert(history.Count()==1);history.Clear();
    for(size_t i=0;i<EventLog::Capacity+3;++i) history.Add(EventCode::LinkOff,uint32_t(i*1000));
    assert(history.Count()==EventLog::Capacity && history.Newest(0)->seconds==EventLog::Capacity+2);
    assert(history.Newest(EventLog::Capacity-1)->seconds==3 && !history.Newest(EventLog::Capacity));
    history.Clear();assert(history.Count()==0 && !history.Newest(0));
    history.Add(EventCode::LinkOff,uint32_t((EventLog::Capacity+4)*1000));
    assert(history.Newest(0)->seconds==EventLog::Capacity+4); // Clear retains clock
    history.Reset();history.ObserveTime(0xfffffff0u);history.Add(EventCode::LinkOff,0x3f0u);
    assert(history.Newest(0)->seconds==uint32_t((uint64_t(0xfffffff0u)+1024)/1000));
    const uint64_t savedNow=FakePicoTime::Now();FakePicoTime::Now()=1000000;
    SystemClass events;Scpi eventScpi(events);ScpiLine eventLine(eventScpi);
    events.SetKeyClick(false);
    assert(!eventScpi.Execute("BOGUS",reply,sizeof(reply)));
    assert(events.GetEventLog().Count()==1 && events.GetEventLog().Newest(0)->seconds==1);
    assert(events.ConsumeErrorBeep(millis())); // independent of KeyClick
    FakePicoTime::Advance(100);
    assert(!eventScpi.Execute("SOUR:FUNC INVALID",reply,sizeof(reply)));
    assert(events.GetEventLog().Count()==2 && !events.ConsumeErrorBeep(millis()));
    assert(eventScpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-113,\"Undefined header\"\n"));
    assert(events.GetEventLog().Count()==2 && !events.ConsumeErrorBeep(millis()));
    assert(!eventScpi.Execute("BOGUS",reply,sizeof(reply)));
    events.ClearEventLog();assert(events.GetEventLog().Count()==0);
    assert(eventScpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-113,\"Undefined header\"\n"));
    events.ConsumeErrorBeep(millis());FakePicoTime::Advance(SystemClass::ErrorBeepIntervalMs);
    assert(!eventScpi.Execute("BOGUS",reply,sizeof(reply)) && events.ConsumeErrorBeep(millis()));
    events.SetErrorBeepEnabled(false);assert(!eventScpi.Execute("BOGUS",reply,sizeof(reply)));
    assert(!events.ConsumeErrorBeep(millis()));
    events.ClearEventLog();
    for(size_t i=0;i<Scpi::LineCapacity+10;++i) eventLine.Feed('X',reply,sizeof(reply));
    eventLine.Feed('\n',reply,sizeof(reply));
    assert(events.GetEventLog().Count()==1 && events.GetEventLog().Newest(0)->code==EventCode::DataOutOfRange);
    FakePicoTime::Now()=savedNow;
}
