/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/stream_events.hpp"

stream_events::stream_events(std::string device_vid, std::string device_pid, char delimiter, bool debug) // class constructor
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::vector<std::string> svec;
	std::string usb_bus_port, event_str, device_path;

	try
	{

		this->debug = debug;
		this->delimiter = delimiter;

		// fill vectors with empty strings
		for (int i = 0; i < 400; i++)
		{
			evtest_code_key.push_back("");
		}

		// get device event number
		svec = get_usb_information(device_vid, device_pid);
		usb_bus_port = svec.at(0);
		event_str = svec.at(1);
		INFO << device_vid << ":" << device_pid << " >> USB Bus-Port = " << usb_bus_port << "; event = " << event_str;

		// build device path
		device_path = "/dev/input/" + event_str;
		if (debug)
			INFO << "device_path = " << device_path;

		// connect to device
		fd = open(device_path.c_str(), O_RDONLY);
		if (fd < 0)
		{
			ERROR << "open >> errno = " << std::strerror(errno);
			throw -4;
		}

		// setup stream descriptor
		// io_service.reset();
		// io_service = boost::make_shared<boost::asio::io_service>();

		str_desc.reset(new boost::asio::posix::stream_descriptor(io_service));
		str_desc->assign(fd); // assign an existing native descriptor to the descriptor

		// populate event codes
		populate_event_codes(device_path);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << " (" << device_vid << ":" << device_pid << ")";
		throw -1;
	}

	INFO << "ended";
}

