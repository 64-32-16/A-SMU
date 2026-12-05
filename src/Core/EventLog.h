#pragma once
#include <stdint.h>
#include <stddef.h>

enum class EventSeverity : uint8_t {Info,Warning,Error};
enum class EventCode : int16_t {
    None=0, Started=1, NetworkReady=2, ClientConnected=3, ClientDisconnected=4,
    IpAssigned=5, NetworkApplied=6, LinkOn=7, LinkOff=8,
    AcquisitionFailed=101, SettingsFailed=102, NetworkFailed=103,
    NetworkStartTimeout=104, NetworkRuntimeTimeout=105, BootOutputLocked=106, BootWarning=107,
    UndefinedHeader=-113, SettingsConflict=-221, DataOutOfRange=-222
};
struct EventDefinition {EventSeverity severity;const char* text;};
inline EventDefinition GetEventDefinition(EventCode code) {
    switch(code) {
        case EventCode::BootOutputLocked:return {EventSeverity::Error,"Boot ERROR: output locked until restart"};
        case EventCode::BootWarning:return {EventSeverity::Warning,"Boot WARNING: check startup results"};
        case EventCode::None:return {EventSeverity::Info,"No error"};
        case EventCode::Started:return {EventSeverity::Info,"System started"};
        case EventCode::NetworkReady:return {EventSeverity::Info,"SCPI server ready"};
        case EventCode::ClientConnected:return {EventSeverity::Info,"SCPI client connected"};
        case EventCode::ClientDisconnected:return {EventSeverity::Info,"SCPI client disconnected"};
        case EventCode::IpAssigned:return {EventSeverity::Info,"IP address assigned"};
        case EventCode::NetworkApplied:return {EventSeverity::Info,"Network settings applied"};
        case EventCode::LinkOn:return {EventSeverity::Info,"Ethernet link ON"};
        case EventCode::LinkOff:return {EventSeverity::Warning,"Ethernet link OFF"};
        case EventCode::AcquisitionFailed:return {EventSeverity::Error,"Core 1 acquisition unavailable"};
        case EventCode::SettingsFailed:return {EventSeverity::Error,"Settings storage failed"};
        case EventCode::NetworkFailed:return {EventSeverity::Error,"Network initialization failed"};
        case EventCode::NetworkStartTimeout:return {EventSeverity::Error,"Network start timed out"};
        case EventCode::NetworkRuntimeTimeout:return {EventSeverity::Error,"Network runtime timed out"};
        case EventCode::UndefinedHeader:return {EventSeverity::Error,"Undefined header"};
        case EventCode::SettingsConflict:return {EventSeverity::Error,"Settings conflict"};
        case EventCode::DataOutOfRange:return {EventSeverity::Error,"Data out of range"};
    }
    return {EventSeverity::Error,"Unknown event"};
}
struct EventEntry {uint32_t seconds=0;EventCode code=EventCode::None;};

// Core 0 only. Independent of the measurement history; no copied text or heap.
class EventLog {
public:
    static constexpr size_t Capacity=64;
    void Reset() {_lastMs=0;_seconds=0;_remainder=0;Clear();}
    void ObserveTime(uint32_t now) {
        const uint64_t delta=uint64_t(uint32_t(now-_lastMs))+_remainder;
        _seconds+=uint32_t(delta/1000);_remainder=uint16_t(delta%1000);_lastMs=now;
    }
    void Add(EventCode code,uint32_t now) {
        ObserveTime(now);
        _entries[_next]={_seconds,code};
        _next=(_next+1)%Capacity;if(_count<Capacity) ++_count;
    }
    void Clear() {_count=0;_next=0;}
    size_t Count() const {return _count;}
    // Non-owning pointer valid until mutation. Offset zero is the newest event.
    const EventEntry* Newest(size_t offset) const {
        return offset<_count?&_entries[(_next+Capacity-1-offset)%Capacity]:nullptr;
    }
private:
    EventEntry _entries[Capacity];
    size_t _next=0,_count=0;
    uint32_t _lastMs=0,_seconds=0;
    uint16_t _remainder=0;
};
