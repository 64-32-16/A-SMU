#include <Arduino.h>
#include "GpioInputPolicy.h"

#if defined(ARDUINO_RASPBERRY_PI_PICO_2)
// Arduino-Pico exposes digitalWrite as a weak alias of __digitalWrite.
// Its gpio_set_function call re-enables the input buffer on EVERY write.
// Preserve the core's behavior, then disable input on known pure outputs.
// This also covers EVE and W5500 library writes and network reinitialization.
extern "C" void __digitalWrite(pin_size_t pin, PinStatus value);
extern "C" void digitalWrite(pin_size_t pin, PinStatus value) {
    __digitalWrite(pin, value);
    const bool outputOnly = pin == EVE_CS || pin == EVE_PDN ||
        pin == Hardware::BeeperPin || pin == Hardware::EthernetCsPin ||
        pin == Hardware::EthernetResetPin;
    if (outputOnly && gpio_get_dir(pin) == GPIO_OUT)
        gpio_set_input_enabled(pin, false);
}
#endif
