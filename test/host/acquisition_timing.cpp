#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "System.h"
using namespace Hardware;
class TestAcquisition : public Acquisition {
public:
    AcquisitionCore core;uint32_t us=0;
    void Configure(bool enabled,const Request& r,const SimulationSettings& s) override {core.Configure(enabled,r,s,us);}
    bool Read(Measurement& m) override {return core.Read(m);}
    void Clear() override {core.Clear();}
    AcquisitionStats Stats() override {return core.Stats();}
    void Tick(uint32_t now) {us=now;core.Tick(now/1000,now);}
};
int main() {
    Request r;r.output=true;r.voltage=5;r.compliance=.02f;
    SimulationSettings settings;Measurement m;
    for(unsigned profile=0;profile<MeasurementTiming::Count;++profile) {
        AcquisitionCore core;r.nplcProfile=profile;
        assert(core.Configure(true,r,settings,0));
        const auto period=MeasurementTiming::PairTimeUs(profile);
        core.Tick((period-1)/1000,period-1);assert(!core.Read(m));
        // Rendering does not drain the queue, but acquisition still runs.
        for(unsigned n=1;n<=100;++n) core.Tick(n*period/1000,n*period);
        for(unsigned n=1;n<=100;++n) {assert(core.Read(m));assert(m.TimeMs==n*period/1000);}
        assert(!core.Read(m));assert(core.Stats().queueOverruns==0 && core.Stats().missedDeadlines==0);
    }
    AcquisitionCore core;r.nplcProfile=0;const auto period=MeasurementTiming::PairTimeUs(0);
    core.Configure(true,r,settings,0);
    for(unsigned n=1;n<=AcquisitionCore::Capacity+5;++n) core.Tick(n*period/1000,n*period);
    assert(core.Stats().queueOverruns==5);assert(core.Read(m) && m.TimeMs==6*period/1000);
    core.Clear();assert(!core.Read(m) && core.Stats().queueOverruns==0);
    core.Configure(false,r,settings,0);core.Configure(true,r,settings,0);
    core.Tick(2,5*period);assert(core.Stats().missedDeadlines==4);
    assert(core.Read(m) && !core.Read(m)); // no fabricated catch-up values
    core.Configure(false,r,settings,5*period);core.Tick(3,6*period);assert(!core.Read(m));
    core.Configure(true,r,settings,0xffffff00u);
    core.Tick(0,0x8f);assert(!core.Read(m));core.Tick(0,0x90);assert(core.Read(m));
    core.Configure(false,r,settings,0);core.Configure(true,r,settings,0);
    core.Tick(1,period);r.voltage=2;core.Configure(true,r,settings,period);
    assert(!core.Read(m));core.Tick(1,2*period);assert(core.Read(m) && m.Voltage<2.001f);

    // System history stays unchanged during a frame; all produced pairs arrive
    // afterward, and the displayed value is the last complete pair.
    TestAcquisition transport;SystemClass system;
    system.SetSimulationEnabled(true);system.SetVoltageSourceValue(5);system.SetCurrentLimitValue(.02f);
    system.SetNplcProfile(0);system.SetAcquisition(&transport);system.ClearMeasurementBuffer();system.ExecuteAtTime(0,0);
    for(unsigned n=1;n<=200;++n) transport.Tick(n*period);
    assert(system.Buffer.IsEmpty());
    system.ExecuteAtTime(80,80000);
    const unsigned validCount=200-(OutputController::RampMs+OutputController::MeasureSettleMs)*1000/period+1;
    assert(system.Buffer.GetCount()==validCount); // settling records never enter history
    assert(system.GetMeasurement().TimeMs==80 && system.Buffer.GetLatest()->TimeMs==80);
    const auto view=system.Buffer.View();const float first=view[0].Voltage;
    transport.Tick(201*period);assert(view.Count()==validCount && view[0].Voltage==first);
    system.ClearMeasurementBuffer();system.ExecuteAtTime(81,81000);assert(system.Buffer.IsEmpty());
    for(unsigned n=202;n<202+AcquisitionCore::Capacity+2;++n) transport.Tick(n*period);
    system.ExecuteAtTime(200,200000);assert(system.GetAcquisitionStats().queueOverruns>0);
    assert(strcmp(system.GetHardwareStatusText(),"ACQ OVERRUN")==0);
    system.ClearMeasurementBuffer();assert(system.GetAcquisitionStats().queueOverruns==0);
    transport.Tick(500*period);system.SetSimulationEnabled(false);
    system.ExecuteAtTime(201,201000);assert(system.Buffer.IsEmpty());
    assert(!system.GetOutputOn() && strcmp(system.GetHardwareStatusText(),"NO HARDWARE")==0);
    // Trigger policy uses the same FIFO and System history as AUTO.
    TestAcquisition triggered;SystemClass device;
    device.SetSimulationEnabled(true);device.SetNplcProfile(0);device.SetAcquisition(&triggered);device.ClearMeasurementBuffer();
    assert(device.SetTriggerMode(TriggerMode::Manual));device.ExecuteAtTime(0,0);
    triggered.Tick(0);triggered.Tick(10000); // settle independently of manual triggers
    triggered.Tick(1000);assert(!triggered.Read(m));assert(!device.StartTrigger());
    device.ExecuteAtTime(1,1000);
    triggered.Tick(2000);assert(!triggered.Read(m)); // selecting MANUAL is not a measurement
    for(unsigned i=0;i<3;++i) assert(device.TriggerMeasurement());
    device.ExecuteAtTime(2,2000);
    triggered.Tick(2000);triggered.Tick(2399);triggered.Tick(2400);triggered.Tick(2800);
    device.ExecuteAtTime(3,3000);assert(device.Buffer.GetCount()==3);
    triggered.Tick(5000);device.ExecuteAtTime(5,5000);assert(device.Buffer.GetCount()==3);
    assert(device.TriggerMeasurement());device.StopTrigger();device.ExecuteAtTime(5,5000);
    triggered.Tick(6000);device.ExecuteAtTime(6,6000);assert(device.Buffer.GetCount()==3);
    assert(device.SetTriggerMode(TriggerMode::Timer));
    assert(!device.SetTriggerIntervalUs(period-1));assert(!device.SetTriggerIntervalUs(TriggerSettings::MaxIntervalUs+1));
    assert(device.SetTriggerIntervalUs(1000));assert(device.StartTrigger());device.ExecuteAtTime(6,6000);
    triggered.Tick(6000);device.ExecuteAtTime(6,6000);assert(device.Buffer.GetCount()==4);
    triggered.Tick(6999);device.ExecuteAtTime(6,6999);assert(device.Buffer.GetCount()==4);
    triggered.Tick(7000);device.ExecuteAtTime(7,7000);assert(device.Buffer.GetCount()==5);
    triggered.Tick(12000);device.ExecuteAtTime(12,12000);assert(device.Buffer.GetCount()==6);
    assert(device.GetAcquisitionStats().missedDeadlines==4);
    device.StopTrigger();device.ExecuteAtTime(12,12000);triggered.Tick(13000);
    device.ExecuteAtTime(13,13000);assert(device.Buffer.GetCount()==6);
    assert(device.SetTriggerMode(TriggerMode::Auto));device.ExecuteAtTime(13,13000);
    triggered.Tick(13400);device.ExecuteAtTime(13,13400);assert(device.Buffer.GetCount()==7);
    // Polling fallback also requires an explicit manual request.
    SystemClass polling;polling.SetSimulationEnabled(true);polling.ExecuteAt(100);polling.SetTriggerMode(TriggerMode::Manual);
    polling.ClearMeasurementBuffer();polling.ExecuteAtTime(0,0);assert(polling.Buffer.IsEmpty());
    assert(!polling.StartTrigger());polling.ExecuteAtTime(1,1000);assert(polling.Buffer.IsEmpty());
    assert(polling.TriggerMeasurement());polling.ExecuteAtTime(1,1000);assert(polling.Buffer.GetCount()==1);
    polling.SetVoltageSourceValue(2);polling.ExecuteAtTime(2,2000);assert(polling.Buffer.GetCount()==1);
    // MANUAL remains ready after cancel and after a backend reconnect.
    polling.StopTrigger();assert(polling.TriggerMeasurement());
    polling.SetSimulationEnabled(false);assert(!polling.TriggerMeasurement());
    polling.SetSimulationEnabled(true);polling.ExecuteAt(100);polling.ClearMeasurementBuffer();
    polling.ExecuteAtTime(3,3000);assert(polling.Buffer.IsEmpty());
    assert(polling.TriggerMeasurement());polling.ExecuteAtTime(4,4000);assert(polling.Buffer.GetCount()==1);
    // Timer rollover and backend-not-ready retry.
    TriggerController timer;TriggerSettings ts;ts.mode=TriggerMode::Timer;ts.armed=true;ts.intervalUs=1000;
    uint32_t missed=0;timer.Configure(ts,0xffffff00u,400);
    assert(timer.Due(0xffffff00u,missed));assert(timer.Due(0xffffff01u,missed));timer.Complete(0xffffff00u);
    assert(!timer.Due(0x2e7u,missed));assert(timer.Due(0x2e8u,missed));
    puts("PASS: all NPLC cadences, acquisition during rendering, bounded FIFO, overflow/deadline counters, wrap, OFF/reconfigure/clear, stable zero-copy views, newest display value");
}
