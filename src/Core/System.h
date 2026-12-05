#ifndef _SYSTEM_H_INCLUDED
#define _SYSTEM_H_INCLUDED

#include <Arduino.h>
#include "Buffer.h"
#include "BootManager.h"
#include "SettingsPersistence.h"
#include "GraphSettings.h"
#include "NetworkSettings.h"
#include "EventLog.h"
#include "Histogram.h"
#include "MeasurementSettings.h"
#include "UserInterfaceSettings.h"
#include "Hardware/Acquisition.h"

enum class MeasureMode : uint8_t
{
    Voltage,
    Current,
    Resistance,
    Power
};

enum class SenseMode : uint8_t
{
    Local,
    Remote
};

enum class RangeMode : uint8_t
{
    Auto,
    Manual
};

enum class VoltageRange : uint8_t
{
    Range5V,
    Range30V
};

enum class CurrentRange : uint8_t
{
    Range10uA,
    Range1mA,
    Range100mA,
    Range1A
};

enum class ResistanceRange : uint8_t
{
    Auto,
    Range10Ohm,
    Range100Ohm,
    Range1kOhm,
    Range100kOhm
};

enum class SourceMode : uint8_t
{
    Voltage,
    Current
};

using OutputOffState = Hardware::OutputOffMode;

enum class OvpSetting : uint8_t
{
    Off,
    Range5V,
    Range30V
};

enum class OcpSetting : uint8_t
{
    Off,
    Range100mA,
    Range1A
};

struct CommunicationStatus {
    bool initialized=false;
    bool linkOn=false;
    bool listening=false;
    bool clientConnected=false;
    char ip[16]={};
    char mac[18]={};
};

class SystemClass
{
public:
    static constexpr uint32_t ErrorBeepIntervalMs=1000;
    const EventLog& GetEventLog() const {return _eventLog;}
    void ClearEventLog() {_eventLog.Clear();}
    void LogEvent(EventCode code) {
        _eventLog.Add(code,millis());
        if(GetEventDefinition(code).severity==EventSeverity::Error && _errorBeepEnabled) _errorBeepPending=true;
    }
    bool IsErrorBeepEnabled() const {return _errorBeepEnabled;}
    void SetErrorBeepEnabled(bool enabled) {_errorBeepEnabled=enabled;if(!enabled) _errorBeepPending=false;}
    bool ConsumeErrorBeep(uint32_t now) {
        _eventLog.ObserveTime(now);
        const bool requested=_errorBeepPending;_errorBeepPending=false;
        if(!requested || !_errorBeepEnabled || (_hasErrorBeep && uint32_t(now-_lastErrorBeepMs)<ErrorBeepIntervalMs)) return false;
        _hasErrorBeep=true;_lastErrorBeepMs=now;return true;
    }
    static constexpr uint16_t ScpiTcpPort=5025;
    const NetworkSettings& GetNetworkSettings() const {return _networkSettings;}
    const NetworkSettings& GetNetworkDraft() const {return _networkDraft;}
    void BeginNetworkEdit() {_networkDraft=_networkSettings;}
    void SetNetworkDraftDhcp(bool dhcp) {_networkDraft.dhcp=dhcp;}
    bool SetNetworkDraftAddress(unsigned field,const char* text) {
        return field<3 && NetworkSettings::Parse(text,field==0?_networkDraft.ip:field==1?_networkDraft.mask:_networkDraft.gateway);
    }
    bool ApplyNetworkSettings() {
        if(!_networkDraft.IsValid()) return false;
        _networkSettings=_networkDraft;++_networkGeneration;return true;
    }
    uint32_t GetNetworkGeneration() const {return _networkGeneration;}
    const CommunicationStatus& GetCommunicationStatus() const {return _communication;}
    void SetCommunicationStatus(const CommunicationStatus& status) {_communication=status;}
    void SetScpiClientConnected(bool connected) {_communication.clientConnected=connected;}
    bool IsRemoteConnected() const {return _communication.clientConnected;}
    const char* GetControlStatusText() const {return IsRemoteConnected()?"REMOTE":"LOCAL";}
    SystemClass();
    SystemClass(const SystemClass&)=delete;
    SystemClass& operator=(const SystemClass&)=delete;

