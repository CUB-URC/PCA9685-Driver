#include "pca9685.h"


#include <linux/i2c-dev.h>
#include <sys/ioctl.h> //Provides the ioctl user spae framework 
#include <fcntl.h> //
#include <unistd.h>
#include <cerrno>


bool PCA9685::open_i2c_device(cost char* device_name)
{
	fd = open(device_name, O_RDWR);

	if(fd < 0)
	{
		perror("Failed to open I2C device");
		return false;
	}

	if(ioctl(fd, I2C_SLAVE, pca9685_i2c_address) < 0)
	{
		perror("Failed to select I2C address");
		close(fd);
		fd = -1;
		return false;
	}

	return true;
}


bool PCA9685::write_data(uint8_t* data, uint16_t length)
{
	if(fd < 0)
	{
		return false;
	}

	size_t result = write(fd, data, length);
	return (result == length);
}


// Partial implementation for skeleton compilation

PCA9685::PCA9685(const string& bus, int addr)
{
	fd = open(bus.c_str(), O_RDWR);
	ioctl(fd, I2C_SLAVE, addr);

	unsigned char mode1 = 0x20;
	writeReg(MODE1, &mode1, 1);
	usleep(500);
}

PCA9685::~PCA9685() 
{
	if(fd >= 0)
	{
		close(fd);
	}	
}

bool PCA9685::write_pwm_full_on_or_full_off(uint8_t register_address, bool flag_on_off, uint8_t num_attempts)
{
	uint8_t on_lsb  = 0x00;
	uint8_t on_msb  = 0x00;
	uint8_t off_lsb = 0x00;
	uint8_t off_msb = 0x00;

	//for FULL On	
	if (flag_on_off)
	{
		on_msb = PCA9685_CHANNEL_FULL_ON;
	}
	//For FULL off
	else
	{
		off_msb = PCA9685_CHANNEL_FULL_OFF;
	}

	bool status = true;

	uint8_t write_array1[] = {(register_address + 0u), on_lsb};
	int num_write_bytes1 = sizeof(write_array1);
	status = status && (this->write_data(this->pca9685_i2c_address, num_write_bytes1, write_array1));

	uint8_t write_array2[] = {(register_address + 1u), on_msb};
	int num_write_bytes2 = sizeof(write_array2);
	status = status && (this->write_data(this->pca9685_i2c_address, num_write_bytes2, write_array2));
	
	uint8_t write_array3[] = {(register_address + 2u), off_lsb};
	int num_write_bytes3 = sizeof(write_array3);
	status = status && (this->write_data(this->pca9685_i2c_address, num_write_bytes3, write_array3));

	uint8_t write_array4[] = {(register_address + 3u), off_msb};
	int num_write_bytes4 = sizeof(write_array4);
	status = status && (this->write_data(this->pca9685_i2c_address, num_write_bytes4, write_array4));

	if(status)
	{
		return true;
	}
	else
	{
		if(num_attempts <= 1)
		{
			return false;
		}
		else
		{
			num_attempts--;
			usleep(1000);
			return this->write_pwm_full_on_or_full_off(register_address, flag_on_off, num_attempts);
		}
	}
}


bool PCA9685::set_pwm_full_on_or_off(uint8_t channel_number, bool flag_on_off)
{
	//check if the channel number is valid 
	if((channel_number < PCA9685_CHANNEL_MIN) || (channel_number > PCA9685_CHANNEL_MAX))
	{
		return false;
	}

	uint8_t channel_start_reg = PCA9685_REGISTER_CHANNEL_0_ON_L + (4 * channel_number);

	bool status = this->write_pwm_full_on_or_full_off(channel_start_reg, flag_on_off, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT);

	return status; //returns true if status is success/ false if failure
}