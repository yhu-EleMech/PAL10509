/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

// dmesg | grep tty (show serial port information)

#ifndef __SERIAL_COMM_HPP
#define __SERIAL_COMM_HPP

#include <boost/asio.hpp>
#include <boost/asio/serial_port.hpp>
#include <boost/system/error_code.hpp>
#include <boost/system/system_error.hpp>
#include <boost/bind.hpp>
#include <boost/thread.hpp>
#include <boost/lockfree/spsc_queue.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/atomic.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>

#include <string>
#include <vector>
#include <bitset>
#include <iostream>
#include <iomanip>
#include <memory>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <cstdio>
#include <stdexcept>
#include <array>

#include "logging.hpp" // Boost logging

#define MAX_RESPONSE_SIZE 1024

class serial_comm
{
public:
	// Functions
	serial_comm(std::string device_name, unsigned int baud_rate, char delimiter, bool testing, bool debug);
	~serial_comm();

	/// Connection
	void flush_serial_port(int flush_command);
	int reset_usb_device(void);
	bool check_port_status(void);

	/// Read
	void read_data(void);
	void read_some(void);
	void async_read(void);
	void async_read_some(void);
	void async_read_until(void);

	/// Write
	void write_data(std::string data);
	void write_some(std::string data);
	void async_write(std::string data);

	/// Other
	std::string decimal_to_binary_str(unsigned long decimal);
	unsigned long binary_str_to_decimal(std::string binary_str);
	std::string execute_command(const char *cmd);

	// Variables
	enum flush_commands
	{
		READ = 1,
		WRITE = 2,
		BOTH = 3
	};
	boost::lockfree::spsc_queue<std::string, boost::lockfree::capacity<1024>> serial_read_data_queue; // single producer, single consumer queue
	boost::atomic<bool> write_complete{false};
	boost::atomic<bool> callback_error{false};

private:
	// read callbacks
	void data_received(const boost::system::error_code &error, size_t bytes_transferred);
	void data_received_some(const boost::system::error_code &error, size_t bytes_transferred);
	void data_received_delimiter(const boost::system::error_code &error, size_t bytes_transferred);
	// write callbacks
	void data_written(const boost::system::error_code &error, size_t bytes_transferred);

	// variables
	bool debug;
	char delimiter;
	unsigned int min_bytes_to_read = 2; // int is 4 bytes
	char read_buffer[MAX_RESPONSE_SIZE];

	boost::mutex mutex;
	boost::asio::io_service io_service;
	boost::shared_ptr<boost::asio::io_service::work> work;
	boost::thread io_service_thread;
	boost::system::error_code error;
	boost::asio::streambuf response_data;
	boost::shared_ptr<boost::asio::serial_port> serial;
};

#endif // __SERIAL_COMM_HPP