stream_events::~stream_events(void) // class destructor
{
	INFO << "started";

	try
	{
		// close and reset stream_descriptor
		if (str_desc)
		{
			str_desc->cancel();
			str_desc->close();
			str_desc.reset();
		}
		else
		{
			WARNING << "str_desc is not open";
		}

		// stop io_service
		INFO << "stop io_service";
		io_service.post([this]() {
			work.reset(); // let io_service run out of work
		});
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

void stream_events::reset_usb_device()
{
	INFO << "started";

	int ret = 0;

	try
	{
		if (!str_desc->is_open())
		{
			WARNING << "stream descriptor is not open";
		}
		else
		{
			ret = ioctl(str_desc->lowest_layer().native_handle(), USBDEVFS_RESET, 0); // or IOCTL_USB_RESET
			if (ret < 0)
			{
				ERROR << "ioctl >> USBDEVFS_RESET >> errno = " << std::strerror(errno);
				throw -2;
			}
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

void stream_events::reset_usb_device_hardware(std::string device_vid, std::string device_pid, int reset_type, bool testing)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::vector<std::string> svec;
	std::string usb_bus_port, command;
	int ret = 0;

	try
	{
		// build script command
		switch (reset_type)
		{
		case 0: // reset with bus-port
		{
			// get USB driver name
			svec = get_usb_information(device_vid, device_pid);
			usb_bus_port = svec.at(0);

			// build command
			if (testing)
			{
				command = "echo EleMech0587 | sudo -S /home/elemech/Documents/github/test/stream_events/shell/reset_usb.sh 0 " + usb_bus_port;
			}
			else
			{
				command = "echo EleMech0587 | sudo -S /home/elemech/Documents/pal/shell/reset_usb.sh 0 " + usb_bus_port;
			}
			break;
		}
		case 1: // reset with vid:pid
		{
			if (testing)
			{
				command = "echo EleMech0587 | sudo -S /home/elemech/Documents/github/test/stream_events/shell/reset_usb.sh 1 " + device_vid + " " + device_pid;
			}
			else
			{
				command = "echo EleMech0587 | sudo -S /home/elemech/Documents/pal/shell/reset_usb.sh 1 " + device_vid + " " + device_pid;
			}
			break;
		}
		default:
		{
			ERROR << "reset_type unhandled >> reset_type = " << reset_type;
			throw -3;
		}
		}

		// call script
		ret = system(command.c_str());
		if (ret < 0)
		{
			ERROR << "system >> ret = " << ret << "; command = " << command;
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

	INFO << "ended";

	return;
}

bool stream_events::check_port_status()
{
	try
	{
		if (!str_desc->is_open())
		{
			WARNING << "str_desc is not open";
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

void stream_events::async_read_some_stream()
{
	INFO << "started";

	try
	{
		if (!str_desc->is_open())
		{
			WARNING << "str_desc is not open";
			throw -2;
		}

		input_event_vect.resize(32);
		str_desc->async_read_some(boost::asio::buffer(input_event_vect),
								  boost::bind(
									  &stream_events::data_received_some_stream,
									  this, boost::asio::placeholders::error,
									  boost::asio::placeholders::bytes_transferred));

		// give IO service work and start running thread
		work = boost::make_shared<boost::asio::io_service::work>(io_service);
		io_service_thread = boost::thread([this] {
			INFO << "io_service_thread running";
			io_service.run();
			INFO << "io_service_thread stopping";
		});
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
		return;
	}

	INFO << "ended";

	return;
}

void stream_events::async_read_until_stream()
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	try
	{
		if (!str_desc->is_open())
		{
			WARNING << "str_desc is not open";
			throw -2;
		}

		boost::asio::async_read_until(
			*str_desc, response_data, delimiter,
			boost::bind(
				&stream_events::data_received_delimiter,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));

		// give IO service work and start running thread
		work = boost::make_shared<boost::asio::io_service::work>(io_service);
		io_service_thread = boost::thread([this] {
			io_service.run();
			INFO << "io_service_thread stopping";
		});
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

void stream_events::data_received_some_stream(const boost::system::error_code &error, size_t bytes_transferred)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	//struct input_event ev;
	std::vector<std::string> ev_status = {"RELEASED", "PRESSED", "REPEATED"};
	std::string ev_key, ev_key_ascii;
	bool adv_debug = false;

	if (adv_debug)
	{
		INFO << "started";
	}

	try
	{
		if (!str_desc->is_open())
		{
			WARNING << "str_desc is not open";
			callback_error = true;
			return;
		}
		else if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			callback_error = true;
			return;
		}

		// show output
		auto const n = bytes_transferred / sizeof(input_event);
		for (auto &ev : input_event_vect | boost::adaptors::sliced(0, n))
		{
			if (adv_debug)
				INFO << "event type = " << ev.type << "; event code = " << ev.code << "; event value = " << ev.value;
			if (ev.type == EV_KEY && ev.value >= 0 && ev.value <= 2)
			{
				if (ev_status.at(ev.value) == "PRESSED") // 1
				{
					ev_key = evtest_code_key.at((int)ev.code);
					if (debug)
					{
						INFO << "ev_key = " << ev_key;
					}

					if (ev_key == "KEY_LEFTSHIFT" || ev_key == "KEY_RIGHTSHIFT")
					{
						if (adv_debug)
						{
							INFO << "shift_key_pressed";
						}
						shift_key_pressed = true;
					}
					else
					{
						// convert key to ascii
						ev_key_ascii = ev_key_to_ascii(shift_key_pressed, ev_key);
						shift_key_pressed = false; // reset
						device_data_queue.push(ev_key_ascii);
					}
				}
			}
		}

		str_desc->async_read_some(boost::asio::buffer(input_event_vect),
								  boost::bind(
									  &stream_events::data_received_some_stream,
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

	if (adv_debug)
		INFO << "ended";

	return;
}

void stream_events::data_received_delimiter(const boost::system::error_code &error, size_t bytes_transferred)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
		INFO << "started";

	try
	{
		std::istream response_data_stream(&response_data);

		if (!str_desc->is_open())
		{
			WARNING << "str_desc is not open";
			callback_error = true;
			return;
		}
		if (error)
		{
			ERROR << "error.message() >> " << error.message().c_str();
			callback_error = true;
			return;
		}

		std::string stream_read_data(std::istreambuf_iterator<char>(response_data_stream), {});
		device_data_queue.push(stream_read_data);
		if (debug)
			INFO << "bytes_transferred = " << bytes_transferred << "; stream_read_data = " << stream_read_data;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		callback_error = true;
		return;
	}

	// prevent io_service from returning due to lack of work
	boost::asio::async_read_until(
		*str_desc, response_data, delimiter,
		boost::bind(
			&stream_events::data_received_delimiter,
			this, boost::asio::placeholders::error,
			boost::asio::placeholders::bytes_transferred));

	if (debug)
		INFO << "ended";

	return;
}

// Utility functions

// Source: https://superuser.com/a/1075286/420149
std::vector<std::string> stream_events::get_usb_information(std::string device_vid, std::string device_pid)
{
	INFO << "started";

	std::ifstream file_input;
	std::size_t pos;
	std::string current_line, search_str, str, event_str, usb_bus_port;
	std::string device_list_file = "/proc/bus/input/devices";
	// Note: another place to check: /sys/kernel/debug/usb/devices
	bool vid_pid_found = false, usb_bus_port_found = false;
	std::vector<std::string> svec_ret, svec;

	try
	{
		// open device list file
		if (debug)
		{
			INFO << "open device list file >> " << device_list_file;
		}
		file_input.open(device_list_file.c_str());
		if (!file_input.is_open())
		{
			ERROR << "file_input.open >> " << std::strerror(errno);
			throw -2;
		}

		/* Example Output
		I: Bus=0003 Vendor=0acd Product=2420 Version=0111
		N: Name="ID TECH ID TECH OMNI TM3 USB-HID KB CONVERTER"
		P: Phys=usb-0000:00:1d.0-2/input0
		S: Sysfs=/devices/pci0000:00/0000:00:1d.0/usb6/6-2/6-2:1.0/0003:0ACD:2420.0006/input/input21
		U: Uniq=
		H: Handlers=sysrq kbd event16
		B: PROP=0
		B: EV=120013
		B: KEY=e090ffdf 1cfffff ffffffff fffffffe
		B: MSC=10
		B: LED=1f
		*/

		// search for first VID:PID
		search_str = "Vendor=" + device_vid + " Product=" + device_pid;
		if (debug)
		{
			INFO << "search_str = " << search_str;
		}
		while (getline(file_input, current_line))
		{
			if (!vid_pid_found)
			{
				// I: Bus=0003 Vendor=0acd Product=2420 Version=0111
				pos = current_line.find(search_str, 0);
				if (pos != std::string::npos)
				{
					vid_pid_found = true;
					search_str = "Sysfs=";
					if (debug)
						INFO << "current_line = " << current_line;
				}
			}
			else
			{
				if (!usb_bus_port_found)
				{
					//      0        1       2          3          4   5
					// S: Sysfs=/devices/pci0000:00/0000:00:1d.0/usb6/6-2/6-2:1.0/0003:0ACD:2420.0006/input/input21
					pos = current_line.find(search_str, 0);
					if (pos != std::string::npos)
					{
						// get string
						str = current_line.substr(pos);
						if (debug)
							INFO << "mark2 >> current_line = " << current_line << "; str = " << str;

						// parse string into vector
						svec = delimiter_str_to_svec(str, "/");
						if (debug)
						{
							for (size_t i = 0; i < svec.size(); i++)
							{
								INFO << "svec.at(" << i << ") = " << svec.at(i);
							}
						}

						// set data
						usb_bus_port = svec.at(5);
						svec_ret.push_back(usb_bus_port);
						if (debug)
							INFO << "mark3 >> usb_bus_port = " << usb_bus_port;

						// d. setup for next search
						usb_bus_port_found = true;
						search_str = "event";
					}
				}
				else
				{
					// H: Handlers=sysrq kbd event16
					pos = current_line.find(search_str, 0);
					if (pos != std::string::npos)
					{
						// get string
						event_str = current_line.substr(pos);

						// find space and substring event##
						pos = event_str.find(' ', 0);

						// set data
						event_str = event_str.substr(0, pos);
						svec_ret.push_back(event_str);
						if (debug)
							INFO << "mark4 >> event_str = " << event_str;
						break;
					}
				}
			}
		}

		if (svec_ret.empty())
		{
			ERROR << "VID:PID " << device_vid << ":" << device_pid << " not found";
			throw -3;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return svec_ret;
}

void stream_events::populate_event_codes(std::string device_path)
{
	INFO << "started";

	try
	{
		std::string command, command_ret, ev_key;
		std::string ss_line;
		int ev_code = 0;
		std::size_t pos, pos1, pos2, ev_key_pos = 0, ev_msc_pos = 0;
		std::vector<std::string> command_ret_vec;
		bool debug = false, adv_debug = false;

		// execute command
		// Notes:
		// apt-get install evtest
		// example command = timeout 0.5s evtest /dev/input/event9
		command = "timeout 0.5s evtest " + device_path;
		if (debug)
			INFO << "command = " << command;
		try
		{
			command_ret = command_response(command.c_str());
		}
		catch (int error)
		{
			ERROR << "command_response >> " << error;
			return;
		}
		/* Example Output:
		Input driver version is 1.0.1
		Input device ID: bus 0x3 vendor 0x2047 product 0x902 version 0x101
		Input device name: "Storm-Interface.com Storm-Interface   "
		Supported events:
		  Event type 0 (EV_SYN)
		  Event type 1 (EV_KEY)
			Event code 1 (KEY_ESC)
			Event code 2 (KEY_1)
			Event code 3 (KEY_2)
			Event code 4 (KEY_3)
			Event code 5 (KEY_4)
			Event code 6 (KEY_5)
			Event code 7 (KEY_6)
			Event code 8 (KEY_7)
			Event code 9 (KEY_8)
			Event code 10 (KEY_9)
			Event code 11 (KEY_0)
			Event code 12 (KEY_MINUS)
			Event code 13 (KEY_EQUAL)
			Event code 14 (KEY_BACKSPACE)
			Event code 15 (KEY_TAB)
			Event code 16 (KEY_Q)
			Event code 17 (KEY_W)
			Event code 18 (KEY_E)
			Event code 19 (KEY_R)
			Event code 20 (KEY_T)
			Event code 21 (KEY_Y)
			Event code 22 (KEY_U)
			Event code 23 (KEY_I)
			Event code 24 (KEY_O)
			Event code 25 (KEY_P)
			Event code 26 (KEY_LEFTBRACE)
			Event code 27 (KEY_RIGHTBRACE)
			Event code 28 (KEY_ENTER)
			Event code 29 (KEY_LEFTCTRL)
			Event code 30 (KEY_A)
			Event code 31 (KEY_S)
			Event code 32 (KEY_D)
			Event code 33 (KEY_F)
			Event code 34 (KEY_G)
			Event code 35 (KEY_H)
			Event code 36 (KEY_J)
			Event code 37 (KEY_K)
			Event code 38 (KEY_L)
			Event code 39 (KEY_SEMICOLON)
			Event code 40 (KEY_APOSTROPHE)
			Event code 41 (KEY_GRAVE)
			Event code 42 (KEY_LEFTSHIFT)
			Event code 43 (KEY_BACKSLASH)
			Event code 44 (KEY_Z)
			Event code 45 (KEY_X)
			Event code 46 (KEY_C)
			Event code 47 (KEY_V)
			Event code 48 (KEY_B)
			Event code 49 (KEY_N)
			Event code 50 (KEY_M)
			Event code 51 (KEY_COMMA)
			Event code 52 (KEY_DOT)
			Event code 53 (KEY_SLASH)
			Event code 54 (KEY_RIGHTSHIFT)
			Event code 55 (KEY_KPASTERISK)
			Event code 56 (KEY_LEFTALT)
			Event code 57 (KEY_SPACE)
			Event code 58 (KEY_CAPSLOCK)
			Event code 59 (KEY_F1)
			Event code 60 (KEY_F2)
			Event code 61 (KEY_F3)
			Event code 62 (KEY_F4)
			Event code 63 (KEY_F5)
			Event code 64 (KEY_F6)
			Event code 65 (KEY_F7)
			Event code 66 (KEY_F8)
			Event code 67 (KEY_F9)
			Event code 68 (KEY_F10)
			Event code 69 (KEY_NUMLOCK)
			Event code 70 (KEY_SCROLLLOCK)
			Event code 71 (KEY_KP7)
			Event code 72 (KEY_KP8)
			Event code 73 (KEY_KP9)
			Event code 74 (KEY_KPMINUS)
			Event code 75 (KEY_KP4)
			Event code 76 (KEY_KP5)
			Event code 77 (KEY_KP6)
			Event code 78 (KEY_KPPLUS)
			Event code 79 (KEY_KP1)
			Event code 80 (KEY_KP2)
			Event code 81 (KEY_KP3)
			Event code 82 (KEY_KP0)
			Event code 83 (KEY_KPDOT)
			Event code 86 (KEY_102ND)
			Event code 87 (KEY_F11)
			Event code 88 (KEY_F12)
			Event code 96 (KEY_KPENTER)
			Event code 97 (KEY_RIGHTCTRL)
			Event code 98 (KEY_KPSLASH)
			Event code 99 (KEY_SYSRQ)
			Event code 100 (KEY_RIGHTALT)
			Event code 102 (KEY_HOME)
			Event code 103 (KEY_UP)
			Event code 104 (KEY_PAGEUP)
			Event code 105 (KEY_LEFT)
			Event code 106 (KEY_RIGHT)
			Event code 107 (KEY_END)
			Event code 108 (KEY_DOWN)
			Event code 109 (KEY_PAGEDOWN)
			Event code 110 (KEY_INSERT)
			Event code 111 (KEY_DELETE)
			Event code 116 (KEY_POWER)
			Event code 119 (KEY_PAUSE)
			Event code 125 (KEY_LEFTMETA)
			Event code 126 (KEY_RIGHTMETA)
			Event code 127 (KEY_COMPOSE)
		  Event type 4 (EV_MSC)
			Event code 4 (MSC_SCAN)
		  Event type 17 (EV_LED)
			Event code 0 (LED_NUML)
			Event code 1 (LED_CAPSL)
			Event code 2 (LED_SCROLLL)
			Event code 3 (LED_COMPOSE)
			Event code 4 (LED_KANA)
		Properties:
		  Property type 20 (EV_REP)
			Property code 0 (REP_DELAY)
			  Value    250
			Property code 1 (REP_PERIOD)
			  Value     33
		Testing ... (interrupt to exit)
		*/
		if (debug)
			INFO << "command_ret = " << command_ret;

		// put string into vector
		std::stringstream stream(command_ret);
		while (std::getline(stream, ss_line))
		{
			command_ret_vec.push_back(ss_line);
		}
		if (adv_debug)
			INFO << "command_ret_vec.size() = " << command_ret_vec.size();

		// find "Event type 1 (EV_KEY)" and "Event type 4 (EV_MSC)" positions
		for (size_t i = 0; i < command_ret_vec.size(); i++)
		{
			pos = command_ret_vec.at(i).find("Event type 1 (EV_KEY)");
			if (pos != std::string::npos)
			{
				ev_key_pos = i;
			}
			pos = command_ret_vec.at(i).find("Event type 4 (EV_MSC)");
			if (pos != std::string::npos)
			{
				ev_msc_pos = i;
			}
		}
		if (debug)
			INFO << "ev_key_pos = " << ev_key_pos << "; ev_msc_pos = " << ev_msc_pos;

		// get and set event key
		for (size_t i = ev_key_pos; i < ev_msc_pos; i++)
		{
			std::string line = command_ret_vec.at(i);
			// check if line has 'Event Code ' in it
			pos = line.find("Event code");
			if (pos != std::string::npos)
			{
				// Ex.:    Event code 1 (KEY_ESC)
				// find parenthesis
				pos1 = line.find(" (");
				pos2 = line.find(")");
				if (adv_debug)
					INFO << "pos1 = " << pos1 << "; pos2 = " << pos2;
				// get substrings
				ev_code = stoi(line.substr(pos + 11, pos1));
				ev_key = line.substr(pos1 + 2, pos2 - pos1 - 2);
				// d. set code description
				if (adv_debug)
					INFO << "ev_code = " << ev_code << "; ev_key = " << ev_key;
				evtest_code_key.at(ev_code) = ev_key;
			}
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

// Source: http://stackoverflow.com/a/478960
std::string stream_events::command_response(const char *cmd)
{
	std::array<char, 1024> buffer;
	std::string result;
	std::shared_ptr<FILE> pipe(popen(cmd, "r"), pclose);
	if (!pipe)
	{
		ERROR << "popen() failed";
		throw -1;
	}
	while (!feof(pipe.get()))
	{
		if (fgets(buffer.data(), 1024, pipe.get()) != NULL)
			result += buffer.data();
	}
	return result;
}

std::string stream_events::ev_key_to_ascii(bool shift_key_pressed, std::string ev_key)
{

	if (debug)
	{
		INFO << "shift_key_pressed = " << shift_key_pressed << "; ev_key = " << ev_key;
	}

	std::string ascii_str;

	try
	{
		if (ev_key == "KEY_1")
		{
			if (shift_key_pressed)
				ascii_str = "!";
			else
				ascii_str = "1";
		}
		else if (ev_key == "KEY_2")
		{
			if (shift_key_pressed)
				ascii_str = "@";
			else
				ascii_str = "2";
		}
		else if (ev_key == "KEY_3")
		{
			if (shift_key_pressed)
				ascii_str = "#";
			else
				ascii_str = "3";
		}
		else if (ev_key == "KEY_4")
		{
			if (shift_key_pressed)
				ascii_str = "$";
			else
				ascii_str = "4";
		}
		else if (ev_key == "KEY_5")
		{
			if (shift_key_pressed)
				ascii_str = "%";
			else
				ascii_str = "5";
		}
		else if (ev_key == "KEY_6")
		{
			if (shift_key_pressed)
				ascii_str = "^";
			else
				ascii_str = "6";
		}
		else if (ev_key == "KEY_7")
		{
			if (shift_key_pressed)
				ascii_str = "&";
			else
				ascii_str = "7";
		}
		else if (ev_key == "KEY_8")
		{
			if (shift_key_pressed)
				ascii_str = "*";
			else
				ascii_str = "8";
		}
		else if (ev_key == "KEY_9")
		{
			if (shift_key_pressed)
				ascii_str = "(";
			else
				ascii_str = "9";
		}
		else if (ev_key == "KEY_0")
		{
			if (shift_key_pressed)
				ascii_str = ")";
			else
				ascii_str = "0";
		}
		else if (ev_key == "KEY_A")
		{
			if (shift_key_pressed)
				ascii_str = "A";
			else
				ascii_str = "a";
		}
		else if (ev_key == "KEY_B")
		{
			if (shift_key_pressed)
				ascii_str = "B";
			else
				ascii_str = "b";
		}
		else if (ev_key == "KEY_C")
		{
			if (shift_key_pressed)
				ascii_str = "C";
			else
				ascii_str = "c";
		}
		else if (ev_key == "KEY_D")
		{
			if (shift_key_pressed)
				ascii_str = "D";
			else
				ascii_str = "d";
		}
		else if (ev_key == "KEY_E")
		{
			if (shift_key_pressed)
				ascii_str = "E";
			else
				ascii_str = "e";
		}
		else if (ev_key == "KEY_F")
		{
			if (shift_key_pressed)
				ascii_str = "F";
			else
				ascii_str = "f";
		}
		else if (ev_key == "KEY_G")
		{
			if (shift_key_pressed)
				ascii_str = "G";
			else
				ascii_str = "g";
		}
		else if (ev_key == "KEY_H")
		{
			if (shift_key_pressed)
				ascii_str = "H";
			else
				ascii_str = "h";
		}
		else if (ev_key == "KEY_I")
		{
			if (shift_key_pressed)
				ascii_str = "I";
			else
				ascii_str = "i";
		}
		else if (ev_key == "KEY_J")
		{
			if (shift_key_pressed)
				ascii_str = "J";
			else
				ascii_str = "j";
		}
		else if (ev_key == "KEY_K")
		{
			if (shift_key_pressed)
				ascii_str = "K";
			else
				ascii_str = "k";
		}
		else if (ev_key == "KEY_L")
		{
			if (shift_key_pressed)
				ascii_str = "L";
			else
				ascii_str = "l";
		}
		else if (ev_key == "KEY_M")
		{
			if (shift_key_pressed)
				ascii_str = "M";
			else
				ascii_str = "m";
		}
		else if (ev_key == "KEY_N")
		{
			if (shift_key_pressed)
				ascii_str = "N";
			else
				ascii_str = "n";
		}
		else if (ev_key == "KEY_O")
		{
			if (shift_key_pressed)
				ascii_str = "O";
			else
				ascii_str = "o";
		}
		else if (ev_key == "KEY_P")
		{
			if (shift_key_pressed)
				ascii_str = "P";
			else
				ascii_str = "p";
		}
		else if (ev_key == "KEY_Q")
		{
			if (shift_key_pressed)
				ascii_str = "Q";
			else
				ascii_str = "q";
		}
		else if (ev_key == "KEY_R")
		{
			if (shift_key_pressed)
				ascii_str = "R";
			else
				ascii_str = "r";
		}
		else if (ev_key == "KEY_S")
		{
			if (shift_key_pressed)
				ascii_str = "S";
			else
				ascii_str = "s";
		}
		else if (ev_key == "KEY_T")
		{
			if (shift_key_pressed)
				ascii_str = "T";
			else
				ascii_str = "t";
		}
		else if (ev_key == "KEY_U")
		{
			if (shift_key_pressed)
				ascii_str = "U";
			else
				ascii_str = "u";
		}
		else if (ev_key == "KEY_V")
		{
			if (shift_key_pressed)
				ascii_str = "V";
			else
				ascii_str = "v";
		}
		else if (ev_key == "KEY_W")
		{
			if (shift_key_pressed)
				ascii_str = "W";
			else
				ascii_str = "w";
		}
		else if (ev_key == "KEY_X")
		{
			if (shift_key_pressed)
				ascii_str = "X";
			else
				ascii_str = "x";
		}
		else if (ev_key == "KEY_Y")
		{
			if (shift_key_pressed)
				ascii_str = "Y";
			else
				ascii_str = "y";
		}
		else if (ev_key == "KEY_Z")
		{
			if (shift_key_pressed)
				ascii_str = "Z";
			else
				ascii_str = "z";
		}
		else if (ev_key == "KEY_MINUS")
		{
			if (shift_key_pressed)
				ascii_str = "_";
			else
				ascii_str = "-";
		}
		else if (ev_key == "KEY_EQUAL")
		{
			if (shift_key_pressed)
				ascii_str = "+";
			else
				ascii_str = "=";
		}
		else if (ev_key == "KEY_LEFTBRACE")
		{
			if (shift_key_pressed)
				ascii_str = "{";
			else
				ascii_str = "[";
		}
		else if (ev_key == "KEY_RIGHTBRACE")
		{
			if (shift_key_pressed)
				ascii_str = "}";
			else
				ascii_str = "]";
		}
		else if (ev_key == "KEY_SEMICOLON")
		{
			if (shift_key_pressed)
				ascii_str = ":";
			else
				ascii_str = ";";
		}
		else if (ev_key == "KEY_APOSTROPHE")
		{
			if (shift_key_pressed)
				ascii_str = '"';
			else
				ascii_str = "'";
		}
		else if (ev_key == "KEY_COMMA")
		{
			if (shift_key_pressed)
				ascii_str = "<";
			else
				ascii_str = ",";
		}
		else if (ev_key == "KEY_DOT") // period
		{
			if (shift_key_pressed)
				ascii_str = ">";
			else
				ascii_str = ".";
		}
		else if (ev_key == "KEY_SLASH")
		{
			if (shift_key_pressed)
				ascii_str = "?";
			else
				ascii_str = "/";
		}
		else if (ev_key == "KEY_GRAVE") // back tick / tilde
		{
			if (shift_key_pressed)
				ascii_str = "~";
			else
				ascii_str = "`";
		}
		else if (ev_key == "KEY_BACKSLASH")
		{
			if (shift_key_pressed)
				ascii_str = "|";
			else
				ascii_str = "\\";
		}
		else if (ev_key == "KEY_ENTER")
		{
			ascii_str = "__ENTER__";
		}
		else if (ev_key == "KEY_F1")
		{
			ascii_str = "F1";
		}
		else if (ev_key == "KEY_F2")
		{
			ascii_str = "F2";
		}
		else if (ev_key == "KEY_F3")
		{
			ascii_str = "F3";
		}
		else if (ev_key == "KEY_F4")
		{
			ascii_str = "F4";
		}
		else if (ev_key == "KEY_F5")
		{
			ascii_str = "F5";
		}
		else
		{
			if (debug)
				WARNING << "ev_key not handled >> ev_key = " << ev_key;
			ascii_str = "";
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ascii_str;
}

// Source: http://stackoverflow.com/a/1894992
std::vector<std::string> stream_events::delimiter_str_to_svec(std::string delimiter_str, std::string delimiter)
{
	INFO << "started";

	std::vector<std::string> svec;
	typedef boost::tokenizer<boost::char_separator<char>> tokenizer;
	boost::char_separator<char> sepa(delimiter.c_str());
	tokenizer tokens(delimiter_str, sepa);

	try
	{
		for (tokenizer::iterator tok_iter = tokens.begin(); tok_iter != tokens.end(); ++tok_iter)
		{
			try
			{
				svec.push_back(*tok_iter);
			}
			catch (boost::bad_lexical_cast &)
			{
				ERROR << "bad lexical cast; *tok_iter = " << *tok_iter;
				throw -2;
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return svec;
}
