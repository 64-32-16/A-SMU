#pragma once
#include <stdint.h>
#include <math.h>
#include "../MeasurementSettings.h"
#include "../Trigger.h"
#include "../SweepSettings.h"
#include "OutputController.h"

namespace Hardware {
enum class Regulation : uint8_t { Off, CV, CC };
enum class Error : uint8_t { None, Unavailable, UnsupportedMode, InvalidConfiguration, NumericOverflow };
enum SampleFlags : uint8_t { OutputOn=1, VoltageOverrange=2, CurrentOverrange=4, VoltageInvalid=8, CurrentInvalid=16, OutputSettling=32 };
// Compact shared record: derived quantities never occupy buffer RAM.
struct Measurement {
    float Voltage=0, Current=0;
    uint32_t TimeMs=0;
    Regulation Mode=Regulation::Off;
    Error Fault=Error::None;
    uint8_t Flags=0;
    OutputPhase Output=OutputPhase::ZHigh;
    bool HasValidVoltage() const {return Fault==Error::None && !(Flags&VoltageInvalid) && isfinite(Voltage);}
    bool HasValidCurrent() const {return Fault==Error::None && !(Flags&CurrentInvalid) && isfinite(Current);}
    bool HasValidPair() const {return HasValidVoltage() && HasValidCurrent();}
    float GetPower() const {return HasValidPair()?Voltage*Current:NAN;}
    bool HasValidResistance() const {
        return HasValidPair() && fabsf(Current)>=1e-9f &&
               isfinite(Voltage/Current);
    }
    float GetResistance() const {return HasValidResistance()?Voltage/Current:0.0f;}
};
static_assert(sizeof(Measurement)==16,"Keep measurement buffers bounded");
struct Request {
    TriggerSettings trigger;
    SweepSettings sweep;
    uint32_t sweepId=0;
    bool sweepActive=false;
    uint8_t nplcProfile=MeasurementTiming::Default;
    float voltage=0, compliance=0;
    float voltageRange=5, currentRange=0.1f;
    bool output=false, voltageMode=true;
    OutputOffMode offMode=OutputOffMode::ZHigh;
};
enum class LoadType : uint8_t { Resistor, Open, Short, Diode };
struct SimulationSettings {
    LoadType load=LoadType::Resistor;
    double resistance=1000;
    double externalCurrent=0; // A injected INTO the output node, parallel to the load.
    uint8_t voltageRanges=3, currentRanges=15;
};
// Called by backends, never by GUI. Legacy test injection uses this same conversion.
inline Measurement MakeMeasurement(uint32_t time,float voltage,float current) {
    Measurement m; m.TimeMs=time;m.Voltage=voltage;m.Current=current;
    return m;
}
class Backend {
public:
    virtual ~Backend()=default;
    // The common HAL owns sequencing; backends only implement electrical I/O.
    void Apply(const Request& request) {
        // Open relays only after a distinct high-Z / PI-reset application.
        if(!request.output && request.offMode==OutputOffMode::RelayOff &&
           _output.State().outputRelay) {
            auto safe=_output.State();safe.highZ=true;safe.piEnabled=false;safe.piReset=true;
            safe.source=0;safe.voltageValid=safe.currentValid=false;
            ApplyOutputSignals(safe);
        }
        _request=request;_output.Request(request.output,request.offMode,request.voltage);
        ApplyOutputSignals(_output.State());
    }
    void Service(uint32_t now) {ApplyOutputSignals(_output.Advance(now));}
    bool Read(uint32_t now,Measurement& measurement) {
        Service(now);
        const auto& state=_output.State();
        measurement=Measurement();measurement.TimeMs=now;
        if(state.voltageValid || state.currentValid) {
            if(!ReadElectrical(now,measurement)) return false;
        }
        measurement.Output=state.phase;
        if(_request.output) measurement.Flags|=OutputOn;
        else measurement.Flags&=~OutputOn;
        if(!state.voltageValid) {measurement.Flags|=VoltageInvalid;measurement.Voltage=0;}
        if(!state.currentValid) {measurement.Flags|=CurrentInvalid;measurement.Current=0;}
        if(_request.output && state.phase!=OutputPhase::On) measurement.Flags|=OutputSettling;
        return true;
    }
    const OutputSignals& GetOutputSignals() const {return _output.State();}
protected:
    Request _request;
    OutputController _output;
    virtual void ApplyOutputSignals(const OutputSignals& signals)=0;
    virtual bool ReadElectrical(uint32_t now,Measurement& measurement)=0;
};
class SimulationBackend : public Backend {
public:
    // Illustrative internal node discharge only, not a measured hardware RC.
    static constexpr uint32_t InternalDischargeTimeMs=20;
    void Configure(const SimulationSettings& settings) {_settings=settings;}
private:
    void ApplyOutputSignals(const OutputSignals&) override {} // Ideal electrical model below.
    bool ReadElectrical(uint32_t now,Measurement& measurement) override;
    SimulationSettings _settings;
    double _internalVoltage=0;
    uint32_t _internalTimeMs=0;
    bool _internalDisconnected=false;
};
}
