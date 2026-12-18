#pragma once

// Pca9685 - C++ userspace contract for the NXP PCA9685 on the CU Rover.

#include <cstdint>
#include <string>

using namespace std;

class Pca9685 {
public:
	static constexpr uint8_t kDefaultAddress = 0x40;
	static constexpr int kChannelCount = 16;

	Pca9685();
	~Pca9685();

	Pca9685(const Pca9685&) = delete;
	Pca9685& operator=(const Pca9685&) = delete;

	// Open the linux i2c-dev nmode at device_path, use i2cdetect to detect for dynamic path, or create a udev rule
	// Returns true only after a real implementation has opened the device. This stub returns false.
	bool open(const string& device_path, uint8_t address = kDefaultAddress);
	
	// Release the I2C device. Safe to call when nothing is open.
	void close();

	// Program the chip-wide PWM frequency in Hz. This stub returns false.
	bool setFrequency(double frequency_hz);

	// Drive one channel (0, ..., kChannelCount - 1) with a pulse width in microseconds. This stub returns false.
	bool setPulseUs(int channel, double pulse_us);

	// Turn one channel fully off so that output stops pulsing. This stub returns false.
	bool setChannelOff(int channel);

private:
	int fd_;
	uint8_t address_;
	double frequency_hz_;
};
