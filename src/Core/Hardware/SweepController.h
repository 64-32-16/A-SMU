#pragma once
#include "HardwareBackend.h"
namespace Hardware {
// Only the acquisition owner calls this state machine. No GUI/System/history.
class SweepController {
public:
    SweepProgress Progress() const {return _progress;}
    bool Step(Backend& backend,const Request& command,uint32_t nowMs,uint32_t nowUs,
              Measurement& sample,bool queueFull=false) {
        if(_progress.commandId!=command.sweepId) {
            _progress=SweepProgress();_progress.commandId=command.sweepId;
            _progress.state=SweepState::Running;_applied=false;
        }
        if(_progress.state!=SweepState::Running) return false;
        if(command.sweep.points<2 || command.sweep.settlingUs>SweepSettings::MaxSettlingUs) {
            _progress.state=SweepState::Error;Request off=command;off.output=false;backend.Apply(off);return false;
        }
        if(!_applied) {
            Request point=command;point.voltage=command.sweep.ValueAt(_progress.completed);
            point.voltageMode=command.sweep.voltageMode;point.output=true;
            backend.Apply(point); // synchronous application acknowledgement
            _progress.setpoint=point.voltage;_since=nowUs;_applied=true;
            return false;
        }
        const uint32_t duration=command.sweep.settlingUs+MeasurementTiming::PairTimeUs(command.nplcProfile);
        if(queueFull || uint32_t(nowUs-_since)<duration || !backend.Read(nowMs,sample)) return false;
        if(sample.Fault==Error::None && !sample.HasValidPair()) return false;
        if(sample.HasValidPair()) ++_progress.completed;
        _applied=false;
        if(sample.Fault!=Error::None || _progress.completed==command.sweep.points) {
            _progress.state=sample.Fault==Error::None?SweepState::Complete:SweepState::Error;
            Request off=command;off.output=false;backend.Apply(off);
        }
        return true;
    }
private:
    SweepProgress _progress;
    uint32_t _since=0;
    bool _applied=false;
};
}
