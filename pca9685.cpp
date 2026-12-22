/*
@File Name : pca9685.cpp
@FILE DESCRIPTION : PCA9685 I2C Driver Implementation
@Date : 12/18/2026
Reference : https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf
		    
*/


#include "pca9685.h"
#include <linux/i2c.h>
#include <linux/i2c-dev.h>

#include <sys/ioctl.h> //Provides the ioctl user spae framework 
#include <fcntl.h> //
#include <unistd.h>
#include <cerrno>
#include <cstdio>

/*
@Description: Constructor for PCA9685 class. Initializes the I2C bus and sets the PCA9685 address.
@input parameters: bus, The I2C bus device file (default is "/dev/i2c-1").
                   address, The I2C address of the PCA9685 device (default is PCA9685_I2C_DEFAULT_ADDRESS).
@return value : N/A
*/
PCA9685::PCA9685(const std::string& bus, std::uint8_t address)
{
    fd = -1;
    pca9685_i2c_address = address;

	//Check if the address is within the range 0x40 - 0x7F
	if ((address < PCA9685_MIN_ADDRESS) || (address > PCA9685_MAX_ADDRESS))
    {
        perror("Invalid I2C address");
        return;
    }

	//If failed to open i2c device return 
    if (!open_i2c_device(bus.c_str()))
    {
        return;
    }

	//Enable AUTO increment, if failed return ERROR
    if (!enable_auto_increment())
    {
        perror("Failed to enable PCA9685 auto-increment");
		::close(fd); //Makes sure to use Linux close function
		fd = -1;
    }
}

/*
@Description: Destructor for PCA9685 class. Closes the I2C file descriptor if it is open.
@return value : N/A	
*/
PCA9685::~PCA9685() 
{
	if(fd >= 0)
	{
		::close(fd); //Makes sure to use Linux close function
		fd = -1;
	}	
}

/*
@Description: Opens the I2C device file and sets the I2C slave address for communication with the PCA9685.
@input parameters: device_name, The I2C bus device file (e.g., "/dev/i2c-1").
@return value : true if the device was opened and the address was set successfully, false otherwise.
*/
bool PCA9685::open_i2c_device(const char* device_name)
{
	fd = open(device_name, O_RDWR); //Open the I2C device file for reading and writing

	//Check if the file descriptor is valid
	if(fd < 0) 
	{
		perror("Failed to open I2C device");
		return false;
	}

	//Set the I2C slave address for communication with the PCA9685
	if(ioctl(fd, I2C_SLAVE, pca9685_i2c_address) < 0)
	{
		perror("Failed to select I2C address");
		close(fd);
		fd = -1;
		return false;
	}

	return true;
}

/*
@Description: Sets the I2C address of the PCA9685 device. Validates the new address and updates the file descriptor.
@input parameters: new_address, The new I2C address to set for the PCA9685 device.
@return value : true if the address was set successfully, false otherwise.	
*/
bool PCA9685::set_i2c_address(std::uint8_t new_address)
{
	//Check if the new address is within the valid range (0x40 - 0x7F)
    if ((new_address < PCA9685_MIN_ADDRESS) || (new_address > PCA9685_MAX_ADDRESS))
    {
        return false;
    }

	//Check if the file descriptor is valid before attempting to set the new address
    if (fd < 0)
    {
        return false;
    }

	//Use ioctl to set the new I2C slave address for communication with the PCA9685
    if (ioctl(fd, I2C_SLAVE, new_address) < 0)
    {
        return false;
    }

    pca9685_i2c_address = new_address;

    return true;
}

/*
@Description: Gets the current I2C address of the PCA9685 device.
@return value : The current I2C address of the PCA9685 device.
*/
std::uint8_t PCA9685::get_i2c_address()
{
    return pca9685_i2c_address;
}

