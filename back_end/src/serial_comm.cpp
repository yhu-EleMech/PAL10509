/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/serial_comm.hpp"

serial_comm::serial_comm(std::string device_name, unsigned int baud_rate, char delimiter, bool testing, bool debug) // class constructor
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started device_name" << device_name <<  std::endl;

	std::string result, line, device_path;
	std::vector<std::string> svec;
	std::size_t pos;

	try
	{
		// set variables
		this->delimiter = delimiter;
		this->debug = debug;

		// call find_usb.sh
		if (testing)
		{
			WARNING << "using script in testing mode: /home/elemech/Documents/github/test/lvk204-25/shell/find_usb.sh";
			// lsusb -v -d 1b3d:0157
			result = execute_command("/home/elemech/Documents/github/test/lvk204-25/shell/find_usb.sh");
			INFO << "result = " << result;
		}
		else
		{
			result = execute_command("/home/elemech/Documents/pal/shell/find_usb.sh");
		}

		// split response into vector
		std::stringstream ss(result);
		while (std::getline(ss, line, '\n'))
		{
			svec.push_back(line);
		}

		// search for display_name
		for (size_t i = 0; i < svec.size(); i++)
		{
			// Example target line = "/dev/ttyUSB1 - MO_LK204-25-USB_0pwCf8D1"
			if ((svec.at(i).find(device_name)) != std::string::npos)
			{
				if ((svec.at(i).find("ttyUSB")) != std::string::npos) // avoid gpio
				{
					pos = svec.at(i).find(" ");
					device_path = svec.at(i).substr(0, pos);
				}
			}
		}
		if (device_path.empty())
		{
			ERROR << "device path not found";
			throw -2;
		}
		INFO << "device_path = " << device_path << "; device_name = " << device_name;

		// create serial port
		serial.reset(new boost::asio::serial_port(io_service));

		// connect to serial device
		serial->open(device_path, error);
		if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			throw -3;
		}

		// set serial options
		serial->set_option(boost::asio::serial_port_base::baud_rate(baud_rate));
		serial->set_option(boost::asio::serial_port_base::character_size(8));
		serial->set_option(boost::asio::serial_port_base::stop_bits(boost::asio::serial_port_base::stop_bits::one));

		// set parity: none, odd, even
		serial->set_option(boost::asio::serial_port_base::parity(boost::asio::serial_port_base::parity::none));

		// set flow_control: none, software, hardware
		serial->set_option(boost::asio::serial_port_base::flow_control(boost::asio::serial_port_base::flow_control::none));
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}

serial_comm::~serial_comm(void) // class destructor
{
	INFO << "started";

	try
	{
		if (serial.get())
		{
			if (serial->is_open())
			{
				serial->cancel();
				serial->close();
			}
		}
		else
		{
			WARNING << "serial is not open";
		}

		// stop io_service
		INFO << "stop io_service";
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
			WARNING << "io_service did not stop";
		}
		io_service.reset();
	}
	catch (int error)
	{
		ERROR << "error = " << error;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended";
}

// Connection

