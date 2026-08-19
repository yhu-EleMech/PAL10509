/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef __MO_LVK204_25_HPP
#define __MO_LVK204_25_HPP

// boost
#include <boost/atomic.hpp>
#include <boost/thread.hpp>

#include <bitset>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include <vector>

#include <array>
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "serial_comm.hpp"

class mo_lvk204_25 : protected serial_comm
{
public:
	// Functions
	mo_lvk204_25(std::string device_name, unsigned int baud_rate, char delimiter,
				 int conn_lost_timeout, bool testing, bool debug, bool adv_debug);
	~mo_lvk204_25();

	/// Write
	void call_write_command(int command, int param1 = 0, int param2 = 0,
							int param3 = 0, int param4 = 0,
							std::string sparam1 = "");
	void call_write_text(int pre_cursor_column, int pre_cursor_row,
						 std::string text, int post_cursor_column = 0,
						 int post_cursor_row = 0);

	/// Read
	void check_status(void);
	/// Screens
	void screen1(void);						   // enter access number
	void screen3(std::string account_balance); // display current account volume
	void screen4(int account_type, std::string volume_type,
				 std::string volume_type_full); // enter volume needed
	void screen5(int account_type, std::string keypad_return_vol,
				 std::string purchase_amount_str,
				 std::string new_account_balance); // review purchase
	void screen6(int account_type, bool manual_stop_used, bool cash_payment,
				 std::string flow_acc); // dispensing: ready
	void screen7(int account_type, bool manual_stop_used,
				 std::string flow_acc); // dispensing: on
	void screen8(int account_type, bool manual_stop_used,
				 std::string flow_acc); // dispensing: paused
	void screen9(int account_type, std::string flow_acc,
				 std::string purchase_amount_str, std::string new_account_balance,
				 bool tg2460_used, bool auto_print_receipt,
				 std::string volume_type, bool account_debit, bool cash_payment,
				 bool manual_stop_used,
				 std::string cash_balance); // sale recorded
	void screen10(void);					// receipt done
	void screen11(void);					// thank you
	void screen12(void);					// station closed
	void screen13(std::string fault_desc);	// station fault
	void screen14(void);					// auth declined
	void screen16(int account_type);		// swipe credit card
	void screen17(void);					// wrong activation code
	void screen18(void);					// wrong account number
	void screen20(void);					// start screen
	void screen27(void);					// truck inactive
	void screen28(void);					// requested volume higher than truck's capacity
	void screen30(void);					// account inactive
	void screen31(void);					// insufficient balance
	void screen38(void);					// credit card authorizing
	void screen41(bool key_fob_used, bool prox_card_used,
				  bool eport_used); // swipe prox screen
	void screen43(void);			// matrix orbital setup
	void screen44(void);			// matrix orbital setup - brightness
	void screen45(void);			// matrix orbital setup - contrast
	void screen46(void);			// enter access number PIN
	void screen47(void);			// wrong access number PIN
	void screen48(void);			// inactive access number
	void screen49(void);			// credit card timeout
	void screen50(std::string volume_type, std::string balance,
				  int requested_volume); // add coins
	void screen51(int station_vol_limit,
				  std::string volume_type); // insufficient station volume
											// (Portalogic limit reached)
	void screen52(int customer_vol_limit,
				  std::string volume_type); // insufficient customer volume
											// (Portalogic limit reached)
	void screen53(std::string volume_type, std::string balance,
				  int requested_volume, bool coins_used); // add cash
	void screen58(std::string payment_type_string);		  // payment method
	void screen59(std::string fill_mode_string);		  // auto/manual fill
	void screen60(std::string nozzle_type_string);		  // nozzle type
	void screen61(void);								  // stop key help
	void screen62(void);								  // enter key help
	void screen63(void);								  // sel key help
	void screen64(void);								  // review help
	void screen65(void);								  // ready help
	void screen66(std::string ip_addr, std::string subnet, std::string gateway,
				  std::string dns); // matrix orbital setup - network
	void screen67(void);			// please wait

	// Utility
	std::string center_string(std::string str);
	std::string prepend_string(std::string str, int max_space);

