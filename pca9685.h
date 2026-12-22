/*
@file pca9685.h
*/

#ifndef PCA9685_H
#define PCA9685_H

#pragma once // This is used for redifinition error

// PCA9685 - C++ userspace contract for the NXP PCA9685 on the CU Rover.

#include <cstdint>
#include <string>


//Default values
#define PCA9685_I2C_DEFAULT_ADDRESS 0x40 //Deafault PCA9685 I2C Slave Address
#define PCA9685_OSC_FREQ_HZ 25000000 //25 MHz (Datasheet 7.3.5)
#define RESOLUTION 4096 //12 bit resolution for PCA9685
#define PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT 3
#define PCA9685_MIN_ADDRESS 0x40
#define PCA9685_MAX_ADDRESS 0x7F

// PCA9685 PWM limits
#define PCA9685_MIN_PRESCALE         3
#define PCA9685_MAX_PRESCALE         255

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


//MODE 1 Register
#define PCA9685_MODE1_REGISTER       0x00
#define PCA9685_MODE1_AUTO_INCREMENT 0x20 //Bit 5
#define PCA9685_MODE1_SLEEP          0x10 //Bit 4


//MODE 2 Register
#define PCA9685_MODE2_REGISTER       0x01

//Restart
#define PCA9685_MODE1_RESTART        0x80 //Bit 7
#define PCA9685_I2C_GENERAL_CALL_ADDRESS 0x00 //General Call Address for I2C
#define PACA9685_SOFTWARE_RESET 0x06 //Software Reset Command for PCA968

class PCA9685 {
public:

    //Constructor
	PCA9685(const std::string& bus = "/dev/i2c-1", std::uint8_t address = PCA9685_I2C_DEFAULT_ADDRESS); // Initializes the address to 0x40 and sets the driver to /dev/i2c-1
	//Destructor
	~PCA9685();

	PCA9685(const PCA9685&) = delete;
	PCA9685& operator=(const PCA9685&) = delete;

	// SET and GET I2C Address
	std::uint8_t get_i2c_address();
	bool set_i2c_address(std::uint8_t new_address);

	// SET and GET PWM frequency
	bool set_pwm_frequency_in_hz(double freq_in_hz);
	bool get_pwm_frequency_in_hz(double& freq_in_hz);

	// Drive one channel (0, ..., kChannelCount - 1) with a pulse width in microseconds. This stub returns false.
	bool set_pulse_us(int channel, double pulse_us);

	// Turn one channel fully off/on so that output stops/starts pulsing. This stub returns false.
	bool set_pwm_full_on_or_off(std::uint8_t channel_number, bool flag_on_off);


	//Turn off all channels
	bool set_all_channels_full_off();

	//Reset I2C bus 
	bool reset();
	
	//Mode 1 and Mode 2 byte
	bool get_mode1(uint8_t *mode1);
	bool get_mode2(uint8_t *mode2);



private:
	std::uint8_t pca9685_i2c_address;
	int fd; //file descriptor
	std::uint32_t osc_freq_hz = PCA9685_OSC_FREQ_HZ;
	bool open_i2c_device(const char* device_name);
	bool write_data_then_read_data(std::uint8_t* write_data, std::uint16_t write_length, std::uint8_t* read_data, std::uint16_t read_length);
	bool write_data(std::uint8_t* data, std::uint16_t length); 
	bool read_register(std::uint8_t register_address, std::uint8_t * value);
	bool write_register(std::uint8_t register_address, std::uint8_t value, std::uint8_t num_attempts);
	bool write_pwm_pulse(std::uint8_t register_address, std::uint16_t on_count, std::uint16_t off_count, std::uint8_t num_attempts);
	bool write_pwm_full_on_or_full_off(std::uint8_t register_address, bool flag_on_off, std::uint8_t num_attempts);
	bool read_pwm_pulse_bytes(std::uint8_t register_address, std::uint16_t * on_bytes, std::uint16_t * off_bytes);
	bool enable_auto_increment();
};

#endif
