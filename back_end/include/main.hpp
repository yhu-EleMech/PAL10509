/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef MAIN_HPP
#define MAIN_HPP

// boost
#include <boost/lockfree/queue.hpp>
#include <boost/thread.hpp>
#include <boost/bind.hpp>
#include <boost/atomic.hpp>
#include <boost/tokenizer.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <boost/timer/timer.hpp>

// standard
// C++
#include <memory>
#include <vector>
#include <string>
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <random>
#include <bitset>

// C
#include <stdlib.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <cmath>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <linux/watchdog.h>

// header files (ORDER MATTERS)
/* #region */

#include "logging.hpp"
#include "mysql_db.hpp"
#include "ping.hpp"
#include "yaml.hpp"
#ifdef EPORT_USED
#include "eport_edge.hpp"
#endif
#ifdef MATRIX_DISPLAY_USED
#include "mo_lvk204-25.hpp"
#endif
#ifdef PRINTER_USED
#include "tg2460.hpp"
#endif
#ifdef MODBUS_USED
#include "libmodbus.hpp"
#endif
#ifdef RESTCLIENT_USED
#include "restclient.hpp"
#endif
#ifdef SAMPLER_USED
#include "sampler.hpp"
#endif
#ifdef STREAM_EVENTS_USED
#include "stream_events.hpp"
#endif
#ifdef PLCTAG_USED
#include "plctag.hpp"
#endif
#ifdef ETH_SOCKET_USED
#include "eth_socket.hpp"
#endif
#ifdef WEB_SOCKET_USED
#include "web_socket.hpp"
#endif

/* #endregion */

class portalogic : public ping
{
public:
	/* Configuration */
	/* #region */

	std::string internal_version = "10.4.2";

	// yaml
	struct Yaml_config
	{
		bool debug = false;
		std::string config_file = "/home/elemech/Documents/pal/config.yaml";
		std::string netplan_file = "/etc/netplan/01-network-manager-all.yaml";
	} yaml_config;

	yaml::General_config general_config;
	yaml::Screen_config screen_config;
	yaml::Dispensing_config dispensing_config;
	yaml::Printer_config printer_config;
	yaml::Webrelay_config webrelay_config;
	yaml::Plc_config plc_config;
	yaml::Modbus_plc_config modbus_plc_config;
	yaml::Keypad_config keypad_config;
	yaml::Prox_card_config prox_card_config;
	yaml::Barcode_reader_config barcode_reader_config;
	yaml::Eport_config eport_config;
	yaml::Mo_lvk204_25_config mo_lvk204_25_config;
	yaml::Sampler_config sampler_config;
	yaml::Eth_socket_config eth_socket_config;
	yaml::Mysql_config mysql_config;
	yaml::Websocket_config websocket_config;
	yaml::Restclient_config restclient_config;

	yaml::Netplan_info netplan_info;

	/* #endregion */
	/***************************************** Variables ****************************************/
	/* #region */

	/// Statuses
	// General
	boost::atomic<bool> station_ok{true};

	// MySQL
	boost::atomic<bool> s_mysql_error{false};

	// PLC
	boost::atomic<bool> s_plc_error{false};

	// Webrelay
	boost::atomic<bool> s_webrelay_modbus_error{false};

	// Printer
	boost::atomic<bool> s_printer_error{false};
	boost::atomic<bool> s_rec_printer_error{false};

	// Serial Port
	boost::atomic<bool> s_eport_error{false};
	boost::atomic<bool> s_mo_lvk204_25_error{false};
	boost::atomic<bool> s_sampler_error{false};

	// Stream Port
	boost::atomic<bool> s_keypad_error{false};
	boost::atomic<bool> s_prox_card_error{false};
	boost::atomic<bool> s_barcode_reader_error{false};

	// Ethernet Socket
	boost::atomic<bool> s_eth_socket_error{false};

	// Restclient
	boost::atomic<bool> s_restclient_error{false};

	// Websocket
	boost::atomic<bool> s_websocket_error{false};

	/// Variables
	boost::lockfree::queue<int> events{1000}, seq_events{1000}; // fills with events as they happen

	struct User
	{
		std::string access_number = "";
		int account_status = 0;
		bool account_debit = false;
		int account_type = 0;
		int account_balance = 0;
		int account_number = 0;
		int access_pin = 0;
		int truck_capacity = 0;
		int truck_capacity_balance = 0;
		int truck_number = 0;
		int truck_tare_weight = 0;
		int default_product_type = 0;
		int access_code_id = 0;
		int sample_volume_level = 0;
		bool sample_next_load = false;
		bool station_vol_limit_enabled = false;
		int station_vol_limit = 0;
		bool customer_vol_limit_enabled = false;
		int customer_vol_limit = 0;
		bool bill_per_1000 = false;
		bool bill_per_100 = false;
	};
	User user1;
	User user2;