	// Variables
	enum mo_command
	{
		// COMMUNICATIONS
		C_CHANGE_SLAVE_ADDRESS = 1,
		C_CHANGE_BAUD_RATE = 2,
		C_SET_NON_STD_BAUD_RATE = 3,
		C_TRANS_PROT_SELECT = 4,
		// TEXT
		C_SET_AUTO_SCROLL_ON = 11,
		C_SET_AUTO_SCROLL_OFF = 12,
		C_CLEAR_SCREEN = 13, // Note: cursor goes home after clear
		C_CHANGE_STARTUP_SCREEN = 14,
		C_SET_AUTO_LINE_WRAP_ON = 15,
		C_SET_AUTO_LINE_WRAP_OFF = 16,
		C_SET_CURSOR_POSITION = 17,
		C_SET_CURSOR_TOP_LEFT = 18,
		C_SET_CURSOR_BACK_LEFT_ONE = 19,
		C_SET_CURSOR_FORWARD_RIGHT_ONE = 20,
		C_SET_UNDERLINE_CURSOR_ON = 21,
		C_SET_UNDERLINE_CURSOR_OFF = 22,
		C_SET_BLINKING_BLOCK_CURSOR_ON = 23,
		C_SET_BLINKING_BLOCK_CURSOR_OFF = 24,
		// SPECIAL CHARACTERS
		C_CREATE_CUSTOM_CHARACTER = 31,
		C_SAVE_CUSTOM_CHARACTER = 32,
		C_LOAD_CUSTOM_CHARACTERS = 33,
		C_SAVE_STARTUP_SCRN_CUSTOM_CHARS = 34,
		C_INIT_MEDIUM_NUMBERS = 35,
		C_PLACE_MEDIUM_NUMBERS = 36,
		C_INIT_LARGE_NUMBERS = 37,
		C_PLACE_LARGE_NUMBER = 38,
		C_INIT_HORIZ_BAR = 39,
		C_PLACE_HORIZ_BAR_GRAPH = 40,
		C_INIT_NARROW_VERT_BAR = 41,
		C_INIT_WIDE_VERT_BAR = 42,
		C_PLACE_VERT_BAR_GRAPH = 43,
		// GENERAL PURPOSE OUTPUT
		C_GPO_OFF = 51,
		C_GPO_ON = 52,
		C_SET_STARTUP_GPO_STATE = 53,
		// DALLAS ONE-WIRE
		C_SEARCH_ONE_WIRE = 61,
		C_ONE_WIRE_TRANS = 62,
		// KEYPAD
		C_AUTO_TRANSMIT_KEY_PRESSES_ON = 71,
		C_AUTO_TRANSMIT_KEY_PRESSES_OFF = 72,
		C_POLL_KEY_PRESS = 73,
		C_CLEAR_KEY_BUFFER = 74,
		C_SET_DEBOUNCE_TIME = 75,
		C_SET_AUTO_REPEAT_MODE_ON = 76,
		C_SET_AUTO_REPEAT_MODE_OFF = 77,
		C_ASSIGN_KEYPAD_CODES = 78,
		C_SET_TYPEMATIC_DELAY = 79,
		C_SET_TYPEMATIC_INTERVAL = 80,
		// DISPLAY FUNCTIONS
		C_DISPLAY_BACKLIGHT_ON = 91,
		C_DISPLAY_BACKLIGHT_OFF = 92,
		C_SET_BRIGHTNESS = 93,
		C_SET_AND_SAVE_BRIGHTNESS = 94,
		C_SET_CONTRAST = 95,
		C_SET_AND_SAVE_CONTRAST = 96,
		// DATA SECURITY
		C_SET_REMEMBER = 101,
		C_SET_DATA_LOCK = 102,
		C_SET_AND_SAVE_DATA_LOCK = 103,
		// MISCELLANEOUS
		C_WRITE_CUSTOMER_DATA = 111,
		C_READ_CUSTOMER_DATA = 112,
		C_READ_VERSION_NUMBER = 113,
		C_READ_MODULE_TYPE = 114,
		// CONTROL CHARACTERS
		CC_BACKSPACE = 121,
		CC_NEW_LINE = 122,
		CC_NEW_PAGE = 123,
		CC_CARRIAGE_RETURN = 124,
	};

	boost::atomic<bool> conn_lost{false};
	void write_command(int command, int param1 = 0, int param2 = 0,
					   int param3 = 0, int param4 = 0, std::string sparam1 = "");
	void write_text(std::string text);
	void write_saved_special_character(int spec_char_id);
	void write_special_character(std::string spec_char_hex);

private:
	// Other
	std::string string_to_hex(std::string str);
	std::string int_to_hex_str(int val);
	std::string hex_str_to_binary(std::string hex_str);
	std::string hex_str_to_ascii_str(std::string hex_str);

	// Variables
	boost::mutex mutex;
	boost::thread check_status_thread;
	bool debug, adv_debug;
	char delimiter;
	int conn_lost_timeout;

