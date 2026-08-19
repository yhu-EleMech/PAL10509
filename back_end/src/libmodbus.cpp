/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this sourete code bundle.
 */

#include "../include/libmodbus.hpp"

libmodbus::libmodbus(std::string host, int port, int timeout_sec, bool debug, bool adv_debug)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	int ret = 0;

	try
	{
		this->debug = debug;
		this->adv_debug = adv_debug;

		if (debug)
		{
			DEBUG << "create connection";
		}
		ctx = modbus_new_tcp(host.c_str(), port); // IP address and default Modbus Port (502)
		if (ctx == nullptr)
		{
			ERROR << "modbus_new_tcp error >> error = " << modbus_strerror(errno) << "; host = " << host;
			throw -3;
		}

		if (debug)
		{
			DEBUG << "flush port";
		}
		ret = modbus_flush(ctx);
		if (ret == -1)
		{
			ERROR << "modbus_flush error >> error = " << modbus_strerror(errno);
			throw -4;
		}

		if (adv_debug)
		{
			DEBUG << "enable modbus debugging";
			ret = modbus_set_debug(ctx, true);
			if (ret == -1)
			{
				ERROR << "modbus_set_debug error >> error = " << modbus_strerror(errno);
				throw -5;
			}
		}

		if (debug)
		{
			DEBUG << "set response timeout";
		}
		ret = modbus_set_response_timeout(ctx, timeout_sec, 0);
		if (ret == -1)
		{
			ERROR << "modbus_set_response_timeout error >> error = " << modbus_strerror(errno);
			throw -6;
		}

		if (debug)
		{
			DEBUG << "set the connection to auto reconnect if lost";
		}
		ret = modbus_set_error_recovery(ctx, (modbus_error_recovery_mode)(MODBUS_ERROR_RECOVERY_LINK | MODBUS_ERROR_RECOVERY_PROTOCOL));
		if (ret == -1)
		{
			ERROR << "modbus_set_error_recovery error >> error = " << modbus_strerror(errno);
			throw -7;
		}

		if (debug)
		{
			DEBUG << "connect to host";
		}
		ret = modbus_connect(ctx);
		if (ret == -1)
		{
			ERROR << "modbus_connect >> error = " << modbus_strerror(errno) << "; host = " << host;
			modbus_close(ctx);
			throw -8;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}

libmodbus::~libmodbus(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
		}
		else
		{
			modbus_close(ctx);
			modbus_free(ctx);
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended";

	return;
}

// Read

std::vector<float> libmodbus::read_floats(int address, int num_read, int read_order) // FC 3
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	// modbus registers can hold a maximum of 16 bits, floats are 32 bits (stored in two 16 bit addresses in dc[0]ba[1] order)
	int modbus_offset = 0;
	int num_read_32_bit = num_read * 2;
	int address_32_bit = address * 2 + modbus_offset; // offset for 32 bits
	uint16_t data_read_16_bit[num_read_32_bit];		  // double array size to hold 32 bits
	uint16_t data_read_16_bit_temp[2];
	std::vector<float> fvec;

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}

		// cannot read more than 62 (124) registers
		ret = modbus_read_registers(ctx, address_32_bit, num_read_32_bit, data_read_16_bit);
		if (ret == -1)
		{
			ERROR << "modbus_write_bit >> " << modbus_strerror(errno);
			throw -3;
		}

		// convert read data into floats
		for (int i = 0, j = 0; i < num_read; i++, j += 2)
		{
			if (read_order)
			{
				fvec.push_back(data_read_16_bit[j + 1] << 16 | data_read_16_bit[j]); // 32 bit int = MSW + LSW
			}
			else
			{
				// reverse bit order
				data_read_16_bit_temp[1] = data_read_16_bit[j];
				data_read_16_bit_temp[0] = data_read_16_bit[j + 1];
				// dcba is inverted modbus format
				fvec.push_back(modbus_get_float_dcba(data_read_16_bit_temp));
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return fvec;
}

std::vector<float> libmodbus::read_floats1(int address, int num_read) // FC 3
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	// modbus registers can hold a maximum of 16 bits, floats are 32 bits (stored in two 16 bit addresses in dc[0]ba[1] order)
	int num_read_32_bit = num_read * 2;
	uint16_t data_read_16_bit[num_read_32_bit]; // double array size to hold 32 bits
	uint16_t data_read_16_bit_temp[2];
	std::vector<float> fvec;

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}

		// cannot read more than 62 (124) registers
		ret = modbus_read_registers(ctx, address, num_read_32_bit, data_read_16_bit);
		if (ret == -1)
		{
			ERROR << "modbus_write_bit >> " << modbus_strerror(errno);
			throw -3;
		}

		// convert read data into floats
		for (int i = 0, j = 0; i < num_read; i++, j += 2)
		{
			data_read_16_bit_temp[1] = data_read_16_bit[j];
			data_read_16_bit_temp[0] = data_read_16_bit[j + 1];

			if (debug)
			{
				INFO << "********************************************************************************************";
				INFO << "j = " << j;
				INFO << "abcd >> " << modbus_get_float_abcd(data_read_16_bit_temp);
				INFO << "badc >> " << modbus_get_float_badc(data_read_16_bit_temp); // Big Endianness
				INFO << "cdab >> " << modbus_get_float_cdab(data_read_16_bit_temp);
				INFO << "dcba >> " << modbus_get_float_dcba(data_read_16_bit_temp); // Little Endianness
			}

			// fvec.push_back(modbus_get_float_dcba(data_read_16_bit_temp)); 	// Ubuntu 20.04

			fvec.push_back(modbus_get_float_abcd(data_read_16_bit_temp)); // Ubuntu 18.04, Ubuntu 22.04, Modicon M340

			// fvec.push_back(modbus_get_float_cdab(data_read_16_bit_temp)); 	// Ubuntu 22.04 - MicroLogix 1400
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return fvec;
}