	struct Transaction
	{
		int access_code_id = 0;
		std::string access_number = "";
		int product_type = 0;
		int product_type_sub_type = 0;
		int time = 0; // minutes
		int requested_volume = 0;
		int alarm = 0;
		int accumulation = 0;
		float flow_rate = 0;
		float ph = 0;
		bool high_level = false;
		bool sample_in_progress = false;
		bool power_loss_saved = false;
		bool cash_payment = false;
		bool credit_card_payment = false;
		std::string manifest_number = "";
		float purchase_rate = 0;
		float purchase_amount = 0;
		float cash_balance = 0;
		float spare1 = 0; // average conductivity
		float spare2 = 0; // average acoustic
		float spare3 = 0;
		float spare4 = 0; // sample bottle
		float spare5 = 0; // fill stations: nozzle type (1 = top; 2 = bottom)
		float spare9 = 0; // Example: 1 = "Class 3 - Gravity"; 2 = "Class 4 - Pump";
		std::string spare12 = "";
		std::string spare13 = "";
		std::string spare14 = "";
		bool complete = false;
		bool in_progress = false;
		bool closing = false;
		bool being_closed = false;
		long eport_trans_num = 0;
		std::string cc_last_4 = "";
	};
	Transaction trans1;
	Transaction trans2;

	enum StationTypes
	{
		DUMP = 1,
		WATER = 2,
		GATE = 3,
		SCALE = 4,
		SCALE_DUMP = 5,
	};

	boost::atomic<int> screen, report_type, eport_item_price;
	boost::atomic<int> access_pin_entered, no_flow_time_limit, trans_time_limit, restricted_sub_type;
	boost::atomic<int> display_keypad_entry_line, inactivity_logoff_timer;
	boost::atomic<int> account_balance, new_account_balance, high_level, payment_type_num, fill_mode_num;
	boost::atomic<int> start_command, pause_stop_command, trans_start_cancel_command, truck_pin;
	boost::atomic<int> volume_type_full_num, volume_type_full_trans_num;
	boost::atomic<int> alarm_code, alarm_code_cleared, sampler_alarm_code, truck_fill_time, fill_area, app_waste_type;
	boost::atomic<int> admin_code, mo_lvk204_25_brightness, mo_lvk204_25_contrast;
	boost::atomic<int> customer_id_pump1, customer_id_pump2, product_type_pump1, product_type_pump2, requested_volume_pump1, requested_volume_pump2;
	boost::atomic<int> sampler_fault_code, cash_pulses, coin_pulses, block_acct_login;
	boost::atomic<float> flow_acc, volume_pulse, drain_valve_open_delay, valve_close_vol_lost, flush_run_time;
	boost::atomic<float> sampler_ph, flow_rate, flow_ph, flow_conductivity;
	boost::atomic<float> purchase_amount_ePort;
	boost::atomic<size_t> max_keypad_entry_size;
	boost::atomic<unsigned char> display_char_pos;

	boost::atomic<bool> pump_state{false}, station_closed{false}, controller_ok{true}, ups_ac_ok{true};
	boost::atomic<bool> transaction_id_acquired{false}, webrelay_input_1_stop_button{false}, first_boot{false};
	boost::atomic<bool> new_keypad_character{false}, contr_order_saved{false}, keypad_enter_pressed{false}, keypad_clear_pressed{false};
	boost::atomic<bool> drain_valve_state{false}, account_reloaded{false}, enable_no_flow_time_limit{false};
	boost::atomic<bool> enable_drain_valve{false}, station_in_use{false}, enable_submit_button{false};
	boost::atomic<bool> area_1_in_use{false}, area_2_in_use{false}, area_1_receipt{false}, area_2_receipt{false};
	boost::atomic<bool> reset_areas{false}, cursor_moved{false};
	boost::atomic<bool> sample_reset{false}, sampler_initialized{false}, eport_waiting_for_card_swipe{false};
	boost::atomic<bool> vehicle_present{false}, relay_4_state{false};
	boost::atomic<bool> sample_in_progress{false}, user_activity{false};
	boost::atomic<bool> sampler_connected{false}, scale_in_use{false};
	boost::atomic<bool> flow_restarted{false}, manual_stop_used{false};
	boost::atomic<bool> update_from_app_on_hold{false}, station_closed_on_hold{false};

	boost::timer::cpu_timer sim_flow_timer;

	std::vector<bool> fill_area_ready;
	std::vector<float> printer_status_id;
	std::vector<std::string> station_errors, station_errors_abbrv, station_error_solutions, scanned_barcodes;

	std::string volume_type, volume_type_full, volume_type_per_min, date_range, eport_item_descr;
	std::string current_volume_str, purchase_amount_str, contr_ip_addr, reader_ip_addr;
	std::string keypad_entry, keypad_number, final_amount_dispensed, prox_card_data;
	std::string restclient_base_url, restclient_url;
	std::string stream_event_read_data, stream_event_port_2_read_data;
	std::string customer_name, screen_message, screen_status, payment_type_string, fill_mode_string, nozzle_type_string;
	boost::atomic<char> keypad_entry_char;
	int eport_item_qty = 1, station_ID, station_type, site_ID, account_balance_before_reload, account_balance_before_trans;
	int truck_number_area_1 = 0, truck_number_area_2 = 0, flow_acc_area_1 = 0, flow_acc_area_2 = 0, desired_volume_area_1 = 0, desired_volume_area_2 = 0;
	int mo_cursor_x = 0, mo_cursor_y = 1, login_retries = 0;
	boost::property_tree::ptree websocket_data;

