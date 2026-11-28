#pragma once
#include <stdint.h>
struct SweepSettings {
    static constexpr uint32_t MaxSettlingUs=60000000;
    float start=0,end=1,limit=0.01f;
    uint32_t settlingUs=10000;
    uint16_t points=11;
    bool voltageMode=true;
    float ValueAt(unsigned index) const {
        return index+1>=points?end:static_cast<float>(double(start)+(double(end)-start)*index/(points-1));
    }
};
enum class SweepState : uint8_t {Idle,Running,Complete,Aborted,Error};
struct SweepProgress {
    uint32_t commandId=0;
    uint16_t completed=0;
    float setpoint=0;
    SweepState state=SweepState::Idle;
};
inline bool SameSweep(const SweepSettings& a,const SweepSettings& b) {
    return a.start==b.start && a.end==b.end && a.limit==b.limit && a.points==b.points &&
        a.settlingUs==b.settlingUs && a.voltageMode==b.voltageMode;
}
