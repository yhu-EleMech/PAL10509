/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/tg2460.hpp"

tg2460::tg2460(std::string device_vid, std::string device_pid, bool testing, bool debug, bool adv_debug)
{
	INFO << "started";

	std::string dev_name;

	try
	{
		// set variables
		this->device_vid = device_vid;
		this->device_pid = device_pid;
		this->testing = testing;
		this->debug = debug;
		this->adv_debug = adv_debug;

		// get printer path (i.e. /dev/usb/lp1)
		dev_name = get_dev_name();

		// open file descriptor
		// Note: nonblocking will not allow printer to print: O_NONBLOCK or O_NDELAY
		fd = open(dev_name.c_str(), O_RDWR);
		if (fd < 0)
		{
			ERROR << "open >> errno = " << std::strerror(errno);
			throw -2;
		}

		// setup stream descriptor
		str_desc.reset(new boost::asio::posix::stream_descriptor(io_service));
		str_desc->assign(fd); // assign an existing native descriptor to the descriptor

		// start reading from printer
		async_read_some_stream();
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
}

tg2460::~tg2460(void) // class destructor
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
		io_service.post([this]()
						{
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

// public

void tg2460::access_number_receipt_print(std::vector<std::vector<std::string>> receipt_data)
{
	boost::mutex::scoped_lock lock(mutex); // prevent receipt printing interference

	INFO << "started";

	try
	{
		/* Target data
		0 'Water Station Receipt', ''
		1 'Station No.', '1'
		2 'Receipt No.', '8'
		3 'Volume Entered', '0'
		4 'Dispensed', '8'
		5 'Units', 'GALLONS'
		6 'Volume Balance', ''
		7 'Product Type', '1'
		8 'Trans No.', ''
		9 'stream No.', 'VJ200001673'
		10 'Account No.', ''
		11 'Credit Card', ''
		12 'Orig. Balance', ''
		13 'Amount Charged', ''
		14 'New Balance', ''
		15 'Alarm', ''
		16 'Contact Information:', ''
		17 'Pocomoke WWTP', ''
		18 '(410) 957-3311', ''
		19 'Frank Daniels', ''
		*/

		// setup
		feed_paper(4);
		simple_command(c_align_the_ticket_with_the_printhead);

		// header
		select_justification(C_CENTER);
		select_print_mode(C_DOUBLE_HEIGHT);
		write_text(receipt_data.at(0).at(0));
		feed_paper(2);

		// horizontal divider
		select_print_mode(C_NORMAL);
		write_horiz_divider();
		feed_paper(2);

		// date and time
		write_text(date_time());
		feed_paper(2);

		// two columns
		select_print_mode(C_NORMAL);
		set_num_horiz_tabs(2);
		select_justification(C_LEFT);
		for (int i = 1; i < 16; i++)
		{
			if (!receipt_data.at(i).at(1).empty())
			{
				// move to first tab position
				simple_command(c_horizontal_tab);

				// column 1
				if (receipt_data.at(i).at(0) == "Alarm") // do not tab
				{
					write_text("Alarm: ");
				}
				else
				{
					write_text(receipt_data.at(i).at(0) + ":");

					// move to second tab position
					simple_command(c_horizontal_tab);
				}

				// column 2
				write_text(receipt_data.at(i).at(1));

				// go to next line
				simple_command(c_print_and_line_feed);
			}
		}

		// horizontal divider
		write_horiz_divider();
		feed_paper(2);

		// contact information header
		select_print_mode(C_UNDERLINED);
		select_justification(C_CENTER);
		write_text(receipt_data.at(16).at(0)); // Contact Information
		simple_command(c_print_and_line_feed);

		// contact information
		select_print_mode(C_NORMAL);
		for (size_t i = 17; i < receipt_data.size(); i++)
		{
			write_text(receipt_data.at(i).at(0));
			simple_command(c_print_and_line_feed);
		}

		// portalogic advertisement
		if (1)
		{
			feed_paper(2);
			select_print_mode(C_SMALL_FONT);
			set_italic_mode(C_ON);
			write_text("PortALogic Software - www.EleMechInc.com");
		}

		// cut the paper
		feed_paper(4);
		simple_command(c_align_the_ticket_with_the_autocutter);
		simple_command(c_total_cut_and_automatic_paper_moving_back);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	INFO << "ended";

	return;
}

void tg2460::truck_receipt_print(std::vector<std::vector<std::string>> receipt_data)
{
	boost::mutex::scoped_lock lock(mutex); // prevent receipt printing interference

	INFO << "started";

	try
	{
		// setup
		feed_paper(4);
		simple_command(c_align_the_ticket_with_the_printhead);

		// header
		select_justification(C_CENTER);
		select_print_mode(C_DOUBLE_HEIGHT);
		write_text(receipt_data.at(0).at(0));
		feed_paper(2);

		// horizontal divider
		select_print_mode(C_NORMAL);
		write_horiz_divider();
		feed_paper(2);

		// date and time
		write_text(date_time());
		feed_paper(2);

		// two columns
		select_print_mode(C_NORMAL);
		set_num_horiz_tabs(2);
		select_justification(C_LEFT);
		for (int i = 1; i < 15; i++)
		{
			if (!receipt_data.at(i).at(1).empty())
			{
				// move to first tab position
				simple_command(c_horizontal_tab);

				// column 1
				if (receipt_data.at(i).at(0) == "Alarm") // do not tab
				{
					write_text("Alarm: ");
				}
				else
				{
					write_text(receipt_data.at(i).at(0) + ":");

					// move to second tab position
					simple_command(c_horizontal_tab);
				}

				// column 2
				write_text(receipt_data.at(i).at(1));

				// go to next line
				simple_command(c_print_and_line_feed);
			}
		}

		// horizontal divider
		write_horiz_divider();
		feed_paper(2);

		// contact information header
		select_print_mode(C_UNDERLINED);
		select_justification(C_CENTER);
		write_text(receipt_data.at(15).at(0)); // Contact Information
		simple_command(c_print_and_line_feed);

		// contact information
		select_print_mode(C_NORMAL);
		for (size_t i = 16; i < receipt_data.size(); i++)
		{
			write_text(receipt_data.at(i).at(0));
			simple_command(c_print_and_line_feed);
		}

		// portalogic advertisement
		if (1)
		{
			feed_paper(2);
			select_print_mode(C_SMALL_FONT);
			set_italic_mode(C_ON);
			write_text("PortALogic Software - www.EleMechInc.com");
		}

		// cut the paper
		feed_paper(4);
		simple_command(c_align_the_ticket_with_the_autocutter);
		simple_command(c_total_cut_and_automatic_paper_moving_back);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	INFO << "ended";

	return;
}

#ifdef WEBSOCKET_USED
void tg2460::print_order_receipt(bool fill_station, bool dump_station, bool scale_used, std::string volume_type_full, web_socket::Order_receipt data, std::string product_type_descr, std::string alarm_descr)
{
	boost::mutex::scoped_lock lock(mutex); // prevent receipt printing interference

	INFO << "started";

	int weight_diff = 0;

	try
	{
		// subtract 1st scale weight from the second
		weight_diff = round(data.Spare2 - data.Spare3);
		if (weight_diff < 0)
		{
			weight_diff = 0;
		}

		// setup
		feed_paper(4);
		simple_command(c_align_the_ticket_with_the_printhead);

		// header
		select_justification(C_CENTER);
		select_print_mode(C_DOUBLE_HEIGHT);
		if (fill_station)
		{
			write_text("Water Station Receipt");
		}
		else if (dump_station)
		{
			write_text("Dump Station Receipt");
		}
		else if (scale_used)
		{
			write_text("Scale Station Receipt");
		}
		else
		{
			ERROR << "case unhandled";
		}
		feed_paper(2);

		// horizontal divider
		select_print_mode(C_NORMAL);
		write_horiz_divider();
		feed_paper(2);

		// date and time
		write_text(data.OrderDate);
		feed_paper(2);

		// two columns
		select_print_mode(C_NORMAL);
		set_num_horiz_tabs(2);
		select_justification(C_LEFT);

		simple_command(c_horizontal_tab);
		write_text("Station No.:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(std::to_string(data.StationID)); // column 2
		simple_command(c_print_and_line_feed);

		simple_command(c_horizontal_tab);
		write_text("Receipt No.:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(std::to_string(data.ReceiptNumber)); // column 2
		simple_command(c_print_and_line_feed);

		simple_command(c_horizontal_tab);
		write_text("Truck No.:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(std::to_string(data.TruckNumber)); // column 2
		simple_command(c_print_and_line_feed);

		simple_command(c_horizontal_tab);
		write_text("Units:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(volume_type_full); // column 2
		simple_command(c_print_and_line_feed);

		simple_command(c_horizontal_tab);
		write_text("Product Type:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(product_type_descr); // column 2
		simple_command(c_print_and_line_feed);

		if (data.ManifestNumber.length())
		{
			simple_command(c_horizontal_tab);
			write_text("Manifest:"); // column 1
			simple_command(c_horizontal_tab);
			write_text(data.ManifestNumber); // column 2
			simple_command(c_print_and_line_feed);
		}
		if (data.pH)
		{
			simple_command(c_horizontal_tab);
			write_text("pH:"); // column 1
			simple_command(c_horizontal_tab);
			write_text(std::to_string(data.pH)); // column 2
			simple_command(c_print_and_line_feed);
		}

		simple_command(c_horizontal_tab);
		write_text("Elapsed Time:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(std::to_string(data.ElapsedTime)); // column 2
		simple_command(c_print_and_line_feed);

		simple_command(c_horizontal_tab);
		write_text("Dispensed:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(std::to_string(data.Volume)); // column 2
		simple_command(c_print_and_line_feed);

		simple_command(c_horizontal_tab);
		write_text("1st Scale:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(std::to_string(data.Spare2)); // column 2
		simple_command(c_print_and_line_feed);

		simple_command(c_horizontal_tab);
		write_text("2nd Scale:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(std::to_string(data.Spare3)); // column 2
		simple_command(c_print_and_line_feed);

		simple_command(c_horizontal_tab);
		write_text("Weight Diff:"); // column 1
		simple_command(c_horizontal_tab);
		write_text(std::to_string(weight_diff)); // column 2
		simple_command(c_print_and_line_feed);

		if (alarm_descr.length())
		{
			simple_command(c_horizontal_tab);
			write_text("Station No.:"); // column 1
			simple_command(c_horizontal_tab);
			write_text(alarm_descr); // column 2
			simple_command(c_print_and_line_feed);
		}

		// horizontal divider
		write_horiz_divider();
		feed_paper(2);

		// portalogic advertisement
		if (1)
		{
			feed_paper(2);
			select_print_mode(C_SMALL_FONT);
			set_italic_mode(C_ON);
			write_text("PortALogic Software - www.EleMechInc.com");
		}

		// cut the paper
		feed_paper(4);
		simple_command(c_align_the_ticket_with_the_autocutter);
		simple_command(c_total_cut_and_automatic_paper_moving_back);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	INFO << "ended";

	return;
}
#endif

void tg2460::print_test_receipt(std::vector<std::string> receipt_data, int station_ID)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	try
	{
		// 0: Testing Receipt
		// 1: Testing Line 1
		// 2: Testing Line 2
		// 3: Testing Line 3

		// setup
		feed_paper(4);
		simple_command(c_align_the_ticket_with_the_printhead);

		// header
		select_justification(C_CENTER);
		select_print_mode(C_DOUBLE_HEIGHT);
		write_text(receipt_data.at(0));
		feed_paper(2);

		// horizontal divider
		select_print_mode(C_NORMAL);
		write_horiz_divider();
		feed_paper(2);

		// date and time
		write_text(date_time());
		feed_paper(2);

		// station ID
		select_print_mode(C_DOUBLE_WIDTH);
		write_text("Station ID: " + std::to_string(station_ID));
		feed_paper(2);

		// receipt data
		select_print_mode(C_NORMAL);
		for (size_t i = 1; i < receipt_data.size(); i++)
		{
			write_text(receipt_data.at(i));
			simple_command(c_print_and_line_feed);
		}

		// cut the paper
		feed_paper(4);
		simple_command(c_align_the_ticket_with_the_autocutter);
		simple_command(c_total_cut_and_automatic_paper_moving_back);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	INFO << "ended";

	return;
}

void tg2460::get_status()
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		simple_command(c_real_time_status_transmission_full);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	if (debug)
	{
		INFO << "ended";
	}

	return;
}

tg2460::printer_status tg2460::parse_status(std::string hex_string)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
	{
		INFO << "started";
	}

	Printer_Status printer_status;
	std::string binary_str, command, paper_status, paper_status_bin_str, user_status, user_status_bin_str, recov_error_status, recov_error_status_bin_str, unrecov_error_status, unrecov_error_status_bin_str;

	try
	{
		if (debug)
		{
			INFO << "hex_string = " << hex_string;
		}

		// e.g. 100F00000000
		if (hex_string.size() == 12)
		{
			command = hex_string.substr(0, 4);
			if (command == "100F") // real-time status transmission
			{
				// handle paper status
				paper_status = hex_string.substr(4, 2);
				paper_status_bin_str = hex_str_to_binary_str(paper_status);
				if (adv_debug)
				{
					INFO << "paper_status = " << paper_status << "; paper_status_bin_str = " << paper_status_bin_str;
				}
				if (paper_status != "00")
				{
					if (paper_status_bin_str.at(7) == '1')
					{
						printer_status.paper_not_present = true;
					}
					if (paper_status_bin_str.at(5) == '1')
					{
						printer_status.paper_low = true;
					}
				}

				// handle user status
				user_status = hex_string.substr(6, 2);
				user_status_bin_str = hex_str_to_binary_str(user_status);
				if (adv_debug)
				{
					INFO << "user_status = " << user_status << "; user_status_bin_str = " << user_status_bin_str;
				}
				if (user_status != "00")
				{
					if (paper_status_bin_str.at(7) == '1')
					{
						printer_status.printing_head_up_error = true;
					}
					if (paper_status_bin_str.at(6) == '1')
					{
						printer_status.cover_open = true;
					}
				}

				// handle recoverable status error
				recov_error_status = hex_string.substr(8, 2);
				recov_error_status_bin_str = hex_str_to_binary_str(recov_error_status);
				if (adv_debug)
				{
					INFO << "recov_error_status = " << recov_error_status << "; recov_error_status_bin_str = " << recov_error_status_bin_str;
				}
				if (recov_error_status != "00")
				{
					if (recov_error_status_bin_str.at(7) == '1')
					{
						printer_status.head_temp_error = true;
					}
					if (recov_error_status_bin_str.at(6) == '1')
					{
						printer_status.RS232_com_error = true;
					}
					if (recov_error_status_bin_str.at(4) == '1')
					{
						printer_status.power_supply_voltage_error = true;
					}
					if (recov_error_status_bin_str.at(2) == '1')
					{
						printer_status.not_ack_command_error = true;
					}
					if (recov_error_status_bin_str.at(1) == '1')
					{
						printer_status.paper_jam = true;
					}
				}

				// handle unrecoverable status error
				unrecov_error_status = hex_string.substr(10, 2);
				unrecov_error_status_bin_str = hex_str_to_binary_str(unrecov_error_status);
				if (adv_debug)
				{
					INFO << "unrecov_error_status = " << unrecov_error_status << "; unrecov_error_status_bin_str = " << unrecov_error_status_bin_str;
				}
				if (unrecov_error_status != "00")
				{
					if (unrecov_error_status_bin_str.at(7) == '1')
					{
						printer_status.autocutter_error = true;
					}
					if (unrecov_error_status_bin_str.at(6) == '1')
					{
						printer_status.autocutter_cover_open = true;
					}
					if (unrecov_error_status_bin_str.at(5) == '1')
					{
						printer_status.RAM_error = true;
					}
					if (unrecov_error_status_bin_str.at(4) == '1')
					{
						printer_status.EEPROM_error = true;
					}
				}
			}
			else
			{
				ERROR << "command is not from 'real-time status transmission'; command = " << command;
			}
		}
		else
		{
			ERROR << "hex_string is not the correct size for 'real-time status transmission'; it should be 12; hex_string = " << hex_string << "; hex_string.size() = " << hex_string.size();
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	if (debug)
	{
		INFO << "ended";
	}

	return printer_status;
}

void tg2460::reset_usb(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::string command;
	int ret = 0;

	try
	{
		// 1. build command
		// Note: cannot use reset_usb with option 0 because the printer does not appear in this file for some reason: /proc/bus/input/devices
		if (testing)
		{
			command = "echo EleMech0587 | sudo -S /home/elemech/Documents/github/testing/tg2460/shell/reset_usb.sh 1 " + device_vid + " " + device_pid;
		}
		else
		{
			command = "echo EleMech0587 | sudo -S /home/elemech/Documents/pal/shell/reset_usb.sh 1 " + device_vid + " " + device_pid;
			;
		}

		// 2. execute command
		ret = system(command.c_str());
		if (ret < 0)
		{
			ERROR << "system >> command = " << command << "; ret = " << ret;
			throw -2;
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

void tg2460::reset_usb_device(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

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

// Read

void tg2460::async_read_some_stream()
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	try
	{
		if (!str_desc->is_open())
		{
			WARNING << "str_desc is not open";
			throw -2;
		}

		str_desc->async_read_some(
			boost::asio::buffer(read_buffer, MAX_RESPONSE_SIZE_PRINTER),
			boost::bind(
				&tg2460::data_received_some_stream,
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
		return;
	}

	INFO << "ended";

	return;
}

void tg2460::async_read_until_stream()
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
				&tg2460::data_received_delimiter,
				this, boost::asio::placeholders::error,
				boost::asio::placeholders::bytes_transferred));

		// give IO service work and start running thread
		work = boost::make_shared<boost::asio::io_service::work>(io_service);
		io_service_thread = boost::thread([this]
										  {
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

// Callbacks

void tg2460::data_received_some_stream(const boost::system::error_code &error, size_t bytes_transferred)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
	{
		INFO << "started";
	}

	std::string stream_read_data;
	std::stringstream ss;

	try
	{
		// check for errors
		if (!str_desc.get() || !str_desc->is_open())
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

		// convert char buffer to hex string
		ss << std::hex << std::setfill('0');
		for (size_t i = 0; i < bytes_transferred; ++i)
		{
			ss << std::setw(2) << static_cast<unsigned>(read_buffer[i]);
		}
		stream_read_data += ss.str();

		// make hex letters uppercase
		std::transform(stream_read_data.begin(), stream_read_data.end(), stream_read_data.begin(), ::toupper);

		// push data to queue
		stream_read_data_queue.push(stream_read_data);
		if (debug)
		{
			INFO << "bytes_transferred = " << bytes_transferred << "; stream_read_data = " << stream_read_data;
		}

		// read again
		str_desc->async_read_some(
			boost::asio::buffer(read_buffer, MAX_RESPONSE_SIZE_PRINTER),
			boost::bind(
				&tg2460::data_received_some_stream,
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
	{
		INFO << "ended";
	}

	return;
}

void tg2460::data_received_delimiter(const boost::system::error_code &error, size_t bytes_transferred)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	if (debug)
	{
		INFO << "started";
	}

	std::string stream_read_data;

	try
	{
		if (!str_desc.get() || !str_desc->is_open())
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

		// handle data
		std::istream response_data_stream(&response_data);
		std::getline(response_data_stream, stream_read_data);
		stream_read_data_queue.push(stream_read_data);
		if (debug)
		{
			INFO << "bytes_transferred = " << bytes_transferred << "; stream_read_data = " << stream_read_data;
		}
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
			&tg2460::data_received_delimiter,
			this, boost::asio::placeholders::error,
			boost::asio::placeholders::bytes_transferred));

	if (debug)
	{
		INFO << "ended";
	}

	return;
}

// private

void tg2460::write_text(std::string text)
{
	std::string data_hex, data_bin;

	try
	{
		data_hex = string_to_hex(text);
		data_bin = hex_str_to_binary(data_hex);
		if (adv_debug)
		{
			INFO << "text = " << text << "; data_hex = " << data_hex << "; data_bin = " << data_bin;
		}

		// write
		write_data(data_bin);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
}

void tg2460::feed_paper(int num_lines)
{
	std::string command, data;

	try
	{
		// create command
		command = c_print_and_feed_paper_n_lines + int_to_hex_str(num_lines);

		// get binary data
		data = hex_str_to_binary(command);
		if (adv_debug)
		{
			INFO << "command = " << command << "; data = " << data;
		}

		// write
		write_data(data);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
}

void tg2460::select_justification(int just_type)
{
	std::string command, data;

	try
	{
		// create command
		command = c_select_justiication;
		switch (just_type)
		{
		case C_LEFT:
		{
			command += "00";
			break;
		}
		case C_CENTER:
		{
			command += "01";
			break;
		}
		case C_RIGHT:
		{
			command += "02";
			break;
		}
		default:
		{
			ERROR << "just_type unhandled >> just_type = " << just_type;
			throw -3;
		}
		}

		// get binary data
		data = hex_str_to_binary(command);
		if (adv_debug)
		{
			INFO << "command = " << command << "; data = " << data;
		}

		// write
		write_data(data);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
}

void tg2460::select_print_mode(int print_mode)
{
	std::string command, data;

	try
	{
		// create command
		command = c_select_print_modes;
		switch (print_mode)
		{
		case C_NORMAL:
		{
			command += "00";
			break;
		}
		case C_SMALL_FONT:
		{
			command += "01";
			break;
		}
		case C_BOLD:
		{
			command += "08";
			break;
		}
		case C_DOUBLE_HEIGHT:
		{
			command += "10";
			break;
		}
		case C_DOUBLE_WIDTH:
		{
			command += "20";
			break;
		}
		case C_ITALIC:
		{
			command += "40";
			break;
		}
		case C_UNDERLINED: // does not work on spaces
		{
			command += "80";
			break;
		}
		default:
		{
			ERROR << "print_mode unhandled >> print_mode = " << print_mode;
			throw -3;
		}
		}

		// get binary data
		data = hex_str_to_binary(command);
		if (adv_debug)
		{
			INFO << "command = " << command << "; data = " << data;
		}

		// write
		write_data(data);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
}

void tg2460::simple_command(std::string command)
{
	std::string data;

	try
	{
		// get binary data
		data = hex_str_to_binary(command);
		if (adv_debug)
		{
			INFO << "command = " << command << "; data = " << data;
		}

		// write
		write_data(data);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
}

void tg2460::write_horiz_divider()
{
	std::string command, data;

	try
	{
		// create command
		command = c_select_character_code_table + "00DC";

		// get binary data
		data = hex_str_to_binary(command);
		if (adv_debug)
		{
			INFO << "command = " << command << "; data = " << data;
		}

		// write all characters
		for (int i = 0; i < 31; i++)
		{
			write_data(data);
		}

		// create command
		command = c_select_character_code_table + "00DC";
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
}

void tg2460::set_italic_mode(int status)
{
	std::string command, data;

	try
	{
		// create command
		command = c_turn_italic_mode_on_or_off;
		switch (status)
		{
		case C_OFF:
		{
			command += "00";
			break;
		}
		case C_ON:
		{
			command += "01";
			break;
		}
		default:
		{
			ERROR << "status unhandled >> status = " << status;
			throw -3;
		}
		}

		// get binary data
		data = hex_str_to_binary(command);
		if (adv_debug)
		{
			INFO << "command = " << command << "; data = " << data;
		}

		// write
		write_data(data);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
}

void tg2460::set_num_horiz_tabs(int num_horiz_tabs)
{
	std::string command, data;

	try
	{
		// Note: see page 105 in the manual
		// create command
		command = c_set_horizontal_tab_positions;
		switch (num_horiz_tabs)
		{
		case 0:
		{
			command += "00";
			break;
		}
		case 1:
		{
			WARNING << "case unhandled";
			break;
		}
		case 2:
		{
			command += "03"; // tab 1 position (0-255 in decimal)
			command += "13"; // tab 2 position (0-255 in decimal)
			command += "02"; // number of tabs being set
			command += "00"; // NUL
			break;
		}
		case 3:
		{
			command += "01"; // tab 1 position (0-255 in decimal)
			command += "08"; // tab 2 position (0-255 in decimal)
			command += "0F"; // tab 3 position (0-255 in decimal)
			command += "03"; // number of tabs being set
			command += "00"; // NUL
			break;
		}
		default:
		{
			ERROR << "num_horiz_tabs unhandled >> num_horiz_tabs = " << num_horiz_tabs;
			throw -3;
		}
		}

		// get binary data
		data = hex_str_to_binary(command);
		if (debug)
		{
			INFO << "command = " << command << "; data = " << data;
		}

		// write
		write_data(data);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
}

// utility

// process the printer status buffer and show error or status
void tg2460::write_data(std::string data)
{
	if (adv_debug)
	{
		INFO << "started";
	}

	try
	{
		if (!str_desc->is_open())
		{
			WARNING << "str_desc is not open";
			throw -3;
		}

		boost::asio::write(
			*str_desc,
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

	if (adv_debug)
	{
		INFO << "ended";
	}

	return;
}

std::string tg2460::get_dev_name(void)
{
	INFO << "started";

	std::stringstream ss;
	std::string command, response, dev_name;
	FILE *in;
	char buff[512];
	int exit_code = 0;

	try
	{
		command = "udevadm info -q property -n /dev/usb/lp* | grep DEVNAME=";

		// open process as read only
		if (!(in = popen(command.c_str(), "r")))
		{
			ERROR << "popen error = " << std::strerror(errno);
			throw -2;
		}

		// put response into stream
		while (fgets(buff, sizeof(buff), in) != NULL)
		{
			ss << buff;
		}

		// run command; returns its exit code; 0 is successful
		exit_code = pclose(in);
		if (exit_code)
		{
			if (debug)
			{
				ERROR << "cannot find printer >> command = " << command << "; exit_code = " << exit_code;
			}
			else
			{
				ERROR << "cannot find printer (is it plugged in?)";
			}
			throw -3;
		}

		// get command response
		response = ss.str();

		// remove DEVNAME=
		dev_name = response.substr(8);
		if (0)
		{
			for (size_t i = 0; i < dev_name.length(); i++)
			{
				INFO << "dev_name[" << i << "] = " << dev_name.at(i);
			}
		}

		// remove new line character at end of string (comes from fgets)
		dev_name.pop_back();

		// log
		if (debug)
		{
			INFO << "command = " << command << "; response = " << response << "; exit_code = " << exit_code << "; dev_name = " << dev_name;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return dev_name;
}

std::string tg2460::string_to_hex(std::string str)
{
	std::stringstream ss;
	std::string ret_str;

	try
	{
		ss << std::hex << std::setfill('0');
		for (size_t i = 0; str.length() > i; ++i)
		{
			ss << std::setw(2) << static_cast<unsigned int>(static_cast<unsigned char>(str[i]));
		}
		ret_str = ss.str();
		std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::toupper);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

std::string tg2460::int_to_hex_str(int val)
{
	std::stringstream ss;
	std::string ret_str;

	try
	{

		if (val < 256)
		{
			ss << std::setfill('0') << std::setw(2) << std::hex << val;
			ret_str = ss.str();
			std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::toupper);
		}
		else if ((val > 255) && (val < 65536))
		{
			ss << std::setfill('0') << std::setw(4) << std::hex << val;
			ret_str = ss.str();
			std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::toupper);
		}
		else
		{
			ERROR << "val unhandled >> val = " << val;
			throw -2;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

std::string tg2460::hex_str_to_binary(std::string hex_str)
{
	std::string binary_str, extract_str;

	try
	{
		assert(hex_str.length() % 2 == 0); // throw exception if string length is not even
		binary_str.reserve(hex_str.length() / 2);
		for (std::string::const_iterator pos = hex_str.begin(); pos < hex_str.end(); pos += 2)
		{
			extract_str.assign(pos, pos + 2);						   // get next hexadecimal byte
			binary_str.push_back(std::stoi(extract_str, nullptr, 16)); // transform one hex byte (i.e. AE) to a 1-byte int (174)
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return binary_str;
}

std::string tg2460::hex_str_to_binary_str(std::string hex_str)
{
	// source: https://www.geeksforgeeks.org/program-to-convert-hexadecimal-number-to-binary/
	std::string binary_str = "";

	try
	{
		for (size_t i = 0; i < hex_str.size(); i++)
		{
			switch (hex_str.at(i))
			{
			case '0':
			{
				binary_str += "0000";
				break;
			}
			case '1':
			{
				binary_str += "0001";
				break;
			}
			case '2':
			{
				binary_str += "0010";
				break;
			}
			case '3':
			{
				binary_str += "0011";
				break;
			}
			case '4':
			{
				binary_str += "0100";
				break;
			}
			case '5':
			{
				binary_str += "0101";
				break;
			}
			case '6':
			{
				binary_str += "0110";
				break;
			}
			case '7':
			{
				binary_str += "0111";
				break;
			}
			case '8':
			{
				binary_str += "1000";
				break;
			}
			case '9':
			{
				binary_str += "1001";
				break;
			}
			case 'A':
			case 'a':
			{
				binary_str += "1010";
				break;
			}
			case 'B':
			case 'b':
			{
				binary_str += "1011";
				break;
			}
			case 'C':
			case 'c':
			{
				binary_str += "1100";
				break;
			}
			case 'D':
			case 'd':
			{
				binary_str += "1101";
				break;
			}
			case 'E':
			case 'e':
			{
				binary_str += "1110";
				break;
			}
			case 'F':
			case 'f':
			{
				binary_str += "1111";
				break;
			}
			default:
			{
				ERROR << "invalid hexadecimal digit; hex_str.at(" << i << ") = " << hex_str.at(i);
				throw -2;
			}
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return binary_str;
}

std::string tg2460::hex_str_to_ascii_str(std::string hex_str)
{
	std::string ret_str;

	try
	{
		for (size_t i = 0; i < hex_str.size(); i += 2)
		{
			std::istringstream iss(hex_str.substr(i, 2));
			int temp;
			iss >> std::hex >> temp;
			ret_str += static_cast<char>(temp);
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

std::string tg2460::date_time(void)
{
	std::string sret;

	try
	{
		char buff[80];
		time_t now = time(NULL); // seconds since the Epoch
		strftime(buff, 80, "%a %b %d, %Y %I:%M %p", localtime(&now));
		std::string str(buff);
		boost::trim_right(str);
		sret = str;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return sret;
}

std::string tg2460::str_money(std::string str)
{
	std::ostringstream out;
	std::string sret;

	try
	{
		out << std::fixed << std::setfill('0') << std::setprecision(2) << stof(str);
		sret = out.str();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return sret;
}
