#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "Core/System.h"
#include "Core/Scpi.h"
#include "Core/Hardware/SimulationAcquisition.h"
using namespace Hardware;
static void Near(float actual,float expected) {assert(fabsf(actual-expected)<=fmaxf(1e-7f,fabsf(expected)*.00021f));}
class RecordingBackend : public Backend {
public:
    OutputSignals prior;bool sawSafeBeforeOpen=false;
private:
    void ApplyOutputSignals(const OutputSignals& s) override {
        if(!s.outputRelay && prior.outputRelay) {
            assert(prior.highZ && prior.piReset && !prior.piEnabled);sawSafeBeforeOpen=true;
        }
        prior=s;
    }
    bool ReadElectrical(uint32_t t,Measurement& m) override {m=MakeMeasurement(t,1,.001f);return true;}
};
int main() {
    assert(sizeof(Measurement)==16);
    SimulationBackend b;SimulationSettings settings;settings.externalCurrent=.002;
    b.Configure(settings);Request r;r.voltage=3;r.compliance=.01f;
    Measurement m;
    // OFF mode and manual source are independent. Positive injection is sunk by ZERO.
    b.Apply(r);assert(b.Read(0,m));assert(m.HasValidPair());Near(m.Voltage,2);
    assert(b.GetOutputSignals().highZ && b.GetOutputSignals().piReset && b.GetOutputSignals().outputRelay);
    r.offMode=OutputOffMode::Zero;b.Apply(r);b.Read(1,m);
    assert(m.HasValidPair() && !(m.Flags&OutputOn));Near(m.Voltage,0);Near(m.Current,-.002f);
    assert(!b.GetOutputSignals().highZ && b.GetOutputSignals().piEnabled);
    settings.externalCurrent=-.002;b.Configure(settings);b.Read(2,m);Near(m.Current,.002f);
    r.offMode=OutputOffMode::RelayOff;b.Apply(r);b.Read(3,m);
    assert(m.HasValidPair());Near(m.Voltage,0);Near(m.Current,0);
    assert(!b.GetOutputSignals().outputRelay && b.GetOutputSignals().sensePath==SensePath::Internal);
    RecordingBackend realContract;realContract.Apply(r);assert(realContract.sawSafeBeforeOpen);
    // Close relays under high-Z, initialize PI, ramp, settle, only then measure.
    r.output=true;b.Apply(r);b.Read(100,m);assert(m.Flags&OutputSettling);
    assert(b.GetOutputSignals().phase==OutputPhase::RelaySettling && b.GetOutputSignals().highZ);
    b.Read(105,m);assert(b.GetOutputSignals().phase==OutputPhase::Ramp && !m.HasValidPair());
    b.Read(107,m);Near(b.GetOutputSignals().source,1.2f);
    b.Read(110,m);assert(b.GetOutputSignals().phase==OutputPhase::Settling && !m.HasValidPair());
    b.Read(115,m);assert(m.HasValidPair() && (m.Flags&OutputOn));Near(m.Voltage,3);Near(m.Current,.005f);
    r.output=false;r.offMode=OutputOffMode::ZHigh;b.Apply(r);b.Read(116,m);Near(m.Voltage,-2);
    assert(m.HasValidCurrent());Near(m.Current,0);
    // OFF/ON before the next read must still restart settling, including clock wrap.
    r.output=true;b.Apply(r);b.Read(0xfffffffbu,m);assert(!m.HasValidPair());
    b.Read(5,m);assert(m.HasValidPair());
    BufferClass buffer;buffer.AddSample(m);const auto count=buffer.GetCount();
    m.Flags|=CurrentInvalid;buffer.AddSample(m);m.Fault=Error::NumericOverflow;buffer.AddSample(m);
    assert(buffer.GetCount()==count);
    // User's passive-load example: OFF readings are measured zeros, not invalid.
    SimulationBackend passive;Request example;example.output=true;example.voltage=5;example.compliance=.1f;
    passive.Apply(example);passive.Read(0,m);passive.Read(10,m);
    Near(m.Voltage,5);Near(m.Current,.005f);
    example.output=false;example.offMode=OutputOffMode::Zero;passive.Apply(example);passive.Read(11,m);
    assert(m.HasValidPair());Near(m.Voltage,0);Near(m.Current,0);
    example.offMode=OutputOffMode::ZHigh;passive.Apply(example);passive.Read(12,m);
    assert(m.HasValidPair());Near(m.Voltage,0);Near(m.Current,0);
    example.offMode=OutputOffMode::RelayOff;passive.Apply(example);passive.Read(13,m);
    assert(m.HasValidPair());Near(m.Voltage,0);Near(m.Current,0);
    // K5 open: nonzero internal residual decays independently of external injection
    // and edits to SOURCE. Repeated Apply must not restart that discharge.
    example.output=true;passive.Apply(example);passive.Read(20,m);passive.Read(35,m);
    const auto internal=m.Voltage;
    example.output=false;passive.Apply(example);passive.Read(36,m);Near(m.Voltage,internal);
    SimulationSettings external;external.externalCurrent=.02;passive.Configure(external);
    example.voltage=-3;passive.Apply(example);
    passive.Read(36+SimulationBackend::InternalDischargeTimeMs,m);
    assert(m.HasValidPair());Near(m.Voltage,internal/expf(1));Near(m.Current,0);
    assert(passive.GetOutputSignals().sensePath==SensePath::Internal);
    passive.Read(36+2*SimulationBackend::InternalDischargeTimeMs,m);Near(m.Voltage,internal/expf(2));
    // Connected high-Z measures external voltage and an actual zero source current.
    example.offMode=OutputOffMode::ZHigh;passive.Apply(example);passive.Read(100,m);
    assert(m.HasValidPair());Near(m.Voltage,20);Near(m.Current,0);
    // Full worker + System + SCPI path for each configured OFF mode.
    for(auto mode : {OutputOffMode::Zero,OutputOffMode::ZHigh,OutputOffMode::RelayOff}) {
        FakePicoTime::Now()=0;SimulationAcquisition acquisition;acquisition.WorkerReady();assert(acquisition.Start());
        SystemClass system;system.SetSimulationEnabled(true);system.SetAcquisition(&acquisition);system.SetNplcProfile(0);
        system.SetOutputOffState(mode);system.SetVoltageSourceValue(3);system.SetCurrentLimitValue(.01f);
        system.SetSimulationExternalCurrent(.001);system.SetVoltageRange(VoltageRange::Range5V);
        SweepSettings plan;plan.start=0;plan.end=1;plan.points=5;plan.settlingUs=0;
        assert(system.SetSweepSettings(plan));assert(system.StartSweep());
        auto step=[&]() {system.Execute();FakePicoTime::Now()+=1000;acquisition.RunOnce();system.Execute();};
        for(unsigned n=0;system.IsSweepRunning() && n<200;++n) step();
        assert(system.GetSweepProgress().state==SweepState::Complete && !system.GetOutputOn());
        assert(system.Buffer.GetCount()==5 && system.GetMeasurement().HasValidPair());const auto history=system.Buffer.GetTotalSamples();
        const auto last=*system.Buffer.GetLatest();
        for(int n=0;n<25;++n) step();
        const auto off=system.GetMeasurement();assert(off.HasValidPair());
        if(mode==OutputOffMode::Zero) {Near(off.Voltage,0);Near(off.Current,-.001f);}
        if(mode==OutputOffMode::ZHigh) Near(off.Voltage,1);
        Near(system.GetVoltageSourceValue(),3);Near(system.GetCurrentLimitValue(),.01f);
        assert(system.GetVoltageRange()==VoltageRange::Range5V);
        Scpi scpi(system);char reply[Scpi::ReplyCapacity];
        assert(scpi.Execute("MEAS:CURR?",reply,sizeof(reply)));
        assert(strcmp(reply,"NAN\n")!=0);
        assert(system.GetMeasurement().HasValidPair());
        scpi.Execute("OUTP OFF",reply,sizeof(reply));
        assert(system.GetMeasurement().HasValidPair()); // OFF itself never invalidates the displayed pair
        scpi.Execute("SOUR:VOLT:RANG 30",reply,sizeof(reply));
        scpi.Execute("SOUR:CURR:RANG 1",reply,sizeof(reply));
        scpi.Execute("SOUR:VOLT 4",reply,sizeof(reply));
        scpi.Execute("SOUR:VOLT:ILIM 0.02",reply,sizeof(reply));
        for(int n=0;n<10;++n) step();
        assert(system.GetMeasurement().HasValidPair() && !system.GetOutputOn());
        Near(system.GetVoltageSourceValue(),4);Near(system.GetCurrentLimitValue(),.02f);
        const auto generation=system.Buffer.GetResetGeneration();
        const auto origin=system.Buffer.GetStartTimeMs();
        scpi.Execute("OUTP ON",reply,sizeof(reply));assert(system.GetOutputOn() && !system.IsSweepRunning());
        assert(system.Buffer.GetCount()==history && system.Buffer.GetResetGeneration()==generation);
        assert(system.HasSweepHistory() && !system.IsSweepBufferActive());
        assert(system.GetTriggerSettings().mode==TriggerMode::Auto);
        assert(!system.GetMeasurement().HasValidPair());
        for(int n=0;n<30;++n) step();
        assert(system.GetMeasurement().HasValidPair());Near(system.GetVoltage(),4);Near(system.GetCurrent(),.003f);
        assert(system.GetVoltageRange()==VoltageRange::Range30V && system.GetCurrentRange()==CurrentRange::Range1A);
        assert(system.GetMeasurement().TimeMs>off.TimeMs);
        assert(system.GetSweepProgress().state==SweepState::Complete && !system.Buffer.IsEmpty());
        Near(system.Buffer.GetLatest()->Voltage,4);
        assert(system.Buffer.GetStartTimeMs()==origin && system.Buffer.GetLatest()->TimeMs>off.TimeMs);
        assert(system.GetSweepHistory().Count()==history);
        Near(system.GetSweepHistory()[history-1].Voltage,last.Voltage);
        const auto liveGeneration=system.Buffer.GetResetGeneration();
        scpi.Execute("OUTP ON",reply,sizeof(reply));
        assert(system.Buffer.GetResetGeneration()==liveGeneration); // repeated ON is not a new series
        for(unsigned n=0;n<BufferClass::Capacity+30;++n) step();
        assert(system.Buffer.GetTotalSamples()>BufferClass::Capacity);
        assert(system.GetSweepHistory().Count()==history);
        Near(system.GetSweepHistory()[history-1].Voltage,last.Voltage);
        // Explicit CLEAR releases both datasets.
        system.ClearMeasurementBuffer();for(int n=0;n<5;++n) step();assert(!system.Buffer.IsEmpty());
        assert(!system.HasSweepHistory() && system.GetSweepHistory().Count()==0);
        scpi.Execute("OUTP OFF",reply,sizeof(reply));scpi.Execute("OUTP ON",reply,sizeof(reply));
        step();assert(!system.GetMeasurement().HasValidPair()); // latched OFF cannot be coalesced away
        for(int n=0;n<30;++n) step();assert(system.GetMeasurement().HasValidPair());
        scpi.Execute("OUTP:OFF:MODE Z_HIGH",reply,sizeof(reply));assert(system.GetOutputOffState()==OutputOffMode::ZHigh);
        scpi.Execute("SIM:EXT:CURR -0.003",reply,sizeof(reply));assert(system.GetSimulationSettings().externalCurrent==-.003);
    }
    puts("PASS: OFF modes, external current, relay/PI ordering, ramp/settling, rollover, validity/history, all sweep modes + SCPI ON, retained results, latched OFF.");
}
