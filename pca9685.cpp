#include "pca9685.h"

#include <linux/i2c.h>
#include <linux/i2c-dev.h>

#include <sys/ioctl.h> //Provides the ioctl user spae framework 
#include <fcntl.h> //
#include <unistd.h>
#include <cerrno>
#include <cstdio>

bool PCA9685::open_i2c_device(const char* device_name)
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

bool PCA9685::set_i2c_address(uint8_t new_address)
{
    if (new_address > PCA9685_MAX_ADDRESS)
    {
        return false;
    }

    if (fd < 0)
    {
        return false;
    }

    if (ioctl(fd, I2C_SLAVE, new_address) < 0)
    {
        return false;
    }

    pca9685_i2c_address = new_address;

    return true;
}

bool PCA9685::write_data(uint8_t* data, uint16_t length)
{
	if (fd < 0 || data == NULL || length == 0)
	{
		return false;
	}

	ssize_t result = write(fd, data, length);

	if (result != length)
    {
        perror("I2C write failed");
        return false;
    }

    return true;
}

bool PCA9685::write_register(uint8_t register_address, uint8_t value, uint8_t num_attempts)
{
	uint8_t write_array[] = {register_address, value};

	bool status = write_data(write_array, sizeof(write_array));

	if(status)
	{
		return true;
	}

	if(num_attempts <= 1)
	{
		return false;
	}

	usleep(1000);

	return write_register(register_address, value, num_attempts - 1);
}

bool PCA9685::write_data_then_read_data(uint8_t* write_data, uint16_t write_length, uint8_t* read_data, uint16_t read_length)
{
	if (fd < 0 || write_data == NULL || write_length == 0 || read_data == NULL || read_length == 0)
	{
		return false;
	}
	
}

bool PCA9685::read_register(uint8_t register_address, uint8_t* value)
{
	if (value == NULL)
    {
        return false;
    }

	return write_data_then_read_data(&register_address, 1, value, 1);
}


// Partial implementation for skeleton compilation

PCA9685::PCA9685(const std::string& bus, uint8_t address)
{
    fd = -1;
    pca9685_i2c_address = address;

	if (address > PCA9685_MAX_ADDRESS)
    {
        perror("Invalid I2C address");
        return;
    }

    if (!open_i2c_device(bus.c_str()))
    {
        return;
    }

    if (!enable_auto_increment())
    {
        perror("Failed to enable PCA9685 auto-increment");
		close();
    }
}

PCA9685::~PCA9685() 
{
	if(fd >= 0)
	{
		close(fd);
		fd = -1;
	}	
}

bool PCA9685::enable_auto_increment()
{
   	uint8_t mode1;

    if (!read_register(PCA9685_MODE1_REGISTER, &mode1))
    {
        return false;
    }

    mode1 = mode1 | PCA9685_MODE1_AUTO_INCREMENT;

    return write_register(PCA9685_MODE1_REGISTER, mode1, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT);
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

	//Auto increment from 250 - 254 registers  (Table 4)
	uint8_t write_array[] = {register_address, on_lsb, on_msb, off_lsb, off_msb};
	bool status = write_data(write_array, sizeof(write_array));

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
			usleep(1000);
			return this->write_pwm_full_on_or_full_off(register_address, flag_on_off, (num_attempts - 1));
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