std::vector<float> libmodbus::read_uints(int address, int num_read) // FC 3
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	// modbus registers can hold a maximum of 16 bits, floats are 32 bits (stored in two 16 bit addresses in dc[0]ba[1] order)
	uint16_t data_read_16_bit[num_read]; // double array size to hold 32 bits
	std::vector<float> fvec;

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}
		// cannot read more than 124 registers
		ret = modbus_read_registers(ctx, address, num_read, data_read_16_bit);
		if (ret == -1)
		{
			ERROR << "modbus_write_bit >> " << modbus_strerror(errno);
			throw -3;
		}

		// convert read data into floats
		for (int i = 0, j = 0; i < num_read; i++, j += 2)
		{
			fvec.push_back(data_read_16_bit[i]);
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return fvec;
}

std::vector<float> libmodbus::read_bits(int address, int num_read) // FC 1
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	std::vector<float> fvec;
	uint8_t bits[num_read];

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}
		ret = modbus_read_bits(ctx, address, num_read, bits);
		if (ret == -1)
		{
			ERROR << "modbus_read_bits >> " << modbus_strerror(errno);
			throw -3;
		}
		for (int i = 0; i < num_read; i++)
		{
			fvec.push_back(bits[i]);
			if (debug)
				INFO << "bits[" << i << "] = " << bits[i];
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return fvec;
}

std::vector<float> libmodbus::read_input_bits(int address, int num_read) // FC 2
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	std::vector<float> fvec;
	uint8_t input_bits[num_read];

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}
		ret = modbus_read_input_bits(ctx, address, num_read, input_bits);
		if (ret == -1)
		{
			ERROR << "modbus_read_input_bits >> " << modbus_strerror(errno);
			throw -3;
		}
		for (int i = 0; i < num_read; i++)
		{
			fvec.push_back(input_bits[i]);
			if (debug)
				INFO << "input_bits[" << i << "] = " << input_bits[i];
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return fvec;
}

// Write

