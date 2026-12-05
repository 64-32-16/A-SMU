#include "System.h"

#include <math.h>

namespace
{
struct VoltageRangeDefinition { VoltageRange range; float maximum; const char* label; };
constexpr VoltageRangeDefinition kVoltageRanges[] = {
    {VoltageRange::Range5V, 5.0f, "5 V"},
    {VoltageRange::Range30V, 30.0f, "30 V"}
};
static_assert(sizeof(kVoltageRanges)/sizeof(kVoltageRanges[0]) == SystemClass::VoltageRangeCount,
              "Voltage range metadata must cover all GUI options");
struct CurrentRangeDefinition
{
    CurrentRange range;
    float maximum;
    const char* label;
};
// User-confirmed ranges, 2026-11-20; supersedes the stale I_Shunt note.
constexpr CurrentRangeDefinition kCurrentRanges[] = {
    {CurrentRange::Range10uA, 10e-6f, "10 uA"},
    {CurrentRange::Range1mA, 1e-3f, "1 mA"},
    {CurrentRange::Range100mA, 100e-3f, "100 mA"},
    {CurrentRange::Range1A, 1.0f, "1 A"}
};
static_assert(sizeof(kCurrentRanges) / sizeof(kCurrentRanges[0]) == SystemClass::CurrentRangeCount,
              "Current range metadata must cover all GUI options");
}

SystemClass::SystemClass()
{
    Reset();
}

void SystemClass::Reset()
{
    _eventLog.Reset();_errorBeepEnabled=true;_errorBeepPending=false;_hasErrorBeep=false;_lastErrorBeepMs=0;
    _communication=CommunicationStatus();
    _networkSettings=NetworkSettings();_networkDraft=_networkSettings;_networkGeneration=0;
    if(_acquisition) {_acquisition->Configure(false,Hardware::Request(),Hardware::SimulationSettings());_acquisition->Clear();}
    _acquisitionStats=Hardware::AcquisitionStats();
    if(_backend) {Hardware::Request off;_backend->Apply(off);}
    _uiSettings=UserInterfaceSettings();RegisterUserActivity(millis());
    _graphSettings=GraphSettings();
    _histogramSettings=HistogramSettings();
    _measureMode = MeasureMode::Voltage;
    _senseMode = SenseMode::Local;

    _voltageRangeMode = RangeMode::Manual;
    _voltageRange = VoltageRange::Range5V;
    _currentRangeMode = RangeMode::Manual;
    _currentRange = CurrentRange::Range100mA;
    _resistanceRange = ResistanceRange::Auto;
    _sourceMode = SourceMode::Voltage;
    _outputOffState = OutputOffState::ZHigh;
    _ovpSetting = OvpSetting::Off;
    _ocpSetting = OcpSetting::Off;
    _sweepSettings=SweepSettings();_sweepProgress=SweepProgress();_pollingSweep=Hardware::SweepController();
    ++_sweepCommandId;_manualCompleted=0;_acquisitionIdle=false;_sweepHistory=false;_savedSweepCount=0;

    _measureAutoUnit = true;
    _outputOn = false;
    _simulationEnabled = false;

    _measurement.Voltage = 0.0f;
    _measurement.Current = 0.0f;
    _voltageSetpoint = 0.0f;
    _currentSetpoint = 0.0f;
    _triggerSettings=TriggerSettings();_trigger=TriggerController();
    _nplcProfile=MeasurementTiming::Default;
    _simulationSettings=Hardware::SimulationSettings();
    _backend=nullptr;_measurement=Hardware::Measurement();
    _measurement.Fault=Hardware::Error::Unavailable;_hardwareDirty=true;

    Buffer.Reset();
}

bool SystemClass::SetBacklightPercent(unsigned percent) {
    if(percent<UserInterfaceSettings::MinBacklight || percent>UserInterfaceSettings::MaxBacklight) return false;
    _uiSettings.backlightPercent=percent;RegisterUserActivity(millis());return true;
}
bool SystemClass::SetDimmerMinutes(unsigned minutes) {
    if(minutes>UserInterfaceSettings::MaxDimmerMinutes) return false;
    _uiSettings.dimmerMinutes=minutes;RegisterUserActivity(millis());return true;
}
void SystemClass::UpdateUserInterface(uint32_t now) {
    if(_uiSettings.dimmerMinutes && uint32_t(now-_lastUserActivityMs)>=uint32_t(_uiSettings.dimmerMinutes)*60000u)
        _backlightDimmed=true;
}

