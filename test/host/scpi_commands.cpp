#include <assert.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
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
    assert(!scpi.Execute("SOUR:FUNC CURR",reply,sizeof(reply)) && system.GetSourceMode()==SourceMode::Voltage);
    assert(scpi.Execute("SYST:ERR?",reply,sizeof(reply)) && !strcmp(reply,"-221,\"Settings conflict\"\n"));
    system.AbortSweep();
}