    const BootManager& GetBootManager() const {return _bootManager;}
    bool CanEnableOutput() const {return _bootManager.CanEnableOutput();}
    void BeginBoot();
    void ReportBootCheck(BootManager::Component item,BootManager::Result result);
    void CompleteBoot(uint32_t now) {_bootManager.Complete(now);}
    void Reset();
    // Call after Reset during startup, before enabling an acquisition backend.
    bool BeginPersistentSettings(SettingsStorage& storage) {return _settingsPersistence.Begin(*this,storage);}
    bool ServicePersistentSettings(uint32_t now) {return _settingsPersistence.Service(*this,now);}
    // Live adjustment transaction: change domain values now, persist on release.
    void BeginSettingsEdit() {_settingsPersistence.BeginEdit();}
    void EndSettingsEdit() {_settingsPersistence.EndEdit();}
    SettingsPersistence::Status GetSettingsStorageStatus() const {return _settingsPersistence.GetStatus();}
    bool HasPendingSettings() const {return _settingsPersistence.IsPending();}
    const UserInterfaceSettings& GetUserInterfaceSettings() const {return _uiSettings;}
    void SetKeyClick(bool enabled) {_uiSettings.keyClick=enabled;}
    bool SetBacklightPercent(unsigned percent);
    bool SetDimmerMinutes(unsigned minutes);
    void RegisterUserActivity(uint32_t now) {_lastUserActivityMs=now;_backlightDimmed=false;}
    void UpdateUserInterface(uint32_t now);
    bool IsBacklightDimmed() const {return _backlightDimmed;}
    unsigned GetEffectiveBacklightPercent() const {return _backlightDimmed?UserInterfaceSettings::MinBacklight:_uiSettings.backlightPercent;}
    void Execute();
    void SetAcquisition(Hardware::Acquisition* acquisition);
    Hardware::AcquisitionStats GetAcquisitionStats() const {return _acquisitionStats;}
    void ExecuteAt(uint32_t now);
    void ExecuteAtTime(uint32_t nowMs, uint32_t nowUs);
    const TriggerSettings& GetTriggerSettings() const {return _triggerSettings;}
    bool SetTriggerMode(TriggerMode mode);
    bool SetTriggerIntervalUs(uint32_t interval);
    bool IsTriggerAvailable() const {return _backend!=nullptr;}
    bool StartTrigger();
    void StopTrigger();
    bool TriggerMeasurement();
    uint8_t GetNplcProfile() const {return _nplcProfile;}
    bool SetNplcProfile(uint8_t index);
    bool HasHardwareBackend() const { return _backend!=nullptr; }
    float GetActiveVoltageRangeMax() const { return IsSweepRunning()?_sweepVoltageRange:GetVoltageRangeMax(_voltageRange); }
    float GetActiveCurrentRangeMax() const { return IsSweepRunning()?_sweepCurrentRange:GetCurrentRangeMax(_currentRange); }
    const Hardware::Measurement& GetMeasurement() const { return _measurement; }
    const Hardware::SimulationSettings& GetSimulationSettings() const {return _simulationSettings;}
    bool SetSimulationLoad(Hardware::LoadType load);
    bool SetSimulationResistance(double ohms);
    bool SetSimulationExternalCurrent(double amps);
    bool IsVoltageRangeAvailable(VoltageRange range) const;
    bool IsCurrentRangeAvailable(CurrentRange range) const;
    bool SetVoltageRangeAvailable(VoltageRange range,bool enabled);
    bool SetCurrentRangeAvailable(CurrentRange range,bool enabled);
    const char* GetBackendText() const;
    const char* GetHardwareStatusText() const;