bool SystemClass::SetNplcProfile(uint8_t index)
{
    if(IsSweepRunning()) return false;
    if(index>=MeasurementTiming::Count) return false;
    if(_triggerSettings.mode==TriggerMode::Timer && _triggerSettings.intervalUs<MeasurementTiming::PairTimeUs(index)) return false;
    _nplcProfile=index;
    return true;
}
bool SystemClass::SetTriggerMode(TriggerMode mode) {
    if(mode!=TriggerMode::Auto && mode!=TriggerMode::Manual && mode!=TriggerMode::Timer && mode!=TriggerMode::Sweep) return false;
    if(IsSweepRunning()) {
        if(mode==TriggerMode::Sweep) return true;
        AbortSweep();
    }
    _acquisitionIdle=false;
    if(mode==_triggerSettings.mode) return true;
    StopTrigger();_triggerSettings.mode=mode;
    if(mode==TriggerMode::Timer && _triggerSettings.intervalUs<MeasurementTiming::PairTimeUs(_nplcProfile))
        _triggerSettings.intervalUs=MeasurementTiming::PairTimeUs(_nplcProfile);
    return true;
}
bool SystemClass::SetTriggerIntervalUs(uint32_t interval) {
    if(IsSweepRunning()) return false;
    if(interval<MeasurementTiming::PairTimeUs(_nplcProfile) || interval>TriggerSettings::MaxIntervalUs) return false;
    if(interval!=_triggerSettings.intervalUs) {StopTrigger();_triggerSettings.intervalUs=interval;}
    return true;
}
bool SystemClass::StartTrigger() {
    if(IsSweepRunning()) return false;
    if(!_backend || _triggerSettings.mode!=TriggerMode::Timer) return false;
    _acquisitionIdle=false;
    if(!_triggerSettings.armed) {++_triggerSettings.generation;_triggerSettings.issued=0;_triggerSettings.armed=true;}
    return true;
}
void SystemClass::StopTrigger() {
    if(IsSweepRunning()) {AbortSweep();return;}
    _manualCompleted=0;
    _triggerSettings.armed=false;_triggerSettings.issued=0;++_triggerSettings.generation;
}
bool SystemClass::TriggerMeasurement() {
    if(IsSweepRunning()) return false;
    if(!_backend || _triggerSettings.mode!=TriggerMode::Manual || _triggerSettings.issued==UINT32_MAX) return false;
    _acquisitionIdle=false;++_triggerSettings.issued;return true;
}
void SystemClass::SetAcquisition(Hardware::Acquisition* acquisition) {
    AbortSweep();
    if(_acquisition) _acquisition->Configure(false,MakeHardwareRequest(),_simulationSettings);
    _acquisition=acquisition;_acquisitionStats=Hardware::AcquisitionStats();
    if(_acquisition) _acquisition->Clear();
    _hardwareDirty=true;
}
void SystemClass::Execute() {ExecuteAtTime(millis(),micros());}
void SystemClass::ExecuteAt(uint32_t now) {ExecuteAtTime(now,now*1000u);}
void SystemClass::ExecuteAtTime(uint32_t now,uint32_t nowUs)
{
    if(_acquisition) {
        const bool enabled=_backend==&_simulator;
        _acquisition->Configure(enabled,MakeHardwareRequest(),_simulationSettings);
        _hardwareDirty=false;
        if(enabled) {
            Hardware::Measurement sample;bool received=false;
            // Bounded draining; the worker never touches the history or GUI.
            for(unsigned i=0;i<Hardware::AcquisitionCore::Capacity && _acquisition->Read(sample);++i) {
                _measurement=sample;if(!_sweepHistory || IsSweepRunning()) Buffer.AddSample(sample);received=true;
            }
            if(received && !IsSweepRunning()) {
                AutoAdjustVoltageRangeForValue(fmaxf(fabsf(sample.Voltage),fabsf(_voltageSetpoint)));
                AutoAdjustCurrentRangeForValue(fmaxf(fabsf(sample.Current),fabsf(_currentSetpoint)));
                _acquisition->Configure(true,MakeHardwareRequest(),_simulationSettings);
            }
        }
        _acquisitionStats=_acquisition->Stats();
        if(_acquisitionStats.triggerGeneration==_triggerSettings.generation)
            _manualCompleted=_acquisitionStats.triggerCompleted;
        if(IsSweepRunning() && _acquisitionStats.sweep.commandId==_sweepCommandId) {
            _sweepProgress=_acquisitionStats.sweep;
            // Worker completion is not consumer completion: drain every published
            // point before changing the command (which invalidates pending data).
            if(Buffer.GetCount()<_sweepProgress.completed) _sweepProgress.state=SweepState::Running;
            if(_sweepProgress.state!=SweepState::Running) FinishSweep();
        }
        if(enabled) return;
    }
    // Polling never invents missed samples after slow rendering. Real backends
    // own ADC timing and return false until a complete U/I pair is available.
    const bool dirty=_hardwareDirty;_hardwareDirty=false;
    if(!_backend) {
        _measurement=Hardware::Measurement();_measurement.TimeMs=now;
        _measurement.Fault=Hardware::Error::Unavailable;
        _measurement.Voltage=_measurement.Current=0;return;
    }
    _simulator.Configure(_simulationSettings);
    if(IsSweepRunning()) {
        Hardware::Measurement point;
        if(_pollingSweep.Step(*_backend,MakeHardwareRequest(),now,nowUs,point)) {_measurement=point;Buffer.AddSample(point);}
        _sweepProgress=_pollingSweep.Progress();
        if(!IsSweepRunning()) FinishSweep();
        return;
    }
    _backend->Apply(MakeHardwareRequest());
    _backend->Service(now);
    _trigger.Configure(MakeHardwareRequest().trigger,nowUs,MeasurementTiming::PairTimeUs(_nplcProfile));
    uint32_t missed=0;
    // Preserve the legacy immediate AUTO refresh after a setpoint change.
    if(!(_triggerSettings.mode==TriggerMode::Auto && dirty && !_acquisitionIdle) && !_trigger.Due(nowUs,missed)) return;
    Hardware::Measurement sample;
    if(!_backend->Read(now,sample)) return;
    // Legacy polling AUTO schedules from the last actual reading; the worker
    // and TIMER keep their deadline grid. This also avoids early reads after wrap.
    if((sample.Flags&Hardware::OutputSettling) && MakeHardwareRequest().trigger.mode!=TriggerMode::Auto) {
        _measurement=sample;return;
    }
    _trigger.Complete(nowUs,_triggerSettings.mode!=TriggerMode::Auto);
    _manualCompleted=_trigger.Completed();
    // Auto range uses the actual shared measurement; it never changes compliance.
    AutoAdjustVoltageRangeForValue(fmaxf(fabsf(sample.Voltage),fabsf(_voltageSetpoint)));
    AutoAdjustCurrentRangeForValue(fmaxf(fabsf(sample.Current),fabsf(_currentSetpoint)));
    // The ideal simulator can immediately re-evaluate after an auto-range change.
    // A real ADC must retain its first completed sample and use the new range next cycle.
    if(_backend==&_simulator && _triggerSettings.mode==TriggerMode::Auto) {_backend->Apply(MakeHardwareRequest());_backend->Read(now,sample);}
    _measurement=sample;
    if(!_sweepHistory) Buffer.AddSample(sample);
}
Hardware::Request SystemClass::MakeHardwareRequest() const
{
    Hardware::Request request;
    request.trigger=_triggerSettings;request.trigger.suspended=_acquisitionIdle;
    // OFF monitoring and retained sweep history still need fresh live readings.
    // This never starts a sweep and never appends to preserved sweep results.
    if(!_outputOn || (_sweepHistory && !IsSweepRunning() && (_acquisitionIdle || _triggerSettings.mode==TriggerMode::Sweep))) {
        request.trigger.mode=TriggerMode::Auto;request.trigger.suspended=false;
    }
    request.offMode=_outputOffState;
    request.nplcProfile=_nplcProfile;
    // Translate the active signed source and unsigned limit to the physical pair.
    // Analog MIN/MAX always receives a signed voltage and a positive current bound.
    request.voltage=_sourceMode==SourceMode::Voltage?_voltageSetpoint:
        copysignf(fabsf(_voltageSetpoint),_currentSetpoint);
    request.compliance=fabsf(_currentSetpoint);
    request.voltageRange=GetVoltageRangeMax(_voltageRange);request.currentRange=GetCurrentRangeMax(_currentRange);
    request.output=_outputOn;request.voltageMode=true;
    if(IsSweepRunning()) {
        request.sweep=_sweepSettings;request.sweepActive=true;request.sweepId=_sweepCommandId;
        request.voltage=_sweepSettings.start;
        request.compliance=_sweepSettings.voltageMode?GetCurrentLimitValue():GetVoltageLimitValue();
        request.voltageMode=_sweepSettings.voltageMode;request.output=true;
        request.voltageRange=_sweepVoltageRange;request.currentRange=_sweepCurrentRange;
    }
    if(!CanEnableOutput()) {request.output=false;request.sweepActive=false;}
    return request;
}

