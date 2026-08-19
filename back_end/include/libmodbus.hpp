/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef LIBMODBUS_HPP
#define LIBMODBUS_HPP

#include <boost/thread/mutex.hpp>

#include <string>
#include <vector>

#include "logging.hpp"	   // Boost logging
#include <modbus/modbus.h> // libmodbus

class libmodbus // Modbus
{
public:
	libmodbus(std::string host, int port, int timeout_sec, bool debug, bool adv_debug);
	~libmodbus(void);

	// read
	std::vector<float> read_floats(int address, int num_read, int read_order); // FC 3 (0x03)
	std::vector<float> read_floats1(int address, int num_read);				   // FC 3 (0x03)
	std::vector<float> read_uints(int address, int num_read);				   // FC 3 (0x03)
	std::vector<float> read_bits(int address, int num_read);				   // FC 1 (0x01)
	std::vector<float> read_input_bits(int address, int num_read);			   // FC 2 (0x02)

	// write
	void write_floats(int address, std::vector<float> data);						  // FC 16 (0x10)
	void write_floats1(int address, std::vector<float> data, bool little_endianness); // FC 16 (0x10)
	void write_uints(int address, std::vector<float> data_write);					  // FC 16 (0x10)
	void write_bits(int address, std::vector<float> data_write);					  // FC 15 (0x0F)
private:
	boost::mutex mutex;
	modbus_t *ctx = NULL;
	int modbus_port = 502; // 502 is default
	int ret = 0;
	uint32_t connection_timeout_sec = 10, connection_timeout_usec = 0;
	bool debug, adv_debug;
};

#endif
