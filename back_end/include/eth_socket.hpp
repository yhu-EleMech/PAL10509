/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef __ETH_SOCKET_HPP
#define __ETH_SOCKET_HPP

#include <string>
#include <vector>
#include <sstream>

#include <sys/types.h>
#include <sys/socket.h>

#include <boost/asio.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/move/unique_ptr.hpp>
#include <boost/bind.hpp>
#include <boost/thread.hpp>
#include <boost/system/error_code.hpp>
#include <boost/system/system_error.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <boost/optional/optional.hpp>
#include <boost/lockfree/queue.hpp>

#include "logging.hpp" // Boost logging

#define MAX_RESPONSE_SIZE_SOCKET 1024

class eth_socket
{
public:
	// Functions
	eth_socket(bool debug, std::string host, int port, char delimiter, unsigned int timeout, int host_number);
	~eth_socket();
	bool check_socket_status(void);
	void write_data(std::string data);

	// variables
	boost::atomic<bool> socket_error{false};
	boost::atomic<bool> keep_alive_rec{false};
	std::string socket_message;
	boost::lockfree::queue<int> seq_events{1000};

private:
	// configuration
	bool debug = false;
	std::string host = "10.0.0.4";
	unsigned int port = 1337;
	char delimiter = '\x0A';	  // new line
	unsigned int timeout = 10000; // milliseconds
	int host_num = 0;			  // for logging

	// Functions
	void read_data(void);
	std::string hex_str_to_binary(std::string hex_str);

	/// Socket Callbacks
	void socket_connect_callback(const boost::system::error_code &error);
	void socket_write_data_callback(const boost::system::error_code &error, size_t bytes_transferred);
	void socket_read_data_callback(const boost::system::error_code &error, size_t bytes_transferred);

	// Variables
	boost::mutex mutex;
	boost::asio::io_service io_service;
	boost::shared_ptr<boost::asio::io_service::work> work;
	boost::thread io_service_thread;
	boost::movelib::unique_ptr<boost::asio::ip::tcp::socket> socket;
	boost::asio::streambuf response_data_socket;
	char read_buffer_socket[MAX_RESPONSE_SIZE_SOCKET];
	boost::system::error_code error;
};

#endif // __eth_socket_HPP