MeasureMode SystemClass::GetMeasureMode() const
{
    return _measureMode;
}

void SystemClass::SetMeasureMode(MeasureMode mode)
{
    if(IsSweepRunning()) return;
    _measureMode = mode;

    if (_measureMode == MeasureMode::Resistance)
    {
        ApplyResolvedResistanceRange(
            _resistanceRange == ResistanceRange::Auto ? ResolveAutoResistanceRange() : _resistanceRange);
    }
}

SenseMode SystemClass::GetSenseMode() const
{
    return _senseMode;
}

void SystemClass::SetSenseMode(SenseMode mode)
{
    _senseMode = mode;
}

RangeMode SystemClass::GetVoltageRangeMode() const
{
    return _voltageRangeMode;
}

void SystemClass::SetVoltageRangeMode(RangeMode mode)
{
    if(IsSweepRunning()) return;
    _hardwareDirty=true;
    _voltageRangeMode = mode;
    if (_voltageRangeMode == RangeMode::Auto)
    {
        RecalculateAutoVoltageRange();
    }
}

VoltageRange SystemClass::GetVoltageRange() const
{
    return _voltageRange;
}

void SystemClass::SetVoltageRange(VoltageRange range)
{
    if(IsSweepRunning()) return;
    if(!IsVoltageRangeAvailable(range)) return;
    _hardwareDirty=true;
    _voltageRange = range;
    if (_voltageRangeMode == RangeMode::Auto)
    {
        RecalculateAutoVoltageRange();
    }

    if (_voltageSetpoint < GetVoltageSourceMin() ||
        _voltageSetpoint > GetVoltageSourceMax())
    {
        _voltageSetpoint = 0.0f;
    }
}

RangeMode SystemClass::GetCurrentRangeMode() const
{
    return _currentRangeMode;
}

void SystemClass::SetCurrentRangeMode(RangeMode mode)
{
    if(IsSweepRunning()) return;
    _hardwareDirty=true;
    _currentRangeMode = mode;
    if (_currentRangeMode == RangeMode::Auto)
    {
        RecalculateAutoCurrentRange();
    }
}

CurrentRange SystemClass::GetCurrentRange() const
{
    return _currentRange;
}

void SystemClass::SetCurrentRange(CurrentRange range)
{
    if(IsSweepRunning()) return;
    if(!IsCurrentRangeAvailable(range)) return;
    _hardwareDirty=true;
    _currentRange = range;
    if (_currentRangeMode == RangeMode::Auto)
    {
        RecalculateAutoCurrentRange();
    }

    if (_currentSetpoint < GetCurrentSourceMin() ||
        _currentSetpoint > GetCurrentSourceMax())
    {
        _currentSetpoint = 0.0f;
    }
}

ResistanceRange SystemClass::GetResistanceRange() const
{
    return _resistanceRange;
}

