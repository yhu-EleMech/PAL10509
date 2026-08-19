/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef TG2460_HPP
#define TG2460_HPP

// general
#include <string>
#include <vector>
#include <sstream>
#include <linux/usbdevice_fs.h>
#include <fcntl.h>

// boost
#include <boost/thread/mutex.hpp>
#include <boost/asio.hpp>
#include <boost/system/error_code.hpp>
#include <boost/system/system_error.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/algorithm/string.hpp>
#include <boost/lockfree/spsc_queue.hpp>

#include "logging.hpp" // Boost logging

#define MAX_RESPONSE_SIZE_PRINTER 2024 // 2k

// comment out for eBoxes
#define WEBSOCKET_USED

#ifdef WEBSOCKET_USED
#include "web_socket.hpp"
#endif

class tg2460
{
public:
	typedef struct Printer_Status
	{
		// paper
		bool paper_not_present = false;
		bool paper_low = false;
		// user
		bool printing_head_up_error = false;
		bool cover_open = false;
		// recoverable errors
		bool head_temp_error = false;
		bool RS232_com_error = false;
		bool power_supply_voltage_error = false;
		bool not_ack_command_error = false;
		bool paper_jam = false;
		// unrecoverable errors
		bool autocutter_error = false;
		bool autocutter_cover_open = false;
		bool RAM_error = false;
		bool EEPROM_error = false;
	} printer_status;

	// Functions
	tg2460(std::string device_vid, std::string device_pid, bool testing, bool debug, bool adv_debug);
	~tg2460();
	void access_number_receipt_print(std::vector<std::vector<std::string>> receipt_data);
	void truck_receipt_print(std::vector<std::vector<std::string>> receipt_data);
#ifdef WEBSOCKET_USED
	void print_order_receipt(bool fill_station, bool dump_station, bool scale_used, std::string volume_type_full, web_socket::Order_receipt data, std::string product_type_descr, std::string alarm_descr);
#endif
	void print_test_receipt(std::vector<std::string> receipt_data, int station_ID);
	void get_status(void);
	printer_status parse_status(std::string hex_string);
	void reset_usb(void);
	void reset_usb_device(void);
	// Read
	void async_read_some_stream();
	void async_read_until_stream();

	// variables
	boost::atomic<bool> callback_error{false};
	boost::lockfree::spsc_queue<std::string, boost::lockfree::capacity<1024>> stream_read_data_queue; // single producer, single consumer queue

private:
	// functions
	void write_text(std::string text);
	void feed_paper(int num_lines);
	void select_justification(int just_type);
	void select_print_mode(int print_mode);
	void simple_command(std::string command);
	void write_horiz_divider(void);
	void set_italic_mode(int status);
	void set_num_horiz_tabs(int num_horiz_tabs);
	// callbacks
	void data_received_some_stream(const boost::system::error_code &error, size_t bytes_transferred);
	void data_received_delimiter(const boost::system::error_code &error, size_t bytes_transferred);
	/// utility
	void write_data(std::string data);
	std::string get_dev_name(void);
	std::string string_to_hex(std::string str);
	std::string int_to_hex_str(int val);
	std::string hex_str_to_binary(std::string hex_str);
	std::string hex_str_to_binary_str(std::string hex_str);
	std::string hex_str_to_ascii_str(std::string hex_str);
	std::string date_time(void);
	std::string str_money(std::string str);
	std::string get_error_descr(unsigned long dwResult);

	// Variables
	int fd; // file descriptor
	char delimiter;
	boost::mutex mutex;
	boost::asio::io_service io_service;
	boost::shared_ptr<boost::asio::io_service::work> work;
	boost::thread io_service_thread;
	std::string device_vid, device_pid;
	bool debug, adv_debug, testing;
	boost::shared_ptr<boost::asio::posix::stream_descriptor> str_desc;
	boost::asio::streambuf response_data;
	boost::system::error_code error;
	char read_buffer[MAX_RESPONSE_SIZE_PRINTER];