	enum controller_commands
	{
		CONTR_START_TRANS_1 = 1,
		CONTR_PAUSE_FLOW = 2,
		CONTR_STOP_FLOW = 3,
		CONTR_UPDATE_STATION_STATUS = 4,
		CONTR_PULSE_OUTPUT_1 = 5,
		CONTR_WRITE_DB_PARAMS = 6,
		CONTR_RESTART_FLOW = 7,
		CONTR_START_TRANS_2 = 8,
		CONTR_READ_STATUS = 9,
		CONTR_DRAIN_VALVE = 11,
		CONTR_WRITE_HEART_BEAT = 12,
		CONTR_CLOSE_TRANS_1 = 16,
		CONTR_SAMPLER_FULL = 17,
		CONTR_SAMPLER_FAULT = 18,
		CONTR_SAMPLER_FAULT_RESET = 19,
		CONTR_CLOSE_TRANS_2 = 20,
		CONTR_READ_ORDER_SAVED = 22,
		CONTR_ENABLE_BYPASS_MODE = 23,
		CONTR_DISABLE_BYPASS_MODE = 24,
	};

	// class objects

	boost::movelib::unique_ptr<mysql_db> _mysql_db;
	boost::movelib::unique_ptr<yaml> _yaml;
#ifdef MATRIX_DISPLAY_USED
	boost::movelib::unique_ptr<mo_lvk204_25> _mo_lvk204_25;
#endif
#ifdef PRINTER_USED
	boost::movelib::unique_ptr<tg2460> _tg2460;
#endif
#ifdef MODBUS_USED
	boost::movelib::unique_ptr<libmodbus> _libmodbus;
#endif
#ifdef RESTCLIENT_USED
	boost::movelib::unique_ptr<restclient> _restclient;
#endif
#ifdef SAMPLER_USED
	boost::movelib::unique_ptr<sampler> _sampler;
#endif
#ifdef EPORT_USED
	boost::movelib::unique_ptr<eport_edge> _eport_edge;
#endif
#ifdef STREAM_EVENTS_USED
	std::vector<boost::movelib::unique_ptr<stream_events>> _stream_events_vect;
#endif
#ifdef PLCTAG_USED
	boost::movelib::unique_ptr<plctag> _plctag;
#endif
#ifdef ETH_SOCKET_USED
	boost::movelib::unique_ptr<eth_socket> _eth_socket;
#endif
#ifdef WEB_SOCKET_USED
	boost::movelib::unique_ptr<web_socket> _web_socket;
#endif

#ifdef _USED
#endif

	/* #endregion */
	/***************************************** Functions ****************************************/
	/* #region */

	/// main.cpp

	portalogic(void);  // class constructor
	~portalogic(void); // class destructor
	void user_logged_in(std::string access_number, int user_num);
	void check_user_screen(bool should_be_logged_in);
	void reset_user(int user_num);
	void reset_trans(int trans_num);
	void calculate_purchase_amount(int user_num, float target_volume);
	std::string money_format(float val);
	std::string mask_acc_number(std::string str);
	std::vector<std::string> delimiter_str_to_svec(std::string csv_str, std::string delimiter);
	void insert_alarm_history(int level, std::string description, std::string solution);
	std::string get_screen_descr(int screen);
	void update_system_status(void);
	void exe_controller_command(int command);
	void event_dispatcher(void);

	/// events.cpp

	// Database
	void check_station_status(void); // 22
	void update_from_app(void);		 // 27
	// Printer
	void print_order_receipt(void);		 // 41
	void print_last_truck_receipt(void); // 42
	void get_printer_status(void);		 // 46
	void print_receipt_trans1(void);	 // 47
	void print_receipt_trans2(void);	 // 48
	// ePort
	void eport_wait_for_card_swipe(void); // 51
	void eport_process_transaction(void); // 52
	void get_eport_status(void);		  // 53
	// WebRelay
	void webrelay_station_in_use(void);	 // 66
	void webrelay_control_pump(void);	 // 67
	void webrelay_reset_flow_acc(void);	 // 68
	void webrelay_read_flow_acc(void);	 // 69
	void webrelay_read_status(void);	 // 70
	void webrelay_close_trans(void);	 // 71
	void webrelay_read_input_1(void);	 // 72
	void webrelay_read_input_4(void);	 // 73
	void webrelay_control_relay_4(void); // 74
	void webrelay_read_input_5(void);	 // 75
	// Allen-Bradley PLC
	void ab_plc_start_trans1(void);			 // 91
	void ab_plc_pause_flow(void);			 // 92
	void ab_plc_stop_flow(void);			 // 93
	void ab_plc_update_station_status(void); // 94
	void ab_plc_reset_sampler(void);		 // 95
	void ab_plc_write_db_params(void);		 // 96
	void ab_plc_read_flow_acc(void);		 // 97
	void ab_plc_start_trans2(void);			 // 98
	void ab_plc_read_controller_ok(void);	 // 99
	void ab_plc_write_heart_beat(void);		 // 100
	void ab_plc_read_order_saved(void);		 // 101
	void ab_plc_close_trans1(void);			 // 102
	void ab_plc_output_1(void);				 // 103
	void ab_plc_close_trans2(void);			 // 104
	// Sampler
	void initialize_sampler(void); // 106
	void take_sample(void);		   // 107
	void get_sampler_status(void); // 108
	// Modbus PLC
	void modbus_plc_start_flow(void);				   // 111
	void modbus_plc_write_db_params(void);			   // 112
	void modbus_plc_read_flow_acc(void);			   // 113
	void modbus_plc_stop_flow(void);				   // 114
	void modbus_plc_read_controller_ok(void);		   // 115
	void modbus_plc_write_heart_beat(void);			   // 116
	void modbus_plc_close_trans(void);				   // 117
	void modbus_plc_read_order_saved(void);			   // 118
	void modbus_plc_get_scada_dispensing_status(void); // 119
	void modbus_plc_sampler_full(void);				   // 120
	void modbus_plc_sampler_fault(void);			   // 121
	void modbus_plc_reset_sampler(void);			   // 122
	void modbus_plc_enable_bypass_mode(void);		   // 123
	void modbus_plc_disable_bypass_mode(void);		   // 124
	void modbus_plc_update_station_status(void);	   // 125
	// Restclient
	void restclient_get_data(void);	   // 136
	void pulse_webrelay_relay_1(void); // 137
	void pulse_webrelay_relay_2(void); // 138
	// Stream Device
	void stream_event_get_prox_card_data(void); // 146
	void stream_event_get_keypad_data(void);	// 148
	void stream_event_get_barcode_data(void);	// 149
	// Matrix Display
	void matrix_display_change_screens(void);			 // 156
	void matrix_display_update_flow(void);				 // 157
	void matrix_display_change_screen_after_delay(void); // 158
	// Ethernet Socket
	void check_eth_socket_events(void);		// 161
	void check_eth_socket_keep_alive(void); // 162
	// Websocket
	void check_websocket_events(void); // 166