void SystemClass::SetResistanceRange(ResistanceRange range)
{
    if(IsSweepRunning()) return;
    _hardwareDirty=true;
    _resistanceRange = range;
    ApplyResolvedResistanceRange(
        _resistanceRange == ResistanceRange::Auto ? ResolveAutoResistanceRange() : _resistanceRange);
}

SourceMode SystemClass::GetSourceMode() const
{
    return _sourceMode;
}

void SystemClass::SetSourceMode(SourceMode mode)
{
    if(IsSweepRunning() || mode==_sourceMode) return;
    if(mode!=SourceMode::Voltage && mode!=SourceMode::Current) return;
    // Preserve magnitudes and the old active source polarity, including signed zero.
    // Do not use range-validating setters: an existing limit may exceed a measure range.
    if(mode==SourceMode::Current)
        _currentSetpoint=copysignf(fabsf(_currentSetpoint),_voltageSetpoint);
    else
        _voltageSetpoint=copysignf(fabsf(_voltageSetpoint),_currentSetpoint);
    // The resolved hardware pair is unchanged; no acquisition restart is needed.
    _sourceMode = mode;
}

OutputOffState SystemClass::GetOutputOffState() const
{
    return _outputOffState;
}

void SystemClass::SetOutputOffState(OutputOffState state)
{
    if(IsSweepRunning()) return;
    if(state!=OutputOffState::Zero && state!=OutputOffState::ZHigh && state!=OutputOffState::RelayOff) return;
    if(_outputOffState==state) return;
    _outputOffState = state;_hardwareDirty=true;
    // OFF mode changes keep the last actual reading until the next ADC sample.
}

OvpSetting SystemClass::GetOvpSetting() const
{
    return _ovpSetting;
}

void SystemClass::SetOvpSetting(OvpSetting setting)
{
    _ovpSetting = setting;
}

OcpSetting SystemClass::GetOcpSetting() const
{
    return _ocpSetting;
}

void SystemClass::SetOcpSetting(OcpSetting setting)
{
    _ocpSetting = setting;
}

bool SystemClass::GetSweepEnabled() const
{
    return IsSweepRunning();
}

void SystemClass::SetSweepEnabled(bool enabled)
{
    if(enabled) StartSweep();else AbortSweep();
}

bool SystemClass::GetMeasureAutoUnit() const
{
    return _measureAutoUnit;
}

void SystemClass::SetMeasureAutoUnit(bool enabled)
{
    _measureAutoUnit = enabled;
}

bool SystemClass::GetOutputOn() const
{
    return _outputOn;
}

void SystemClass::BeginBoot() {
    _bootManager.Begin();SetOutputOn(false);
}
void SystemClass::ReportBootCheck(BootManager::Component item,BootManager::Result result) {
    const bool hadError=_bootManager.HasError();
    const auto previous=_bootManager.GetResult(item);
    _bootManager.Report(item,result);
    if(!hadError && _bootManager.HasError()) LogEvent(EventCode::BootOutputLocked);
    else if(result==BootManager::Result::Warning && previous!=result) LogEvent(EventCode::BootWarning);
    if(!CanEnableOutput()) SetOutputOn(false);
}

void SystemClass::SetOutputOn(bool enabled)
{
    if(enabled && !CanEnableOutput()) return;
    if(IsSweepRunning()) {if(!enabled) AbortSweep();return;}
    _outputOn = enabled && _backend!=nullptr;
    if(_outputOn) {
        ResumeLiveHistory();
        _acquisitionIdle=false;
        if(_triggerSettings.mode==TriggerMode::Sweep) SetTriggerMode(TriggerMode::Auto);
    }
    if(_outputOn) InvalidateLiveMeasurement();
    _hardwareDirty=true;
    // Publish immediately so OFF followed by ON in one SCPI burst cannot erase
    // the mandatory OFF transition before the next Execute()/worker iteration.
    if(_acquisition) _acquisition->Configure(_backend==&_simulator,MakeHardwareRequest(),_simulationSettings);
    else if(_backend) _backend->Apply(MakeHardwareRequest());
}

bool SystemClass::GetSimulationEnabled() const
{
    return _simulationEnabled;
}

void SystemClass::SetSimulationEnabled(bool enabled)
{
    if(enabled==_simulationEnabled) return;
    AbortSweep();
    // Disable the previous backend before changing ownership; no real driver yet.
    _outputOn=false;
    if(_backend) _backend->Apply(MakeHardwareRequest());
    StopTrigger();
    _backend=nullptr;_simulationEnabled=enabled;
    _measurement=Hardware::Measurement();_measurement.Voltage=_measurement.Current=0;
    if(enabled) {_backend=&_simulator;SetOutputOn(true);}
    else _measurement.Fault=Hardware::Error::Unavailable;
    _hardwareDirty=true;
    Execute();
}

float SystemClass::GetVoltage() const
{
    return _measurement.Voltage;
}

void SystemClass::SetVoltage(float value)
{
    _measurement.Voltage = value;
    AutoAdjustVoltageRangeForValue(value);
}

float SystemClass::GetCurrent() const
{
    return _measurement.Current;
}

void SystemClass::SetCurrent(float value)
{
    _measurement.Current = value;
    RecalculateAutoCurrentRange();
}

float SystemClass::GetResistance() const
{
    return _measurement.GetResistance();
}


float SystemClass::GetPower() const
{
    return _measurement.GetPower();
}


float SystemClass::GetVoltageSourceValue() const
{
    return _voltageSetpoint;
}