	/// commands
	/* #region */
	//// commands for barcode printing
	std::string c_print_two_dimensional_barcode = "1D286B";
	std::string c_specify_encoding_scheme_of_qrcode_barcode = "1D286B";										   // Fn 165
	std::string c_specify_qrcode_barcode_version = "1D286B";												   // Fn 166
	std::string c_specify_dot_size_of_the_module_of_the_qrcode_barcode = "1D286B";							   // Fn 167
	std::string c_specify_the_error_correction_level_of_the_qrcode_barcode = "1D286B";						   // Fn 169
	std::string c_store_the_data_in_the_barcode_save_area_for_printing_in_qrcode_format = "1D286B";			   // Fn 180
	std::string c_prints_the_data_stored_in_the_barcode_save_area_in_qrcode_format = "1D286B";				   // Fn 181
	std::string c_transmit_the_qrcode_barcode_size_in_the_barcode_save_area = "1D286B";						   // Fn 182
	std::string c_specify_the_encoding_scheme_of_datamatrix_barcode = "1D286B";								   // Fn Q65
	std::string c_set_rotation_of_datamatrix_barcode = "1D286B";											   // Fn Q66
	std::string c_set_dot_size_of_the_module_of_datamatrix_barcode = "1D286B";								   // Fn Q67
	std::string c_set_size_of_datamatrix_barcode = "1D286B";												   // Fn Q68
	std::string c_store_the_datamatrix_barcode_data_in_the_barcode_save_area = "1D286B";					   // Fn Q80
	std::string c_encodes_and_prints_the_data_stored_in_the_barcode_save_area_in_datamatrix_format = "1D286B"; // Fn Q81
	std::string c_select_printing_position_of_hri_characters_in_1d_barcodes = "1D48";
	std::string c_set_1d_barcode_height = "1D68";
	std::string c_print_1d_barcode = "1D6B";
	std::string c_set_1d_barcode_width = "1D77";
	//// character commands
	std::string c_cancel_current_line_transmitted = "18";
	std::string c_set_right_side_character_spacing = "1B20";
	std::string c_select_print_modes = "1B21";
	std::string c_deines_user_deined_characters = "1B26";
	std::string c_turn_underline_mode_on_or_off = "1B2D";
	std::string c_turn_italic_mode_on_or_off = "1B34";
	std::string c_turn_bold_mode_on_or_off = "1B45";
	std::string c_turn_double_strike_mode_on_or_off = "1B47";
	std::string c_select_character_font = "1B4D";
	std::string c_select_an_international_character_set = "1B52";
	std::string c_set_90_degr_rotated_print_mode = "1B56";
	std::string c_select_character_code_table = "1B74";
	std::string c_turn_upside_down_printing_mode_on_or_off = "1B7B";
	std::string c_select_character_pitch = "1BC1";
	std::string c_select_the_font_type = "1C25";
	std::string c_select_character_size = "1D21";
	std::string c_turn_black_and_white_reverse_printing_mode_on_or_off = "1D42";
	//// line spacing commands
	std::string c_select_1_8_inch_line_spacing = "1B30";
	std::string c_select_1_6_inch_line_spacing = "1B32";
	std::string c_set_line_spacing = "1B33";
	//// print commands
	std::string c_print_and_line_feed = "0A";
	std::string c_print_and_carriage_return = "0D";
	std::string c_print_and_paper_feed = "1B4A";
	std::string c_print_and_feed_paper_n_lines = "1B64";
	std::string c_print_date = "1C82";
	std::string c_print_time = "1C83";
	std::string c_set_printing_density = "1D7C";
	//// status commands
	std::string c_real_time_status_transmission = "1004";
	std::string c_real_time_status_transmission_full = "100414";
	std::string c_transmit_the_device_serial_number = "1CEA";
	std::string c_transmit_status = "1D72";
	std::string c_enable_or_disable_automatic_full_status_back = "1DE0";
	std::string c_reading_of_length_paper_available_before_virtual_paper_end = "1DE1";
	std::string c_reading_number_of_cuts_performed_by_the_autocutter = "1DE2";
	std::string c_reading_of_length_of_printed_paper = "1DE3";
	std::string c_reading_number_of_power_up = "1DE5";
	//// bit-image commands
	std::string c_select_bit_image_mode = "1B2A";
	std::string c_print_nv_bit_image = "1C70";
	std::string c_deine_nv_bit_image = "1C71";
	std::string c_logo_storage = "1D2A";
	std::string c_print_logo = "1D70";
	//// print position commands
	std::string c_back_space = "08";
	std::string c_horizontal_tab = "09";
	std::string c_set_absolute_print_position = "1B24";
	std::string c_set_relative_vertical_print_position = "1B2876";
	std::string c_set_horizontal_tab_positions = "1B44";
	std::string c_set_relative_print_position = "1B5C";
	std::string c_select_justiication = "1B61";
	std::string c_set_left_margin = "1D4C";
	std::string c_set_printing_area_width = "1D57";
	//// commands for mechanism control
	std::string c_total_cut = "1B69";
	std::string c_partial_cut = "1B6D";
	std::string c_total_cut_and_automatic_paper_moving_back = "1CC034";
	//// alignment commands
	std::string c_set_black_mark_distance = "1DE7";
	std::string c_align_the_ticket_with_the_printhead = "1DF6";
	std::string c_align_the_ticket_with_the_autocutter = "1DF8";
	//// ejector commands
	std::string c_ejector_management = "1C50";
	//// anti-jamming commands
	std::string c_enable_or_disable_automatic_anti_jamming_movement = "1CC1";
	std::string c_perform_the_anti_jamming_movement = "1DDC";
	//// miscellaneous commands
	std::string c_select_peripheral_device = "1B3D";
	std::string c_initialize_device = "1B40";
	std::string c_power_on_or_off_led_bar = "1B4B";
	std::string c_enable_or_disable_keys_panel = "1B6335";
	std::string c_select_print_mode = "1B78";
	std::string c_change_emulation = "1C3C";
	std::string c_read_date_time_of_the_real_time_clock = "1C80";
	std::string c_set_date_time_of_the_real_time_clock = "1C81";
	std::string c_set_user_defined_date_time_formats = "1C84";
	std::string c_minimum_ticket_length_reading = "1CB0";
	std::string c_set_device_in_low_power_mode = "1CEF";
	std::string c_transmit_device_id = "1D49";
	std::string c_set_horizontal_and_vertical_motion_units = "1D50";
	std::string c_set_minimum_ticket_length = "1DE8";
	std::string c_set_print_mode = "1DF0";
	/* #endregion */

	/// enumurators
	enum justification_type
	{
		C_LEFT = 0,
		C_CENTER = 1,
		C_RIGHT = 2,
	};

	enum print_modes
	{
		C_NORMAL = 0,
		C_SMALL_FONT = 1,
		C_BOLD = 2,
		C_DOUBLE_HEIGHT = 3,
		C_DOUBLE_WIDTH = 4,
		C_ITALIC = 5,
		C_UNDERLINED = 6,
	};

	enum status
	{
		C_OFF = 0,
		C_ON = 1,
	};
};

#endif
