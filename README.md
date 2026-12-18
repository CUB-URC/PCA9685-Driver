## Folder Layout

PCA9685-Driver/\
	README.md				this file\
	CMakeLists.txt			builds the skeleton as a static library\
	pca9685.h				class, public API, and hardware facts\
	pca9685.cpp 			unimplemented function bodies\
	

## Public API

| Function | What it's for |
|---|---|
| 'open(device_path, address = 0x40)' | Open the linux I2C device node and select the PCA9685 7-bit address. 'device_path' is a path such as '/dev/i2c-N` after you confirm `N`. | 
| `close()` | Release the device. |
| `setFrequency(frequency_hz)` | Set the PWM frequency shared by all 16 channels. |
| `setPulseUs(channel, pulse_us)` | Command one channel wiht a pulse width in microseconds. Channels are `0` through `15`. |
| `setChannelOff(channel)` | Stop pulse on one channel. |

Destructor calls `close()`.

## What needs to be implemented

`open`: open the `/dev/i2c-N` path you confirmed on the Jetson, select the slave address, and keep the file descriptor.\
`close`: clsoe the descriptor if it is open.\
`setFrequency`: put the chip to the requested PWM frequency, which all channels share.\
`setPulseUs`: turn a pulse width in microseconds into the chip's 12-bit counts at the current frequency, then write the one channel.\
`setChannelOff`: turn that channel fully off.

Check channel range, reject callse when the device is not open, and return an error when encountering I2C errors.

### Optional Functions

`setPulseCounts(channel, counts)`: Skip the math of us and write the 12-bit count directly.\
`setDuty(channel, duty)`: Set a duty cycle from 0.0 to 1.0 \
`setAngle(channel, degrees)`: Converts angle into pulse width, then calls setPulseUs, but needs servos own range, maybe seperate class to setup servos? and then feed that info from a .json or .yaml?

## Jetson I2C

The rover computer is a Jetson Orin Nano Super Developer Kit. Userspace I2C goes through Linux i2c-dev: you open `/dev/i2c-N`.

NVIDIA Jetson Orin Nano Developer Kit Carrier Board Specification SP-11324-001:

- 40-pin header J12, two I2C buses
- Pin 3 = I2C1_SDA, pin 5 = I2C1_SCL (SoC I2C8)
- Pin 27 = I2C0_SDA, pin 28 = I2C0_SCL (SoC I2C2)
- All header signals are 3.3 V

NVIDIA Jetson Linux Developer Guide lists `0x0c250000` as the 40-pin expansion header I2C controller on Jetson Orin series. That is the pins 3 and 5 controller. The same guide tells you to confirm a device with:

```
i2cdetect -y -r <i2c-bus-number>
```

NVIDIA does not freeze one `/dev/i2c-N` path as the only possibility. The Linux bus number depends on the kernel and device-tree aliases, and those can change with JetPack / L4T version. On many JetPack 5 and 6 Orin Nano images, pins 3 and 5 appear as `/dev/i2c-7` and pins 27 and 28 as `/dev/i2c-1`. Confirm on the board you have. Do not copy a bus number from a tutorial.

On the Jetson:

```
sudo apt install i2c-tools
i2cdetect -l
ls /dev/i2c-*
```

In `i2cdetect -l`, match the adapter to the header pins the PCA9685 is wired to. On many Orin Nano images the adapter name contains `c250000` for pins 3 and 5, or `c240000` for pins 27 and 28. Then scan that bus number, for example:

```
sudo i2cdetect -y -r <N>
```

The default PCA9685 address is `0x40`, which shows up as `40` in the table. Pass the matching `/dev/i2c-N` to `open`. If `i2cdetect` is missing, install `i2c-tools`. If `/dev/i2c-*` nodes are missing, the i2c-dev module is not loaded.

You need permission to open the device (root, or membership in the `i2c` group).

## Building

On a machine with `g++` and CMake:

```
cmake -S . -B build
cmake --build build
```

Or compile the source alone:

```
g++ -std=c++17 -Wall -Wextra -c pca9685.cpp -o pca9685.o
```
