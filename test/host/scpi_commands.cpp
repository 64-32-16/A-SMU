#include <assert.h>
#include <string.h>
#include "Core/Scpi.h"
#include "Core/ScpiLine.h"
int main() {
    SystemClass system;Scpi scpi(system);char reply[Scpi::ReplyCapacity];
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
}