void SystemClass::SetVoltageSourceValue(float value)
{
    if(IsSweepRunning()) return;
    if(!isfinite(value)) return;
    _hardwareDirty=true;
    if (value < GetVoltageSourceMin() || value > GetVoltageSourceMax())
    {
        return;
    }

    AutoAdjustVoltageRangeForValue(value);
    _voltageSetpoint = value;
}

float SystemClass::GetVoltageSourceMin() const
{
    return -GetVoltageSourceMax();
}

float SystemClass::GetVoltageSourceMax() const
{
    if (_voltageRangeMode == RangeMode::Auto)
    {
        return IsVoltageRangeAvailable(VoltageRange::Range30V)?30.0f:5.0f;
    }

    switch (_voltageRange)
    {
        case VoltageRange::Range5V:
            return GetVoltageRangeMax(VoltageRange::Range5V);
        case VoltageRange::Range30V:
        default:
            return IsVoltageRangeAvailable(VoltageRange::Range30V)?30.0f:5.0f;
    }
}

float SystemClass::GetVoltageLimitValue() const
{
    return fabsf(_voltageSetpoint);
}

void SystemClass::SetVoltageLimitValue(float value)
{
    if(IsSweepRunning()) return;
    if(!isfinite(value)) return;
    _hardwareDirty=true;
    if (value < GetVoltageLimitMin() || value > GetVoltageLimitMax())
    {
        return;
    }

    AutoAdjustVoltageRangeForValue(value);
    _voltageSetpoint = copysignf(value,_voltageSetpoint);
}

float SystemClass::GetVoltageLimitMin() const
{
    return 0.0f;
}

float SystemClass::GetVoltageLimitMax() const
{
    if (_voltageRangeMode == RangeMode::Auto)
    {
        return IsVoltageRangeAvailable(VoltageRange::Range30V)?30.0f:5.0f;
    }

    switch (_voltageRange)
    {
        case VoltageRange::Range5V:
            return GetVoltageRangeMax(VoltageRange::Range5V);
        case VoltageRange::Range30V:
        default:
            return IsVoltageRangeAvailable(VoltageRange::Range30V)?30.0f:5.0f;
    }
}

float SystemClass::GetCurrentSourceValue() const
{
    return _currentSetpoint;
}

void SystemClass::SetCurrentSourceValue(float value)
{
    if(IsSweepRunning()) return;
    if(!isfinite(value)) return;
    _hardwareDirty=true;
    if (value < GetCurrentSourceMin() || value > GetCurrentSourceMax())
    {
        return;
    }

    _currentSetpoint = value;
    RecalculateAutoCurrentRange();
}

float SystemClass::GetCurrentSourceMin() const
{
    return -GetCurrentSourceMax();
}

float SystemClass::GetCurrentSourceMax() const
{
    if (_currentRangeMode == RangeMode::Auto)
    {
        for(int i=CurrentRangeCount-1;i>=0;--i)
            if(IsCurrentRangeAvailable(GetCurrentRangeAt(i))) return GetCurrentRangeMax(GetCurrentRangeAt(i));
        return 0;
    }

    return GetCurrentRangeMax(_currentRange);
}

float SystemClass::GetCurrentLimitValue() const
{
    return fabsf(_currentSetpoint);
}

void SystemClass::SetCurrentLimitValue(float value)
{
    if(IsSweepRunning()) return;
    if(!isfinite(value)) return;
    _hardwareDirty=true;
    if (value < GetCurrentLimitMin() || value > GetCurrentLimitMax())
    {
        return;
    }

    _currentSetpoint = copysignf(value,_currentSetpoint);
    RecalculateAutoCurrentRange();
}

float SystemClass::GetCurrentLimitMin() const
{
    return 0.0f;
}

float SystemClass::GetCurrentLimitMax() const {return GetCurrentSourceMax();}

const char* SystemClass::GetMeasureModeText() const
{
    switch (_measureMode)
    {
        case MeasureMode::Voltage: return "VOLT";
        case MeasureMode::Current: return "CURR";
        case MeasureMode::Resistance: return "RES";
        case MeasureMode::Power: return "POWER";
        default: return "--";
    }
}

const char* SystemClass::GetSenseModeText() const
{
    switch (_senseMode)
    {
        case SenseMode::Local: return "LOCAL";
        case SenseMode::Remote: return "REMOTE";
        default: return "--";
    }
}

const char* SystemClass::GetRangeText() const
{
    switch (_measureMode)
    {
        case MeasureMode::Voltage:
            return GetVoltageRangeText();

        case MeasureMode::Current:
            return GetCurrentRangeText();

        case MeasureMode::Resistance:
            return GetResistanceRangeText();

        case MeasureMode::Power:
            return "AUTO";

        default:
            return "--";
    }
}

const char* SystemClass::GetVoltageRangeText() const
{
    return GetVoltageRangeText(_voltageRange);
}
VoltageRange SystemClass::GetVoltageRangeAt(uint8_t index)
{
    return kVoltageRanges[index < VoltageRangeCount ? index : 0].range;
}
const char* SystemClass::GetVoltageRangeText(VoltageRange range)
{
    for (const auto& definition : kVoltageRanges)
        if (definition.range == range) return definition.label;
    return "--";
}

CurrentRange SystemClass::GetCurrentRangeAt(uint8_t index)
{
    return kCurrentRanges[index < CurrentRangeCount ? index : 0].range;
}

