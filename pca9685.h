#pragma once // This is used for redifinition error

// PCA9685 - C++ userspace contract for the NXP PCA9685 on the CU Rover.

#include <cstdint>
#include <string>


//Default values
#define PCA9685_I2C_DEFAULT_ADDRESS 0x40 //Deafault PCA9685 I2C Slave Address
#define PCA9685_OSC_FREQ_HZ 25000000 //25 MHz (Datasheet 7.3.5)
#define RESOLUTION 4096 //12 bit resolution for PCA9685


// Number of Channels
#define PCA9685_CHANNEL_MIN      0 // Minimum channel number
#define PCA9685_CHANNEL_MAX     15 // Maximum channel number


//Registers for Channel 0, the other channels we can scale the number (Table 4, Section 7.3 Register Definitions)
#define PCA9685_REGISTER_CHANNEL_0_ON_L 0x06
#define PCA9685_REGISTER_CHANNEL_0_ON_H 0x07
#define PCA9685_REGISTER_CHANNEL_0_OFF_L 0x08
#define PCA9685_REGISTER_CHANNEL_0_OFF_H 0x09


//All ON and OFF Channels Registers (Section 7.3.4 Datasheet)
#define PCA9685_ALL_CHANNEL_ON_L 0xFA
#define PCA9685_ALL_CHANNEL_ON_H 0xFB
#define PCA9685_ALL_CHANNEL_OFF_L 0xFC
#define PCA9685_ALL_CHANNEL_OFF_H 0xFD


//Register values for FULL ON & OFF (Section 7.3.4 Datasheet)
#define PCA9685_CHANNEL_FULL_ON 0x10 
#define PCA9685_CHANNEL_FULL_OFF 0x10
//Precaler for PWM output frequency
#define PCA9685_PRESCALE 0xFE




using namespace std;

class PCA9685 {
public:

	PCA9685(string& bus = "/dev/i2c-1", uint8_t address); // Initializes the address to 0x40 and sets the driver to /dev/i2c-1
	~PCA9685();

	PCA9685(const PCA9685&) = delete;
	PCA9685& operator=(const PCA9685&) = delete;

	// Open the linux i2c-dev nmode at device_path, use i2cdetect to detect for dynamic path, or create a udev rule
	// Returns true only after a real implementation has opened the device. This stub returns false.
	bool open(const string& device_path, uint8_t address);
	
	// Release the I2C device. Safe to call when nothing is open.
	void close();

	// SET and GET I2C Address
	uint8_t get_i2c_address();
	bool set_i2c_address(uint8_t new_address);

	// SET and GET PWM frequency
	bool set_pwm_frequency_in_hz(double freq_in_hz);
	bool get_pwm_frequency_in_hz(double freq_in_hz);

	// Drive one channel (0, ..., kChannelCount - 1) with a pulse width in microseconds. This stub returns false.
	bool setPulseUs(int channel, double pulse_us);

	// Turn one channel fully off/on so that output stops/starts pulsing. This stub returns false.
	bool set_pwm_full_on_or_off(uint8_t channel_number, bool flag_on_off);


	//Turn off all channels
	bool set_all_channels_full_off(int channel);

	//Reset I2C bus 
	bool reset();
	
	//Mode 1 and Mode 2 byte
	bool get_mode1(uint8_t *mode1);
	bool get_mode2(uint8_t *mode2);



private:
	uint8_t pca9685_i2c_address;
	int fd; //file descriptor
	uint32_t osc_freq_hz = PCA9685_OSC_FREQ_HZ;
	bool open_i2c_device(const char* device_name);
	bool write_data_then_read_data(uint8_t write_data, uint16_t write_length, uint8_t* read_data,uint16_t read_length);
	bool write_data(uint8_t* data, uint16_t length); 
	bool read_register(uint8_t register_address, uint8_t * value);
	bool write_register(uint8_t register_address, uint8_t value, uint8_t num_attempts);
	bool write_pwm_pulse(uint8_t register_address, uint16_t on_count, uint16_t off_count, uint8_t num_attempts);
	bool write_pwm_full_on_or_full_off(uint8_t register_address, bool flag_on_off, uint8_t num_attempts);
	bool read_pwm_pulse_bytes(uint8_t register_address, uint16_t * on_bytes, uint16_t * off_bytes);


};