	/// events_error.cpp

	// MySQL
	void mysql_error(void); // 502
	// Modbus PLC
	void modbus_plc_error(void); // 507
	// Allen-Bradley PLC
	void ab_plc_error(void); // 518
	// Serial Port
	void eport_error(void);		// 521
	void mo_lvk204_error(void); // 522
	void sampler_error(void);	// 523
	// TG2460 printer
	void tg2460_print_error(void); // 531
	// WebRelay Modbus
	void webrelay_modbus_error(void); // 542
	// Stream Events
	void keypad_error(void);		 // 551
	void prox_card_error(void);		 // 552
	void barcode_reader_error(void); // 553
	// Ethernet Socket
	void eth_socket_error(void); // 556
	// Restclient
	void restclient_error(void); // 561
	// Websocket
	void websocket_error(void); // 566

	/// events_other.cpp

	void handle_screen_number(void);  // 904
	void update_station_in_use(void); // 909
	void check_no_flow_logoff(void);  // 910
	void inactivity_logoff(void);	  // 911
	void update_app_flow(void);		  // 913
	void shutdown_station(void);	  // 914

	/// events_sequence.cpp

	void sequence_of_operation(void); // 985
	void check_task(void);			  // 999

	/* #endregion */
	/***************************************** Thread objects ****************************************/
	/* #region */

