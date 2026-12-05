#pragma once

#if defined(ARDUINO_RASPBERRY_PI_PICO_2)
#include <hardware/gpio.h>
#endif

namespace Hardware {
constexpr unsigned BeeperPin = 9;
constexpr unsigned EthernetCsPin = 22;
constexpr unsigned EthernetResetPin = 28;

inline void DisableOutputInputBuffer(unsigned pin) {
#if defined(ARDUINO_RASPBERRY_PI_PICO_2)
    gpio_set_input_enabled(pin, false);
#else
    (void)pin;
#endif
}

inline void ConfigureUnusedInputBuffers() {
    // Only unassigned header pins in the current mainboard pin map.
    // Do not change direction, output level, pulls, or board-internal pins.
    DisableOutputInputBuffer(7);
    DisableOutputInputBuffer(27);
}
}
