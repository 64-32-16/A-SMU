#pragma once
#include <stdint.h>

enum class TriggerMode : uint8_t {Auto, Manual, Timer, Sweep};
struct TriggerSettings {
    static constexpr uint32_t MaxIntervalUs=1800000000u;
    TriggerMode mode=TriggerMode::Auto;
    uint32_t intervalUs=1000000, generation=0, issued=0;
    bool suspended=false;
    bool armed=false; // TIMER running; MANUAL always waits for explicit requests.
};
inline bool SameTrigger(const TriggerSettings& a,const TriggerSettings& b) {
    return a.suspended==b.suspended && a.mode==b.mode && a.intervalUs==b.intervalUs && a.generation==b.generation && a.armed==b.armed;
}
// Backend-independent timing policy. Only the acquisition owner advances it.
// A due request is retained until a complete U/I pair has been read.
class TriggerController {
public:
    void Configure(const TriggerSettings& settings,uint32_t now,uint32_t pairTime,bool restart=false) {
        if(!_initialized || !SameTrigger(settings,_settings)) {
            _completed=0;_last=now;_immediate=settings.mode!=TriggerMode::Auto;_due=false;
        } else if(restart && settings.mode==TriggerMode::Auto) {_last=now;_due=false;}
        _settings=settings;_pairTime=pairTime;_initialized=true;
    }
    uint32_t Completed() const {return _completed;}
    bool Due(uint32_t now,uint32_t& missed) {
        missed=0;
        if(_settings.suspended || _settings.mode==TriggerMode::Sweep) return false;
        if(_due) return true;
        if(_settings.mode==TriggerMode::Timer && !_settings.armed) return false;
        if(_settings.mode==TriggerMode::Manual) {
            if(_completed==_settings.issued || (!_immediate && uint32_t(now-_last)<_pairTime)) return false;
        } else {
            const auto period=_settings.mode==TriggerMode::Auto?_pairTime:_settings.intervalUs;
            if(!_immediate && uint32_t(now-_last)<period) return false;
            if(!_immediate) missed=uint32_t(now-_last)/period-1;
        }
        _due=true;return true;
    }
    void Complete(uint32_t now,bool preserveCadence=true) {
        if(preserveCadence && _due && !_immediate && _settings.mode!=TriggerMode::Manual) {
            const auto period=_settings.mode==TriggerMode::Auto?_pairTime:_settings.intervalUs;
            _last+=(uint32_t(now-_last)/period)*period;
        } else _last=now;
        _immediate=false;_due=false;++_completed;
    }
private:
    TriggerSettings _settings;
    uint32_t _last=0,_completed=0,_pairTime=0;
    bool _initialized=false,_immediate=false,_due=false;
};
