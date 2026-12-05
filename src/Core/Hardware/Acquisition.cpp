#include "Acquisition.h"
namespace Hardware {
bool SameRequest(const Request& a,const Request& b) {
    return a.sweepActive==b.sweepActive && a.sweepId==b.sweepId && SameSweep(a.sweep,b.sweep) && SameTrigger(a.trigger,b.trigger) && a.nplcProfile==b.nplcProfile && a.voltage==b.voltage && a.compliance==b.compliance &&
        a.voltageRange==b.voltageRange && a.currentRange==b.currentRange && a.offMode==b.offMode && a.output==b.output && a.voltageMode==b.voltageMode;
}
bool SameSimulation(const SimulationSettings& a,const SimulationSettings& b) {
    return a.load==b.load && a.resistance==b.resistance && a.externalCurrent==b.externalCurrent && a.voltageRanges==b.voltageRanges && a.currentRanges==b.currentRanges;
}
static void AddSaturating(uint32_t& value,uint32_t add) {value=UINT32_MAX-value<add?UINT32_MAX:value+add;}
bool AcquisitionCore::Configure(bool enabled,const Request& request,const SimulationSettings& settings,uint32_t nowUs) {
    enabled=enabled && request.nplcProfile<MeasurementTiming::Count;
    UpdateTriggerCount(request.trigger.issued);
    if(enabled==_enabled && SameRequest(request,_request) && SameSimulation(settings,_settings)) return false;
    _enabled=enabled;_request=request;_settings=settings;
    // Old queued readings must not appear after OFF or a configuration change.
    _head=_count=0;
    _backend.Configure(settings);
    if(!enabled) {Request off=request;off.output=false;_backend.Apply(off);}
    else if(!request.sweepActive || !request.output) _backend.Apply(request);
    if(enabled) _trigger.Configure(request.trigger,nowUs,MeasurementTiming::PairTimeUs(request.nplcProfile),true);
    return true;
}
void AcquisitionCore::Tick(uint32_t nowMs,uint32_t nowUs) {
    Measurement sample;uint32_t missed=0;
    if(Produce(nowMs,nowUs,sample,missed,QueueFull())) Publish(sample,missed);
    PublishProgress();
}
bool AcquisitionCore::Produce(uint32_t nowMs,uint32_t nowUs,Measurement& sample,uint32_t& missed,bool queueFull) {
    if(!_enabled) return false;
    _backend.Service(nowMs);
    if(_request.sweepActive) return _sweep.Step(_backend,_request,nowMs,nowUs,sample,queueFull);
    _trigger.Configure(_request.trigger,nowUs,MeasurementTiming::PairTimeUs(_request.nplcProfile));
    if(!_trigger.Due(nowUs,missed) || !_backend.Read(nowMs,sample)) return false;
    // AUTO may publish an invalid status record at its normal cadence. Manual
    // and timer requests remain pending until settling yields a valid reading.
    if((sample.Flags&OutputSettling) && _request.trigger.mode!=TriggerMode::Auto) return false;
    _trigger.Complete(nowUs);
    return true;
}
void AcquisitionCore::Publish(const Measurement& sample,uint32_t missed) {
    AddSaturating(_stats.missedDeadlines,missed);
    if(_count==Capacity) {
        // Keep the newest actual reading, with an explicit loss counter.
        _head=(_head+1)%Capacity;--_count;AddSaturating(_stats.queueOverruns,1);
    }
    _pending[(_head+_count)%Capacity]=sample;++_count;
}
bool AcquisitionCore::Read(Measurement& sample) {
    if(!_count) return false;
    sample=_pending[_head];_head=(_head+1)%Capacity;--_count;return true;
}
}