void serial_comm::flush_serial_port(int flush_command)
{
	if (debug)
		INFO << "started";

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial port is not open";
		}
		else
		{
			switch (flush_command)
			{
			case 1: // TCIFLUSH = flushes data received but not read
			{
				if (tcflush(serial->lowest_layer().native_handle(), TCIFLUSH) < 0)
				{
					ERROR << "errno = " << std::strerror(errno);
					throw -3;
				}
				break;
			}
			case 2: // TCOFLUSH = flushes data written but not transmitted
			{
				if (tcflush(serial->lowest_layer().native_handle(), TCOFLUSH) < 0)
				{
					ERROR << "errno = " << std::strerror(errno);
					throw -4;
				}
				break;
			}
			case 3: // TCIOFLUSH = flushes both data received but not read, and data written but not transmitted
			{
				if (tcflush(serial->lowest_layer().native_handle(), TCIOFLUSH) < 0)
				{
					ERROR << "errno = " << std::strerror(errno);
					throw -5;
				}
				break;
			}
			default:
			{
				WARNING << flush_command << " unhandled";
				break;
			}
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

	return;
}

int serial_comm::reset_usb_device(void)
{
	INFO << "started";

	int ret = 0;

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial port is not open";
		}
		else
		{
			ret = ioctl(serial->lowest_layer().native_handle(), USBDEVFS_RESET, 0);
			if (ret < 0)
			{
				ERROR << "ioctl >> USBDEVFS_RESET >> errno = " << std::strerror(errno);
				throw -3;
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		return -1;
	}

	INFO << "ended";

	return 0;
}

bool serial_comm::check_port_status(void)
{
	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			return false;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return true;
}

// Read

void serial_comm::read_data(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	std::string data;
	size_t num_bytes_read;
	std::stringstream ss;

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			throw -2;
		}
		num_bytes_read = boost::asio::read(*serial, boost::asio::buffer(read_buffer, MAX_RESPONSE_SIZE));
		ss << std::hex << std::setfill('0');
		for (size_t i = 0; i < num_bytes_read; ++i)
		{
			data += read_buffer[i];
			if (debug)
			{
				ss << std::setw(2) << static_cast<unsigned>(read_buffer[i]);
				std::cout << "read_buffer[" << i << "] = " << read_buffer[i];
			}
		}
		serial_read_data_queue.push(data);
		INFO << "num_bytes_read = " << num_bytes_read << "; data = " << data;
		if (debug)
		{
			INFO << "read_buffer >> (hex) " << ss.str() << "; size = " << ss.str().size();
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

void serial_comm::read_some(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	std::string data;
	size_t num_bytes_read;
	std::stringstream ss;

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			throw -3;
		}
		num_bytes_read = serial->read_some(boost::asio::buffer(read_buffer, MAX_RESPONSE_SIZE));
		ss << std::hex << std::setfill('0');
		for (size_t i = 0; i < num_bytes_read; ++i)
		{
			data += read_buffer[i];
			if (debug)
			{
				ss << std::setw(2) << static_cast<unsigned>(read_buffer[i]) << " ";
				INFO << "read_buffer[" << i << "] = " << read_buffer[i];
			}
		}
		serial_read_data_queue.push(data);
		INFO << "num_bytes_read = " << num_bytes_read << "; data = " << data;
		if (debug)
		{
			INFO << "read_buffer >> (hex) " << ss.str() << "; size = " << ss.str().size();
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

void serial_comm::async_read(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			throw -2;
		}

		boost::asio::async_read(
			*serial,
			boost::asio::buffer(read_buffer, MAX_RESPONSE_SIZE),
			boost::asio::transfer_at_least(min_bytes_to_read),
			boost::bind(
				&serial_comm::data_received,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));

		// give IO service work and start running thread
		work = boost::make_shared<boost::asio::io_service::work>(io_service);
		io_service_thread = boost::thread([this]
										  {
			INFO << "io_service_thread running";
			io_service.run();
			INFO << "io_service_thread stopping"; });
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}

void serial_comm::async_read_some(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			throw -2;
		}

		serial->async_read_some(
			boost::asio::buffer(read_buffer, MAX_RESPONSE_SIZE),
			boost::bind(
				&serial_comm::data_received_some,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));

		// give IO service work and start running thread
		work = boost::make_shared<boost::asio::io_service::work>(io_service);
		io_service_thread = boost::thread([this]
										  {
			INFO << "io_service_thread running";
			io_service.run();
			INFO << "io_service_thread stopping"; });
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}

void serial_comm::async_read_until(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			throw -2;
		}

		boost::asio::async_read_until(
			*serial, response_data, delimiter,
			boost::bind(
				&serial_comm::data_received_delimiter,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));

		// give IO service work and start running thread
		work = boost::make_shared<boost::asio::io_service::work>(io_service);
		io_service_thread = boost::thread([this]
										  {
			INFO << "io_service_thread running";
			io_service.run();
			INFO << "io_service_thread stopping"; });
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}

