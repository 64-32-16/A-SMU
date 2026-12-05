#pragma once
#include <stdint.h>

namespace Hardware {
// Values retain the existing persisted OFF-mode encoding (1 was "Standard").
enum class OutputOffMode : uint8_t { ZHigh=0, RelayOff=1, Zero=2 };
enum class OutputPhase : uint8_t { ZHigh, RelayOff, Zero, RelaySettling, Ramp, Settling, On };
enum class SensePath : uint8_t { Output, Internal };
struct OutputSignals {
    OutputPhase phase=OutputPhase::ZHigh;
    bool outputRelay=true, highZ=true, piEnabled=false, piReset=true;
    SensePath sensePath=SensePath::Output;
    // All steady output states keep U/I acquisition active. Only ON settling
    // temporarily withholds a valid reading.
    bool voltageValid=true, currentValid=true;
    float source=0;
};
// Shared HAL sequencing, independent of GUI, SCPI, simulation and GPIO wiring.
// Hardware drivers must apply highZ/reset before opening relays, and initialize
// PI before releasing highZ. These conservative simulation timings are not a
// characterization of the eventual analog hardware.
class OutputController {
public:
    static constexpr uint32_t RelaySettleMs=5, RampMs=5, MeasureSettleMs=5;
    void Request(bool on,OutputOffMode off,float source) {
        _target=source;
        if(!on) {
            _on=false;_started=false;_state=OutputSignals();
            if(off==OutputOffMode::RelayOff) {
                _state.phase=OutputPhase::RelayOff;
                _state.outputRelay=false;_state.sensePath=SensePath::Internal;
            } else if(off==OutputOffMode::Zero) {
                _state.phase=OutputPhase::Zero;_state.highZ=false;
                _state.piEnabled=true;_state.piReset=false;
            }
        } else if(!_on) {
            _needsRelay=!_state.outputRelay || _state.sensePath==SensePath::Internal;
            _on=true;_started=false;
            _state.highZ=true;_state.piEnabled=false;_state.piReset=true;_state.source=0;
            _state.phase=_needsRelay?OutputPhase::RelaySettling:OutputPhase::Ramp;
            _state.voltageValid=_state.currentValid=false;
        }
    }
    const OutputSignals& Advance(uint32_t now) {
        if(!_on) return _state;
        if(_state.phase==OutputPhase::On) {_state.source=_target;return _state;}
        if(!_started) {_since=now;_started=true;}
        const uint32_t elapsed=now-_since;
        const uint32_t relay=_needsRelay?RelaySettleMs:0;
        _state.outputRelay=true;_state.sensePath=SensePath::Output;
        _state.voltageValid=_state.currentValid=false;
        _state.highZ=true;_state.piEnabled=false;_state.piReset=true;_state.source=0;
        if(elapsed<relay) {_state.phase=OutputPhase::RelaySettling;return _state;}
        // Initialize at zero, release high-Z, then ramp the saved source value.
        _state.piEnabled=true;_state.piReset=false;_state.highZ=false;
        if(elapsed-relay<RampMs) {
            _state.phase=OutputPhase::Ramp;
            _state.source=_target*float(elapsed-relay)/RampMs;return _state;
        }
        _state.source=_target;
        if(elapsed-relay-RampMs<MeasureSettleMs) {_state.phase=OutputPhase::Settling;return _state;}
        _state.phase=OutputPhase::On;_state.voltageValid=_state.currentValid=true;
        return _state;
    }
    const OutputSignals& State() const {return _state;}
private:
    OutputSignals _state;
    bool _on=false,_started=false,_needsRelay=false;
    float _target=0;
    uint32_t _since=0;
};
}
