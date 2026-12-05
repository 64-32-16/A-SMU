#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "Core/System.h"
#include "Core/Hardware/SimulationAcquisition.h"
using namespace Hardware;
static void Near(float a,float b) {assert(fabsf(a-b)<=fmaxf(1e-7f,fabsf(b)*.00021f));}
static void Status(SystemClass& s,const char* status) {assert(strcmp(s.GetAcquisitionStatusText(),status)==0);}
static void Step(SimulationAcquisition& a,SystemClass& s,bool drain=true,uint32_t us=200) {
    FakePicoTime::Now()+=us;a.RunOnce();if(drain) s.ExecuteAtTime(millis(),micros());
}
int main() {
    // The limit edited for a sweep is the same System value shown by HOME.
    SystemClass shared;shared.SetSimulationEnabled(true);shared.SetNplcProfile(0);
    shared.SetCurrentLimitValue(2e-6f);
    shared.SetCurrentLimitValue(.01f); // Sweep limit editor uses this setter.
    assert(shared.GetCurrentLimitValue()==.01f);
    SweepSettings sharedPlan;sharedPlan.points=2;sharedPlan.settlingUs=0;
    assert(shared.SetSweepSettings(sharedPlan) && shared.StartSweep());
    assert(shared.GetOutputOn() && shared.GetCurrentLimitValue()==.01f);
    shared.SetCurrentLimitValue(2e-6f);assert(shared.GetCurrentLimitValue()==.01f);
    uint32_t sharedUs=0;
    for(unsigned n=0;shared.IsSweepRunning() && n<200;++n) {
        sharedUs+=500;shared.ExecuteAtTime(sharedUs/1000,sharedUs);
    }
    assert(shared.GetSweepProgress().state==SweepState::Complete && !shared.GetOutputOn());
    assert(shared.GetCurrentLimitValue()==.01f);
    shared.SetTriggerMode(TriggerMode::Auto);
    assert(shared.GetCurrentLimitValue()==.01f && !shared.GetOutputOn());
    sharedPlan.voltageMode=false;sharedPlan.start=-.001f;sharedPlan.end=.001f;
    shared.SetVoltageLimitValue(2);assert(shared.SetSweepSettings(sharedPlan));
    assert(shared.StartSweep() && shared.GetVoltageLimitValue()==2);
    shared.AbortSweep();assert(!shared.GetOutputOn() && shared.GetVoltageLimitValue()==2);
    SimulationAcquisition acq;acq.WorkerReady();assert(acq.Start());
    SystemClass s;Status(s,"IDLE");assert(!s.StartSweep());
    s.SetSimulationEnabled(true);s.SetNplcProfile(0);s.SetAcquisition(&acq);Status(s,"CONT");
    s.Execute();for(int n=0;n<100;++n) Step(acq,s);s.ClearMeasurementBuffer();
    s.SetTriggerMode(TriggerMode::Manual);Status(s,"WAIT");assert(s.TriggerMeasurement());Status(s,"RUN");
    s.Execute();for(int i=0;i<5;++i) Step(acq,s);Status(s,"WAIT");
    s.SetTriggerMode(TriggerMode::Timer);Status(s,"IDLE");assert(s.StartTrigger());Status(s,"RUN");
    SweepSettings plan;plan.start=-1;plan.end=1;plan.points=5;plan.settlingUs=1000;s.SetCurrentLimitValue(.01f);
    assert(s.SetSweepSettings(plan));assert(s.GetCurrentLimitValue()==.01f);assert(s.StartSweep());Status(s,"RUN");assert(s.GetTriggerSettings().mode==TriggerMode::Sweep);assert(s.Buffer.IsEmpty());
    assert(!s.StartSweep() && !s.TriggerMeasurement() && !s.StartTrigger() && !s.SetNplcProfile(1));
    s.SetVoltageSourceValue(4);assert(s.GetVoltageSourceValue()==0); // frozen source configuration
    assert(!s.SetSweepSettings(plan));
    s.Execute();acq.RunOnce();
    for(unsigned i=0;i<6;++i) Step(acq,s);assert(s.Buffer.IsEmpty()); // 1200us < settle + pair (1400us)
    Step(acq,s);assert(s.Buffer.GetCount()==1);Near(s.Buffer.GetLatest()->Voltage,-1);
    for(unsigned i=0;s.IsSweepRunning() && i<200;++i) Step(acq,s);
    assert(s.GetSweepProgress().state==SweepState::Complete && s.Buffer.GetCount()==5);Status(s,"IDLE");
    assert(s.GetCurrentLimitValue()==.01f);
    assert(!s.GetOutputOn() && s.GetTriggerSettings().mode==TriggerMode::Sweep);auto v=s.Buffer.View();for(unsigned i=0;i<5;++i) Near(v[i].Voltage,plan.ValueAt(i));
    for(int i=0;i<20;++i) Step(acq,s);assert(s.Buffer.GetCount()==5); // no automatic restart/zero samples
    // Descending sweep and compliance continue, endpoints included.
    plan.start=2;plan.end=-2;plan.points=3;plan.settlingUs=0;s.SetCurrentLimitValue(.001f);
    assert(s.SetSweepSettings(plan) && s.StartSweep());s.Execute();
    for(unsigned i=0;s.IsSweepRunning() && i<100;++i) Step(acq,s);
    assert(s.Buffer.GetCount()==3);v=s.Buffer.View();Near(v[0].Voltage,1);Near(v[2].Voltage,-1);
    assert(v[0].Mode==Regulation::CC && v[2].Mode==Regulation::CC);
    // Current sweep uses the same backend and measured U/I pairs.
    plan.voltageMode=false;plan.start=-.002f;plan.end=.002f;plan.points=5;s.SetVoltageLimitValue(1);
    assert(s.GetVoltageLimitValue()==1);
    assert(s.SetSweepSettings(plan) && s.StartSweep());s.Execute();
    for(unsigned i=0;s.IsSweepRunning() && i<100;++i) Step(acq,s);
    assert(s.Buffer.GetCount()==5);v=s.Buffer.View();Near(v[0].Current,-.001f);Near(v[4].Current,.001f);
    assert(v[0].Mode==Regulation::CV);Near(v[2].Current,0);
    // FIFO backpressure: full transport must pause instead of dropping sweep points.
    plan=SweepSettings();plan.points=BufferClass::Capacity;plan.settlingUs=0;
    assert(s.SetSweepSettings(plan) && s.StartSweep());s.Execute();
    for(unsigned i=0;i<AcquisitionCore::Capacity*4;++i) Step(acq,s,false,500);
    auto stats=acq.Stats();assert(stats.sweep.completed==AcquisitionCore::Capacity && stats.queueOverruns==0);
    assert(s.Buffer.IsEmpty());
    for(unsigned i=0;s.IsSweepRunning() && i<BufferClass::Capacity*4;++i) Step(acq,s,true,500);
    assert(!s.IsSweepRunning() && s.Buffer.GetCount()==BufferClass::Capacity && s.GetAcquisitionStats().queueOverruns==0);
    v=s.Buffer.View();for(unsigned i=0;i<v.Count();++i) Near(v[i].Voltage,plan.ValueAt(i));
    // Abort drains queued completed points and rejects later work.
    assert(s.StartSweep());s.Execute();for(unsigned i=0;i<40;++i) Step(acq,s,false,500);
    s.AbortSweep();const auto kept=s.Buffer.GetCount();assert(kept>0 && !s.GetOutputOn());Status(s,"IDLE");
    for(unsigned i=0;i<10;++i) Step(acq,s);assert(s.Buffer.GetCount()==kept && s.GetSweepProgress().state==SweepState::Aborted);
    s.SetOutputOn(true);assert(s.Buffer.GetCount()==kept && !s.IsSweepBufferActive());
    for(unsigned i=0;i<100;++i) Step(acq,s);
    assert(!s.Buffer.IsEmpty() && s.GetSweepHistory().Count()==kept);
    assert(s.GetSweepProgress().state==SweepState::Aborted);
    // Pending Start then Abort before the worker receives it never produces data.
    assert(s.StartSweep());s.Execute();s.AbortSweep();for(unsigned i=0;i<10;++i) Step(acq,s);assert(s.Buffer.IsEmpty());
    // Settings validation and reset/restart use distinct command IDs.
    plan.points=1;assert(!s.SetSweepSettings(plan));plan.points=BufferClass::Capacity+1;assert(!s.SetSweepSettings(plan));
    plan.points=2;plan.end=NAN;assert(!s.SetSweepSettings(plan));plan.end=100;assert(!s.SetSweepSettings(plan));
    s.Reset();s.SetSimulationEnabled(true);s.SetNplcProfile(0);plan=SweepSettings();plan.points=2;plan.settlingUs=0;
    assert(s.SetSweepSettings(plan) && s.StartSweep());s.Execute();
    for(unsigned i=0;s.IsSweepRunning() && i<200;++i) Step(acq,s);assert(s.Buffer.GetCount()==2 && !s.IsSweepRunning());
    s.SetTriggerMode(TriggerMode::Auto);Status(s,"CONT");
    const auto beforeAuto=s.Buffer.GetTotalSamples();s.Execute();
    for(int i=0;i<10;++i) Step(acq,s);assert(s.Buffer.GetTotalSamples()==beforeAuto); // preserve sweep history even while live readings continue
    assert(s.SetTriggerMode(TriggerMode::Sweep));Status(s,"IDLE");s.Execute();
    const auto idleCount=s.Buffer.GetTotalSamples();
    for(int i=0;i<20;++i) Step(acq,s);assert(s.Buffer.GetTotalSamples()==idleCount);
    assert(!s.StartTrigger() && !s.TriggerMeasurement());Status(s,"IDLE");
    assert(s.StartSweep());s.Execute();acq.RunOnce();
    assert(s.SetTriggerMode(TriggerMode::Sweep) && s.IsSweepRunning()); // reselect does not restart
    assert(s.SetTriggerMode(TriggerMode::Auto));Status(s,"CONT");
    assert(!s.IsSweepRunning() && !s.GetOutputOn() && s.GetSweepProgress().state==SweepState::Aborted);
    s.Execute();for(int i=0;i<10;++i) Step(acq,s);
    assert(s.Buffer.IsEmpty()); // aborted before a valid point; OFF monitoring does not fabricate history
    assert(s.SetTriggerMode(TriggerMode::Sweep) && s.SetTriggerMode(TriggerMode::Manual));Status(s,"WAIT");
    assert(s.SetTriggerMode(TriggerMode::Sweep) && s.SetTriggerMode(TriggerMode::Timer));Status(s,"IDLE");
    TriggerSettings paused;paused.mode=TriggerMode::Sweep;paused.armed=true;paused.issued=10;
    TriggerController controller;controller.Configure(paused,0,400);uint32_t missed=0;
    assert(!controller.Due(1000000,missed)); // Sweep cannot fall through to TIMER timing
    // Identical sequence in the synchronous fallback, across micros rollover.
    SystemClass fallback;fallback.SetSimulationEnabled(true);fallback.SetNplcProfile(0);
    fallback.ExecuteAt(100);
    assert(fallback.SetSweepSettings(plan) && fallback.StartSweep());
    uint32_t now=0xffffff00u;fallback.ExecuteAtTime(0,now);assert(fallback.Buffer.IsEmpty());
    now+=399;fallback.ExecuteAtTime(1,now);assert(fallback.Buffer.IsEmpty());
    now+=1;fallback.ExecuteAtTime(1,now);assert(fallback.Buffer.GetCount()==1);
    now+=1;fallback.ExecuteAtTime(1,now);now+=400;fallback.ExecuteAtTime(2,now);
    assert(fallback.Buffer.GetCount()==2 && fallback.GetSweepProgress().state==SweepState::Complete);Status(fallback,"IDLE");
    // Real worker path: diode curve published into the one U/I history.
    s.Reset();s.SetSimulationEnabled(true);s.SetNplcProfile(0);
    assert(s.SetSimulationLoad(LoadType::Diode));
    plan=SweepSettings();plan.start=-1;plan.end=1;plan.points=101;plan.settlingUs=0;s.SetCurrentLimitValue(.01f);
    assert(s.SetSweepSettings(plan) && s.StartSweep());s.Execute();
    for(unsigned n=0;s.IsSweepRunning() && n<1000;++n) Step(acq,s,true,500);
    assert(s.GetSweepProgress().state==SweepState::Complete && s.Buffer.GetCount()==101);
    v=s.Buffer.View();Near(v[0].Voltage,-1);assert(v[0].Current<0 && fabs(v[0].Current)<2e-9);
    Near(v[50].Voltage,0);Near(v[50].Current,0);
    Near(v[100].Current,.01f);assert(v[100].Voltage>.69 && v[100].Voltage<.70 && v[100].Mode==Regulation::CC);
    for(unsigned n=1;n<101;++n) assert(v[n].Current>=v[n-1].Current-2.1e-6f);
    puts("PASS: voltage/current sweeps, endpoints, descending, settling+NPLC, FIFO backpressure, completion/abort, preserved history, frozen config, statuses, reset and rollover fallback");
}