const char* SystemClass::GetCurrentRangeText(CurrentRange range)
{
    for (const auto& definition : kCurrentRanges)
    {
        if (definition.range == range) return definition.label;
    }
    return "--";
}

const char* SystemClass::GetCurrentRangeText() const
{
    return GetCurrentRangeText(_currentRange);
}

const char* SystemClass::GetResistanceRangeText() const
{
    switch (_resistanceRange)
    {
        case ResistanceRange::Auto: return "AUTO";
        case ResistanceRange::Range10Ohm: return "10 Ohm";
        case ResistanceRange::Range100Ohm: return "100 Ohm";
        case ResistanceRange::Range1kOhm: return "1 kOhm";
        case ResistanceRange::Range100kOhm: return "100 kOhm";
        default: return "--";
    }
}

const char* SystemClass::GetOutputOffStateText() const
{
    switch (_outputOffState)
    {
        case OutputOffState::ZHigh: return "Z_HIGH";
        case OutputOffState::RelayOff: return "RELAY_OFF";
        case OutputOffState::Zero: return "ZERO";
        default: return "--";
    }
}

const char* SystemClass::GetOvpSettingText() const
{
    switch (_ovpSetting)
    {
        case OvpSetting::Off: return "OVP Off";
        case OvpSetting::Range5V: return "OVP 5 V";
        case OvpSetting::Range30V: return "OVP 30 V";
        default: return "--";
    }
}

const char* SystemClass::GetOcpSettingText() const
{
    switch (_ocpSetting)
    {
        case OcpSetting::Off: return "OCP Off";
        case OcpSetting::Range100mA: return "OCP 100 mA";
        case OcpSetting::Range1A: return "OCP 1 A";
        default: return "--";
    }
}

const char* SystemClass::GetSweepSettingText() const
{
    return IsSweepRunning() ? "Sweep On" : "Sweep Off";
}

void SystemClass::ApplyResolvedResistanceRange(ResistanceRange range)
{
    const auto vr=range==ResistanceRange::Range100kOhm?VoltageRange::Range30V:VoltageRange::Range5V;
    const auto ir=(range==ResistanceRange::Range10Ohm || range==ResistanceRange::Range100Ohm)?CurrentRange::Range100mA:CurrentRange::Range1mA;
    if(!IsVoltageRangeAvailable(vr) || !IsCurrentRangeAvailable(ir)) return;
    _hardwareDirty=true;
    _sourceMode = SourceMode::Voltage;
    _voltageRangeMode = RangeMode::Manual;
    _currentRangeMode = RangeMode::Manual;

    switch (range)
    {
        case ResistanceRange::Range10Ohm:
            _voltageRange = VoltageRange::Range5V;
            _currentRange = CurrentRange::Range100mA;
            _voltageSetpoint = 1.0f;
            _currentSetpoint = 0.1f;
            break;

        case ResistanceRange::Range100Ohm:
            _voltageRange = VoltageRange::Range5V;
            _currentRange = CurrentRange::Range100mA;
            _voltageSetpoint = 1.0f;
            _currentSetpoint = 0.01f;
            break;

        case ResistanceRange::Range1kOhm:
            _voltageRange = VoltageRange::Range5V;
            _currentRange = CurrentRange::Range1mA;
            _voltageSetpoint = 1.0f;
            _currentSetpoint = 0.001f;
            break;

        case ResistanceRange::Range100kOhm:
        default:
            _voltageRange = VoltageRange::Range30V;
            _currentRange = CurrentRange::Range1mA;
            _voltageSetpoint = 10.0f;
            _currentSetpoint = 0.0001f;
            break;
    }
}

ResistanceRange SystemClass::ResolveAutoResistanceRange() const
{
    const float absResistance = (_measurement.GetResistance() < 0.0f) ? -_measurement.GetResistance() : _measurement.GetResistance();

    if (absResistance <= 12.0f)
    {
        return ResistanceRange::Range10Ohm;
    }

    if (absResistance <= 120.0f)
    {
        return ResistanceRange::Range100Ohm;
    }

    if (absResistance <= 1200.0f)
    {
        return ResistanceRange::Range1kOhm;
    }

    return ResistanceRange::Range100kOhm;
}


void SystemClass::AutoAdjustVoltageRangeForValue(float value)
{
    if (_voltageRangeMode != RangeMode::Auto)
    {
        return;
    }

    const VoltageRange range = IsVoltageRangeAvailable(VoltageRange::Range5V) &&
        (fabsf(value)<=5 || !IsVoltageRangeAvailable(VoltageRange::Range30V))
        ? VoltageRange::Range5V : VoltageRange::Range30V;

    if (_voltageRange != range)
    {
        _voltageRange = range;
    }
}

void SystemClass::AutoAdjustCurrentRangeForValue(float value)
{
    if (_currentRangeMode != RangeMode::Auto)
    {
        return;
    }

    CurrentRange range = CurrentRange::Range1A;
    for (const auto& definition : kCurrentRanges)
    {
        if (!IsCurrentRangeAvailable(definition.range)) continue;
        range=definition.range;
        if (fabsf(value) <= definition.maximum)
        {
            range = definition.range;
            break;
        }
    }
    _currentRange = range;
}

void SystemClass::RecalculateAutoVoltageRange()
{
    if (_voltageRangeMode != RangeMode::Auto)
    {
        return;
    }

    const float maxValue = fmaxf(fabsf(_measurement.Voltage), fabsf(_voltageSetpoint));
    AutoAdjustVoltageRangeForValue(maxValue);
}