    BufferStatistics GetMeasurementStatistics() const;
    void ClearMeasurementBuffer();
    const GraphSettings& GetGraphSettings() const { return _graphSettings; }
    bool SetGraphStyle(GraphStyle style);
    bool SetIVGraphStyle(GraphStyle style);
    const HistogramSettings& GetHistogramSettings() const { return _histogramSettings; }
    bool SetHistogramSettings(const HistogramSettings& settings);
    MeasureMode GetMeasureMode() const;
    void SetMeasureMode(MeasureMode mode);

    SenseMode GetSenseMode() const;
    void SetSenseMode(SenseMode mode);

    RangeMode GetVoltageRangeMode() const;
    void SetVoltageRangeMode(RangeMode mode);
    VoltageRange GetVoltageRange() const;
    void SetVoltageRange(VoltageRange range);

    RangeMode GetCurrentRangeMode() const;
    void SetCurrentRangeMode(RangeMode mode);
    CurrentRange GetCurrentRange() const;
    void SetCurrentRange(CurrentRange range);

    ResistanceRange GetResistanceRange() const;
    void SetResistanceRange(ResistanceRange range);

    SourceMode GetSourceMode() const;
    void SetSourceMode(SourceMode mode);

    OutputOffState GetOutputOffState() const;
    void SetOutputOffState(OutputOffState state);

    OvpSetting GetOvpSetting() const;
    void SetOvpSetting(OvpSetting setting);

    OcpSetting GetOcpSetting() const;
    void SetOcpSetting(OcpSetting setting);

    const SweepSettings& GetSweepSettings() const {return _sweepSettings;}
    const SweepProgress& GetSweepProgress() const {return _sweepProgress;}
    bool IsSweepRunning() const {return _sweepProgress.state==SweepState::Running;}
    bool HasSweepHistory() const {return _sweepHistory || _savedSweepCount!=0;}
    bool IsSweepBufferActive() const {return _sweepHistory;}
    // Borrowed immutable result, independent of the current live time series.
    BufferView GetSweepHistory() const {
        return _sweepHistory?Buffer.View():BufferView(_savedSweep,_savedSweepCount);
    }
    bool SetSweepSettings(const SweepSettings& settings);
    bool StartSweep();
    void AbortSweep();
    const char* GetAcquisitionStatusText() const;
    bool GetSweepEnabled() const;
    void SetSweepEnabled(bool enabled);

    bool GetMeasureAutoUnit() const;
    void SetMeasureAutoUnit(bool enabled);

    bool GetOutputOn() const;
    void SetOutputOn(bool enabled);

    bool GetSimulationEnabled() const;
    void SetSimulationEnabled(bool enabled);

    float GetVoltage() const;
    // Legacy host-test injection; acquisition uses the backend record atomically.
    void SetVoltage(float value);

    float GetCurrent() const;
    void SetCurrent(float value);

    float GetResistance() const;

    float GetPower() const;

    float GetVoltageSetpoint() const {return _voltageSetpoint;}
    float GetCurrentSetpoint() const {return _currentSetpoint;}

    // Source access is signed; limit access edits magnitude, preserving polarity.
    float GetVoltageSourceValue() const;
    void SetVoltageSourceValue(float value);
    float GetVoltageSourceMin() const;
    float GetVoltageSourceMax() const;

    float GetVoltageLimitValue() const;
    void SetVoltageLimitValue(float value);
    float GetVoltageLimitMin() const;
    float GetVoltageLimitMax() const;

    float GetCurrentSourceValue() const;
    void SetCurrentSourceValue(float value);
    float GetCurrentSourceMin() const;
    float GetCurrentSourceMax() const;

    float GetCurrentLimitValue() const;
    void SetCurrentLimitValue(float value);
    float GetCurrentLimitMin() const;
    float GetCurrentLimitMax() const;