/*
@Description: Writes data to the PCA9685 device over I2C. Validates the file descriptor and data before writing.
@input parameters: data, Pointer to the data buffer to write.
				   length, The number of bytes to write from the data buffer.		
@return value : true if the data was written successfully, false otherwise.
*/
bool PCA9685::write_data(std::uint8_t* data, std::uint16_t length)
{
	//Check if the file descriptor is valid and the data pointer is not NULL and length is greater than 0
	if (fd < 0 || data == NULL || length == 0)
	{
		return false;
	}

	//Write the data to the I2C device
	ssize_t result = write(fd, data, length);

	//Check if the write operation was successful
	if (result != length)
    {
        perror("I2C write failed");
        return false;
    }

    return true;
}

/*
@Description: Writes data to the PCA9685 device and then reads data from it over I2C. Validates the file descriptor and data before performing the operation.
@input parameters: write_data, Pointer to the data buffer to write.
				   write_length, The number of bytes to write from the write_data buffer.
				   read_data, Pointer to the data buffer to read into.
				   read_length, The number of bytes to read into the read_data buffer.
@return value : true if the write and read operations were successful, false otherwise.
*/
bool PCA9685::write_data_then_read_data(std::uint8_t* write_data, std::uint16_t write_length, std::uint8_t* read_data, std::uint16_t read_length)
{
	if (fd < 0 || write_data == NULL || write_length == 0 || read_data == NULL || read_length == 0)
	{
		return false;
	}

	//Set up the I2C messages for the write and read operations
	struct i2c_msg messages[2] = {};
	
	//write the register address first
	messages[0].addr = pca9685_i2c_address;
	messages[0].flags = 0; //Write operation
	messages[0].len = write_length;
	messages[0].buf = write_data;

	//Next send the read register value
	messages[1].addr = pca9685_i2c_address;
	messages[1].flags = I2C_M_RD;
	messages[1].len = read_length;
	messages[1].buf = read_data;

	struct i2c_rdwr_ioctl_data transaction = {};

    transaction.msgs  = messages;
    transaction.nmsgs = 2;

	//Perform the I2C_RDWR ioctl operation to execute the write and read transactions
    int result = ioctl(fd, I2C_RDWR, &transaction);

	///Check if the ioctl operation was successful and if the expected number of messages were processed
    if (result != 2)
    {
        perror("I2C read transaction failed");
        return false;
    }

    return true;
}

/*
@Description: Reads a single byte from a specified register of the PCA9685 device over I2C. Validates the input parameters before performing the operation.
@input parameters: register_address, The address of the register to read from.
				   value, Pointer to the variable where the read value will be stored.
@return value : true if the read operation was successful, false otherwise.	
*/
bool PCA9685::read_register(std::uint8_t register_address, std::uint8_t* value)
{
	if (value == NULL)
    {
        return false;
    }

	return write_data_then_read_data(&register_address, 1, value, 1);
}

/*
@Description: Writes a single byte to a specified register of the PCA9685 device over I2C. Validates the input parameters before performing the operation.
@input parameters: register_address, The address of the register to write to.
				   value, The value to write to the register.
				   num_attempts, The number of attempts to retry the write operation in case of failure.
@return value : true if the write operation was successful, false otherwise.	
*/
bool PCA9685::write_register(std::uint8_t register_address, std::uint8_t value, std::uint8_t num_attempts)
{
	std::uint8_t write_array[] = {register_address, value};

	//Write the register address and value to the PCA9685 device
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

	//Retry the write operation recursively with decremented attempt count
	return write_register(register_address, value, num_attempts - 1);
}


/*
@Description: Enables the auto-increment feature of the PCA9685 device by setting the appropriate bit in the MODE1 register. Validates the read and write operations before performing the operation.
@return value : true if the auto-increment feature was enabled successfully, false otherwise.
*/
bool PCA9685::enable_auto_increment()
{
   	std::uint8_t mode1;

    if (!read_register(PCA9685_MODE1_REGISTER, &mode1)) //Read the current value of the MODE1 register
    {
        return false;
    }

    mode1 = mode1 | PCA9685_MODE1_AUTO_INCREMENT; //Set the auto increment bit (Bit 5) in the MODE1 register

    return write_register(PCA9685_MODE1_REGISTER, mode1, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT);
}