	boost::movelib::unique_ptr<boost::thread> thr_ev_21;
	boost::movelib::unique_ptr<boost::thread> thr_ev_22;
	boost::movelib::unique_ptr<boost::thread> thr_ev_23;
	boost::movelib::unique_ptr<boost::thread> thr_ev_24;
	boost::movelib::unique_ptr<boost::thread> thr_ev_25;
	boost::movelib::unique_ptr<boost::thread> thr_ev_26;
	boost::movelib::unique_ptr<boost::thread> thr_ev_27;
	boost::movelib::unique_ptr<boost::thread> thr_ev_28;
	boost::movelib::unique_ptr<boost::thread> thr_ev_29;
	boost::movelib::unique_ptr<boost::thread> thr_ev_30;
	boost::movelib::unique_ptr<boost::thread> thr_ev_31;
	boost::movelib::unique_ptr<boost::thread> thr_ev_32;
	boost::movelib::unique_ptr<boost::thread> thr_ev_33;
	boost::movelib::unique_ptr<boost::thread> thr_ev_34;
	boost::movelib::unique_ptr<boost::thread> thr_ev_35;
	boost::movelib::unique_ptr<boost::thread> thr_ev_36;
	boost::movelib::unique_ptr<boost::thread> thr_ev_37;
	boost::movelib::unique_ptr<boost::thread> thr_ev_38;
	boost::movelib::unique_ptr<boost::thread> thr_ev_39;
	boost::movelib::unique_ptr<boost::thread> thr_ev_40;
	boost::movelib::unique_ptr<boost::thread> thr_ev_41;
	boost::movelib::unique_ptr<boost::thread> thr_ev_42;
	boost::movelib::unique_ptr<boost::thread> thr_ev_43;
	boost::movelib::unique_ptr<boost::thread> thr_ev_44;
	boost::movelib::unique_ptr<boost::thread> thr_ev_45;
	boost::movelib::unique_ptr<boost::thread> thr_ev_46;
	boost::movelib::unique_ptr<boost::thread> thr_ev_47;
	boost::movelib::unique_ptr<boost::thread> thr_ev_48;
	boost::movelib::unique_ptr<boost::thread> thr_ev_49;
	boost::movelib::unique_ptr<boost::thread> thr_ev_50;
	boost::movelib::unique_ptr<boost::thread> thr_ev_51;
	boost::movelib::unique_ptr<boost::thread> thr_ev_52;
	boost::movelib::unique_ptr<boost::thread> thr_ev_53;
	boost::movelib::unique_ptr<boost::thread> thr_ev_54;
	boost::movelib::unique_ptr<boost::thread> thr_ev_55;
	boost::movelib::unique_ptr<boost::thread> thr_ev_56;
	boost::movelib::unique_ptr<boost::thread> thr_ev_57;
	boost::movelib::unique_ptr<boost::thread> thr_ev_58;
	boost::movelib::unique_ptr<boost::thread> thr_ev_59;
	boost::movelib::unique_ptr<boost::thread> thr_ev_60;
	boost::movelib::unique_ptr<boost::thread> thr_ev_61;
	boost::movelib::unique_ptr<boost::thread> thr_ev_62;
	boost::movelib::unique_ptr<boost::thread> thr_ev_63;
	boost::movelib::unique_ptr<boost::thread> thr_ev_64;
	boost::movelib::unique_ptr<boost::thread> thr_ev_65;
	boost::movelib::unique_ptr<boost::thread> thr_ev_66;
	boost::movelib::unique_ptr<boost::thread> thr_ev_67;
	boost::movelib::unique_ptr<boost::thread> thr_ev_68;
	boost::movelib::unique_ptr<boost::thread> thr_ev_69;
	boost::movelib::unique_ptr<boost::thread> thr_ev_70;
	boost::movelib::unique_ptr<boost::thread> thr_ev_71;
	boost::movelib::unique_ptr<boost::thread> thr_ev_72;
	boost::movelib::unique_ptr<boost::thread> thr_ev_73;
	boost::movelib::unique_ptr<boost::thread> thr_ev_74;
	boost::movelib::unique_ptr<boost::thread> thr_ev_75;
	boost::movelib::unique_ptr<boost::thread> thr_ev_76;
	boost::movelib::unique_ptr<boost::thread> thr_ev_77;
	boost::movelib::unique_ptr<boost::thread> thr_ev_78;
	boost::movelib::unique_ptr<boost::thread> thr_ev_79;
	boost::movelib::unique_ptr<boost::thread> thr_ev_80;
	boost::movelib::unique_ptr<boost::thread> thr_ev_81;
	boost::movelib::unique_ptr<boost::thread> thr_ev_82;
	boost::movelib::unique_ptr<boost::thread> thr_ev_83;
	boost::movelib::unique_ptr<boost::thread> thr_ev_84;
	boost::movelib::unique_ptr<boost::thread> thr_ev_85;
	boost::movelib::unique_ptr<boost::thread> thr_ev_86;
	boost::movelib::unique_ptr<boost::thread> thr_ev_87;
	boost::movelib::unique_ptr<boost::thread> thr_ev_88;
	boost::movelib::unique_ptr<boost::thread> thr_ev_89;
	boost::movelib::unique_ptr<boost::thread> thr_ev_90;
	boost::movelib::unique_ptr<boost::thread> thr_ev_91;
	boost::movelib::unique_ptr<boost::thread> thr_ev_92;
	boost::movelib::unique_ptr<boost::thread> thr_ev_93;
	boost::movelib::unique_ptr<boost::thread> thr_ev_94;
	boost::movelib::unique_ptr<boost::thread> thr_ev_95;
	boost::movelib::unique_ptr<boost::thread> thr_ev_96;
	boost::movelib::unique_ptr<boost::thread> thr_ev_97;
	boost::movelib::unique_ptr<boost::thread> thr_ev_98;
	boost::movelib::unique_ptr<boost::thread> thr_ev_99;
	boost::movelib::unique_ptr<boost::thread> thr_ev_100;
	boost::movelib::unique_ptr<boost::thread> thr_ev_101;
	boost::movelib::unique_ptr<boost::thread> thr_ev_102;
	boost::movelib::unique_ptr<boost::thread> thr_ev_103;
	boost::movelib::unique_ptr<boost::thread> thr_ev_104;
	boost::movelib::unique_ptr<boost::thread> thr_ev_105;
	boost::movelib::unique_ptr<boost::thread> thr_ev_106;
	boost::movelib::unique_ptr<boost::thread> thr_ev_107;
	boost::movelib::unique_ptr<boost::thread> thr_ev_108;
	boost::movelib::unique_ptr<boost::thread> thr_ev_109;
	boost::movelib::unique_ptr<boost::thread> thr_ev_110;
	boost::movelib::unique_ptr<boost::thread> thr_ev_111;
	boost::movelib::unique_ptr<boost::thread> thr_ev_112;
	boost::movelib::unique_ptr<boost::thread> thr_ev_113;
	boost::movelib::unique_ptr<boost::thread> thr_ev_114;
	boost::movelib::unique_ptr<boost::thread> thr_ev_115;
	boost::movelib::unique_ptr<boost::thread> thr_ev_116;
	boost::movelib::unique_ptr<boost::thread> thr_ev_117;
	boost::movelib::unique_ptr<boost::thread> thr_ev_118;
	boost::movelib::unique_ptr<boost::thread> thr_ev_119;
	boost::movelib::unique_ptr<boost::thread> thr_ev_120;
	boost::movelib::unique_ptr<boost::thread> thr_ev_121;
	boost::movelib::unique_ptr<boost::thread> thr_ev_122;
	boost::movelib::unique_ptr<boost::thread> thr_ev_123;
	boost::movelib::unique_ptr<boost::thread> thr_ev_124;
	boost::movelib::unique_ptr<boost::thread> thr_ev_125;
	boost::movelib::unique_ptr<boost::thread> thr_ev_126;
	boost::movelib::unique_ptr<boost::thread> thr_ev_127;
	boost::movelib::unique_ptr<boost::thread> thr_ev_128;
	boost::movelib::unique_ptr<boost::thread> thr_ev_129;
	boost::movelib::unique_ptr<boost::thread> thr_ev_130;
	boost::movelib::unique_ptr<boost::thread> thr_ev_131;
	boost::movelib::unique_ptr<boost::thread> thr_ev_132;
	boost::movelib::unique_ptr<boost::thread> thr_ev_133;
	boost::movelib::unique_ptr<boost::thread> thr_ev_134;
	boost::movelib::unique_ptr<boost::thread> thr_ev_135;
	boost::movelib::unique_ptr<boost::thread> thr_ev_136;
	boost::movelib::unique_ptr<boost::thread> thr_ev_137;
	boost::movelib::unique_ptr<boost::thread> thr_ev_138;
	boost::movelib::unique_ptr<boost::thread> thr_ev_139;
	boost::movelib::unique_ptr<boost::thread> thr_ev_140;
	boost::movelib::unique_ptr<boost::thread> thr_ev_141;
	boost::movelib::unique_ptr<boost::thread> thr_ev_142;
	boost::movelib::unique_ptr<boost::thread> thr_ev_143;
	boost::movelib::unique_ptr<boost::thread> thr_ev_144;
	boost::movelib::unique_ptr<boost::thread> thr_ev_145;
	boost::movelib::unique_ptr<boost::thread> thr_ev_146;
	boost::movelib::unique_ptr<boost::thread> thr_ev_147;
	boost::movelib::unique_ptr<boost::thread> thr_ev_148;
	boost::movelib::unique_ptr<boost::thread> thr_ev_149;
	boost::movelib::unique_ptr<boost::thread> thr_ev_150;
	boost::movelib::unique_ptr<boost::thread> thr_ev_151;
	boost::movelib::unique_ptr<boost::thread> thr_ev_152;
	boost::movelib::unique_ptr<boost::thread> thr_ev_153;
	boost::movelib::unique_ptr<boost::thread> thr_ev_154;
	boost::movelib::unique_ptr<boost::thread> thr_ev_155;
	boost::movelib::unique_ptr<boost::thread> thr_ev_156;
	boost::movelib::unique_ptr<boost::thread> thr_ev_157;
	boost::movelib::unique_ptr<boost::thread> thr_ev_158;
	boost::movelib::unique_ptr<boost::thread> thr_ev_159;
	boost::movelib::unique_ptr<boost::thread> thr_ev_160;
	boost::movelib::unique_ptr<boost::thread> thr_ev_161;
	boost::movelib::unique_ptr<boost::thread> thr_ev_162;
	boost::movelib::unique_ptr<boost::thread> thr_ev_163;
	boost::movelib::unique_ptr<boost::thread> thr_ev_164;
	boost::movelib::unique_ptr<boost::thread> thr_ev_165;
	boost::movelib::unique_ptr<boost::thread> thr_ev_166;
	boost::movelib::unique_ptr<boost::thread> thr_ev_167;
	boost::movelib::unique_ptr<boost::thread> thr_ev_168;
	boost::movelib::unique_ptr<boost::thread> thr_ev_169;
	boost::movelib::unique_ptr<boost::thread> thr_ev_170;
	boost::movelib::unique_ptr<boost::thread> thr_ev_171;
	boost::movelib::unique_ptr<boost::thread> thr_ev_172;
	boost::movelib::unique_ptr<boost::thread> thr_ev_173;
	boost::movelib::unique_ptr<boost::thread> thr_ev_174;
	boost::movelib::unique_ptr<boost::thread> thr_ev_175;
	boost::movelib::unique_ptr<boost::thread> thr_ev_176;
	boost::movelib::unique_ptr<boost::thread> thr_ev_177;
	boost::movelib::unique_ptr<boost::thread> thr_ev_178;
	boost::movelib::unique_ptr<boost::thread> thr_ev_179;
	boost::movelib::unique_ptr<boost::thread> thr_ev_180;
	boost::movelib::unique_ptr<boost::thread> thr_ev_181;
	boost::movelib::unique_ptr<boost::thread> thr_ev_182;
	boost::movelib::unique_ptr<boost::thread> thr_ev_183;
	boost::movelib::unique_ptr<boost::thread> thr_ev_184;
	boost::movelib::unique_ptr<boost::thread> thr_ev_185;
	boost::movelib::unique_ptr<boost::thread> thr_ev_186;
	boost::movelib::unique_ptr<boost::thread> thr_ev_187;
	boost::movelib::unique_ptr<boost::thread> thr_ev_188;
	boost::movelib::unique_ptr<boost::thread> thr_ev_189;
	boost::movelib::unique_ptr<boost::thread> thr_ev_190;
	boost::movelib::unique_ptr<boost::thread> thr_ev_191;
	boost::movelib::unique_ptr<boost::thread> thr_ev_192;
	boost::movelib::unique_ptr<boost::thread> thr_ev_193;
	boost::movelib::unique_ptr<boost::thread> thr_ev_194;
	boost::movelib::unique_ptr<boost::thread> thr_ev_195;
	boost::movelib::unique_ptr<boost::thread> thr_ev_196;
	boost::movelib::unique_ptr<boost::thread> thr_ev_197;
	boost::movelib::unique_ptr<boost::thread> thr_ev_198;
	boost::movelib::unique_ptr<boost::thread> thr_ev_199;
	boost::movelib::unique_ptr<boost::thread> thr_ev_200;