// Write

void serial_comm::write_data(std::string data)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			throw -3;
		}

		boost::asio::write(
			*serial,
			boost::asio::buffer(data.c_str(), data.size()),
			boost::asio::transfer_at_least(data.size()),
			error);

		if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			throw -4;
		}
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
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

void serial_comm::write_some(std::string data)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			throw -2;
		}

		serial->write_some(boost::asio::buffer(data.c_str(), data.size()), error);
		if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			throw -3;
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

void serial_comm::async_write(std::string data)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	try
	{
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			throw -2;
		}

		boost::asio::async_write(
			*serial,
			boost::asio::buffer(data.c_str(), data.size()),
			boost::asio::transfer_at_least(data.size()),
			boost::bind(
				&serial_comm::data_written,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}

// Callbacks

void serial_comm::data_received(const boost::system::error_code &error, size_t bytes_transferred)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
	{
		INFO << "started";
	}

	std::string serial_read_data;
	std::stringstream ss;

	try
	{
		// check for errors
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			callback_error = true;
			return;
		}
		else if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			callback_error = true;
			return;
		}

		// get data
		ss << std::hex << std::setfill('0');
		for (size_t i = 0; i < bytes_transferred; ++i)
		{
			serial_read_data += read_buffer[i];
			if (debug)
			{
				ss << std::setw(2) << static_cast<unsigned>(read_buffer[i]) << " ";
				// INFO << "read_buffer[" << i << "] = " << read_buffer[i];
			}
		}
		serial_read_data_queue.push(serial_read_data);
		if (debug)
		{
			INFO << "bytes_transferred = " << bytes_transferred << "; serial_read_data = " << serial_read_data << "; read_buffer >> (hex) " << ss.str() << "; size = " << ss.str().size();
		}

		// restart read
		boost::asio::async_read(
			*serial,
			boost::asio::buffer(read_buffer, MAX_RESPONSE_SIZE),
			boost::asio::transfer_at_least(min_bytes_to_read),
			boost::bind(
				&serial_comm::data_received,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		callback_error = true;
		return;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		callback_error = true;
		return;
	}

	if (debug)
		INFO << "ended";

	return;
}

void serial_comm::data_received_some(const boost::system::error_code &error, size_t bytes_transferred)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
	{
		INFO << "started";
	}

	std::string serial_read_data, binary_array_str, serial_read_data_int_array_str, printf_str_total;
	unsigned int serial_read_data_int_array[bytes_transferred];
	unsigned long serial_read_data_int;
	char printf_char[1024];

	try
	{
		// check for errors
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			callback_error = true;
			return;
		}
		else if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			callback_error = true;
			return;
		}

		// handle data
		for (size_t i = 0; i < bytes_transferred; ++i)
		{
			serial_read_data += read_buffer[i];
			if (debug)
				serial_read_data_int_array[i] = read_buffer[i];
		}
		serial_read_data_queue.push(serial_read_data);
		if (debug)
		{
			INFO << "bytes_transferred = " << bytes_transferred << "; serial_read_data = " << serial_read_data;
			if (!serial_read_data.empty())
			{
				serial_read_data_int = strtoul(serial_read_data.c_str(), NULL, 0);
				snprintf(printf_char, sizeof(printf_char), "%s >> %lu (decimal); %#lo (octal); %#lx (hex)", serial_read_data.c_str(), serial_read_data_int, serial_read_data_int, serial_read_data_int);
				std::string printf_str(printf_char);
				INFO << "formatting >> " << printf_str;
			}
			if (bytes_transferred)
			{
				for (size_t i = 0; i < sizeof(serial_read_data_int_array); i++)
				{
					snprintf(printf_char, sizeof(printf_char), "%#x ", serial_read_data_int_array[i]);
					std::string printf_str(printf_char);
					printf_str_total += printf_str;
				}
				INFO << "bytes_transferred (hex) = " << printf_str_total << "; size = " << printf_str_total.size();
			}
		}

		// restart read
		serial->async_read_some(
			boost::asio::buffer(read_buffer, MAX_RESPONSE_SIZE),
			boost::bind(
				&serial_comm::data_received_some,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		callback_error = true;
		return;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		callback_error = true;
		return;
	}

	if (debug)
		INFO << "ended";

	return;
}