/*
@Description: Writes PWM values to the FULL ON or FULL OFF registers of the PCA9685 device over I2C.
@input parameters: register_address, The address of the register to write to.
				   flag_on_off, A boolean indicating whether to set the FULL ON or FULL OFF bit.
				   num_attempts, The number of attempts to retry the write operation in case of failure.
@return value : true if the write operation was successful, false otherwise.
*/
bool PCA9685::write_pwm_full_on_or_full_off(std::uint8_t register_address, bool flag_on_off, std::uint8_t num_attempts)
{
	std::uint8_t on_lsb  = 0x00;
	std::uint8_t on_msb  = 0x00;
	std::uint8_t off_lsb = 0x00;
	std::uint8_t off_msb = 0x00;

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
	std::uint8_t write_array[] = {register_address, on_lsb, on_msb, off_lsb, off_msb};
	bool status = write_data(write_array, sizeof(write_array));

	if(status)
	{
		return true;
	}
	else
	{
		//If the write operation fails and there are no more attempts left, return false. 
		//Otherwise, wait for 1 millisecond and retry the write operation recursively with decremented attempt count.
		if(num_attempts <= 1)
		{
			return false;
		}
		else
		{
			usleep(1000);
			//Retry the write operation recursively with decremented attempt count
			return this->write_pwm_full_on_or_full_off(register_address, flag_on_off, (num_attempts - 1));
		}
	}
}

/*
@Description: Sets the FULL ON or FULL OFF state for a specific channel of the PCA9685 device over I2C.
@input parameters: channel_number, The channel number (0 to 15) to set the FULL ON or FULL OFF state for.
				   flag_on_off, A boolean indicating whether to set the FULL ON or FULL OFF state.
@return value : true if the operation was successful, false otherwise.		
*/
bool PCA9685::set_pwm_full_on_or_off(std::uint8_t channel_number, bool flag_on_off)
{
	//check if the channel number is valid 
	if(channel_number > PCA9685_CHANNEL_MAX)
	{
		return false;
	}

	std::uint8_t channel_start_reg = PCA9685_REGISTER_CHANNEL_0_ON_L + (4 * channel_number);

	//Write the FULL ON or FULL OFF state to the appropriate registers for the specified channel
	bool status = this->write_pwm_full_on_or_full_off(channel_start_reg, flag_on_off, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT);

	return status; //returns true if status is success/ false if failure
}

/*
@Description: Sets all channels of the PCA9685 device to FULL OFF state over I2C.
@return value : true if the operation was successful, false otherwise.	
*/
bool PCA9685::set_all_channels_full_off()
{
	//Write the FULL OFF state to the ALL CHANNELS registers of the PCA9685 device
	return write_pwm_full_on_or_full_off(PCA9685_ALL_CHANNEL_ON_L, false, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT); //returns true if status is success/ false if failure
}

/*
@Description : Writes PWM values to the specified register of the PCA9685 device over I2C. Validates the input parameters before performing the operation.
@input parameters: register_address, The address of the register to write to.
				   on_count, The ON count value to write to the register.
				   off_count, The OFF count value to write to the register.
				   num_attempts, The number of attempts to retry the write operation in case of failure.
@return value : true if the write operation was successful, false otherwise.
*/
bool PCA9685::write_pwm_pulse(std::uint8_t register_address, std::uint16_t on_count, std::uint16_t off_count, std::uint8_t num_attempts)
{
	if(on_count > RESOLUTION || off_count > RESOLUTION)
	{
		return false;
	}

	std::uint8_t write_array[5];

	write_array[0] = register_address; //the Pin addresss you want to control

	//ON Counter
	write_array[1] = on_count & 0xFF;
	write_array[2] = (on_count >> 8) & 0x0F;

	//OFF Counter
	write_array[3] = off_count & 0xFF;
	write_array[4] = (off_count >> 8) & 0x0F;

	//Write the ON and OFF counts to the PCA9685 device
	if(write_data(write_array, sizeof(write_array)))
	{
		return true;
	}

	//If the write operation fails and there are no more attempts left, return false.
	if(num_attempts <= 1)
	{
		return false;
	}

	usleep(1000);

	return write_pwm_pulse(register_address, on_count, off_count, (num_attempts - 1));
}

