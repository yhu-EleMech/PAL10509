/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/eth_socket.hpp"

eth_socket::eth_socket(bool debug, std::string host, int port, char delimiter, unsigned int timeout, int host_num) // class constructor
{
	INFO << "started; host_num = " << host_num;

	try
	{
		// set variables
		this->debug = debug;
		this->host = host;
		this->port = port;
		this->delimiter = delimiter;
		this->timeout = timeout;
		this->host_num = host_num;

		// open socket
		INFO << "host = " << host << "; port = " << port;

		// create endpoint
		boost::asio::ip::tcp::endpoint remote_endpoint(
			boost::asio::ip::address::from_string(host),
			port);

		// create socket
		socket.reset(new boost::asio::ip::tcp::socket(io_service));

		// connect socket
		socket->async_connect(remote_endpoint,
							  boost::bind(
								  &eth_socket::socket_connect_callback,
								  this, boost::asio::placeholders::error));

		// give IO service work and start running thread
		work = boost::make_shared<boost::asio::io_service::work>(io_service);
		io_service_thread = boost::thread([this]
										  {
											  io_service.run();
											  INFO << "io_service_thread stopping"; });
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -1;
		return;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended; host_num = " << host_num;
}

eth_socket::~eth_socket() // class destructor
{
	INFO << "started; host_num = " << host_num;

	try
	{
		// close TCP socket
		if (socket.get())
		{
			if (socket->is_open())
			{
				INFO << "close TCP socket";
				socket->cancel();
				socket->close();
				socket.reset();
			}
			else
			{
				WARNING << "socket is not open";
			}
		}
		else
		{
			WARNING << "socket is null";
		}

		// stop IO service
		INFO << "stop IO service";
		io_service.post([this]()
						{
							// let io_service run out of work
							work.reset(); });
		if (io_service_thread.joinable())
		{
			INFO << "end IO service thread";
			io_service_thread.join();
		}
		io_service.stop();
		if (!io_service.stopped())
		{
			WARNING << "IO service did not stop";
		}
		io_service.reset();
	}
	catch (int error_socket)
	{
		ERROR << "error_socket = " << error_socket;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended; host_num = " << host_num;
}

// Connection

bool eth_socket::check_socket_status(void)
{
	try
	{
		if (socket.get())
		{
			if (socket->is_open())
			{
				if (debug)
				{
					INFO << "socket is open; host_num = " << host_num;
				}
				return true;
			}
			else
			{
				WARNING << "socket is not open";
				return false;
			}
		}
		else
		{
			WARNING << "socket is null";
			return false;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
}

// Write

void eth_socket::write_data(std::string data)
{
	boost::mutex::scoped_lock lock(mutex);

	if (debug)
	{
		INFO << "started; host_num = " << host_num;
	}

	try
	{
		// check socket status
		if (!socket.get())
		{
			WARNING << "socket is null";
			throw -2;
		}
		else if (!socket->is_open())
		{
			WARNING << "socket is not open";
			throw -3;
		}

		// start asynchronous write
		socket->async_write_some(
			boost::asio::buffer(data.c_str(), data.size()),
			boost::bind(
				&eth_socket::socket_write_data_callback,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
	{
		INFO << "ended; host_num = " << host_num;
	}

	return;
}

// Read

void eth_socket::read_data(void)
{
	if (debug)
	{
		INFO << "started; host_num = " << host_num;
	}

	try
	{

		// check socket status
		if (!socket.get())
		{
			WARNING << "socket is null";
			socket_error = true;
			return;
		}
		else if (!socket->is_open())
		{
			WARNING << "socket is not open";
			socket_error = true;
			return;
		}

		// start asynchronous write
		boost::asio::async_read_until(
			*socket, response_data_socket, delimiter,
			boost::bind(
				&eth_socket::socket_read_data_callback,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
	{
		INFO << "ended; host_num = " << host_num;
	}

	return;
}

// Callbacks

void eth_socket::socket_connect_callback(const boost::system::error_code &error)
{
	if (debug)
	{
		INFO << "started; host_num = " << host_num;
	}

	try
	{
		// check for errors
		if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str() << "; host_num = " << host_num;
			socket_error = true;
			return;
		}
		else if (!socket.get())
		{
			WARNING << "socket is null";
			socket_error = true;
			return;
		}
		else
		{
			INFO << "connection to " << host << ":" << port << " succeeded; host_num = " << host_num;
		}

		// 2. set socket keep alive
		boost::asio::socket_base::keep_alive opt_keep_alive(true);
		boost::system::error_code ec;
		socket->set_option(opt_keep_alive, ec);
		if (ec)
		{
			ERROR << "ec.message() >> " << ec.message().c_str();
			socket_error = true;
			return;
		}
		struct timeval tv;
		tv.tv_sec = timeout / 1000;
		tv.tv_usec = timeout % 1000;
		setsockopt(socket->native_handle(), SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
		setsockopt(socket->native_handle(), SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

		// read continuously from socket
		read_data();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		socket_error = true;
		return;
	}

	if (debug)
	{
		INFO << "ended; host_num = " << host_num;
	}

	return;
}

void eth_socket::socket_write_data_callback(const boost::system::error_code &error, size_t bytes_transferred)
{
	if (debug)
	{
		INFO << "started; host_num = " << host_num;
	}

	try
	{
		// 1. check for errors
		if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str() << "; host_num = " << host_num;
			socket_error = true;
			return;
		}

		if (debug)
		{
			INFO << "data written to " << host << ":" << port << " succeeded; bytes_transferred = " << bytes_transferred << "; host_num = " << host_num;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		socket_error = true;
		return;
	}

	if (debug)
	{
		INFO << "ended; host_num = " << host_num;
	}

	return;
}

void eth_socket::socket_read_data_callback(const boost::system::error_code &error, size_t bytes_transferred)
{
	if (debug)
	{
		INFO << "started; host_num = " << host_num;
	}

	std::string socket_read_data, message, mark;
	boost::property_tree::ptree pt;
	std::stringstream ss;

	try
	{
		// reset io_service
		io_service.reset();

		// check for errors
		if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str() << "; host_num = " << host_num;
			socket_error = true;
			return;
		}
		else if (!socket.get())
		{
			WARNING << "socket is null";
			socket_error = true;
			return;
		}
		else if (!socket->is_open())
		{
			WARNING << "socket is not open";
			socket_error = true;
			return;
		}

		// get data
		std::istream response_data_stream(&response_data_socket);
		std::getline(response_data_stream, socket_read_data);
		if (debug)
		{
			INFO << "socket_read_data = " << socket_read_data << "; bytes_transferred = " << bytes_transferred << "; host_num = " << host_num;
		}

		// handle response
		if (socket_read_data.length())
		{
			// check known responses first
			if (socket_read_data.find("Welcome to ACT") != std::string::npos)
			{
				INFO << "read connection established"
					 << "; host_num = " << host_num;
			}
			else if (socket_read_data.find("REPLY00") != std::string::npos) // LR-6 response
			{
				keep_alive_rec = true;
			}
			else if (socket_read_data.find("REPLY01") != std::string::npos) // XT-5 response
			{
				keep_alive_rec = true;
			}
			else
			{
				ss << socket_read_data;

				// parse JSON
				try
				{
					boost::property_tree::read_json(ss, pt);
					boost::optional<boost::property_tree::ptree &> child = pt.get_child_optional("mark");
					if (child)
					{
						mark = pt.get<std::string>("mark");
						if (debug)
						{
							INFO << "mark = " << mark << "; host_num = " << host_num;
						}
						socket_message = mark;
						seq_events.push(37); // Proximity Card Scanned
					}
				}
				catch (const boost::property_tree::json_parser_error &pt_err)
				{
					WARNING << "JSON parse error >> error = " << pt_err.message().c_str();
				}
			}
		}
		else
		{
			INFO << "no data to read";
		}

		// restart read
		boost::asio::async_read_until(
			*socket, response_data_socket, delimiter,
			boost::bind(
				&eth_socket::socket_read_data_callback,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		socket_error = true;
		return;
	}

	if (debug)
	{
		INFO << "ended; host_num = " << host_num;
	}

	return;
}

// Other

std::string eth_socket::hex_str_to_binary(std::string hex_str)
{
	std::string binary_str, extract_str;

	try
	{
		assert(hex_str.length() % 2 == 0); // throw exception if string length is not even
		binary_str.reserve(hex_str.length() / 2);
		for (std::string::const_iterator pos = hex_str.begin(); pos < hex_str.end(); pos += 2)
		{
			extract_str.assign(pos, pos + 2);
			binary_str.push_back(std::stoi(extract_str, nullptr, 16));
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return binary_str;
}

/* Notes
****************************************************************************************************************************************

*/