	boost::movelib::unique_ptr<boost::thread> thr_ev_500;
	boost::movelib::unique_ptr<boost::thread> thr_ev_501;
	boost::movelib::unique_ptr<boost::thread> thr_ev_502;
	boost::movelib::unique_ptr<boost::thread> thr_ev_503;
	boost::movelib::unique_ptr<boost::thread> thr_ev_504;
	boost::movelib::unique_ptr<boost::thread> thr_ev_505;
	boost::movelib::unique_ptr<boost::thread> thr_ev_506;
	boost::movelib::unique_ptr<boost::thread> thr_ev_507;
	boost::movelib::unique_ptr<boost::thread> thr_ev_508;
	boost::movelib::unique_ptr<boost::thread> thr_ev_509;
	boost::movelib::unique_ptr<boost::thread> thr_ev_510;
	boost::movelib::unique_ptr<boost::thread> thr_ev_511;
	boost::movelib::unique_ptr<boost::thread> thr_ev_512;
	boost::movelib::unique_ptr<boost::thread> thr_ev_513;
	boost::movelib::unique_ptr<boost::thread> thr_ev_514;
	boost::movelib::unique_ptr<boost::thread> thr_ev_515;
	boost::movelib::unique_ptr<boost::thread> thr_ev_516;
	boost::movelib::unique_ptr<boost::thread> thr_ev_517;
	boost::movelib::unique_ptr<boost::thread> thr_ev_518;
	boost::movelib::unique_ptr<boost::thread> thr_ev_519;
	boost::movelib::unique_ptr<boost::thread> thr_ev_520;
	boost::movelib::unique_ptr<boost::thread> thr_ev_521;
	boost::movelib::unique_ptr<boost::thread> thr_ev_522;
	boost::movelib::unique_ptr<boost::thread> thr_ev_523;
	boost::movelib::unique_ptr<boost::thread> thr_ev_524;
	boost::movelib::unique_ptr<boost::thread> thr_ev_525;
	boost::movelib::unique_ptr<boost::thread> thr_ev_526;
	boost::movelib::unique_ptr<boost::thread> thr_ev_527;
	boost::movelib::unique_ptr<boost::thread> thr_ev_528;
	boost::movelib::unique_ptr<boost::thread> thr_ev_529;
	boost::movelib::unique_ptr<boost::thread> thr_ev_530;
	boost::movelib::unique_ptr<boost::thread> thr_ev_531;
	boost::movelib::unique_ptr<boost::thread> thr_ev_532;
	boost::movelib::unique_ptr<boost::thread> thr_ev_533;
	boost::movelib::unique_ptr<boost::thread> thr_ev_534;
	boost::movelib::unique_ptr<boost::thread> thr_ev_535;
	boost::movelib::unique_ptr<boost::thread> thr_ev_536;
	boost::movelib::unique_ptr<boost::thread> thr_ev_537;
	boost::movelib::unique_ptr<boost::thread> thr_ev_538;
	boost::movelib::unique_ptr<boost::thread> thr_ev_539;
	boost::movelib::unique_ptr<boost::thread> thr_ev_540;
	boost::movelib::unique_ptr<boost::thread> thr_ev_541;
	boost::movelib::unique_ptr<boost::thread> thr_ev_542;
	boost::movelib::unique_ptr<boost::thread> thr_ev_543;
	boost::movelib::unique_ptr<boost::thread> thr_ev_544;
	boost::movelib::unique_ptr<boost::thread> thr_ev_545;
	boost::movelib::unique_ptr<boost::thread> thr_ev_546;
	boost::movelib::unique_ptr<boost::thread> thr_ev_547;
	boost::movelib::unique_ptr<boost::thread> thr_ev_548;
	boost::movelib::unique_ptr<boost::thread> thr_ev_549;
	boost::movelib::unique_ptr<boost::thread> thr_ev_550;
	boost::movelib::unique_ptr<boost::thread> thr_ev_551;
	boost::movelib::unique_ptr<boost::thread> thr_ev_552;
	boost::movelib::unique_ptr<boost::thread> thr_ev_553;
	boost::movelib::unique_ptr<boost::thread> thr_ev_554;
	boost::movelib::unique_ptr<boost::thread> thr_ev_555;
	boost::movelib::unique_ptr<boost::thread> thr_ev_556;
	boost::movelib::unique_ptr<boost::thread> thr_ev_557;
	boost::movelib::unique_ptr<boost::thread> thr_ev_558;
	boost::movelib::unique_ptr<boost::thread> thr_ev_559;
	boost::movelib::unique_ptr<boost::thread> thr_ev_560;
	boost::movelib::unique_ptr<boost::thread> thr_ev_561;
	boost::movelib::unique_ptr<boost::thread> thr_ev_562;
	boost::movelib::unique_ptr<boost::thread> thr_ev_563;
	boost::movelib::unique_ptr<boost::thread> thr_ev_564;
	boost::movelib::unique_ptr<boost::thread> thr_ev_565;
	boost::movelib::unique_ptr<boost::thread> thr_ev_566;
	boost::movelib::unique_ptr<boost::thread> thr_ev_567;
	boost::movelib::unique_ptr<boost::thread> thr_ev_568;
	boost::movelib::unique_ptr<boost::thread> thr_ev_569;
	boost::movelib::unique_ptr<boost::thread> thr_ev_570;
	boost::movelib::unique_ptr<boost::thread> thr_ev_571;
	boost::movelib::unique_ptr<boost::thread> thr_ev_572;
	boost::movelib::unique_ptr<boost::thread> thr_ev_573;
	boost::movelib::unique_ptr<boost::thread> thr_ev_574;
	boost::movelib::unique_ptr<boost::thread> thr_ev_575;
	boost::movelib::unique_ptr<boost::thread> thr_ev_576;
	boost::movelib::unique_ptr<boost::thread> thr_ev_577;
	boost::movelib::unique_ptr<boost::thread> thr_ev_578;
	boost::movelib::unique_ptr<boost::thread> thr_ev_579;
	boost::movelib::unique_ptr<boost::thread> thr_ev_580;
	boost::movelib::unique_ptr<boost::thread> thr_ev_581;
	boost::movelib::unique_ptr<boost::thread> thr_ev_582;
	boost::movelib::unique_ptr<boost::thread> thr_ev_583;
	boost::movelib::unique_ptr<boost::thread> thr_ev_584;
	boost::movelib::unique_ptr<boost::thread> thr_ev_585;
	boost::movelib::unique_ptr<boost::thread> thr_ev_586;
	boost::movelib::unique_ptr<boost::thread> thr_ev_587;
	boost::movelib::unique_ptr<boost::thread> thr_ev_588;
	boost::movelib::unique_ptr<boost::thread> thr_ev_589;
	boost::movelib::unique_ptr<boost::thread> thr_ev_590;
	boost::movelib::unique_ptr<boost::thread> thr_ev_591;
	boost::movelib::unique_ptr<boost::thread> thr_ev_592;
	boost::movelib::unique_ptr<boost::thread> thr_ev_593;
	boost::movelib::unique_ptr<boost::thread> thr_ev_594;
	boost::movelib::unique_ptr<boost::thread> thr_ev_595;
	boost::movelib::unique_ptr<boost::thread> thr_ev_596;
	boost::movelib::unique_ptr<boost::thread> thr_ev_597;
	boost::movelib::unique_ptr<boost::thread> thr_ev_598;
	boost::movelib::unique_ptr<boost::thread> thr_ev_599;
	boost::movelib::unique_ptr<boost::thread> thr_ev_600;