void serial_comm::data_received_delimiter(const boost::system::error_code &error, size_t bytes_transferred)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	std::string serial_read_data;

	try
	{
		// check for errors
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			callback_error = true;
			return;
		}
		else if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			callback_error = true;
			return;
		}

		// handle data
		std::istream response_data_stream(&response_data);
		std::getline(response_data_stream, serial_read_data);
		serial_read_data_queue.push(serial_read_data);
		if (debug)
		{
			INFO << "bytes_transferred = " << bytes_transferred << "; serial_read_data = " << serial_read_data;
		}

		// restart read
		boost::asio::async_read_until(
			*serial, response_data, delimiter,
			boost::bind(
				&serial_comm::data_received_delimiter,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		callback_error = true;
		return;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		callback_error = true;
		return;
	}

	if (debug)
		INFO << "ended";

	return;
}

void serial_comm::data_written(const boost::system::error_code &error, size_t bytes_transferred)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		// check for errors
		if (!serial->is_open())
		{
			WARNING << "serial is not open";
			callback_error = true;
			return;
		}
		else if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			callback_error = true;
			return;
		}

		if (debug)
			INFO << "bytes_transferred = " << bytes_transferred;

		write_complete = true;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		callback_error = true;
		return;
	}

	if (debug)
		INFO << "ended";

	return;
}

// Other

std::string serial_comm::decimal_to_binary_str(unsigned long decimal)
{
	std::string binary_str;

	try
	{
		binary_str = std::bitset<8>(decimal).to_string();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return binary_str;
}

unsigned long serial_comm::binary_str_to_decimal(std::string binary_str)
{
	unsigned long decimal;

	try
	{
		decimal = std::bitset<8>(binary_str).to_ulong();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return decimal;
}

// source: http://stackoverflow.com/a/478960
std::string serial_comm::execute_command(const char *cmd)
{
	std::string result;
	std::array<char, 128> buffer;

	try
	{
		std::shared_ptr<FILE> pipe(popen(cmd, "r"), pclose);

		if (!pipe)
		{
			ERROR << "popen error = " << std::strerror(errno);
			throw -2;
		}
		while (!feof(pipe.get()))
		{
			if (fgets(buffer.data(), 128, pipe.get()) != nullptr)
				result += buffer.data();
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return result;
}

/* Notes
****************************************************************************************************************************************
stty -F /dev/ttyS0 -a

eBox 3310
speed 9600 baud; rows 0; columns 0; line = 0;
intr = ^C; quit = ^\; erase = ^?; kill = ^U; eof = ^D; eol = <undef>; eol2 = <undef>; swtch = <undef>; start = ^Q;
stop = ^S; susp = ^Z; rprnt = ^R; werase = ^W; lnext = ^V; flush = ^O; min = 1; time = 0;
-parenb -parodd -cmspar cs8 hupcl -cstopb cread clocal -crtscts
-ignbrk -brkint ignpar -parmrk -inpck -istrip -inlcr -igncr -icrnl -ixon -ixoff -iuclc -ixany -imaxbel -iutf8
-opost -olcuc -ocrnl onlcr -onocr -onlret -ofill -ofdel nl0 cr0 tab0 bs0 vt0 ff0
-isig -icanon -iexten -echo echoe echok -echonl -noflsh -xcase -tostop -echoprt echoctl echoke
****************************************************************************************************************************************
dmesg | grep tty (show serial port information)
****************************************************************************************************************************************
// regular setup: 9600 8-N-1 (no flow control)
stty -F /dev/ttyUSB0 9600 cs8 -parenb -cstopb -crtscts

*/