void SystemClass::RecalculateAutoCurrentRange()
{
    if (_currentRangeMode != RangeMode::Auto)
    {
        return;
    }

    const float maxValue = fmaxf(fabsf(_measurement.Current), fabsf(_currentSetpoint));
    AutoAdjustCurrentRangeForValue(maxValue);
}

float SystemClass::GetVoltageRangeMax(VoltageRange range) const
{
    for (const auto& definition : kVoltageRanges)
        if (definition.range == range) return definition.maximum;
    return kVoltageRanges[VoltageRangeCount-1].maximum;
}

float SystemClass::GetCurrentRangeMax(CurrentRange range) const
{
    for (const auto& definition : kCurrentRanges)
    {
        if (definition.range == range) return definition.maximum;
    }
    return 0.0f;
}

SystemClass System;

BufferStatistics SystemClass::GetMeasurementStatistics() const
{
    switch (GetMeasureMode())
    {
        case MeasureMode::Voltage: return Buffer.GetStatistics(BufferQuantity::Voltage);
        case MeasureMode::Current: return Buffer.GetStatistics(BufferQuantity::Current);
        case MeasureMode::Power: return Buffer.GetStatistics(BufferQuantity::Power);
        case MeasureMode::Resistance: return Buffer.GetStatistics(BufferQuantity::Resistance);
        default: return BufferStatistics{};
    }
}

void SystemClass::ClearMeasurementBuffer()
{
    ClearMeasurementHistory(false);
}

void SystemClass::ClearMeasurementHistory(bool preserveTimeOrigin)
{
    AbortSweep();_sweepHistory=false;_savedSweepCount=0;_sweepProgress=SweepProgress();
    if(_acquisition) _acquisition->Clear();
    _acquisitionStats=Hardware::AcquisitionStats();
    Buffer.Reset(preserveTimeOrigin);
}

bool SystemClass::SetIVGraphStyle(GraphStyle style)
{
    if(style!=GraphStyle::Lines && style!=GraphStyle::Points && style!=GraphStyle::Both) return false;
    _graphSettings.ivStyle=style;return true;
}

bool SystemClass::SetGraphStyle(GraphStyle style)
{
    if(style!=GraphStyle::Lines && style!=GraphStyle::Points && style!=GraphStyle::Both) return false;
    _graphSettings.style=style;return true;
}

bool SystemClass::SetHistogramSettings(const HistogramSettings& settings)
{
    if(!ValidHistogramSettings(settings)) return false;
    _histogramSettings=settings;return true;
}

bool SystemClass::IsVoltageRangeAvailable(VoltageRange range) const {
    const auto i=static_cast<unsigned>(range);return i<2 && (_simulationSettings.voltageRanges&(1u<<i));
}
bool SystemClass::IsCurrentRangeAvailable(CurrentRange range) const {
    const auto i=static_cast<unsigned>(range);return i<4 && (_simulationSettings.currentRanges&(1u<<i));
}
bool SystemClass::SetVoltageRangeAvailable(VoltageRange range,bool enabled) {
    if(IsSweepRunning()) return false;
    const auto i=static_cast<unsigned>(range);if(i>=2 || (!enabled && range==_voltageRange)) return false;
    if(enabled) _simulationSettings.voltageRanges|=1u<<i;else _simulationSettings.voltageRanges&=~(1u<<i);
    _hardwareDirty=true;return true;
}
bool SystemClass::SetCurrentRangeAvailable(CurrentRange range,bool enabled) {
    if(IsSweepRunning()) return false;
    const auto i=static_cast<unsigned>(range);if(i>=4 || (!enabled && range==_currentRange)) return false;
    if(enabled) _simulationSettings.currentRanges|=1u<<i;else _simulationSettings.currentRanges&=~(1u<<i);
    _hardwareDirty=true;return true;
}
bool SystemClass::SetSimulationLoad(Hardware::LoadType load) {
    if(IsSweepRunning()) return false;
    if(static_cast<unsigned>(load)>static_cast<unsigned>(Hardware::LoadType::Diode)) return false;
    _simulationSettings.load=load;_hardwareDirty=true;return true;
}
bool SystemClass::SetSimulationResistance(double ohms) {
    if(IsSweepRunning()) return false;
    if(!isfinite(ohms) || ohms<=0) return false;
    _simulationSettings.resistance=ohms;_hardwareDirty=true;return true;
}
const char* SystemClass::GetBackendText() const {return _simulationEnabled?"SIM":"NO HW";}
const char* SystemClass::GetHardwareStatusText() const {
    if(_bootManager.HasError()) return "BOOT ERROR";
    if(!CanEnableOutput()) return "BOOTING";
    switch(_measurement.Fault) {
        case Hardware::Error::Unavailable:return "NO HARDWARE";
        case Hardware::Error::UnsupportedMode:return "MODE UNSUPPORTED";
        case Hardware::Error::InvalidConfiguration:return "CONFIG ERROR";
        case Hardware::Error::NumericOverflow:return "NUMERIC ERROR";
        default:break;
    }
    if(!_outputOn) {
        switch(_outputOffState) {
            case OutputOffState::Zero:return "OFF ZERO";
            case OutputOffState::RelayOff:return "OFF RELAY INT";
            default:return "OFF Z_HIGH";
        }
    }
    if(_measurement.Flags&Hardware::OutputSettling) return "SETTLING";
    if(_acquisitionStats.queueOverruns || _acquisitionStats.missedDeadlines) return "ACQ OVERRUN";
    if(_measurement.Flags&(Hardware::VoltageOverrange|Hardware::CurrentOverrange)) return "OVERRANGE";
    if(!(_measurement.Flags&Hardware::OutputOn)) return "OUTPUT OFF";
    return _measurement.Mode==Hardware::Regulation::CC?"CC":"CV";
}