    const char* GetMeasureModeText() const;
    const char* GetSenseModeText() const;
    const char* GetRangeText() const;
    const char* GetVoltageRangeText() const;
    const char* GetCurrentRangeText() const;
    float GetVoltageRangeMax(VoltageRange range) const;
    float GetCurrentRangeMax(CurrentRange range) const;
    static constexpr uint8_t VoltageRangeCount = 2;
    static VoltageRange GetVoltageRangeAt(uint8_t index);
    static const char* GetVoltageRangeText(VoltageRange range);
    static constexpr uint8_t CurrentRangeCount = 4;
    static CurrentRange GetCurrentRangeAt(uint8_t index);
    static const char* GetCurrentRangeText(CurrentRange range);
    const char* GetResistanceRangeText() const;
    const char* GetOutputOffStateText() const;
    const char* GetOvpSettingText() const;
    const char* GetOcpSettingText() const;
    const char* GetSweepSettingText() const;

public:
    BufferClass Buffer;

private:
    friend class SettingsCodec;
    void ApplyResolvedResistanceRange(ResistanceRange range);
    ResistanceRange ResolveAutoResistanceRange() const;
    void AutoAdjustVoltageRangeForValue(float value);
    void AutoAdjustCurrentRangeForValue(float value);
    void RecalculateAutoVoltageRange();
    void RecalculateAutoCurrentRange();
    Hardware::Request MakeHardwareRequest() const;
    void FinishSweep();
    void ResumeLiveHistory();
    void ClearMeasurementHistory(bool preserveTimeOrigin);
    void InvalidateLiveMeasurement();

private:
    BootManager _bootManager; // Reset / SCPI *RST must not clear boot errors.
    SettingsPersistence _settingsPersistence;
    CommunicationStatus _communication;
    EventLog _eventLog;
    bool _errorBeepEnabled=true,_errorBeepPending=false,_hasErrorBeep=false;
    uint32_t _lastErrorBeepMs=0;
    NetworkSettings _networkSettings,_networkDraft;
    uint32_t _networkGeneration=0;
    UserInterfaceSettings _uiSettings;
    uint32_t _lastUserActivityMs=0;
    bool _backlightDimmed=false;
    MeasureMode _measureMode;
    SenseMode _senseMode;

    VoltageRange _voltageRange;
    RangeMode _voltageRangeMode;
    CurrentRange _currentRange;
    RangeMode _currentRangeMode;
    ResistanceRange _resistanceRange;
    SourceMode _sourceMode;
    OutputOffState _outputOffState;
    OvpSetting _ovpSetting;
    OcpSetting _ocpSetting;
    SweepSettings _sweepSettings;
    SweepProgress _sweepProgress;
    Hardware::SweepController _pollingSweep;
    float _sweepVoltageRange=5,_sweepCurrentRange=0.1f;
    uint32_t _sweepCommandId=0,_manualCompleted=0;
    bool _acquisitionIdle=false,_sweepHistory=false;
    // One bounded archived sweep, never a second live ring or a GUI copy.
    BufferSample _savedSweep[BufferClass::Capacity];
    uint16_t _savedSweepCount=0;

    bool _measureAutoUnit;
    bool _outputOn;
    bool _simulationEnabled;

    // User setpoints; active source polarity is translated to the physical DAC pair.
    float _voltageSetpoint;
    float _currentSetpoint;
    TriggerSettings _triggerSettings;
    TriggerController _trigger;
    uint8_t _nplcProfile=MeasurementTiming::Default;
    Hardware::SimulationSettings _simulationSettings;
    Hardware::SimulationBackend _simulator;
    Hardware::Acquisition* _acquisition=nullptr;
    Hardware::AcquisitionStats _acquisitionStats;
    Hardware::Backend* _backend=nullptr;
    Hardware::Measurement _measurement;
    bool _hardwareDirty=true;
    GraphSettings _graphSettings;
    HistogramSettings _histogramSettings;
};

extern SystemClass System;

#endif
