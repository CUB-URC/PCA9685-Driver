#include "pca9685.h"

// Partial implementation for skeleton compilation

Pca9685::Pca9685()
	: fd_(-1), 
	  address_(kDefaultAddress), 
	  frequency_hz_(0.0) {}

Pca9685::~Pca9685() {
	close();
}

bool Pca9685::open(const std::string& device_path, std::uint8_t address) {
	// TODO: open the Linux i2c-dev node at device_path, remember address,
	// and leave the chip ready for later register writes.
	(void)device_path;
	(void)address;
	return false;
}

void Pca9685::close() {
	// TODO: close the I2C file descriptor if it is open, then mark it closed.
	fd_ = -1;
}

bool Pca9685::setFrequency(double frequency_hz){
	// TODO: program the PCA9685 PWM frequency, shared for all channels.
	(void) frequency_hz;
	return false;
}

bool Pca9685::setPulseUs(int channel, double pulse_us) {
	// TODO convert pulse_us to the chip's 12-bit counts at the current frequency
	// and write that channel. 
	(void)channel;
	(void)pulse_us;
	return false;
}

bool Pca9685::setChannelOff(int channel){
	// TODO: Turn this channel fully off.
	(void)channel;
	return false;
}
