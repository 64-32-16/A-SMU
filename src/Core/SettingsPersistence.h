#pragma once
#include <stdint.h>
#include <stddef.h>
class SystemClass;

// Storage transport only. SystemClass remains the owner of all domain settings.
class SettingsStorage {
public:
    virtual ~SettingsStorage()=default;
    virtual bool Begin(size_t bytes)=0;
    virtual bool Read(uint8_t* data,size_t bytes)=0;
    virtual bool Write(const uint8_t* data,size_t bytes)=0;
};
class SettingsPersistence {
public:
    static constexpr size_t RecordSize=48;
    static constexpr uint32_t RetryDelayMs=30000;
    enum class Status : uint8_t {NotStarted, Defaults, Loaded, Pending, Saved, Error};
    bool Begin(SystemClass& system,SettingsStorage& storage);
    bool Service(const SystemClass& system,uint32_t now);
    void BeginEdit() {++_editDepth;}
    void EndEdit() {if(_editDepth) --_editDepth;}
    Status GetStatus() const {return _status;}
    bool IsPending() const {return _pending;}
private:
    SettingsStorage* _storage=nullptr;
    // Serialized comparison records, never read by the GUI or acquisition.
    uint8_t _observed[RecordSize]={},_saved[RecordSize]={};
    uint32_t _lastAttempt=0;
    unsigned _editDepth=0;
    bool _pending=false,_hasSaved=false,_retry=false;
    Status _status=Status::NotStarted;
};
