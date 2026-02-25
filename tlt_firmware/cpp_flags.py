"""Set C++ (or C) specific compiler options within PlatformIO.

Shared options can already be set with build_flags in platformio.ini.

Use: Call as `extra_scripts = pre:cpp_flags.py` in platformio.ini.
"""

Import("env")

# C++ options
# Suppress the 'register' storage class deprecation warning,
# caused by the external ArduinoLog library.
env.Append(CXXFLAGS=["-Wno-register"])

# C options
# env.Append(CFLAGS=["-std=gnu99", "-Wall"])