/*
@Description : Reads PWM pulse bytes from the specified register of the PCA9685 device over I2C. Validates the input parameters before performing the operation.
@input parameters: register_address, The address of the register to read from.
				   on_bytes, A pointer to store the ON bytes read from the register.
				   off_bytes, A pointer to store the OFF bytes read from the register.
@return value : true if the read operation was successful, false otherwise.
*/
bool PCA9685::read_pwm_pulse_bytes(std::uint8_t register_address, std::uint16_t * on_bytes, std::uint16_t * off_bytes)
{
	if (on_bytes == NULL || off_bytes == NULL)
    {
        return false;
    }

	std::uint8_t read_array[4] = {0};

	//Read the ON and OFF bytes from the PCA9685 device
	if(!write_data_then_read_data(&register_address, 1, read_array, 4))
	{
		return false;
	}

	//{ON_LSB, ON_MSB, OFF_LSB, OFF_MSB}
	*on_bytes = read_array[0] | ((read_array[1] & 0x0F) << 8);
	*off_bytes = read_array[2] | ((read_array[3] & 0x0F) << 8);

	return true;
}

/*
@Description : Sets the PWM frequency of the PCA9685 device by calculating and writing the appropriate prescale value to the PRESCALE register. Validates the input frequency and performs necessary operations to change the frequency.
@input parameters: freq_in_hz, The desired PWM frequency in Hertz.
@return value : true if the PWM frequency was set successfully, false otherwise.
@Usage example : PCA9685 pca9685;
				pca9685.set_pwm_frequency_in_hz(50.0); // Set PWM frequency to 50 Hz		
*/
bool PCA9685::set_pwm_frequency_in_hz(double freq_in_hz)
{
	if(freq_in_hz <= 0)
	{
		return false;
	}

	double prescaleval = (osc_freq_hz / (freq_in_hz * RESOLUTION)) - 1.0;

	double rounded_prescale = prescaleval + 0.5; //Round to nearest integer

	if(rounded_prescale < PCA9685_MIN_PRESCALE || rounded_prescale > PCA9685_MAX_PRESCALE)
	{
		return false;
	}

	std::uint8_t prescale = static_cast<std::uint8_t>(rounded_prescale);

	std::uint8_t old_mode;
	if(!get_mode1(&old_mode))
	{
		return false;
	}

	//Set the PCA9685 to sleep mode before changing the prescale value
	std::uint8_t new_mode = (old_mode & ~PCA9685_MODE1_RESTART) | PCA9685_MODE1_SLEEP; //Set sleep bit (Bit 4) to 1

	if(!write_register(PCA9685_MODE1_REGISTER, new_mode, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT))
	{
		return false;
	}

	//Write the new prescale value to the PCA9685
	if(!write_register(PCA9685_PRESCALE, prescale, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT))
	{	
		return false;
	}

	//Restore the PCA9685 to its original mode and restart it
	if(!write_register(PCA9685_MODE1_REGISTER, old_mode, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT))
	{
		return false;
	}

	usleep(500); //Wait for 500 microseconds to allow the oscillator to stabilize

	//Set the restart bit (Bit 7) to 1 to restart the PCA9685
	if(!write_register(PCA9685_MODE1_REGISTER, old_mode | PCA9685_MODE1_RESTART, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT))
	{
		return false;
	}	

	return true;
}

/*
@Description : Gets the current PWM frequency of the PCA9685 device by reading the prescale value from the PRESCALE register and calculating the frequency based on the oscillator frequency and resolution.
@input parameters: freq_in_hz, A reference variable to store the calculated PWM frequency in Hertz.
@return value : true if the PWM frequency was retrieved successfully, false otherwise.		
*/
bool PCA9685::get_pwm_frequency_in_hz(double& freq_in_hz)
{
	std::uint8_t prescale;
	if(!read_register(PCA9685_PRESCALE, &prescale))
	{
		return false;
	}

	freq_in_hz = osc_freq_hz / (RESOLUTION * (prescale + 1.0));

	return true;
}

