/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/mo_lvk204-25.hpp"

mo_lvk204_25::mo_lvk204_25(std::string device_name, unsigned int baud_rate, char delimiter, int conn_lost_timeout, bool testing, bool debug, bool adv_debug)
	: serial_comm(device_name, baud_rate, delimiter, testing, debug)
{
	INFO << "started";

	try
	{
		// set variables
		this->debug = debug;
		this->adv_debug = adv_debug;
		this->delimiter = delimiter;
		this->conn_lost_timeout = conn_lost_timeout;

		// continuously read from display
		// async_read_until();

		// start check status thread
		// check_status_thread = boost::thread(boost::bind(&mo_lvk204_25::check_status, this));

		// clear screen
		write_command(C_CLEAR_SCREEN);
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

mo_lvk204_25::~mo_lvk204_25(void) // class destructor
{
	INFO << "started";

	try
	{
		// clear screen
		write_command(C_CLEAR_SCREEN);

		// end check status thread
		// if (check_status_thread.joinable())
		// {
		// 	INFO << "end check_status_thread";
		// 	check_status_thread.interrupt();
		// 	check_status_thread.join();
		// }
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

/// Read

void mo_lvk204_25::check_status(void)
{
	INFO << "started";

	std::string serial_read_data;

	try
	{
		while (true)
		{
			// wait for new data
			while (true)
			{
				if (serial_read_data_queue.pop(serial_read_data))
				{
					break; // returns true if the queue is not empty
				}
				boost::this_thread::sleep(boost::posix_time::milliseconds(100));
			}

			if (true)
			{
				INFO << "serial_read_data = " << serial_read_data;
			}

			boost::this_thread::sleep(boost::posix_time::milliseconds(250));
		}
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted";
		return;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		conn_lost = true;
	}

	INFO << "ended";

	return;
}

/// Write

void mo_lvk204_25::call_write_command(int command, int param1, int param2, int param3, int param4, std::string sparam1)
{
	boost::mutex::scoped_lock lock(mutex);

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		write_command(command, param1, param2, param3, param4, sparam1);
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

void mo_lvk204_25::call_write_text(int pre_cursor_column, int pre_cursor_row, std::string text, int post_cursor_column, int post_cursor_row)
{
	boost::mutex::scoped_lock lock(mutex);

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		write_command(C_SET_CURSOR_POSITION, pre_cursor_column, pre_cursor_row);
		write_text(text);
		if (post_cursor_column || post_cursor_row)
		{
			write_command(C_SET_CURSOR_POSITION, post_cursor_column, post_cursor_row);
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

	return;
}

void mo_lvk204_25::write_command(int command, int param1, int param2, int param3, int param4, std::string sparam1)
{
	if (debug)
	{
		INFO << "started; command = " << command;
	}

	std::string data;

	try
	{
		switch (command)
		{
		// COMMUNICATIONS
		case C_CHANGE_SLAVE_ADDRESS: // 1
		{
			if (debug)
				INFO << "change slave address";
			data = hex_str_to_binary(c_change_slave_address);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_CHANGE_BAUD_RATE: // 2
		{
			if (debug)
				INFO << "change baud rate";
			data = hex_str_to_binary(c_change_baud_rate);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_NON_STD_BAUD_RATE: // 3
		{
			if (debug)
				INFO << "set non-standard baud rate";
			data = hex_str_to_binary(c_set_non_std_baud_rate);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_TRANS_PROT_SELECT: // 4
		{
			if (debug)
				INFO << "transmission protocol select";
			data = hex_str_to_binary(c_trans_prot_select);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// TEXT
		case C_SET_AUTO_SCROLL_ON: // 11
		{
			if (debug)
				INFO << "set auto scroll on";
			data = hex_str_to_binary(c_set_auto_scroll_on);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_AUTO_SCROLL_OFF: // 12
		{
			if (debug)
				INFO << "set auto scroll off";
			data = hex_str_to_binary(c_set_auto_scroll_off);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_CLEAR_SCREEN: // 13
		{
			if (debug)
				INFO << "clear screen";
			data = hex_str_to_binary(c_clear_screen);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_CHANGE_STARTUP_SCREEN: // 14
		{
			if (debug)
				INFO << "change startup screen";
			data = hex_str_to_binary(c_change_startup_screen + string_to_hex(sparam1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_AUTO_LINE_WRAP_ON: // 15
		{
			if (debug)
				INFO << "set automatic line wrap on";
			data = hex_str_to_binary(c_set_auto_line_wrap_on);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_AUTO_LINE_WRAP_OFF: // 16
		{
			if (debug)
				INFO << "set automatic line wrap off";
			data = hex_str_to_binary(c_set_auto_line_wrap_off);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_CURSOR_POSITION: // 17 (column X row)
		{
			if (debug)
				INFO << "set cursor position to column " << param1 << " and row " << param2;
			data = hex_str_to_binary(c_set_cursor_position + int_to_hex_str(param1) + int_to_hex_str(param2));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_CURSOR_TOP_LEFT: // 18
		{
			if (debug)
				INFO << "set cursor to top left of screen (home position)";
			data = hex_str_to_binary(c_set_cursor_top_left);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_CURSOR_BACK_LEFT_ONE: // 19
		{
			if (debug)
				INFO << "move cursor back left one position";
			data = hex_str_to_binary(c_set_cursor_back_left_one);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_CURSOR_FORWARD_RIGHT_ONE: // 20
		{
			if (debug)
				INFO << "move cursor forward right one position";
			data = hex_str_to_binary(c_set_cursor_forward_right_one);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_UNDERLINE_CURSOR_ON: // 21
		{
			if (debug)
				INFO << "set underline cursor on";
			data = hex_str_to_binary(c_set_underline_cursor_on);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_UNDERLINE_CURSOR_OFF: // 22
		{
			if (debug)
				INFO << "set underline cursor off";
			data = hex_str_to_binary(c_set_underline_cursor_off);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_BLINKING_BLOCK_CURSOR_ON: // 23
		{
			if (debug)
				INFO << "set blinking block cursor on";
			data = hex_str_to_binary(c_set_blinking_block_cursor_on);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_BLINKING_BLOCK_CURSOR_OFF: // 24
		{
			if (debug)
				INFO << "set blinking block cursor off";
			data = hex_str_to_binary(c_set_blinking_block_cursor_off);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// SPECIAL CHARACTERS
		case C_CREATE_CUSTOM_CHARACTER: // 31
		{
			if (debug)
				INFO << "create custom character: ID = " << param1 << ", Data = " << sparam1;
			if (sparam1.length() > 16)
			{
				ERROR << "maximum of 8 rows exceeded";
				break;
			}
			else if (sparam1.length() % 2)
			{
				ERROR << "sparam1 is not divisible by two >> sparam1 = " << sparam1;
				break;
			}
			data = hex_str_to_binary(c_create_custom_character + int_to_hex_str(param1) + sparam1);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SAVE_CUSTOM_CHARACTER: // 32
		{
			if (debug)
				INFO << "save custom character: Bank = " << param1 << ", ID = " << param2 << ", Data = " << sparam1;
			if (sparam1.length() > 16)
			{
				ERROR << "maximum of 8 rows exceeded";
				break;
			}
			data = hex_str_to_binary(c_save_custom_character + int_to_hex_str(param1) + int_to_hex_str(param2) + sparam1);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_LOAD_CUSTOM_CHARACTERS: // 33
		{
			if (debug)
				INFO << "load custom character from Bank " << param1;
			data = hex_str_to_binary(c_load_custom_characters + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SAVE_STARTUP_SCRN_CUSTOM_CHARS: // 34
		{
			if (debug)
				INFO << "save startup screen custom characters: ID = " << param1 << ", Data = " << sparam1;
			if (sparam1.length() > 16)
			{
				ERROR << "maximum of 8 rows exceeded";
				break;
			}
			else if (sparam1.length() % 2)
			{
				ERROR << "sparam1 is not divisible by two >> sparam1 = " << sparam1;
				break;
			}
			data = hex_str_to_binary(c_save_startup_scrn_custom_chars + int_to_hex_str(param1) + sparam1);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_INIT_MEDIUM_NUMBERS: // 35 (call before place medium numbers)
		{
			if (debug)
				INFO << "initialize medium numbers";
			data = hex_str_to_binary(c_init_medium_numbers);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_PLACE_MEDIUM_NUMBERS: // 36 (2 row height, 1 column width)
		{
			if (debug)
				INFO << "place medium number " << param3 << " at row " << param1 << ", column " << param2;
			data = hex_str_to_binary(c_place_medium_numbers + int_to_hex_str(param1) + int_to_hex_str(param2) + int_to_hex_str(param3));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_INIT_LARGE_NUMBERS: // 37 (call before place large numbers)
		{
			if (debug)
				INFO << "initialize large numbers";
			data = hex_str_to_binary(c_init_large_numbers);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_PLACE_LARGE_NUMBER: // 38 (4 row height, 3 column width)
		{
			if (debug)
				INFO << "place medium number " << param3 << " at row " << param1 << ", column " << param2;
			data = hex_str_to_binary(c_place_large_number + int_to_hex_str(param1) + int_to_hex_str(param2) + int_to_hex_str(param3));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_INIT_HORIZ_BAR: // 39
		{
			if (debug)
				INFO << "initialize horizontal bar graph";
			data = hex_str_to_binary(c_init_horiz_bar);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_PLACE_HORIZ_BAR_GRAPH: // 40
		{
			if (debug)
				INFO << "place horizontal bar graph at column " << param1 << ", row " << param2 << ", direction " << (param3 == 0 ? "right" : "left") << ", length " << param4;
			data = c_place_horiz_bar_graph + int_to_hex_str(param1) + int_to_hex_str(param2) + int_to_hex_str(param3) + int_to_hex_str(param4);
			if (adv_debug)
				INFO << "hex data = " << data;
			data = hex_str_to_binary(c_place_horiz_bar_graph + int_to_hex_str(param1) + int_to_hex_str(param2) + int_to_hex_str(param3) + int_to_hex_str(param4));
			write_data(data);
			break;
		}
		case C_INIT_NARROW_VERT_BAR: // 41
		{
			if (debug)
				INFO << "initialize narrow vertical bar graph";
			data = hex_str_to_binary(c_init_narrow_vert_bar);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_INIT_WIDE_VERT_BAR: // 42
		{
			if (debug)
				INFO << "initialize wide vertical bar graph";
			data = hex_str_to_binary(c_init_wide_vert_bar);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_PLACE_VERT_BAR_GRAPH: // 43
		{
			if (debug)
				INFO << "place vertical bar graph at column " << param1 << " with length " << param2;
			data = hex_str_to_binary(c_place_vert_bar_graph + int_to_hex_str(param1) + int_to_hex_str(param2));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// GENERAL PURPOSE OUTPUT
		case C_GPO_OFF: // 51
		{
			if (debug)
				INFO << "set GPO " << param1 << " off";
			data = hex_str_to_binary(c_gpo_off + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_GPO_ON: // 52
		{
			if (debug)
				INFO << "set GPO " << param1 << " on";
			data = hex_str_to_binary(c_gpo_on + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_STARTUP_GPO_STATE: // 53
		{
			if (debug)
				INFO << "set startup GPO " << param1 << " state to " << (param2 == 0 ? "off" : "on");
			data = hex_str_to_binary(c_set_startup_gpo_state + int_to_hex_str(param1) + int_to_hex_str(param2));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// DALLAS ONE-WIRE
		case C_SEARCH_ONE_WIRE: // 61
		{
			if (debug)
				INFO << "search for a one-wire device";
			data = hex_str_to_binary(c_search_one_wire);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_ONE_WIRE_TRANS: // 62
		{
			if (debug)
				INFO << "one wire transaction";
			data = hex_str_to_binary(c_one_wire_trans);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// KEYPAD
		case C_AUTO_TRANSMIT_KEY_PRESSES_ON: // 71
		{
			if (debug)
				INFO << "set automatic transmit key presses on";
			data = hex_str_to_binary(c_auto_transmit_key_presses_on);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_AUTO_TRANSMIT_KEY_PRESSES_OFF: // 72
		{
			if (debug)
				INFO << "set automatic transmit key presses off";
			data = hex_str_to_binary(c_auto_transmit_key_presses_off);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_POLL_KEY_PRESS: // 73
		{
			if (debug)
				INFO << "poll key press";
			data = hex_str_to_binary(c_poll_key_press);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_CLEAR_KEY_BUFFER: // 74
		{
			if (debug)
				INFO << "clear key buffer";
			data = hex_str_to_binary(c_clear_key_buffer);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_DEBOUNCE_TIME: // 75
		{
			if (debug)
				INFO << "set debounce time";
			data = hex_str_to_binary(c_set_debounce_time);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_AUTO_REPEAT_MODE_ON: // 76
		{
			if (debug)
				INFO << "set auto repeat mode on";
			data = hex_str_to_binary(c_set_auto_repeat_mode_on);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_AUTO_REPEAT_MODE_OFF: // 77
		{
			if (debug)
				INFO << "set automatic repeat mode off";
			data = hex_str_to_binary(c_set_auto_repeat_mode_off);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_ASSIGN_KEYPAD_CODES: // 78
		{
			if (debug)
				INFO << "assign keypad codes";
			data = hex_str_to_binary(c_assign_keypad_codes);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_TYPEMATIC_DELAY: // 79
		{
			if (debug)
				INFO << "set typematic delay";
			data = hex_str_to_binary(c_set_typematic_delay);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_TYPEMATIC_INTERVAL: // 80
		{
			if (debug)
				INFO << "set typematic interval";
			data = hex_str_to_binary(c_set_typematic_interval);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// DISPLAY FUNCTIONS
		case C_DISPLAY_BACKLIGHT_ON: // 91
		{
			if (param1)
			{
				INFO << "set backlight on for " << param1 << " minutes";
			}
			else
			{
				INFO << "set backlight on indefinitely";
			}
			data = hex_str_to_binary(c_display_backlight_on + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_DISPLAY_BACKLIGHT_OFF: // 92
		{
			INFO << "set backlight off";
			data = hex_str_to_binary(c_display_backlight_off);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_BRIGHTNESS: // 93
		{
			INFO << "set backlight brightness to " << param1 << " (0-255, default is 255)";
			data = hex_str_to_binary(c_set_brightness + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_AND_SAVE_BRIGHTNESS: // 94
		{
			INFO << "set and save backlight brightness to " << param1 << " (0-255, default is 255)";
			data = hex_str_to_binary(c_set_and_save_brightness + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_CONTRAST: // 95 (param1 = 0% - 100%)
		{
			INFO << "set contrast to " << param1 << " (0-255, default is 128)";
			data = hex_str_to_binary(c_set_contrast + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_AND_SAVE_CONTRAST: // 96 (param1 = 0% - 100%)
		{
			INFO << "set and save contrast to " << param1 << " (0-255, default is 128)";
			data = hex_str_to_binary(c_set_and_save_contrast + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// DATA SECURITY
		case C_SET_REMEMBER: // 101
		{
			INFO << "set remember " << (param1 == 0 ? "off" : "on");
			data = hex_str_to_binary(c_set_remember + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_DATA_LOCK: // 102
		{
			INFO << "set data lock to level " << param1;
			data = hex_str_to_binary(c_set_data_lock + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_SET_AND_SAVE_DATA_LOCK: // 103
		{
			INFO << "set and save data lock to level " << param1;
			data = hex_str_to_binary(c_set_and_save_data_lock + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// Miscellaneous
		case C_WRITE_CUSTOMER_DATA: // 111
		{
			INFO << "write customer data";
			data = hex_str_to_binary(c_write_customer_data + int_to_hex_str(param1));
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_READ_CUSTOMER_DATA: // 112
		{
			INFO << "read customer data";
			data = hex_str_to_binary(c_read_customer_data);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_READ_VERSION_NUMBER: // 113
		{
			INFO << "read version number";
			data = hex_str_to_binary(c_read_version_number);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case C_READ_MODULE_TYPE: // 114
		{
			INFO << "read module type";
			data = hex_str_to_binary(c_read_module_type);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}

		// Control Characters
		case CC_BACKSPACE: // 121
		{
			if (debug)
				INFO << "write backspace";
			data = hex_str_to_binary(cc_bck);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case CC_NEW_LINE: // 122
		{
			if (debug)
				INFO << "write new line";
			data = hex_str_to_binary(cc_nl);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case CC_NEW_PAGE: // 123
		{
			if (debug)
				INFO << "write new page";
			data = hex_str_to_binary(cc_np);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		case CC_CARRIAGE_RETURN: // 124
		{
			if (debug)
				INFO << "write carriage return";
			data = hex_str_to_binary(cc_cr);
			if (adv_debug)
				INFO << "data = " << data;
			write_data(data);
			break;
		}
		default:
		{
			ERROR << "command unhandled >> command = " << command;
			break;
		}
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
		INFO << "ended";

	return;
}

void mo_lvk204_25::write_text(std::string text)
{
	if (debug)
	{
		INFO << "started";
	}

	std::string data_hex, data_bin;

	try
	{
		data_hex = string_to_hex(text);
		data_bin = hex_str_to_binary(data_hex);
		if (debug)
			INFO << "data_hex = " << data_hex << "; data_bin = " << data_bin;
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

	if (debug)
		INFO << "ended";

	return;
}

void mo_lvk204_25::write_saved_special_character(int spec_char_id)
{
	if (debug)
	{
		INFO << "started";
	}

	try
	{
		switch (spec_char_id)
		{
		case 0:
		{
			write_data(hex_str_to_binary("00"));
			break;
		}
		case 1:
		{
			write_data(hex_str_to_binary("01"));
			break;
		}
		case 2:
		{
			write_data(hex_str_to_binary("02"));
			break;
		}
		case 3:
		{
			write_data(hex_str_to_binary("03"));
			break;
		}
		case 4:
		{
			write_data(hex_str_to_binary("04"));
			break;
		}
		case 5:
		{
			write_data(hex_str_to_binary("05"));
			break;
		}
		case 6:
		{
			write_data(hex_str_to_binary("06"));
			break;
		}
		case 7:
		{
			write_data(hex_str_to_binary("07"));
			break;
		}
		default:
		{
			ERROR << "spec_char_id unhandled >> spec_char_id = " << spec_char_id;
			break;
		}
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
		INFO << "ended";

	return;
}

void mo_lvk204_25::write_special_character(std::string spec_char_hex)
{
	// Note: Refer to Figure 20 on page 36 of the LK204-25 Technical Manual
	// Format: XY (i.e. C8 = <- )

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		if (spec_char_hex.length() % 2)
		{
			ERROR << "spec_char_hex's length is not divisible by two >> spec_char_hex = " << spec_char_hex;
			return;
		}

		write_data(hex_str_to_binary(spec_char_hex));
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
		INFO << "ended";

	return;
}

/************ Screens ************/
// 4 rows of 20 characters each (32 x 100)
// Monochrome display
// Character = 8 rows of 5 pixels each
// After a row fills with 20 characters, the cursor automatically goes to the next line
void mo_lvk204_25::screen1(void) // enter access number
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_ON);

		write_text("ACCOUNT PAYMENT:");
		write_command(CC_NEW_LINE);

		write_text("     ENTER YOUR");
		write_command(CC_NEW_LINE);

		write_text(" ACCESS NO: ");
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");

		// set cursor
		write_command(C_SET_CURSOR_POSITION, 13, 3);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen3(std::string account_balance) // display current account volume
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("ACCOUNT INFO:");
		write_command(CC_NEW_LINE);

		write_text("    MY REMAINING");
		write_command(CC_NEW_LINE);

		write_text("  BALANCE:   " + account_balance);
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen4(int account_type, std::string volume_type, std::string volume_type_full) // enter volume needed
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_ON);

		if (account_type == 2) // credit pay
		{
			write_text("CREDIT CARD PAY:");
			write_command(CC_NEW_LINE);
		}
		else
		{
			write_text("AUTO SHUT-OFF:");
			write_command(CC_NEW_LINE);
		}

		write_text("    ENTER VOLUME");
		write_command(CC_NEW_LINE);

		write_text(prepend_string(volume_type_full + ":", 10));
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");

		// set cursor
		write_command(C_SET_CURSOR_POSITION, 12, 3);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen5(int account_type, std::string keypad_return_vol, std::string purchase_amount_str, std::string new_account_balance) // review purchase
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		if (account_type == 1 || account_type == 2) // bill pay or credit pay
		{
			write_text("VOLUME: " + keypad_return_vol);
			write_command(CC_NEW_LINE);

			write_text("CHARGE: $" + purchase_amount_str);
			write_command(CC_NEW_LINE);
		}
		else // pre-pay
		{
			write_text("NEW BAL: " + new_account_balance);
			write_command(CC_NEW_LINE);

			write_text("CHARGE:  $" + purchase_amount_str);
			write_command(CC_NEW_LINE);
		}

		write_text(" \"");
		write_saved_special_character(0); // <
		write_saved_special_character(1); // =
		write_text("\" TO GO BACK  ");
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen6(int account_type, bool manual_stop_used, bool cash_payment, std::string flow_acc) // dispensing: ready
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		if (account_type == 2) // credit pay
		{
			if (cash_payment)
			{
				write_text("NO REFUNDS!");
				write_command(CC_NEW_LINE);
			}
			else
			{
				write_text("APPROVED!");
				write_command(CC_NEW_LINE);
			}
		}
		else if (manual_stop_used)
		{
			write_text("MANUAL SHUT-OFF:");
			write_command(CC_NEW_LINE);
		}
		else
		{
			write_text("AUTO SHUT-OFF:");
			write_command(CC_NEW_LINE);
		}

		write_text("   ARE YOU READY?");
		write_command(CC_NEW_LINE);

		write_text(" WATER METER: " + flow_acc);
		write_command(CC_NEW_LINE);

		write_text("   PRESS  \"START\"");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen7(int account_type, bool manual_stop_used, std::string flow_acc) // dispensing: on
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		if (account_type == 2) // credit pay
		{
			write_text("FILLING ACTIVE:");
			write_command(CC_NEW_LINE);
		}
		else if (manual_stop_used)
		{
			write_text("MANUAL SHUT-OFF:");
			write_command(CC_NEW_LINE);
		}
		else
		{
			write_text("AUTO SHUT-OFF:");
			write_command(CC_NEW_LINE);
		}

		write_text("   NEED TO PAUSE?");
		write_command(CC_NEW_LINE);

		write_text(" WATER METER: " + flow_acc);
		write_command(CC_NEW_LINE);

		write_text("   PRESS   \"STOP\"");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen8(int account_type, bool manual_stop_used, std::string flow_acc) // dispensing: paused
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("FILLING PAUSED:");
		write_command(CC_NEW_LINE);

		write_text("   START OR STOP?");
		write_command(CC_NEW_LINE);

		write_text(" WATER METER: " + flow_acc);
		write_command(CC_NEW_LINE);

		write_text("   PRESS \"BUTTON\"");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen9(int account_type, std::string flow_acc, std::string purchase_amount_str, std::string new_account_balance, bool tg2460_used, bool auto_print_receipt, std::string volume_type, bool account_debit, bool cash_payment, bool manual_stop_used, std::string cash_balance) // sale recorded
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	if (debug)
	{
		INFO << "account_type = " << account_type << "; flow_acc = " << flow_acc << "; purchase_amount_str = " << purchase_amount_str << "; new_account_balance = " << new_account_balance << "; tg2460_used = " << tg2460_used << "; auto_print_receipt = " << auto_print_receipt << "; volume_type = " << volume_type << "; account_debit = " << account_debit << "; cash_payment = " << cash_payment << "; manual_stop_used = " << manual_stop_used << "; cash_balance = " << cash_balance;
	}

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("PAYMENT RECEIPT:");
		write_command(CC_NEW_LINE);

		write_text(" VOLUME:  " + prepend_string(flow_acc + " ", 10));

		if ((account_type == 1) && !account_debit) // bill pay
		{
			if (tg2460_used && !auto_print_receipt)
			{
				write_command(CC_NEW_LINE);

				write_text("RECEIPT? PRESS ENTER");
			}
			else
			{
				write_command(CC_NEW_LINE);

				write_text("     THANK-YOU!");
			}
		}
		else if (account_type == 2) // credit pay
		{
			if (cash_payment)
			{
				write_text(" AMOUNT:  " + prepend_string("$" + cash_balance + " ", 10));
			}
			else
			{
				write_text(" AMOUNT:  " + prepend_string("$" + purchase_amount_str + " ", 10));
			}

			if (tg2460_used && !auto_print_receipt)
			{
				write_text("RECEIPT? PRESS ENTER");
			}
			else
			{
				write_text("     THANK-YOU!");
			}
		}
		else if ((account_type == 3) || account_debit) // pre-pay
		{
			if (tg2460_used && !auto_print_receipt)
			{
				write_text(" BALANCE: " + prepend_string(new_account_balance + " ", 10));

				write_text("RECEIPT? PRESS ENTER");
			}
			else
			{
				write_text(" BALANCE: " + prepend_string(new_account_balance + " ", 10));

				write_text("     THANK-YOU!");
			}
		}
		else
		{
			ERROR << "account_type unhandled >> account_type = " << account_type;
			INFO << "account_type = " << account_type << "; flow_acc = " << flow_acc << "; purchase_amount_str = " << purchase_amount_str << "; new_account_balance = " << new_account_balance << "; tg2460_used = " << tg2460_used << "; auto_print_receipt = " << auto_print_receipt << "; volume_type = " << volume_type << "; account_debit = " << account_debit << "; cash_payment = " << cash_payment << "; manual_stop_used = " << manual_stop_used << "; cash_balance = " << cash_balance;
		}
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen10(void) // receipt done
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("RECEIPT IS PRINTING");
		write_command(CC_NEW_LINE);
		write_command(CC_NEW_LINE);
		write_text("     THANK YOU");
		write_command(CC_NEW_LINE);
		write_text("    TAKE RECEIPT");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen11(void) // thank you
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("     THANK YOU");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen12(void) // station closed
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text(" STATION IS CLOSED");
		write_command(CC_NEW_LINE);
		write_command(CC_NEW_LINE);
		write_text("       PLEASE");
		write_command(CC_NEW_LINE);
		write_text("   CONTACT OFFICE");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen13(std::string fault_desc) // station fault
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("STATION IS NOT READY");
		write_command(CC_NEW_LINE);

		if (fault_desc.size())
		{
			write_text(center_string(fault_desc));
		}
		else
		{
			write_text("   UNKNOWN ERROR");
		}
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen14(void) // auth declined
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text(" CREDIT CARD ERROR");
		write_command(CC_NEW_LINE);
		write_command(CC_NEW_LINE);
		write_text("AMOUNT AUTHORIZATION");
		write_text("      DECLINED");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen16(int account_type) // swipe credit card
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);

		write_text(" SWIPE CREDIT CARD");
		write_command(CC_NEW_LINE);

		write_command(CC_NEW_LINE);

		write_text("  \"STOP\" TO CANCEL");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen17(void) // wrong activation code
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_command(CC_NEW_LINE);
		write_text("  ACTIVATION CODE");
		write_command(CC_NEW_LINE);
		write_text("  ENTERED IS WRONG");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen18(void) // wrong access number
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("   INVALID ACCESS");
		write_command(CC_NEW_LINE);
		write_text("       NUMBER");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen20() // start screen
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("WELCOME...");
		write_command(CC_NEW_LINE);
		write_text("    PRESS \"START\"");
		write_command(CC_NEW_LINE);
		write_text("     WHEN READY");
		write_command(CC_NEW_LINE);
		write_text("HELP?  PRESS \"ENTER\"");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen27(void) // truck inactive
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("      TRUCK IS");
		write_command(CC_NEW_LINE);
		write_text("      INACTIVE");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen28(void) // requested volume higher than truck's capacity
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("   TRUCK CAPACITY");
		write_command(CC_NEW_LINE);
		write_text("      EXCEEDED");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen30(void) // account inactive
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("      ACCOUNT");
		write_command(CC_NEW_LINE);
		write_text("      INACTIVE");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen31(void) // insufficient balance
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("    INSUFFICIENT");
		write_command(CC_NEW_LINE);
		write_text("      BALANCE");
		write_command(CC_NEW_LINE);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen38(void) // credit card processing
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_command(CC_NEW_LINE);
		write_text("   PROCESSING...");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen41(bool key_fob_used, bool prox_card_used, bool eport_used) // swipe prox screen
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("WELCOME ...");

		if (eport_used)
		{
			write_command(CC_NEW_LINE);

			if (key_fob_used)
			{
				write_text("PRESENT FOB TO BEGIN");
			}
			else if (prox_card_used)
			{
				write_text(" SCAN CARD TO BEGIN");
				write_command(CC_NEW_LINE);
			}
			else
			{
				ERROR << "case unhandled";
			}

			write_text("OR START FOR CREDIT");
			write_command(CC_NEW_LINE);
			write_text("HELP?  PRESS \"ENTER\"");
		}
		else
		{
			write_command(CC_NEW_LINE);
			write_command(CC_NEW_LINE);

			if (key_fob_used)
			{
				write_text("PRESENT FOB TO BEGIN");
			}
			else if (prox_card_used)
			{
				write_text(" SCAN CARD TO BEGIN");
				write_command(CC_NEW_LINE);
			}
			else
			{
				write_text("SWIPE CARD TO BEGIN");
				write_command(CC_NEW_LINE);
			}

			write_text("HELP?  PRESS \"ENTER\"");
		}
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen43(void) // matrix orbital setup
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	std::string str;

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_ON);

		write_text("1:REBOOT 2:SHUTDOWN");
		write_command(CC_NEW_LINE);

		write_text("3:NETWORK 4:CONTRAST");

		write_text("5: BRIGHTNESS");
		write_command(CC_NEW_LINE);

		write_text("EDIT: ");

		// set cursor
		write_command(C_SET_CURSOR_POSITION, 7, 4);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen44(void) // matrix orbital setup - brightness (default: 255)
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	std::string str;

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text(" ADJUST BRIGHTNESS");
		write_command(CC_NEW_LINE);
		write_command(CC_NEW_LINE);

		write_text("    ");
		write_saved_special_character(0); // <
		write_saved_special_character(1); // =
		write_text(" = DIMMER");
		write_command(CC_NEW_LINE);

		write_text("     ");
		write_special_character("C6"); // (C5: up arrow, C6: down arrow)
		write_text(" = BRIGHTER");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen45(void) // matrix orbital setup - contrast (default: 128)
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	std::string str;

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("  ADJUST CONTRAST");
		write_command(CC_NEW_LINE);
		write_command(CC_NEW_LINE);

		write_text("    ");
		write_saved_special_character(0); // <
		write_saved_special_character(1); // =
		write_text(" = LIGHTER");
		write_command(CC_NEW_LINE);

		write_text("     ");
		write_special_character("C6"); // (C5: up arrow, C6: down arrow)
		write_text(" = DARKER");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen46(void) // enter access number PIN
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_ON);

		write_text("TO ACCESS ACCOUNT:");

		write_text("     ENTER YOUR");
		write_command(CC_NEW_LINE);

		write_text("  PIN CODE:");
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");

		// set cursor
		write_command(C_SET_CURSOR_POSITION, 13, 3);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen47(void) // wrong access number PIN
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("   INCORRECT PIN");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen48(void) // inactive access number
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("   ACCESS NUMBER");
		write_command(CC_NEW_LINE);
		write_text("      INACTIVE");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen49(void) // credit card timeout
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("  CARD NOT SWIPED");
		write_command(CC_NEW_LINE);
		write_text("      IN TIME");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen50(std::string volume_type, std::string balance, int requested_volume) // add coins
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("ENTER COINS:");
		write_command(CC_NEW_LINE);

		write_text(" AMOUNT:  " + prepend_string("$" + balance + " ", 10));

		write_text(" VOLUME:  " + prepend_string(std::to_string(requested_volume) + " ", 10));

		write_text(" \"ENTER\" TO ACCEPT");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen51(int station_vol_limit, std::string volume_type) // insufficient station volume (Portalogic limit reached)
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("   VOLUME EXCEEDS");
		write_command(CC_NEW_LINE);
		write_text("  STATION LIMIT OF");
		write_command(CC_NEW_LINE);
		write_text(center_string(std::to_string(station_vol_limit) + " " + volume_type));
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen52(int customer_vol_limit, std::string volume_type) // insufficient customer volume (Portalogic limit reached)
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("   VOLUME EXCEEDS");
		write_command(CC_NEW_LINE);
		write_text("   YOUR LIMIT OF");
		write_command(CC_NEW_LINE);
		write_text(center_string(std::to_string(customer_vol_limit) + " " + volume_type));
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen53(std::string volume_type, std::string balance, int requested_volume, bool coins_used) // add cash
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		if (coins_used)
		{
			write_text("INSERT COINS OR CASH");
		}
		else
		{
			write_text("INSERT CASH:");
			write_command(CC_NEW_LINE);
		}

		write_text(" AMOUNT:  " + prepend_string("$" + balance + " ", 10));

		write_text(" VOLUME:  " + prepend_string(std::to_string(requested_volume) + " ", 10));

		write_text(" \"ENTER\" TO ACCEPT");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen58(std::string payment_type_string) // payment method
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("PAYMENT METHOD?");
		write_command(CC_NEW_LINE);

		write_text(center_string(payment_type_string));

		write_text(" \"");
		write_special_character("C8"); // <-
		write_text("SEL");
		write_special_character("C7"); // ->
		write_text("\" TO CHANGE");
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");

		// set cursor
		write_command(C_SET_CURSOR_POSITION, 6 + payment_type_string.size(), 2);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen59(std::string fill_mode_string) // auto/manual fill
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("AUTO FILL OR MANUAL?");

		write_text("   MODE: " + fill_mode_string);
		write_command(CC_NEW_LINE);

		write_text(" \"");
		write_special_character("C8"); // <-
		write_text("SEL");
		write_special_character("C7"); // ->
		write_text("\" TO CHANGE");
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");

		// set cursor
		write_command(C_SET_CURSOR_POSITION, 10 + fill_mode_string.size(), 2);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen60(std::string nozzle_type_string) // nozzle type
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("SELECT OUTLET:");
		write_command(CC_NEW_LINE);

		write_text("      " + nozzle_type_string);
		write_command(CC_NEW_LINE);

		write_text(" \"");
		write_special_character("C8"); // <-
		write_text("SEL");
		write_special_character("C7"); // ->
		write_text("\" TO CHANGE");
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");

		// set cursor
		write_command(C_SET_CURSOR_POSITION, 6 + nozzle_type_string.size(), 2);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen61(void) // stop key help
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("HELP SCREEN:");
		write_command(CC_NEW_LINE);
		write_text(" TO EXIT AT ANYTIME");
		write_command(CC_NEW_LINE);
		write_text("    PRESS \"STOP\"");
		write_command(CC_NEW_LINE);
		write_text(" GIVE IT A TRY NOW!");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen62(void) // enter key help
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("GREAT!");
		write_command(CC_NEW_LINE);
		write_text("  PRESS \"ENTER\" TO");
		write_command(CC_NEW_LINE);
		write_text("    ACCEPT VALUE");
		write_command(CC_NEW_LINE);
		write_text(" GIVE IT A TRY NOW!");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen63(void) // sel key help
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("GREAT!");
		write_command(CC_NEW_LINE);

		write_text("  PRESS \"");
		write_special_character("C8"); // <-
		write_text("SEL");
		write_special_character("C7"); // ->
		write_text("\" TO");
		write_command(CC_NEW_LINE);

		write_text("   CHANGE OPTIONS");
		write_command(CC_NEW_LINE);
		write_text(" GIVE IT A TRY NOW!");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen64(void) // review help
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("TO REVIEW: PRESS");
		write_command(CC_NEW_LINE);

		write_text(" \"STOP\" TO EXIT");
		write_command(CC_NEW_LINE);

		write_text(" ");
		write_special_character("C8"); // <-
		write_text("SEL");
		write_special_character("C7"); // ->
		write_text(" FOR OPTIONS");
		write_command(CC_NEW_LINE);

		write_text(" \"ENTER\" TO ACCEPT");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen65(void) // ready help
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_text("GREAT-YOU ARE READY!");
		write_text("    PRESS \"STOP\"");
		write_command(CC_NEW_LINE);
		write_text("      TO EXIT");
		write_command(CC_NEW_LINE);
		write_text("   TO MAIN SCREEN");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen66(std::string ip_addr, std::string subnet, std::string gateway, std::string dns) // matrix orbital setup - network
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	std::string str;

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_ON);

		write_text("IP:  " + ip_addr);
		if (ip_addr.empty())
		{
			write_command(CC_NEW_LINE);
		}

		write_text("SUB: " + subnet);
		if (subnet.empty())
		{
			write_command(CC_NEW_LINE);
		}

		write_text("GW:  " + gateway);
		if (gateway.empty())
		{
			write_command(CC_NEW_LINE);
		}

		write_text("DNS: " + dns);

		// set cursor
		write_command(C_SET_CURSOR_POSITION, 6, 1);
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mo_lvk204_25::screen67() // please wait
{
	boost::mutex::scoped_lock lock(mutex);
	INFO << "started";

	try
	{
		write_command(C_CLEAR_SCREEN);
		write_command(C_SET_BLINKING_BLOCK_CURSOR_OFF);

		write_command(CC_NEW_LINE);
		write_text("   PLEASE WAIT...");
	}
	catch (int error)
	{
		ERROR << "error: " << error;
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

/// Other

std::string mo_lvk204_25::string_to_hex(std::string str)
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
		if (debug)
			INFO << "ret_str = " << ret_str;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

std::string mo_lvk204_25::int_to_hex_str(int val)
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

		if (debug)
			INFO << "ret_str = " << ret_str;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

std::string mo_lvk204_25::hex_str_to_binary(std::string hex_str)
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

std::string mo_lvk204_25::hex_str_to_ascii_str(std::string hex_str)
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
			if (debug)
				INFO << "ret_str = " << ret_str;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

// center string within a 20 character line
std::string mo_lvk204_25::center_string(std::string str)
{
	int str_left, str_right;
	std::string str_centered, filler_left, filler_right;

	try
	{
		str_left = floor(20 - str.length()) / 2;
		str_right = 20 - str_left - str.length();
		filler_left.append("          ", str_left);	  // fill left with spaces
		filler_right.append("          ", str_right); // fill right with spaces
		str_centered = filler_left + str + filler_right;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return str_centered;
}

// add spaces to front of string
std::string mo_lvk204_25::prepend_string(std::string str, int max_space)
{
	try
	{
		int prepend_space = max_space - str.length();
		if (prepend_space > 0)
		{
			str.insert(0, prepend_space, ' '); // insert spaces at front of string
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return str;
}

/* Notes
***************************************************************************************************************
			case :	//
			{
				INFO << "";
				data = hex_str_to_binary();
				if (debug) INFO << "data = " << data;
				write_data(data);
				break;
			}
***************************************************************************************************************
void mo_lvk204_25:: (void)
{
	boost::mutex::scoped_lock lock (mutex);	// prevent multiple threads

	INFO << "started";

	try
	{

	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}
***************************************************************************************************************
// Clear Screen (doesn't work)
echo -en ‘\xFE\x58’ > /dev/ttyUSB0
***************************************************************************************************************
		switch (command)
		{
			case :	//
			{

				break;
			}
			default:
			{
				ERROR << command << " unhandled";
				break;
			}
		}
***************************************************************************************************************

*/