	boost::movelib::unique_ptr<boost::thread> thr_ev_900;
	boost::movelib::unique_ptr<boost::thread> thr_ev_901;
	boost::movelib::unique_ptr<boost::thread> thr_ev_902;
	boost::movelib::unique_ptr<boost::thread> thr_ev_903;
	boost::movelib::unique_ptr<boost::thread> thr_ev_904;
	boost::movelib::unique_ptr<boost::thread> thr_ev_905;
	boost::movelib::unique_ptr<boost::thread> thr_ev_906;
	boost::movelib::unique_ptr<boost::thread> thr_ev_907;
	boost::movelib::unique_ptr<boost::thread> thr_ev_908;
	boost::movelib::unique_ptr<boost::thread> thr_ev_909;
	boost::movelib::unique_ptr<boost::thread> thr_ev_910;
	boost::movelib::unique_ptr<boost::thread> thr_ev_911;
	boost::movelib::unique_ptr<boost::thread> thr_ev_912;
	boost::movelib::unique_ptr<boost::thread> thr_ev_913;
	boost::movelib::unique_ptr<boost::thread> thr_ev_914;
	boost::movelib::unique_ptr<boost::thread> thr_ev_915;
	boost::movelib::unique_ptr<boost::thread> thr_ev_916;
	boost::movelib::unique_ptr<boost::thread> thr_ev_917;
	boost::movelib::unique_ptr<boost::thread> thr_ev_918;
	boost::movelib::unique_ptr<boost::thread> thr_ev_919;
	boost::movelib::unique_ptr<boost::thread> thr_ev_920;

	boost::movelib::unique_ptr<boost::thread> thr_ev_985;
	boost::movelib::unique_ptr<boost::thread> thr_ev_999;

	/* #endregion */
};

#endif