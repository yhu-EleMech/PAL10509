/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef STREAM_EVENTS_HPP
#define STREAM_EVENTS_HPP

#include <boost/asio.hpp>
#include <boost/system/error_code.hpp>
#include <boost/system/system_error.hpp>
#include <boost/bind.hpp>
#include <boost/thread.hpp>
#include <boost/range/adaptor/sliced.hpp>
#include <boost/lockfree/spsc_queue.hpp>
#include <boost/atomic.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/tokenizer.hpp>

#include <string>
#include <vector>
#include <iomanip>
#include <fstream>
#include <linux/input.h> // allows 'input_event'
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <array>
#include <sstream>
#include <bitset>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>

#include "logging.hpp" // Boost logging

// leafpad /var/log/Xorg.0.log
// leafpad /proc/bus/input/devices

class stream_events
{
public:
	/// Functions
	stream_events(std::string device_vid, std::string device_pid, char delimiter, bool debug);
	~stream_events();
	// Connection
	void reset_usb_device();
	void reset_usb_device_hardware(std::string device_vid, std::string device_pid, int reset_type, bool testing = false);
	bool check_port_status();
	// Read
	void async_read_some_stream();
	void async_read_until_stream();
	// Other
	std::vector<std::string> get_usb_information(std::string device_vid, std::string device_pid);

	/// Variables
	boost::lockfree::spsc_queue<std::string, boost::lockfree::capacity<1024>> device_data_queue; // single producer, single consumer queue
	boost::atomic<bool> callback_error{false};

private:
	// callbacks
	void data_received_some_stream(const boost::system::error_code &error, size_t bytes_transferred);
	void data_received_delimiter(const boost::system::error_code &error, size_t bytes_transferred);

	// utility functions
	void populate_event_codes(std::string device_path);
	std::string command_response(const char *cmd);
	std::string ev_key_to_ascii(bool shift_key_pressed, std::string ev_key);
	std::vector<std::string> delimiter_str_to_svec(std::string delimiter_str, std::string delimiter);

	// Variables
	bool debug;
	char delimiter;
	int fd; // file descriptor
	boost::mutex mutex;
	boost::asio::io_service io_service;
	boost::shared_ptr<boost::asio::io_service::work> work;
	boost::thread io_service_thread;
	boost::shared_ptr<boost::asio::posix::stream_descriptor> str_desc;
	boost::asio::streambuf response_data;
	std::vector<input_event> input_event_vect;
	std::vector<std::string> evtest_code_key;
	boost::atomic<bool> shift_key_pressed{false};
};

#endif
