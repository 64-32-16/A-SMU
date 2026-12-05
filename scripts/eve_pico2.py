"""Select EVE 5.x's Pico SDK SPI backend for Pico 2 as well."""
from pathlib import Path

Import("env")

# Change only EVE's target selection, not the Arduino core's board identity.
source = Path(env.subst("$PROJECT_LIBDEPS_DIR")) / env.subst("$PIOENV") / "EmbeddedVideoEngine" / "src"
old = b"defined (ARDUINO_RASPBERRY_PI_PICO)"
new = old + b" || defined (ARDUINO_RASPBERRY_PI_PICO_2)"
for name in ("EVE_target.h", "EVE_cpp_target.cpp"):
    path = source / name
    data = path.read_bytes()
    if new in data:
        continue
    if data.count(old) != 1:
        raise RuntimeError(f"Review Pico 2 compatibility for updated EVE library: {path}")
    path.write_bytes(data.replace(old, new))
