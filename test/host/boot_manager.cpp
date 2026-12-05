#include <assert.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <algorithm>
#include "Core/System.h"
#include "Core/Scpi.h"
#include "Core/Hardware/SimulationAcquisition.h"
#include "UI/Core/GDClass.h"
using C=BootManager::Component;
using R=BootManager::Result;
using S=BootManager::State;
GDClass GD;
static std::vector<std::string> texts;
void GDClass::SaveContext() {} void GDClass::RestoreContext() {}
void GDClass::VertexFormat(byte) {} void GDClass::ColorRGB(uint32_t) {}
void GDClass::LineWidth(uint16_t) {} void GDClass::Begin(Primitive) {}
void GDClass::Vertex2f(int16_t x,int16_t y) {assert(x>=0 && x<800 && y>=0 && y<480);}
void GDClass::DrawSolidRoundedRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t,uint32_t) {
    assert(w>0 && h>0 && x>=0 && y>=0 && x+w<=800 && y+h<=480);
}
void GDClass::cmd_text(int16_t x,int16_t y,byte font,uint16_t,const char* s) {
    assert(font>=28 && font<=31); // readable native handles, valid before ROM-font setup
    assert(x>=0 && x<800 && y>=0 && y<480);texts.push_back(s);
}
static bool Has(const char* s) {return std::find(texts.begin(),texts.end(),s)!=texts.end();}
static void Ready(SystemClass& s) {
    s.BeginBoot();
    for(unsigned n=0;n<BootManager::Count;++n) s.ReportBootCheck(static_cast<C>(n),R::Ok);
    s.CompleteBoot(10);
}
int main() {
    SystemClass system;system.BeginBoot();system.SetSimulationEnabled(true);
    assert(!system.CanEnableOutput() && !system.GetOutputOn());
    system.SetOutputOn(true);assert(!system.GetOutputOn());assert(!system.StartSweep());
    system.GetBootManager().Draw();assert(Has("WARTET") && Has("OUTPUT OFF"));
    system.ReportBootCheck(C::Display,R::Ok);
    system.ReportBootCheck(C::Network,R::Warning);
    system.CompleteBoot(0xfffffff0u);
    assert(system.GetBootManager().GetState()==S::Warning);
    assert(system.GetBootManager().GetProgress()==100);
    assert(system.GetBootManager().GetResult(C::Temperature)==R::NotChecked);
    assert(system.GetBootManager().IsScreenVisible(100));
    assert(!system.GetBootManager().IsScreenVisible(3000));
    assert(!system.GetOutputOn()); // successful completion never energizes
    system.SetOutputOn(true);assert(system.GetOutputOn()); // WARNING allows ON
    texts.clear();system.GetBootManager().Draw();assert(Has("WARNING") && Has("NICHT GEPRUEFT"));
    system.ReportBootCheck(C::Temperature,R::Error);
    assert(!system.GetOutputOn() && !system.CanEnableOutput());
    assert(system.GetBootManager().GetState()==S::Error);
    system.ExecuteAt(100);assert(!(system.GetMeasurement().Flags&Hardware::OutputOn));
    Scpi scpi(system);char reply[Scpi::ReplyCapacity];
    scpi.Execute("OUTP ON",reply,sizeof(reply));scpi.Execute("SYST:ERR?",reply,sizeof(reply));
    assert(std::string(reply).find("-221,")==0 && !system.GetOutputOn());
    assert(!system.StartSweep());
    system.SetSimulationEnabled(false);system.SetSimulationEnabled(true);assert(!system.GetOutputOn());
    system.ReportBootCheck(C::Temperature,R::Ok);system.BeginBoot();system.CompleteBoot(4000);
    assert(system.GetBootManager().HasError() && system.GetBootManager().GetResult(C::Temperature)==R::Error);
    system.ClearEventLog();system.Reset();system.SetSimulationEnabled(true);system.SetOutputOn(true);
    assert(!system.GetOutputOn() && system.GetBootManager().HasError());
    assert(std::string(system.GetHardwareStatusText())=="BOOT ERROR");
    texts.clear();system.GetBootManager().Draw();assert(Has("ERROR"));
    // Error during a worker-driven sweep must publish OFF immediately, retain
    // existing results and never allow a coalesced ON to undo the interlock.
    FakePicoTime::Now()=0;Hardware::SimulationAcquisition worker;
    worker.WorkerReady();assert(worker.Start());
    SystemClass swept;Ready(swept);swept.SetSimulationEnabled(true);swept.SetAcquisition(&worker);
    swept.SetNplcProfile(0);assert(swept.StartSweep());
    for(unsigned n=0;n<20;++n) {swept.Execute();FakePicoTime::Now()+=1000;worker.RunOnce();swept.Execute();}
    assert(swept.IsSweepRunning());
    swept.ReportBootCheck(C::Acquisition,R::Error);
    const auto count=swept.Buffer.GetTotalSamples();
    const auto generation=swept.Buffer.GetResetGeneration();
    assert(!swept.IsSweepRunning() && !swept.GetOutputOn());
    for(unsigned n=0;n<30;++n) {swept.SetOutputOn(true);swept.Execute();FakePicoTime::Now()+=1000;worker.RunOnce();swept.Execute();}
    assert(!swept.GetOutputOn() && !(swept.GetMeasurement().Flags&Hardware::OutputOn));
    assert(swept.Buffer.GetTotalSamples()==count && !swept.StartSweep());
    assert(swept.IsSweepBufferActive() && swept.Buffer.GetResetGeneration()==generation);
    assert(swept.GetSweepHistory().Count()==count);
    SystemClass ok;Ready(ok);assert(ok.GetBootManager().GetState()==S::Ready);
    ok.SetSimulationEnabled(true);ok.SetOutputOn(true);assert(ok.GetOutputOn());
    puts("PASS: boot progress/render bounds, WARNING versus ERROR, startup OFF, SCPI rejection, latched error across reset/backend changes, worker sweep abort/history and OFF interlock.");
}
