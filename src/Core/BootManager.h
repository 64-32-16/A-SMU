#pragma once
#include <stdint.h>

class SystemClass;
// Core 0 owns boot results. SystemClass is the only writer and enforces the
// output interlock synchronously when a result changes. No heap or sample copy.
class BootManager {
public:
    enum class Component : uint8_t { Display, Interfaces, Temperature, Fan, Storage, Acquisition, Network, Count };
    enum class Result : uint8_t { Pending, Running, Ok, NotChecked, Warning, Error };
    enum class State : uint8_t { NotStarted, Starting, Ready, Warning, Error };
    static constexpr unsigned Count=static_cast<unsigned>(Component::Count);
    static constexpr uint32_t CheckDisplayMs=1000;
    static constexpr uint32_t ResultDisplayMs=2500;
    Result GetResult(Component item) const {return static_cast<unsigned>(item)<Count?_results[static_cast<unsigned>(item)]:Result::Error;}
    bool HasError() const {return _error;}
    bool IsComplete() const {return _complete;}
    bool CanEnableOutput() const {return !_error && (!_started || _complete);}
    State GetState() const {
        if(_error) return State::Error;
        if(!_started) return State::NotStarted;
        if(!_complete) return State::Starting;
        for(auto r:_results) if(r==Result::Warning || r==Result::NotChecked) return State::Warning;
        return State::Ready;
    }
    unsigned GetProgress() const {
        unsigned done=0;
        for(auto r:_results) if(r!=Result::Pending && r!=Result::Running) ++done;
        return done*100/Count;
    }
    bool IsScreenVisible(uint32_t now) const {return _started && (!_complete || uint32_t(now-_finishedAt)<ResultDisplayMs);}
    // Native vector/text renderer, implemented in UI; called only on Core 0
    // inside an existing GD frame. It never writes system or hardware state.
    void Draw() const;
private:
    friend class SystemClass;
    void Begin() {if(!_started) {_started=true;_complete=false;}}
    void Report(Component item,Result result) {
        const unsigned index=static_cast<unsigned>(item);
        if(index>=Count) return;
        if(result==Result::Error) _error=true; // latched until a physical restart
        if(_results[index]!=Result::Error) _results[index]=result;
    }
    void Complete(uint32_t now) {
        if(!_started || _complete) return;
        for(auto& r:_results) if(r==Result::Pending || r==Result::Running) r=Result::NotChecked;
        _complete=true;_finishedAt=now;
    }
    Result _results[Count]={};
    bool _started=false,_complete=false,_error=false;
    uint32_t _finishedAt=0;
};