void libmodbus::write_floats(int address, std::vector<float> data_write) // FC 6
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	// modbus registers can hold a maximum of 16 bits, floats are 32 bits (stored in two 16 bit addresses in dc[0]ba[1] order)
	int modbus_offset = 0;
	int num_write = data_write.size();
	int num_write_32_bit = num_write * 2;
	int address_32_bit = address * 2 + modbus_offset; // offset for 32 bits
	uint16_t data_write_16_bit[num_write_32_bit];	  // double array size to hold 32 bits
	uint16_t data_write_16_bit_temp[2];
	std::vector<float> fvec;

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}
		// format write data
		// 1234.1234 >> 0x449A 0x43F3 (hex)
		for (int i = 0, j = 0; i < num_write; i++, j += 2)
		{
			// dcba is inverted modbus format
			modbus_set_float_dcba(data_write.at(i), data_write_16_bit_temp);
			// uint16_t order [0] = 17562; [1] = 17395
			if (debug)
				INFO << "modbus_set_float_dcba >> data_write_16_bit_temp >> [0] = " << data_write_16_bit_temp[0] << "; [1] = " << data_write_16_bit_temp[1] << "; address_32_bit = " << address_32_bit;
			// reverse uint16_t order [0] = 17395; [1] = 17562
			data_write_16_bit[j] = data_write_16_bit_temp[1];
			data_write_16_bit[j + 1] = data_write_16_bit_temp[0];
		}
		ret = modbus_write_registers(ctx, address_32_bit, num_write_32_bit, data_write_16_bit);
		if (ret == -1)
		{
			ERROR << "modbus_write_registers = " << modbus_strerror(errno);
			throw -3;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return;
}

void libmodbus::write_floats1(int address, std::vector<float> data_write, bool little_endianness) // FC 6
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	// modbus registers can hold a maximum of 16 bits, floats are 32 bits (stored in two 16 bit addresses in dc[0]ba[1] order)
	int num_write = data_write.size();
	int num_write_32_bit = num_write * 2;
	uint16_t data_write_16_bit[num_write_32_bit]; // double array size to hold 32 bits
	uint16_t data_write_16_bit_temp[2];
	std::vector<float> fvec;

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}

		// convert floats to uint16_t
		for (int i = 0, j = 0; i < num_write; i++, j += 2)
		{
			if (little_endianness)
			{
				modbus_set_float_dcba(data_write.at(i), data_write_16_bit_temp);
			}
			else
			{
				modbus_set_float_badc(data_write.at(i), data_write_16_bit_temp);
			}
			if (debug)
			{
				INFO << "modbus_set_float_dcba >> data_write_16_bit_temp >> [0] = " << data_write_16_bit_temp[0] << "; [1] = " << data_write_16_bit_temp[1];
			}
			data_write_16_bit[j] = data_write_16_bit_temp[1];
			data_write_16_bit[j + 1] = data_write_16_bit_temp[0];
		}
		ret = modbus_write_registers(ctx, address, num_write_32_bit, data_write_16_bit);
		if (ret == -1)
		{
			ERROR << "modbus_write_registers = " << modbus_strerror(errno);
			throw -3;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return;
}

void libmodbus::write_uints(int address, std::vector<float> data_write) // FC 6
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	// modbus registers can hold a maximum of 16 bits, floats are 32 bits (stored in two 16 bit addresses in dc[0]ba[1] order)
	int num_write = data_write.size();
	uint16_t data_write_16_bit[num_write];

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}
		// format write data
		for (int i = 0, j = 0; i < num_write; i++, j += 2)
		{
			data_write_16_bit[i] = data_write.at(i);
		}
		ret = modbus_write_registers(ctx, address, num_write, data_write_16_bit);
		if (ret == -1)
		{
			ERROR << "modbus_write_registers = " << modbus_strerror(errno);
			throw -3;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return;
}

void libmodbus::write_bits(int address, std::vector<float> data_write) // FC 5
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	int num_write = data_write.size();
	uint8_t bits[num_write];

	try
	{
		if (ctx == nullptr)
		{
			ERROR << "connection not open";
			throw -2;
		}
		// set data
		for (int i = 0; i < num_write; i++)
		{
			if (data_write.at(i) == 0)
				bits[i] = false;
			else
				bits[i] = true;
			if (debug)
				INFO << address + i << " = " << bits[i];
		}

		ret = modbus_write_bits(ctx, address, num_write, bits);
		if (ret == -1)
		{
			ERROR << "modbus_write_bits >> " << modbus_strerror(errno);
			throw -3;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
		INFO << "ended";

	return;
}
