#include <assert.h>
#include <initializer_list>
#include <math.h>
#include <stdio.h>
#include "System.h"

static void near(float actual, float expected) {
    assert(fabsf(actual - expected) <= fmaxf(fabsf(expected) * 1e-6f, 1e-12f));
}
int main() {
    SystemClass system;
    const CurrentRange ranges[] = {CurrentRange::Range10uA, CurrentRange::Range1mA,
                                  CurrentRange::Range100mA, CurrentRange::Range1A};
    const float limits[] = {10e-6f, 1e-3f, 0.1f, 1.0f};
    for (int i = 0; i < 4; ++i) {
        system.Reset();
        system.SetCurrentRange(ranges[i]);
        near(system.GetCurrentSourceMax(), limits[i]);
        near(system.GetCurrentSourceMin(), -limits[i]);
        near(system.GetCurrentLimitMax(), limits[i]);
        near(system.GetCurrentLimitMin(), 0);
        system.SetCurrentSourceValue(-limits[i]);
        near(system.GetCurrentSourceValue(), -limits[i]);
        system.SetCurrentSourceValue(-limits[i] * 1.01f);
        near(system.GetCurrentSourceValue(), -limits[i]);
        system.SetCurrentSourceValue(limits[i]);
        system.SetCurrentSourceValue(limits[i] * 1.01f);
        near(system.GetCurrentSourceValue(), limits[i]);
        system.SetCurrentLimitValue(limits[i]);
        system.SetCurrentLimitValue(limits[i] * 1.01f);
        system.SetCurrentLimitValue(1.01f);
        system.SetCurrentLimitValue(-limits[i]);
        near(system.GetCurrentLimitValue(), limits[i]);
        assert(system.GetCurrentRange() == ranges[i]);

        system.Reset();
        system.SetCurrentRangeMode(RangeMode::Auto);
        system.SetCurrentSourceValue(-limits[i]);
        assert(system.GetCurrentRange() == ranges[i]);
        if (i < 3) {
            system.SetCurrentSourceValue(-limits[i] * 1.01f);
            assert(system.GetCurrentRange() == ranges[i + 1]);
        }
    }
    // A smaller manual range resets an out-of-range I_SET, including its limit alias.
    system.Reset();
    system.SetCurrentRange(CurrentRange::Range1A);
    system.SetCurrentSourceValue(0.2f);
    system.SetCurrentLimitValue(0.3f);
    system.SetCurrentRange(CurrentRange::Range10uA);
    near(system.GetCurrentSourceValue(), 0.0f);
    near(system.GetCurrentLimitValue(), 0.0f);
    // AUTO respects all current values, and can shrink after they change.
    system.Reset();
    system.SetCurrentRangeMode(RangeMode::Auto);
    system.SetCurrentSourceValue(0.2f);
    system.SetCurrentLimitValue(1e-6f);
    system.SetCurrent(0.0f);
    assert(system.GetCurrentRange() == CurrentRange::Range10uA);
    system.SetCurrentSourceValue(0.0f);
    assert(system.GetCurrentRange() == CurrentRange::Range10uA);
    system.SetCurrent(-0.002f);
    assert(system.GetCurrentRange() == CurrentRange::Range100mA);
    system.SetCurrent(0);
    assert(system.GetCurrentRange() == CurrentRange::Range10uA);
    system.SetCurrentSourceValue(1.01f);
    near(system.GetCurrentSourceValue(), 0);
    // Existing resistance excitation must fit its resolved current range.
    for (auto range : {ResistanceRange::Range10Ohm, ResistanceRange::Range100Ohm,
                       ResistanceRange::Range1kOhm, ResistanceRange::Range100kOhm}) {
        system.SetResistanceRange(range);
        assert(system.GetCurrentLimitValue() <= system.GetCurrentLimitMax());
    }
    // Mode changes preserve both signed setpoints; limits expose only magnitude.
    system.Reset();system.SetVoltageSourceValue(-4);system.SetCurrentSourceValue(-.02f);
    for(auto mode : {SourceMode::Current,SourceMode::Voltage,SourceMode::Current}) {
        system.SetSourceMode(mode);
        near(system.GetVoltageSetpoint(),-4);near(system.GetCurrentSetpoint(),-.02f);
        near(system.GetVoltageLimitValue(),4);near(system.GetCurrentLimitValue(),.02f);
    }
    system.SetVoltageLimitValue(3);system.SetCurrentLimitValue(.01f);
    near(system.GetVoltageSourceValue(),-3);near(system.GetCurrentSourceValue(),-.01f);
    system.SetVoltageLimitValue(-1);system.SetCurrentLimitValue(-.1f);
    near(system.GetVoltageSetpoint(),-3);near(system.GetCurrentSetpoint(),-.01f);
    // Opposite inactive signs are replaced by the active source direction on switch.
    system.Reset();system.SetVoltageSourceValue(-5);system.SetCurrentLimitValue(.01f);
    system.SetSourceMode(SourceMode::Current);
    near(system.GetCurrentSourceValue(),-.01f);near(system.GetVoltageLimitValue(),5);
    system.SetSourceMode(SourceMode::Voltage);
    near(system.GetVoltageSourceValue(),-5);near(system.GetCurrentLimitValue(),.01f);
    system.SetSourceMode(SourceMode::Current);system.SetCurrentSourceValue(.01f);
    system.SetSourceMode(SourceMode::Voltage);near(system.GetVoltageSourceValue(),5);
    system.SetVoltageSourceValue(-0.0f);system.SetSourceMode(SourceMode::Current);
    near(system.GetCurrentSourceValue(),-.01f);
    system.SetCurrentSourceValue(-0.0f);system.SetSourceMode(SourceMode::Voltage);
    assert(signbit(system.GetVoltageSourceValue()));
    // Re-selecting the active mode cannot normalize or overwrite its source sign.
    system.SetVoltageSourceValue(2);system.SetSourceMode(SourceMode::Voltage);
    near(system.GetVoltageSourceValue(),2);
    puts("PASS: manual bounds, signed input, AUTO transitions, range reset, resistance presets");
}