bool SystemClass::SetSweepSettings(const SweepSettings& s) {
    if(IsSweepRunning() || !isfinite(s.start) || !isfinite(s.end) ||
       s.points<2 || s.points>BufferClass::Capacity || s.settlingUs>SweepSettings::MaxSettlingUs) return false;
    const float maximum=s.voltageMode?GetVoltageSourceMax():GetCurrentSourceMax();
    if(fabsf(s.start)>maximum || fabsf(s.end)>maximum) return false;
    _sweepSettings=s;return true;
}
bool SystemClass::StartSweep() {
    if(!CanEnableOutput() || !_backend || IsSweepRunning() || !SetSweepSettings(_sweepSettings)) return false;
    ClearMeasurementHistory(true);StopTrigger();_triggerSettings.mode=TriggerMode::Sweep;_acquisitionIdle=true;
    _sweepVoltageRange=GetVoltageRangeMax(_voltageRange);_sweepCurrentRange=GetCurrentRangeMax(_currentRange);
    const float span=fmaxf(fabsf(_sweepSettings.start),fabsf(_sweepSettings.end));
    const float voltage=_sweepSettings.voltageMode?span:GetVoltageLimitValue();
    const float current=_sweepSettings.voltageMode?GetCurrentLimitValue():span;
    if(_voltageRangeMode==RangeMode::Auto) {
        for(const auto& r:kVoltageRanges) if(IsVoltageRangeAvailable(r.range)) {
            _sweepVoltageRange=r.maximum;if(voltage<=r.maximum) break;
        }
    }
    if(_currentRangeMode==RangeMode::Auto) {
        for(const auto& r:kCurrentRanges) if(IsCurrentRangeAvailable(r.range)) {
            _sweepCurrentRange=r.maximum;if(current<=r.maximum) break;
        }
    }
    _sweepProgress=SweepProgress();_sweepProgress.commandId=++_sweepCommandId;
    _sweepProgress.state=SweepState::Running;_sweepProgress.setpoint=_sweepSettings.start;
    _sweepHistory=true;_outputOn=true;_hardwareDirty=true;
    InvalidateLiveMeasurement();
    if(_acquisition) _acquisition->Configure(_backend==&_simulator,MakeHardwareRequest(),_simulationSettings);
    return true;
}
void SystemClass::AbortSweep() {
    if(!IsSweepRunning()) return;
    // Keep all already queued points. The revision barrier then cancels in-flight work.
    if(_acquisition) {
        Hardware::Measurement sample;
        for(unsigned i=0;i<Hardware::AcquisitionCore::Capacity && _acquisition->Read(sample);++i) {
            _measurement=sample;Buffer.AddSample(sample);
        }
    }
    _sweepProgress.completed=Buffer.GetCount();_sweepProgress.state=SweepState::Aborted;
    FinishSweep();
}
const char* SystemClass::GetAcquisitionStatusText() const {
    if(!_backend) return "IDLE";
    if(IsSweepRunning()) return "RUN";
    if(_acquisitionIdle || _triggerSettings.mode==TriggerMode::Sweep) return "IDLE";
    if(_triggerSettings.mode==TriggerMode::Auto) return "CONT";
    if(_triggerSettings.mode==TriggerMode::Timer) return _triggerSettings.armed?"RUN":"IDLE";
    return _triggerSettings.issued>_manualCompleted?"RUN":"WAIT";
}

void SystemClass::InvalidateLiveMeasurement() {
    _measurement=Hardware::Measurement();
    _measurement.Flags=Hardware::VoltageInvalid|Hardware::CurrentInvalid;
    if(_outputOn) _measurement.Flags|=Hardware::OutputOn|Hardware::OutputSettling;
    if(!_backend) _measurement.Fault=Hardware::Error::Unavailable;
}
void SystemClass::ResumeLiveHistory() {
    if(!_sweepHistory) return;
    const auto samples=Buffer.View();
    _savedSweepCount=samples.Count();
    for(uint16_t i=0;i<_savedSweepCount;++i) _savedSweep[i]=samples[i];
    _sweepHistory=false;
    // Reject queued OFF readings and in-flight work, but retain the time origin
    // and existing samples. Live readings continue on the same elapsed-time axis.
    if(_acquisition) _acquisition->Clear();
}

void SystemClass::FinishSweep() {
    _outputOn=false;_acquisitionIdle=true;_hardwareDirty=true;
    // Keep the last measured pair until a fresh OFF reading arrives. OFF is
    // not a measurement failure; do not manufacture zeros or invalid flags.
    // Manual source/range/compliance settings were never overwritten by the sweep.
    // Restore them now while retaining output OFF and the sole history buffer.
    if(_acquisition) _acquisition->Configure(_backend==&_simulator,MakeHardwareRequest(),_simulationSettings);
    else if(_backend) _backend->Apply(MakeHardwareRequest());
}
bool SystemClass::SetSimulationExternalCurrent(double amps) {
    if(IsSweepRunning() || !isfinite(amps) || fabs(amps)>GetCurrentRangeMax(GetCurrentRangeAt(CurrentRangeCount-1))) return false;
    _simulationSettings.externalCurrent=amps;_hardwareDirty=true;return true;
}