	/// Matrix Orbital commands in ASCII hex (qty. 59)
	//// Communications
	std::string c_change_slave_address = "FE33";  // 1
	std::string c_change_baud_rate = "FE39";	  // 2
	std::string c_set_non_std_baud_rate = "FEA4"; // 3
	std::string c_trans_prot_select = "FEA0";	  // 4
	//// Text
	std::string c_set_auto_scroll_on = "FE51";			  // 11
	std::string c_set_auto_scroll_off = "FE52";			  // 12
	std::string c_clear_screen = "FE58";				  // 13
	std::string c_change_startup_screen = "FE40";		  // 14
	std::string c_set_auto_line_wrap_on = "FE43";		  // 15
	std::string c_set_auto_line_wrap_off = "FE44";		  // 16
	std::string c_set_cursor_position = "FE47";			  // 17
	std::string c_set_cursor_top_left = "FE48";			  // 18
	std::string c_set_cursor_back_left_one = "FE4C";	  // 19
	std::string c_set_cursor_forward_right_one = "FE4D";  // 20
	std::string c_set_underline_cursor_on = "FE4A";		  // 21
	std::string c_set_underline_cursor_off = "FE4B";	  // 22
	std::string c_set_blinking_block_cursor_on = "FE53";  // 23
	std::string c_set_blinking_block_cursor_off = "FE54"; // 24
	//// Special Characters
	std::string c_create_custom_character = "FE4E";		   // 31
	std::string c_save_custom_character = "FEC1";		   // 32
	std::string c_load_custom_characters = "FEC0";		   // 33
	std::string c_save_startup_scrn_custom_chars = "FEC2"; // 34
	std::string c_init_medium_numbers = "FE6D";			   // 35
	std::string c_place_medium_numbers = "FE6F";		   // 36
	std::string c_init_large_numbers = "FE6E";			   // 37
	std::string c_place_large_number = "FE23";			   // 38
	std::string c_init_horiz_bar = "FE68";				   // 39
	std::string c_place_horiz_bar_graph = "FE7C";		   // 40
	std::string c_init_narrow_vert_bar = "FE73";		   // 41
	std::string c_init_wide_vert_bar = "FE76";			   // 42
	std::string c_place_vert_bar_graph = "FE3D";		   // 43
	//// General Purpose Output
	std::string c_gpo_off = "FE56";				  // 51
	std::string c_gpo_on = "FE57";				  // 52
	std::string c_set_startup_gpo_state = "FEC3"; // 53
	//// Dallas One-Wire
	std::string c_search_one_wire = "FEC802"; // 61
	std::string c_one_wire_trans = "FEC801";  // 62
	//// Keypad
	std::string c_auto_transmit_key_presses_on = "FE41";  // 71
	std::string c_auto_transmit_key_presses_off = "FE4F"; // 72
	std::string c_poll_key_press = "FE26";				  // 73
	std::string c_clear_key_buffer = "FE45";			  // 74
	std::string c_set_debounce_time = "FE55";			  // 75
	std::string c_set_auto_repeat_mode_on = "FE7E";		  // 76
	std::string c_set_auto_repeat_mode_off = "FE60";	  // 77
	std::string c_assign_keypad_codes = "FED5";			  // 78
	std::string c_set_typematic_delay = "FE9F";			  // 79
	std::string c_set_typematic_interval = "FE9E";		  // 80
	//// Display Functions
	std::string c_display_backlight_on = "FE42";	// 91
	std::string c_display_backlight_off = "FE46";	// 92
	std::string c_set_brightness = "FE99";			// 93
	std::string c_set_and_save_brightness = "FE98"; // 94
	std::string c_set_contrast = "FE50";			// 95
	std::string c_set_and_save_contrast = "FE91";	// 96
	//// Data Security
	std::string c_set_remember = "FE93";			   // 101
	std::string c_set_data_lock = "FECAF5A0";		   // 102
	std::string c_set_and_save_data_lock = "FECBF5A0"; // 103
	//// Miscellaneous
	std::string c_write_customer_data = "FE34"; // 111
	std::string c_read_customer_data = "FE35";	// 112
	std::string c_read_version_number = "FE36"; // 113
	std::string c_read_module_type = "FE37";	// 114

	/// control characters in ASCII hex
	std::string cc_bck = "08"; // backspace
	std::string cc_nl = "0A";  // new line (line feed)
	std::string cc_np = "0C";  // new page (form feed)
	std::string cc_cr = "0D";  // carriage return (enter key)
};

#endif // __MO_LVK204_25_HPP