/*
@Description : Reads the MODE1 register of the PCA9685 device over I2C. Validates the input parameter before performing the operation.
@input parameters: mode1, A pointer to store the value read from the MODE1 register
@return value : true if the read operation was successful, false otherwise.
*/
bool PCA9685::get_mode1(std::uint8_t *mode1)
{
	if(mode1 == NULL)
	{
		return false;
	}

	return read_register(PCA9685_MODE1_REGISTER, mode1);
}

/*
@Description : Reads the MODE2 register of the PCA9685 device over I2C. Validates the input parameter before performing the operation.
@input parameters: mode2, A pointer to store the value read from the MODE2 register
@return value : true if the read operation was successful, false otherwise.
*/
bool PCA9685::get_mode2(std::uint8_t *mode2)
{
	if(mode2 == NULL)
	{
		return false;
	}

	return read_register(PCA9685_MODE2_REGISTER, mode2);
}

/*
@Description : Drives a specific channel of the PCA9685 device with a pulse width in microseconds. Validates the input parameters and calculates the ON and OFF counts based on the desired pulse width and current PWM frequency.
@input parameters: channel, The channel number (0 to 15) to drive.
				   pulse_us, The desired pulse width in microseconds.
@return value : true if the operation was successful, false otherwise.
*/
bool PCA9685::set_pulse_us(int channel, double pulse_us)
{
	//Check if the channel number is valid and the pulse width is non-negative
	if(channel < PCA9685_CHANNEL_MIN || channel > PCA9685_CHANNEL_MAX)
	{
		return false;
	}

	//Check if the pulse width is non-negative
	if(pulse_us < 0)
	{
		return false;
	}

	double freq_in_hz;
	if(!get_pwm_frequency_in_hz(freq_in_hz))
	{
		return false;
	}

	//Calculate the count value based on the desired pulse width in microseconds and the current PWM frequency
	double count_value = (pulse_us * freq_in_hz * RESOLUTION) / 1000000.0; 

	if(count_value < 0 || count_value > RESOLUTION)
	{
		return false;
	}

	std::uint16_t on_count = 0;
	std::uint16_t off_count = static_cast<std::uint16_t>(count_value + 0.5); //0.5 for rounding to nearest integer

	std::uint8_t register_address = PCA9685_REGISTER_CHANNEL_0_ON_L + (4 * channel); //Calculate the register address for the specified channel

	//Write the ON and OFF counts to the PCA9685 device for the specified channel
	return write_pwm_pulse(register_address, on_count, off_count, PCA9685_I2C_WRITE_ATTEMPTS_DEFAULT);
}

/*
@Description : Resets the PCA9685 device by sending a software reset command over I2C. Validates the operation and re-enables auto-increment after the reset.
@return value : true if the reset operation was successful, false otherwise.
*/
bool PCA9685::reset()
{
	//Send a software reset command to the PCA9685 device using the General Call Address (0x00) and the Software Reset Command (0x06)
	std::uint8_t reset_command = PACA9685_SOFTWARE_RESET;
	struct i2c_msg message = {};

	message.addr = PCA9685_I2C_GENERAL_CALL_ADDRESS;
	message.flags = 0; //Write operation
	message.len = 1; //Length of the reset command
	message.buf = &reset_command; 

	//Set up the I2C transaction structure for the ioctl operation
	struct i2c_rdwr_ioctl_data transaction = {};
	transaction.msgs  = &message;
	transaction.nmsgs = 1;

	//Perform the I2C_RDWR ioctl operation to send the reset command
	int result = ioctl(fd, I2C_RDWR, &transaction);

	if(result != 1)
	{
		perror("I2C reset transaction failed");
		return false;
	}

	usleep(500); //Wait for 500 microseconds to allow the PCA9685 to reset

	return enable_auto_increment(); //Re-enable auto-increment after reset
}
