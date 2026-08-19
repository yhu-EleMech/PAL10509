/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef EPORT_EDGE_HPP
#define EPORT_EDGE_HPP

#include <boost/crc.hpp>	 // for boost::crc_basic, boost::crc_optimal
#include <boost/cstdint.hpp> // for boost::uintXX_t
#include <boost/thread/mutex.hpp>
#include <boost/atomic.hpp>

#include <string>
#include <vector>
#include <locale>
#include <iomanip>
#include <bitset>
#include <sstream>
#include <array>
#include "serial_comm.hpp"

#include <cmath>
#include <cstring>
#include <hidapi/hidapi.h>
#include <iostream>
#include <unistd.h>
#include <chrono>
#include <thread>




class eport_edge 
{
public:
	// Functions
	eport_edge(std::string device_name, unsigned int baud_rate, char delimiter, int conn_lost_timeout, bool testing, bool debug); // class constructor
	~eport_edge();																												  // class destructor
   
    void printLog(std::string recordName, const unsigned char *data_out, bool displayHexValue) ;
	
	// Read
	void check_status(void);
     
	// Write
	void write_basic_command(int command);
	void pre_authorize_amount(int pre_auth_amount, hid_device *handle);	
	void check_authorize_status(hid_device * handle);
    void read_result(hid_device * handle);
	void send_transaction_result(int line_items, int item_quantity, int item_price, int item_id, std::string item_description); // 22
	void display_message(bool msg_origin_payload, bool beep_sound, std::string msg_line_1, std::string msg_line_2);				// 26
    
	// Other
	std::string string_to_hex(std::string str);
	std::string int_to_hex_str(int val);
	std::string hex_str_to_binary(std::string hex_str);
	std::string hex_str_to_ascii_str(std::string hex_str);
    int write_message(std::string message, hid_device *handle); 
	int read_status_message(hid_device *handle);
	int read_approved_message(hid_device *handle);
	
	int CalcCRC(std::string message, unsigned int len); 
	std::string prepareMessage(std::string amount); 
   
	
	// Variables
	boost::atomic<bool> conn_lost{false};
	std::string cc_last_4;
	int transaction_id = 0;

	// ePort statuses

	/// regular statuses
	boost::atomic<bool> s_ePort_initializing{false};
	boost::atomic<bool> s_ePort_ok{false};
	boost::atomic<bool> s_ePort_disabled{false};
	boost::atomic<bool> s_ePort_end_button_pressed{false}; // complete button pressed

	/// pre-auth statuses
	boost::atomic<bool> s_ePort_expecting_swipe{false};
	boost::atomic<bool> s_ePort_authorizing{false};
	boost::atomic<bool> s_ePort_auth_ok{false};
	boost::atomic<bool> s_ePort_auth_decl{false};
	boost::atomic<bool> s_ePort_session_to{false};

	/// post-auth statuses
	boost::atomic<bool> s_ePort_expecting_transaction_result{false};
	boost::atomic<bool> s_ePort_trans_id{false};

	/// other statuses
	boost::atomic<bool> s_ePort_busy{false};
	boost::atomic<bool> s_ePort_invalid_cmd{false};
	boost::atomic<bool> s_ePort_file_available{false};
	boost::atomic<bool> s_ePort_expecting_record_for_upload{false};
	boost::atomic<bool> s_ePort_cancel_file_transfer{false};
	boost::atomic<bool> s_ePort_signal_quality{false};
	boost::atomic<bool> s_ePort_time_and_date{false};
	boost::atomic<bool> s_ePort_config{false};
	boost::atomic<bool> s_ePort_fail_network{false};
	boost::atomic<bool> s_ePort_fail_modem{false};
	boost::atomic<bool> s_ePort_fail_server{false};

	enum eport_command
	{
		C_STATUS = 1,
		C_REBOOT = 2,
		C_RESET = 3,
		C_PROCESS_UPDATE = 4,
		C_ENABLE = 5,
		C_DISABLE = 6,
		C_ACQUIRE_SIGNAL_QUALITY = 9,
		C_ACQUIRE_TIME_AND_DATE = 10,
		C_EVENT_LOG = 11,
		C_ACQUIRE_ePORT_CONFIG_DATA = 12,
		C_ACQUIRE_TRANSACTION_ID = 13,
		C_CONFIG = 20,
		C_AUTH_REQ = 21,
		C_TRANSACTION_RESULT = 22,
		C_CASH_REPORT = 23,
		C_FILE_READY_FOR_UPLOAD = 24,
		C_FILE_RECORD = 25,
		C_DISP_MESSAGE = 26
	};

private:
	boost::mutex mutex;
	boost::thread check_status_thread;
	bool debug;
	char delimiter;
	int conn_lost_timeout;

	// ePort statuses in hex
	std::string s_ok = "30";							// 0
	std::string s_busy = "31";							// 1
	std::string s_auth_ok = "32";						// 2
	std::string s_auth_decl = "33";						// 3
	std::string s_session_to = "34";					// 4
	std::string s_initializing = "35";					// 5
	std::string s_disabled = "36";						// 6
	std::string s_expecting_swipe = "37";				// 7
	std::string s_authorizing = "38";					// 8
	std::string s_expecting_trans_result = "39";		// 9
	std::string s_invalid_cmd = "3130";					// 10
	std::string s_expecting_record_for_upload = "3132"; // 12
	std::string s_cancel_file_transfer = "3133";		// 13
	std::string s_signal_quality = "3134";				// 14
	std::string s_time_and_date = "3135";				// 15
	std::string s_eport_config = "3136";				// 16
	std::string s_trans_id = "3137";					// 17
	std::string s_end_button_pressed = "3138";			// 18
	std::string s_fail_network = "3330";				// 30
	std::string s_fail_modem = "3331";					// 31
	std::string s_fail_server = "3332";					// 32
	std::string s_fail_time_request = "3333";			// 33

	// ePort commands in hex
	std::string c_status = "31";					  // 1
	std::string c_reboot = "32";					  // 2
	std::string c_reset = "33";						  // 3
	std::string c_process_update = "34";			  // 4
	std::string c_enable = "35";					  // 5
	std::string c_disable = "36";					  // 6
	std::string c_acquire_signal_quality = "39";	  // 9
	std::string c_acquire_time_and_date = "3130";	  // 10
	std::string c_event_log = "3131";				  // 11
	std::string c_acquire_eport_config_data = "3132"; // 12
	std::string c_acquire_transaction_id = "3133";	  // 13
	std::string c_config = "3200";					  // 20
	std::string c_auth_req = "3231";				  // 21
	std::string c_transaction_result = "3232";		  // 22
	std::string c_cash_report = "3233";				  // 23
	std::string c_file_ready_for_upload = "3234";	  // 24
	std::string c_file_record = "3235";				  // 25
	std::string c_disp_message = "3236";			  // 26

	// control characters in hex
	std::string cc_ack = "06"; // acknowledge
	std::string cc_cr = "0D";  // carriage return (enter key)
	std::string cc_nak = "15"; // negative acknowledge
	std::string cc_gs = "1D";  // group separator
	std::string cc_rs = "1E";  // record reparator
};

#endif // EPORT_EDGE_HPP
