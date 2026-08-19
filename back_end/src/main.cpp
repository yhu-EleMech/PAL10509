/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/main.hpp"

portalogic::portalogic(void) : ping(false) // class constructor
{
	INFO << "started";

	mysql_db::mysql_conn _mysql_conn;
	_mysql_conn.host = mysql_config.host;
	_mysql_conn.user_name = mysql_config.user_name;
	_mysql_conn.password = mysql_config.password;
	_mysql_conn.database = mysql_config.database;
	std::vector<float> fvec, fvec_reset(1, 0);
	std::vector<std::string> column_names;
	std::string query;

loop:

	try
	{
		/*TRACE 	<< "TRACE TEST OK";	  // does not work
		DEBUG 	<< "DEBUG TEST OK";	  // does not work
		INFO 	<< "INFO TEST OK";
		WARNING << "WARNING TEST OK";
		ERROR 	<< "ERROR TEST OK";
		FATAL 	<< "FATAL TEST OK";*/

		// initialize variables
		for (int i = 0; i < 17; i++)
		{
			printer_status_id.push_back(0);
		}
#ifdef STREAM_EVENTS_USED
		_stream_events_vect.resize(3); // keypad, prox card, barcode reader
#endif
		alarm_code = 0;
		alarm_code_cleared = 0;
		user1.default_product_type = 1;
		trans1.requested_volume = 0;

		// get config
		try
		{
			// create class
			_yaml.reset(new yaml(yaml_config.debug, yaml_config.config_file, yaml_config.netplan_file));

			// get config
			_yaml->get_config();

			// set data locally
			general_config = _yaml->general_config;
			screen_config = _yaml->screen_config;
			dispensing_config = _yaml->dispensing_config;
			printer_config = _yaml->printer_config;
			webrelay_config = _yaml->webrelay_config;
			plc_config = _yaml->plc_config;
			modbus_plc_config = _yaml->modbus_plc_config;
			keypad_config = _yaml->keypad_config;
			prox_card_config = _yaml->prox_card_config;
			barcode_reader_config = _yaml->barcode_reader_config;
			eport_config = _yaml->eport_config;
			mo_lvk204_25_config = _yaml->mo_lvk204_25_config;
			sampler_config = _yaml->sampler_config;
			eth_socket_config = _yaml->eth_socket_config;
			mysql_config = _yaml->mysql_config;
			websocket_config = _yaml->websocket_config;
			restclient_config = _yaml->restclient_config;
		}
		catch (int error)
		{
			FATAL << "cannot get config >> error = " << error;
			return;
		}

		INFO << "job_number = " << general_config.job_number << "; internal_version = " << internal_version;

		// initialize devices
		if (general_config.node_app_used)
		{
			if (screen_config.card_swipe_login)
			{
				screen = 102; // swipe proximity card screen
			}
			else if (screen_config.language_screen_used)
			{
				screen = 101; // select language screen
			}
			else
			{
				screen = 100; // home screen
			}
		}
		else if (mo_lvk204_25_config.used)
		{
			if (screen_config.card_swipe_login)
			{
				screen = 41; // swipe card screen
			}
			else
			{
				screen = 20; // start screen
			}
		}
		else if (plc_config.hmi_used)
		{
			if (screen_config.card_swipe_login)
			{
				screen = 202; // swipe access card
			}
			else
			{
				ERROR << "case unhandled";
			}
		}
		else if ((station_type == GATE) || (station_type == SCALE))
		{
			if (screen_config.card_swipe_login)
			{
				screen = 102; // swipe proximity card screen
			}
			else if (screen_config.language_screen_used)
			{
				screen = 101; // select language screen
			}
			else
			{
				screen = 100; // home screen
			}
		}
		else
		{
			screen = 0;
		}

		if (mysql_config.used)
		{
			try
			{
				// instantiate class
				_mysql_db.reset(new mysql_db(_mysql_conn));

				// query LookUpInt
				query = "select Val from LookUpInt";
				fvec = _mysql_db->float_from_mysql(query, "Val");
				site_ID = fvec.at(0);
				admin_code = fvec.at(4);
				mo_lvk204_25_brightness = fvec.at(5);
				mo_lvk204_25_contrast = fvec.at(6);
				restricted_sub_type = fvec.at(7);

				// get Station ID
				query = "select StationID, StationType from LocalPLC";
				column_names.push_back("StationID");
				column_names.push_back("StationType");
				fvec = _mysql_db->floats_from_mysql(query, column_names);
				station_ID = fvec.at(0);
				station_type = fvec.at(1);

				// get controller errors and solutions
				query = "select FaultDesc from StationFaultLookup";
				station_errors = _mysql_db->string_from_mysql(query, "FaultDesc");
				query = "select FaultDescAbbrev from StationFaultLookup";
				station_errors_abbrv = _mysql_db->string_from_mysql(query, "FaultDescAbbrev");
				query = "select FaultSolution from StationFaultLookup";
				station_error_solutions = _mysql_db->string_from_mysql(query, "FaultSolution");

				// get station status
				query = "select StationOpenClosed from LocalPLC";
				fvec = _mysql_db->float_from_mysql(query, "StationOpenClosed");
				if (fvec.at(0) == 1)
				{
					station_closed = true; // closed
				}
				else
				{
					station_closed = false; // open
				}

				// log output
				INFO << "site_ID = " << site_ID
					 << "; station_ID = " << station_ID
					 << "; station_type = " << station_type
					 << "; mo_lvk204_25_brightness = " << mo_lvk204_25_brightness
					 << "; mo_lvk204_25_contrast = " << mo_lvk204_25_contrast
					 << "; restricted_sub_type = " << restricted_sub_type
					 << "; station_closed = " << station_closed;

				first_boot = true;
				update_from_app(); // blocking call
				first_boot = false;
			}
			catch (int error)
			{
				ERROR << "_mysql_db >> error = " << error << "; query = " << query;
				events.push(502); // mysql_error
			}
		}

		if (keypad_config.used)
		{
#ifdef STREAM_EVENTS_USED
			try
			{
				_stream_events_vect.at(0).reset(new stream_events(keypad_config.vid, keypad_config.pid, keypad_config.delimiter, keypad_config.debug));
				_stream_events_vect.at(0)->async_read_some_stream(); // this function will always check for data

				events.push(148); // stream_event_get_keypad_data
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				events.push(551); // keypad_error
			}
#endif
		}
		if (prox_card_config.used)
		{
#ifdef STREAM_EVENTS_USED
			try
			{
				_stream_events_vect.at(1).reset(new stream_events(prox_card_config.vid, prox_card_config.pid, prox_card_config.delimiter, prox_card_config.debug));
				_stream_events_vect.at(1)->async_read_some_stream(); // this function will always check for data

				events.push(146); // stream_event_get_prox_card_data
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				events.push(552); // prox_card_error
			}
#endif
		}
		if (barcode_reader_config.used)
		{
#ifdef STREAM_EVENTS_USED
			try
			{
				_stream_events_vect.at(2).reset(new stream_events(barcode_reader_config.vid, barcode_reader_config.pid, barcode_reader_config.delimiter, barcode_reader_config.debug));
				_stream_events_vect.at(2)->async_read_some_stream(); // this function will always check for data

				events.push(149); // stream_event_get_barcode_data
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				events.push(553); // barcode_reader_error
			}
#endif
		}
		if (plc_config.used)
		{
#ifdef PLCTAG_USED
			try
			{
				_plctag.reset(new plctag(plc_config.ab_prot, contr_ip_addr, plc_config.debug, station_ID, plc_config.custom_scada_used, plc_config.multi_station_plc_used, plc_config.multi_station_plc_second));

				if (station_type != GATE)
				{
					exe_controller_command(CONTR_WRITE_HEART_BEAT);
					if (station_type != SCALE)
					{
						exe_controller_command(CONTR_WRITE_DB_PARAMS);
					}
				}

				exe_controller_command(CONTR_READ_STATUS);
			}
			catch (int error)
			{
				ERROR << "_plctag.reset() >> error = " << error;
				events.push(518); // ab_plc_error
			}
#endif
		}
		if (modbus_plc_config.used)
		{
#ifdef MODBUS_USED
			try
			{
				_libmodbus.reset(new libmodbus(contr_ip_addr, modbus_plc_config.port, modbus_plc_config.timeout, modbus_plc_config.debug, modbus_plc_config.adv_debug));

				modbus_plc_write_db_params();
				if (sampler_config.used || sampler_config.used)
				{
					exe_controller_command(CONTR_SAMPLER_FAULT_RESET);
				}
				exe_controller_command(CONTR_READ_STATUS);
				exe_controller_command(CONTR_WRITE_HEART_BEAT);
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				events.push(507); // modbus_plc_error
			}
#endif
		}
		if (webrelay_config.used)
		{
#ifdef MODBUS_USED
			try
			{
				_libmodbus.reset(new libmodbus(webrelay_config.host, webrelay_config.port, webrelay_config.timeout, webrelay_config.debug, webrelay_config.adv_debug));

				// reset all relays on boot
				if (webrelay_config.x410_used)
				{
					if (screen_config.nozzle_type_screen_used)
					{
						_libmodbus->write_bits(5, fvec_reset); // relay 2
						_libmodbus->write_bits(7, fvec_reset); // relay 4
					}
					else
					{
						_libmodbus->write_bits(5, fvec_reset); // relay 2
					}
				}
				else
				{
					if (screen_config.nozzle_type_screen_used)
					{
						_libmodbus->write_bits(0, fvec_reset); // relay 1
						_libmodbus->write_bits(1, fvec_reset); // relay 2
					}
					else
					{
						_libmodbus->write_bits(1, fvec_reset); // relay 2
					}
				}

				// read status
				exe_controller_command(CONTR_READ_STATUS);
			}
			catch (int error)
			{
				ERROR << "_libmodbus >> error = " << error;
				events.push(542); // webrelay_modbus_error
			}
#endif
		}
		if (printer_config.used)
		{
#ifdef PRINTER_USED
			try
			{
				_tg2460.reset(new tg2460(printer_config.vid, printer_config.pid, printer_config.testing, printer_config.debug, printer_config.adv_debug));
				events.push(46); // get_printer_status
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				events.push(531); // tg2460_print_error
			}
#endif
		}
		if (eport_config.used)
		{
#ifdef EPORT_USED
			try
			{
				_eport_edge.reset(new eport_edge(eport_config.device_name, eport_config.baud_rate, eport_config.delimiter, eport_config.conn_lost_timeout, eport_config.testing, eport_config.debug));
				events.push(53); // get_eport_status
			}
			catch (int error)
			{
				ERROR << "_eport_edge >> error = " << error;
				events.push(521); // eport_error
			}
#endif
		}
		if (mo_lvk204_25_config.used)
		{
#ifdef MATRIX_DISPLAY_USED
			screen_message = "PRESS START";

			try
			{
				_mo_lvk204_25.reset(new mo_lvk204_25(mo_lvk204_25_config.device_name, mo_lvk204_25_config.baud_rate, mo_lvk204_25_config.delimiter, mo_lvk204_25_config.conn_lost_timeout, mo_lvk204_25_config.testing, mo_lvk204_25_config.debug, mo_lvk204_25_config.adv_debug));
			}
			catch (int error)
			{
				ERROR << "_mo_lvk204_25 >> error = " << error;
				events.push(522); // mo_lvk204_error
			}
#endif
		}
		if (eth_socket_config.used)
		{
#ifdef ETH_SOCKET_USED
			try
			{
				_eth_socket.reset(new eth_socket(eth_socket_config.debug, eth_socket_config.host, eth_socket_config.port, eth_socket_config.delimiter, eth_socket_config.timeout, 1));
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				events.push(556); // eth_socket_error
			}
#endif

			// push events
			events.push(161); // check_eth_socket_events
			events.push(162); // check_eth_socket_keep_alive
		}
		if (websocket_config.used)
		{
#ifdef WEB_SOCKET_USED
			try
			{
				// connect
				_web_socket.reset(new web_socket(websocket_config.port, websocket_config.debug));

				// push event
				events.push(166); // check_websocket_events
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				events.push(566); // websocket_error
			}
#endif
		}
		if (restclient_config.used)
		{
#ifdef RESTCLIENT_USED
			try
			{
				_restclient.reset(new restclient());
			}
			catch (int error)
			{
				ERROR << "error >> " << error;
				events.push(561); // restclient_error
			}
#endif
		}
		if (sampler_config.used)
		{
#ifdef SAMPLER_USED
			try
			{
				_sampler.reset(new sampler(sampler_config.device_name, sampler_config.baud_rate, sampler_config.delimiter, sampler_config.conn_lost_timeout, sampler_config.testing, sampler_config.debug, sampler_config.total_num_bottles, sampler_config.sample_vol));
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				events.push(523); // sampler_error
			}
#endif
		}

		// start sequence of operation
		// general
		events.push(999); // check_task
		events.push(985); // sequence_of_operation

		// specific
		if (screen_config.screen_used && !plc_config.hmi_used && (station_type != SCALE))
		{
			events.push(22);  // check_station_status
			events.push(904); // handle_screen_number
			if (!general_config.node_app_used)
			{
				events.push(911); // inactivity_logoff
			}
			seq_events.push(10); // initial screen setup
		}
		else if (plc_config.hmi_used)
		{
			seq_events.push(10); // initial screen setup
		}
		else if (!screen_config.screen_used)
		{
			if (screen_config.card_swipe_login)
			{
				screen = 102; // swipe proximity card
			}
			else
			{
				screen = 100; // home screen
			}
		}

		// close open transaction power loss with PLC
		if (plc_config.used && station_type != GATE)
		{
			exe_controller_command(CONTR_READ_ORDER_SAVED);
		}
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		goto loop;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		goto loop;
	}

	INFO << "ended";
}

portalogic::~portalogic(void) // class destructor
{
	INFO << "started";

	try
	{
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
	}

	INFO << "ended";
}

void portalogic::user_logged_in(std::string access_number, int user_num)
{
	INFO << "started; user_num = " << user_num;

	std::vector<float> fvec;
	std::vector<std::string> column_names;
	std::string query;
	bool truck_active = false;

	try
	{
		// get account information
		try
		{
			if (!s_mysql_error)
			{
				fvec = _mysql_db->GetBalanceAccessCode(access_number);
			}
		}
		catch (int error)
		{
			ERROR << "_mysql_db->GetBalanceAccessCode(" << access_number << ")";
			events.push(502); // mysql_query_error
			return;
		}

		if (user_num == 1)
		{
			user1.access_number = access_number;
			user1.account_status = fvec.at(0);
			user1.account_type = fvec.at(1);
			user1.account_balance = fvec.at(2);
			user1.account_number = fvec.at(3);
			user1.access_pin = fvec.at(4);
			user1.truck_capacity = fvec.at(5);
			user1.truck_capacity_balance = fvec.at(6);
			user1.truck_number = fvec.at(7);
			user1.default_product_type = fvec.at(8);
			user1.access_code_id = fvec.at(9);
			user1.sample_volume_level = fvec.at(10);
			user1.sample_next_load = user1.sample_volume_level ? true : false;
			truck_active = fvec.at(11) == 1 ? true : false;
			user1.station_vol_limit_enabled = fvec.at(12) == 1 ? true : false;
			user1.station_vol_limit = fvec.at(13);
			user1.customer_vol_limit_enabled = fvec.at(14) == 1 ? true : false;
			user1.customer_vol_limit = fvec.at(15);
			user1.truck_tare_weight = fvec.at(16);
			INFO << "GetBalanceAccessCode >> user1 >> account_status = " << user1.account_status << "; account_type = " << user1.account_type << "; account_balance = " << user1.account_balance << "; account_number = " << user1.account_number << "; access_pin = " << user1.access_pin << "; truck_capacity = " << user1.truck_capacity << "; truck_capacity_balance = " << user1.truck_capacity_balance << "; truck_number = " << user1.truck_number << "; default_product_type = " << user1.default_product_type << "; access_code_id = " << user1.access_code_id << "; sample_volume_level = " << user1.sample_volume_level << "; truck_active = " << truck_active << "; sample_next_load = " << user1.sample_next_load << "; station_vol_limit_enabled = " << user1.station_vol_limit_enabled << "; station_vol_limit = " << user1.station_vol_limit << "; customer_vol_limit_enabled = " << user1.customer_vol_limit_enabled << "; customer_vol_limit = " << user1.customer_vol_limit << "; user1.truck_tare_weight = " << user1.truck_tare_weight;

			// handle status
			if (user1.account_status == 3)
			{ // bill pay debit account
				user1.account_debit = true;
			}
			if (user1.access_number == "999999")
			{ // credit pay
				user1.access_code_id = 999999;
			}
			if (!user1.access_code_id)
			{
				INFO << "access number " << user1.access_number << " does not exist in Portalogic";
				user1.account_status = 0;
			}
			else if (general_config.trucks_used)
			{
				user1.account_balance = user1.truck_capacity_balance;
				if (user1.truck_number == 0)
				{
					INFO << "access number " << user1.access_number << " exists, but there is no truck assigned to it";
					user1.account_status = 5;
				}
				else if (!truck_active && user1.account_status)
				{
					INFO << "access number " << user1.access_number << " exists, but truck " << user1.truck_number << " is inactive";
					user1.account_status = 6;
				}
			}
			if (block_acct_login > 0)
			{
				if (user1.account_number == block_acct_login)
				{
					INFO << "this account is not allowed access; block_acct_login = " << block_acct_login;
					user1.account_status = 7;
				}
			}

			// get default trans1.purchase_rate
			if (user1.default_product_type)
			{
				try
				{
					if (!s_mysql_error)
					{
						query = "select CostPerUnit, BillPer1000, BillPer100 from ProductType where ProductTypeID = " + std::to_string(user1.default_product_type);
						column_names.push_back("CostPerUnit");
						column_names.push_back("BillPer1000");
						column_names.push_back("BillPer100");
						fvec = _mysql_db->floats_from_mysql(query, column_names);
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->float_from_mysql >> error = " << error << "; query = " << query;
					events.push(502); // mysql_query_error
					return;
				}
				trans1.purchase_rate = fvec.at(0);
				if (fvec.at(1))
				{
					user1.bill_per_1000 = true;
				}
				else if (fvec.at(2))
				{
					user1.bill_per_100 = true;
				}
				else
				{
					user1.bill_per_1000 = false;
					user1.bill_per_100 = false;
				}
				if (fvec.at(2))
				{
					user1.bill_per_100 = true;
				}
				else
				{
					user1.bill_per_100 = false;
				}
			}
			INFO << "purchase_rate = " << trans1.purchase_rate << "; cost per unit = " << fvec.at(0);
		}
		else if (user_num == 2)
		{
			user2.access_number = access_number;
			user2.account_status = fvec.at(0);
			user2.account_type = fvec.at(1);
			user2.account_balance = fvec.at(2);
			user2.account_number = fvec.at(3);
			user2.access_pin = fvec.at(4);
			user2.truck_capacity = fvec.at(5);
			user2.truck_capacity_balance = fvec.at(6);
			user2.truck_number = fvec.at(7);
			user2.default_product_type = fvec.at(8);
			user2.access_code_id = fvec.at(9);
			user2.sample_volume_level = fvec.at(10);
			user2.sample_next_load = user2.sample_volume_level ? true : false;
			truck_active = fvec.at(11) == 1 ? true : false;
			user2.station_vol_limit_enabled = fvec.at(12) == 1 ? true : false;
			user2.station_vol_limit = fvec.at(13);
			user2.customer_vol_limit_enabled = fvec.at(14) == 1 ? true : false;
			user2.customer_vol_limit = fvec.at(15);
			INFO << "GetBalanceAccessCode >> user2 >> account_status = " << user2.account_status << "; account_type = " << user2.account_type << "; account_balance = " << user2.account_balance << "; account_number = " << user2.account_number << "; access_pin = " << user2.access_pin << "; truck_capacity = " << user2.truck_capacity << "; truck_capacity_balance = " << user2.truck_capacity_balance << "; truck_number = " << user2.truck_number << "; default_product_type = " << user2.default_product_type << "; access_code_id = " << user2.access_code_id << "; sample_volume_level = " << user2.sample_volume_level << "; truck_active = " << truck_active << "; sample_next_load = " << user2.sample_next_load << "; station_vol_limit_enabled = " << user2.station_vol_limit_enabled << "; station_vol_limit = " << user2.station_vol_limit << "; customer_vol_limit_enabled = " << user2.customer_vol_limit_enabled << "; customer_vol_limit = " << user2.customer_vol_limit;

			// handle status
			if (user2.account_status == 3)
			{ // bill pay debit account
				user2.account_debit = true;
			}
			if (user2.access_number == "999999")
			{ // credit pay
				user2.access_code_id = 999999;
			}
			if (!user2.access_code_id)
			{
				INFO << "access number " << user2.access_number << " does not exist in Portalogic";
				user2.account_status = 0;
			}
			else if (general_config.trucks_used)
			{
				user2.account_balance = user2.truck_capacity_balance;
				if (user2.truck_number == 0)
				{
					INFO << "access number " << user2.access_number << " exists, but there is no truck assigned to it";
					user2.account_status = 5;
				}
				else if (!truck_active && user2.account_status)
				{
					INFO << "access number " << user2.access_number << " exists, but truck " << user2.truck_number << " is inactive";
					user2.account_status = 6;
				}
			}
			if (block_acct_login > 0)
			{
				if (user2.account_number == block_acct_login)
				{
					INFO << "this account is not allowed access; block_acct_login = " << block_acct_login;
					user2.account_status = 7;
				}
			}

			// get default trans2.purchase_rate
			if (user2.default_product_type)
			{
				try
				{
					if (!s_mysql_error)
					{
						query = "select CostPerUnit, BillPer1000, BillPer100 from ProductType where ProductTypeID = " + std::to_string(user2.default_product_type);
						column_names.push_back("CostPerUnit");
						column_names.push_back("BillPer1000");
						column_names.push_back("BillPer100");
						fvec = _mysql_db->floats_from_mysql(query, column_names);
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->float_from_mysql >> error = " << error << "; query = " << query;
					events.push(502); // mysql_query_error
					return;
				}
				trans2.purchase_rate = fvec.at(0);
				if (fvec.at(1))
				{
					user2.bill_per_1000 = true;
				}
				else if (fvec.at(2))
				{
					user2.bill_per_100 = true;
				}
				else
				{
					user2.bill_per_1000 = false;
					user2.bill_per_100 = false;
				}
				if (fvec.at(2))
				{
					user2.bill_per_100 = true;
				}
				else
				{
					user2.bill_per_100 = false;
				}
			}
			INFO << "purchase_rate = " << trans2.purchase_rate << "; cost per unit = " << fvec.at(0);
		}
		else
		{
			ERROR << "user_num unhandled >> user_num = " << user_num;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted";
		return;
	}

	INFO << "ended";

	return;
}

// handle certain things based on whether or not the user should be logged in right now; called by handle_screen_number
void portalogic::check_user_screen(bool should_be_logged_in)
{
	try
	{
		if (should_be_logged_in)
		{
			if (!station_in_use)
			{
				station_in_use = true;
				events.push(909); // update_station_in_use
			}
			if (enable_drain_valve && (!plc_config.used && !modbus_plc_config.used) && !drain_valve_state)
			{
				drain_valve_state = true;
				exe_controller_command(CONTR_DRAIN_VALVE);
			}
		}
		else
		{
			if (station_in_use)
			{
				station_in_use = false;
				events.push(909); // update_station_in_use
			}
			if (enable_drain_valve && (!plc_config.used && !modbus_plc_config.used) && drain_valve_state)
			{
				drain_valve_state = false;
				exe_controller_command(CONTR_DRAIN_VALVE);
			}
		}

		if (screen_config.bill_acceptor_used && webrelay_config.used && (screen != 53) && relay_4_state) // add cash
		{
			relay_4_state = false; // disable bill acceptor
			events.push(74);	   // webrelay_control_relay_4
		}

		if ((!station_ok || !controller_ok) && alarm_code)
		{
			// station hardware fault screen, field entry screen, network screen
			if ((screen != 116) && (screen != 128) && (screen != 131) && (screen != 13) && (screen != 43) && (screen != 44) && (screen != 45) && (screen != 66))
			{
				seq_events.push(34); // station fault
			}
		}
		else if (station_ok && controller_ok)
		{
			// station hardware fault screen
			if (screen == 116 || screen == 13)
			{
				seq_events.push(35); // alarm cleared
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
}

void portalogic::reset_user(int user_num)
{
	INFO << "started";

	std::vector<float> fvec, fvec_reset(1, 0);
	std::string query;
	int temp_num = 0;

	try
	{
		// user
		switch (user_num)
		{
		case 1:
		{
			user1.access_number = "";
			user1.account_status = 0;
			user1.account_debit = false;
			user1.account_type = 0;
			user1.account_balance = 0;
			user1.account_number = 0;
			user1.access_pin = 0;
			user1.truck_capacity = 0;
			user1.truck_capacity_balance = 0;
			user1.truck_number = 0;
			user1.truck_tare_weight = 0;
			user1.default_product_type = 0;
			user1.access_code_id = 0;
			user1.sample_volume_level = 0;
			user1.sample_next_load = false;
			user1.station_vol_limit_enabled = false;
			user1.station_vol_limit = 0;
			user1.customer_vol_limit_enabled = false;
			user1.customer_vol_limit = 0;
			user1.bill_per_1000 = false;
			user1.bill_per_100 = false;
			break;
		}
		case 2:
		{
			user2.access_number = "";
			user2.account_status = 0;
			user2.account_debit = false;
			user2.account_type = 0;
			user2.account_balance = 0;
			user2.account_number = 0;
			user2.access_pin = 0;
			user2.truck_capacity = 0;
			user2.truck_capacity_balance = 0;
			user2.truck_number = 0;
			user2.truck_tare_weight = 0;
			user2.default_product_type = 0;
			user2.access_code_id = 0;
			user2.sample_volume_level = 0;
			user2.sample_next_load = false;
			user2.station_vol_limit_enabled = false;
			user2.station_vol_limit = 0;
			user2.customer_vol_limit_enabled = false;
			user2.customer_vol_limit = 0;
			user2.bill_per_1000 = false;
			user2.bill_per_100 = false;
			break;
		}
		default:
		{
			ERROR << "user_num unhandled >> user_num = " << user_num;
			break;
		}
		}

		// general
		access_pin_entered = 0;
		cash_pulses = 0;

		fill_mode_string = "AUTO";
		if (screen_config.nozzle_type_screen_used)
		{
			switch (screen_config.initial_nozzle_type_num)
			{
			case 1:
			{
				nozzle_type_string = screen_config.nozzle_type_string_1;
				break;
			}
			case 2:
			{
				nozzle_type_string = screen_config.nozzle_type_string_2;
				break;
			}
			case 3:
			{
				nozzle_type_string = screen_config.nozzle_type_string_3;
				break;
			}
			case 4:
			{
				nozzle_type_string = screen_config.nozzle_type_string_4;
				break;
			}
			default:
			{
				ERROR << "case unhandled >> screen_config.initial_nozzle_type_num = " << screen_config.initial_nozzle_type_num;
				break;
			}
			}
			trans1.spare5 = screen_config.initial_nozzle_type_num;
		}
		else
		{
			trans1.spare5 = 0;
		}

		volume_type_full_trans_num = 0;
		fill_mode_num = 1; // 1: auto, 2: manual
		temp_num = volume_type_full_num;
		volume_type_full_trans_num = temp_num;

		if (screen_config.initial_payment_type_num == 1)
		{
			payment_type_string = "ACCOUNT";
			payment_type_num = 1;
		}
		else if (screen_config.initial_payment_type_num == 2)
		{
			payment_type_string = "CREDIT CARD";
			payment_type_num = 2;
		}
		else if (screen_config.initial_payment_type_num == 3)
		{
			payment_type_string = "CASH";
			payment_type_num = 3;
		}

		flow_restarted = false;
		manual_stop_used = false;
		scale_in_use = false;

		eport_waiting_for_card_swipe = false;

		if (webrelay_config.used)
		{
			events.push(68); // webrelay_reset_flow_acc
			if (screen_config.bill_acceptor_used)
			{
				relay_4_state = false; // disable bill acceptor
				events.push(74);	   // webrelay_control_relay_4
			}
		}

		INFO << "user " << user_num << " reset";
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted";
		return;
	}

	INFO << "ended";

	return;
}

void portalogic::reset_trans(int trans_num)
{
	INFO << "started";

	try
	{
		switch (trans_num)
		{
		case 1:
		{
			trans1.access_code_id = 0;
			trans1.access_number = "";
			trans1.product_type = 0;
			trans1.product_type_sub_type = 0;
			trans1.time = 0;
			trans1.requested_volume = 0;
			trans1.alarm = 0;
			trans1.accumulation = 0;
			trans1.flow_rate = 0;
			trans1.ph = 0;
			trans1.high_level = false;
			trans1.sample_in_progress = false;
			trans1.power_loss_saved = false;
			trans1.cash_payment = false;
			trans1.credit_card_payment = false;
			trans1.manifest_number = "";
			trans1.purchase_rate = 0;
			trans1.purchase_amount = 0;
			trans1.cash_balance = 0;
			trans1.spare1 = 0;
			trans1.spare2 = 0;
			trans1.spare3 = 0;
			trans1.spare4 = 0;
			if (screen_config.nozzle_type_screen_used)
			{
				trans1.spare5 = screen_config.initial_nozzle_type_num;
			}
			else
			{
				trans1.spare5 = 0;
			}
			trans1.spare9 = 0;
			trans1.complete = false;
			trans1.in_progress = false;
			trans1.closing = false;
			trans1.being_closed = false;
			trans1.eport_trans_num = 0;
			trans1.cc_last_4 = "";
			break;
		}
		case 2:
		{
			trans2.access_code_id = 0;
			trans2.access_number = "";
			trans2.product_type = 0;
			trans2.product_type_sub_type = 0;
			trans2.time = 0;
			trans2.requested_volume = 0;
			trans2.alarm = 0;
			trans2.accumulation = 0;
			trans2.flow_rate = 0;
			trans2.ph = 0;
			trans2.high_level = false;
			trans2.sample_in_progress = false;
			trans2.power_loss_saved = false;
			trans2.cash_payment = false;
			trans2.credit_card_payment = false;
			trans2.manifest_number = "";
			trans2.purchase_rate = 0;
			trans2.purchase_amount = 0;
			trans2.cash_balance = 0;
			trans2.spare1 = 0;
			trans2.spare2 = 0;
			trans2.spare3 = 0;
			trans2.spare4 = 0;
			if (screen_config.nozzle_type_screen_used)
			{
				trans2.spare5 = 1;
			}
			else
			{
				trans2.spare5 = 0;
			}
			trans2.spare9 = 0;
			trans2.complete = false;
			trans2.in_progress = false;
			trans2.closing = false;
			trans2.being_closed = false;
			trans2.eport_trans_num = 0;
			trans2.cc_last_4 = "";
			break;
		}
		default:
		{
			ERROR << "user_num unhandled >> trans_num = " << trans_num;
			break;
		}
		}

		// reset simulate flow timer
		if (dispensing_config.simulate_flow)
		{
			boost::timer::cpu_times times = sim_flow_timer.elapsed();
			if (times.wall > 0)
			{
				sim_flow_timer.start(); // resets timer
				sim_flow_timer.stop();
			}
		}

		INFO << "transaction " << trans_num << " reset";
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted";
		return;
	}

	INFO << "ended";

	return;
}
void portalogic::calculate_purchase_amount(int user_num, float target_volume)
{
	INFO << "started";

	try
	{
		// user
		switch (user_num)
		{
		case 1:
		{
			if (user1.bill_per_1000)
			{
				trans1.purchase_amount = ceil(target_volume / 1000) * trans1.purchase_rate;
			}
			else if (user1.bill_per_100)
			{
				trans1.purchase_amount = (ceil(target_volume / 100)) / 10 * trans1.purchase_rate;
			}
			else
			{
				trans1.purchase_amount = floor((trans1.purchase_rate / 1000) * target_volume * 10000) / 10000;
			}
			break;
		}
		case 2:
		{
			if (user2.bill_per_1000)
			{
				trans2.purchase_amount = ceil(target_volume / 1000) * trans2.purchase_rate;
			}
			else if (user1.bill_per_100)
			{
				trans2.purchase_amount = (ceil(target_volume / 100)) / 10 * trans2.purchase_rate;
			}
			else
			{
				trans2.purchase_amount = floor((trans2.purchase_rate / 1000) * target_volume * 10000) / 10000;
			}
			break;
		}
		default:
		{
			ERROR << "user_num unhandled >> user_num = " << user_num;
			break;
		}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		throw -1;
	}

	INFO << "ended";

	return;
}

std::string portalogic::money_format(float val)
{
	try
	{
		std::ostringstream oss;
		oss << std::fixed << std::setfill('0') << std::setprecision(2) << val;
		return oss.str();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		return "";
	}
}

std::string portalogic::mask_acc_number(std::string str)
{
	str.erase(0, 3);	  // erase first three numbers of string
	str.insert(0, "***"); // insert asterisks in front of string
	str.resize(6);		  // make sure string is exactly 6 characters long

	return str;
}

std::vector<std::string> portalogic::delimiter_str_to_svec(std::string delimiter_str, std::string delimiter)
{
	INFO << "started";

	// Source: http://stackoverflow.com/a/1894992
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

void portalogic::insert_alarm_history(int level, std::string description, std::string solution)
{
	/* Levels:
	 * 1: FATAL
	 * 2: ERROR
	 * 3: WARNING
	 * 4: INFORMATION
	 */

	try
	{
		if (!s_mysql_error)
		{
			_mysql_db->InsertAlarmHistory(level, description, solution);
		}
	}
	catch (int error)
	{
		ERROR << "_mysql_db->InsertAlarmHistory(" << level << ", " << description << ", " << solution << ")";
		events.push(502); // mysql_query_error
		return;
	}

	return;
}

std::string portalogic::get_screen_descr(int screen)
{
	std::string descr = "";

	try
	{
		if (screen_config.screen_used)
		{
			// get screen's description for logging
			switch (screen)
			{
				// Matrix Orbital
			/* #region */
			case 1: // enter access number
			{
				descr = "enter access number";
				break;
			}
			case 3: // display current access code volume
			{
				descr = "display current access code volume";
				break;
			}
			case 4: // enter volume needed
			{
				descr = "enter volume needed";
				break;
			}
			case 5: // review purchase
			{
				descr = "review purchase";
				break;
			}
			case 6: // dispensing: ready
			{
				descr = "dispensing: ready";
				break;
			}
			case 7: // dispensing: on
			{
				descr = "dispensing: on";
				break;
			}
			case 8: // dispensing: paused
			{
				descr = "dispensing: paused";
				break;
			}
			case 9: // sale recorded
			{
				descr = "sale recorded";
				break;
			}
			case 10: // receipt done
			{
				descr = "receipt done";
				break;
			}
			case 11: // thank you
			{
				descr = "thank you";
				break;
			}
			case 12: // station closed
			{
				descr = "station closed";
				break;
			}
			case 13: // station fault
			{
				descr = "station fault";
				break;
			}
			case 14: // auth declined
			{
				descr = "auth declined";
				break;
			}
			case 16: // swipe credit card
			{
				descr = "swipe credit card";
				break;
			}
			case 17: // wrong activation code
			{
				descr = "wrong activation code";
				break;
			}
			case 18: // wrong access number
			{
				descr = "wrong access number";
				break;
			}
			case 20: // start screen
			{
				descr = "start screen";
				break;
			}
			case 27: // truck inactive
			{
				descr = "truck inactive";
				break;
			}
			case 28: // requested volume higher than truck's capacity
			{
				descr = "requested volume higher than truck's capacity";
				break;
			}
			case 30: // account inactive
			{
				descr = "account inactive";
				break;
			}
			case 31: // bill pay debit account: insufficient balance
			{
				descr = "bill pay debit account: insufficient balance";
				break;
			}
			case 38: // credit card authorizing
			{
				descr = "credit card authorizing";
				break;
			}
			case 41: // swipe prox screen
			{
				descr = "swipe prox screen";
				break;
			}
			case 43: // matrix orbital setup
			{
				descr = "matrix orbital setup";
				break;
			}
			case 44: // matrix orbital setup - brightness
			{
				descr = "matrix orbital setup - brightness";
				break;
			}
			case 45: // matrix orbital setup - contrast
			{
				descr = "matrix orbital setup - contrast";
				break;
			}
			case 46: // enter access number PIN
			{
				descr = "enter access number PIN";
				break;
			}
			case 47: // wrong access number PIN
			{
				descr = "wrong access number PIN";
				break;
			}
			case 48: // inactive access number
			{
				descr = "inactive access number";
				break;
			}
			case 49: // credit card timeout
			{
				descr = "credit card timeout";
				break;
			}
			case 50: // add coins
			{
				descr = "add coins";
				break;
			}
			case 51: // insufficient station volume
			{
				descr = "insufficient station volume";
				break;
			}
			case 52: // insufficient customer volume
			{
				descr = "insufficient customer volume";
				break;
			}
			case 53: // add cash
			{
				descr = "add cash";
				break;
			}
			case 58: // payment method
			{
				descr = "payment method";
				break;
			}
			case 59: // auto/manual fill
			{
				descr = "auto/manual fill";
				break;
			}
			case 60: // nozzle type
			{
				descr = "nozzle type";
				break;
			}
			case 61: // stop key help
			{
				descr = "stop key help";
				break;
			}
			case 62: // enter key help
			{
				descr = "enter key help";
				break;
			}
			case 63: // sel key help
			{
				descr = "sel key help";
				break;
			}
			case 64: // review help
			{
				descr = "review help";
				break;
			}
			case 65: // ready help
			{
				descr = "ready help";
				break;
			}
			case 66: // matrix orbital setup - network
			{
				descr = "matrix orbital setup - network";
				break;
			}
			case 67: // please wait
			{
				descr = "please wait";
				break;
			}
			/* #endregion */
			// Node App
			/* #region */
			case 100: // home screen
			{
				descr = "home screen";
				break;
			}
			case 101: // select language screen
			{
				descr = "select language screen";
				break;
			}
			case 102: // swipe proximity card screen
			{
				descr = "swipe proximity card screen";
				break;
			}
			case 103: // enter truck number screen
			{
				descr = "enter truck number screen";
				break;
			}
			case 104: // enter pin screen
			{
				descr = "enter pin screen";
				break;
			}
			case 105: // select product type screen
			{
				descr = "select product type screen";
				break;
			}
			case 106: // enter manifest screen
			{
				descr = "enter manifest screen";
				break;
			}
			case 107: // add waste generator pickup screen
			{
				descr = "add waste generator pickup screen";
				break;
			}
			case 108: // add pickup screen
			{
				descr = "add pickup screen";
				break;
			}
			case 109: // edit pickup screen
			{
				descr = "edit pickup screen";
				break;
			}
			case 110: // manifest details screen
			{
				descr = "manifest details screen";
				break;
			}
			case 111: // select single pickup screen
			{
				descr = "select single pickup screen";
				break;
			}
			case 112: // confirm single pickup screen
			{
				descr = "confirm single pickup screen";
				break;
			}
			case 113: // dispensing screen
			{
				descr = "dispensing screen";
				break;
			}
			case 114: // print receipt screen
			{
				descr = "print receipt screen - yes/no";
				break;
			}
			case 115: // thank you
			{
				descr = "thank you screen";
				break;
			}
			case 116: // station hardware fault screen
			{
				descr = "station hardware fault screen";
				break;
			}
			case 117: // station closed screen
			{
				descr = "station closed screen";
				break;
			}
			case 118: // display truck volume screen
			{
				descr = "display truck volume screen";
				break;
			}
			case 119: // enter volume screen
			{
				descr = "enter volume screen";
				break;
			}
			case 120: // scan barcode screen
			{
				descr = "scan barcode screen";
				break;
			}
			case 121: // manifest details keypad screen
			{
				descr = "manifest details keypad screen";
				break;
			}
			case 122: // administrator screen
			{
				descr = "administrator screen";
				break;
			}
			case 123: // enter account number screen
			{
				descr = "enter account number screen";
				break;
			}
			case 124: // account volume screen
			{
				descr = "account volume screen";
				break;
			}
			case 125: // credit card transaction screen
			{
				descr = "credit card transaction screen";
				break;
			}
			case 126: // select login type screen
			{
				descr = "select login type screen";
				break;
			}
			case 127: // enter waste generator volume screen
			{
				descr = "enter waste generator volume screen";
				break;
			}
			case 128: // field entry screen
			{
				descr = "field entry screen";
				break;
			}
			case 129: // confirm screen
			{
				descr = "confirm screen";
				break;
			}
			case 130: // enter order spare1 screen
			{
				descr = "enter order spare1 screen";
				break;
			}
			case 131: // network screen
			{
				descr = "network screen";
				break;
			}
			case 132: // please wait screen
			{
				descr = "please wait screen";
				break;
			}
			case 133: // enter order spare12 screen
			{
				descr = "enter order spare12 screen";
				break;
			}
			case 134: // enter order spare13 screen
			{
				descr = "enter order spare13 screen";
				break;
			}
			case 135: // enter order spare14 screen
			{
				descr = "enter order spare14 screen";
				break;
			}
			case 136: // confirm dispensing screen
			{
				descr = "confirm dispensing screen";
				break;
			}
			case 137: // enter order spare1 screen
			{
				descr = "enter order spare1 screen";
				break;
			}
			case 138: // enter order spare2 screen
			{
				descr = "enter order spare2 screen";
				break;
			}
			case 139: // enter order spare3 screen
			{
				descr = "enter order spare3 screen";
				break;
			}
			case 140: // enter order spare4 screen
			{
				descr = "enter order spare4 screen";
				break;
			}
			case 141: // enter order spare5 screen
			{
				descr = "enter order spare5 screen";
				break;
			}
			case 142: // tank flush screen
			{
				descr = "tank flush - yes/no screen";
				break;
			}
			case 143: // countdown
			{
				descr = "countdown";
				break;
			}
			/* #endregion */
			// PLC / OIU
			/* #region */
			case 201: // system starting screen
			{
				descr = "system starting screen";
				break;
			}
			case 202: // swipe access card
			{
				descr = "swipe access card";
				break;
			}
			case 203: // select waste type
			{
				descr = "select waste type";
				break;
			}
			case 204: // enter waste generator ID
			{
				descr = "enter waste generator ID";
				break;
			}
			case 205: // dispensing
			{
				descr = "dispensing";
				break;
			}
			case 206: // thank you
			{
				descr = "thank you";
				break;
			}
			case 207: // truck inactive
			{
				descr = "truck inactive";
				break;
			}
			case 208: // station fault
			{
				descr = "station fault";
				break;
			}
			/* #endregion */
			default:
			{
				ERROR << "screen unhandled >> screen = " << screen;
				break;
			}
			}
		}
	}
	catch (int error)
	{
		ERROR << "error = " << error << "; screen = " << screen;
		events.push(522); // mo_lvk204_error
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
	}

	return descr;
}

void portalogic::update_system_status(void)
{
	bool cond_1 = true, cond_2 = true, cond_3 = true, cond_4 = true, cond_5 = true, cond_6 = true, cond_7 = true, cond_8 = true, cond_9 = true, cond_10 = true;
	bool cond_11 = true, cond_12 = true, cond_13 = true, cond_14 = true, cond_15 = true;

	// check condition variables
	if (keypad_config.used && s_keypad_error)
	{
		cond_1 = false;
	}
	if (prox_card_config.used && s_prox_card_error)
	{
		cond_2 = false;
	}
	if (plc_config.used && s_plc_error)
	{
		cond_3 = false;
	}
	if (mysql_config.used && s_mysql_error)
	{
		cond_4 = false;
	}
	if (barcode_reader_config.used && s_barcode_reader_error)
	{
		cond_5 = false;
	}
	if (webrelay_config.used && s_webrelay_modbus_error)
	{
		cond_6 = false;
	}
	if (eport_config.used && s_eport_error)
	{
		cond_7 = false;
	}
	if (mo_lvk204_25_config.used && s_mo_lvk204_25_error)
	{
		cond_8 = false;
	}
	if (eth_socket_config.used && s_eth_socket_error)
	{
		cond_10 = false;
	}
	if (restclient_config.used && s_restclient_error)
	{
		cond_11 = false;
	}
	if (websocket_config.used && s_websocket_error)
	{
		cond_12 = false;
	}
	if (sampler_config.used && s_sampler_error)
	{
		cond_13 = false;
	}
	if (modbus_plc_config.used && s_plc_error)
	{
		cond_14 = false;
	}
	if (webrelay_config.ups_used && !ups_ac_ok)
	{
		cond_15 = false;
	}

	// set station_ok
	if (cond_1 && cond_2 && cond_3 && cond_4 && cond_5 && cond_6 && cond_7 && cond_8 && cond_9 && cond_10 && cond_11 && cond_12 && cond_13 && cond_14 && cond_15)
	{
		station_ok = true;
	}
	else
	{
		station_ok = false;
	}

	return;
}

void portalogic::exe_controller_command(int command)
{
	bool debug = false;

	if (debug)
		INFO << "started";

	std::string var;

	try
	{
		switch (command)
		{
		case CONTR_START_TRANS_1: // 1
		{
			INFO << "CONTR_START_TRANS_1";
			trans1.in_progress = true;
			flow_restarted = false;
			alarm_code = 0;
			if (plc_config.used)
			{
				events.push(91); // ab_plc_start_trans1
				events.push(97); // ab_plc_read_flow_acc
			}
			else if (webrelay_config.used)
			{
				events.push(68);												 // webrelay_reset_flow_acc
				boost::this_thread::sleep(boost::posix_time::milliseconds(500)); // wait for counter to be reset
				pump_state = true;
				events.push(67); // webrelay_control_pump
				events.push(69); // webrelay_read_flow_acc
				if (webrelay_config.x410_used || !webrelay_config.mcp_used)
				{
					events.push(72); // webrelay_read_input_1 (water stop)
				}
			}
			else if (modbus_plc_config.used)
			{
				events.push(111); // modbus_plc_start_flow
				events.push(113); // modbus_plc_read_flow_acc
			}
			else
			{
				ERROR << "controller type not handled";
			}
			if (!plc_config.used)
				events.push(910); // check_no_flow_logoff
			break;
		}
		case CONTR_START_TRANS_2: // 8
		{
			INFO << "CONTR_START_TRANS_2";
			trans2.in_progress = true;
			flow_restarted = false;
			alarm_code = 0;
			if (plc_config.used)
			{
				events.push(98); // ab_plc_start_trans2
				events.push(97); // ab_plc_read_flow_acc
			}
			else
			{
				ERROR << "controller type not handled";
			}
			if (!plc_config.used)
				events.push(910); // check_no_flow_logoff
			break;
		}
		case CONTR_PAUSE_FLOW: // 2
		{
			INFO << "CONTR_PAUSE_FLOW";
			if (plc_config.used)
			{
				events.push(92); // ab_plc_pause_flow
			}
			else if (webrelay_config.used)
			{
				pump_state = false;
				events.push(67); // webrelay_control_pump
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_STOP_FLOW: // 3
		{
			INFO << "CONTR_STOP_FLOW";
			if (plc_config.used)
			{
				if (thr_ev_97.get())
					thr_ev_97->interrupt(); // ab_plc_read_flow_acc
				events.push(93);			// ab_plc_stop_flow
			}
			else if (webrelay_config.used)
			{
				if (thr_ev_69.get())
					thr_ev_69->interrupt(); // webrelay_read_flow_acc
				if (thr_ev_72.get())
					thr_ev_72->interrupt(); // webrelay_read_input_1
				pump_state = false;
				events.push(67); // webrelay_control_pump
			}
			else if (modbus_plc_config.used)
			{
				if (thr_ev_113.get())
					thr_ev_113->interrupt(); // modbus_plc_read_flow_acc
				events.push(114);			 // modbus_plc_stop_flow
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_UPDATE_STATION_STATUS: // 4
		{
			INFO << "CONTR_UPDATE_STATION_STATUS";
			if (plc_config.used)
			{
				events.push(94); // ab_plc_update_station_status
			}
			else if (modbus_plc_config.used)
			{
				events.push(125); // modbus_plc_update_station_status
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_PULSE_OUTPUT_1: // 5
		{
			INFO << "CONTR_PULSE_OUTPUT_1";
			if (plc_config.used)
			{
				events.push(103); // ab_plc_output_1
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_WRITE_DB_PARAMS: // 6
		{
			INFO << "CONTR_WRITE_DB_PARAMS";
			if (plc_config.used)
			{
				events.push(96); // ab_plc_write_db_params
			}
			else if (modbus_plc_config.used)
			{
				events.push(112); // modbus_plc_write_db_params
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_RESTART_FLOW: // 7
		{
			if (station_type == WATER)
			{
				INFO << "CONTR_RESTART_FLOW";
				flow_restarted = true;
				if (plc_config.used)
				{
					events.push(91); // ab_plc_start_trans1
				}
				else if (webrelay_config.used)
				{
					pump_state = true;
					events.push(67); // webrelay_control_pump
				}
				else
				{
					ERROR << "controller type not handled";
				}
			}
			else
			{
				ERROR << "station_type unhandled; station_type = " << station_type;
			}
			break;
		}
		case CONTR_READ_STATUS: // 9
		{
			INFO << "CONTR_READ_STATUS";
			if (plc_config.used)
			{
				events.push(99); // ab_plc_read_controller_ok
			}
			else if (modbus_plc_config.used)
			{
				events.push(115); // modbus_plc_read_controller_ok
			}
			else if (webrelay_config.used)
			{
				events.push(70); // webrelay_read_status
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_DRAIN_VALVE: // 11
		{
			INFO << "CONTR_DRAIN_VALVE";
			if (enable_drain_valve || dispensing_config.flush_valve_used)
			{
				if (webrelay_config.used)
				{
					events.push(66); // webrelay_station_in_use
				}
				else
				{
					ERROR << "controller type not handled";
				}
			}
			break;
		}
		case CONTR_WRITE_HEART_BEAT: // 12
		{
			INFO << "CONTR_WRITE_HEART_BEAT";
			if (plc_config.used)
			{
				events.push(100); // ab_plc_write_heart_beat
			}
			else if (modbus_plc_config.used)
			{
				events.push(116); // modbus_plc_write_heart_beat
			}
			else if (webrelay_config.used)
			{
				// do nothing
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_CLOSE_TRANS_1: // 16
		{
			INFO << "CONTR_CLOSE_TRANS_1";
			if ((trans1.in_progress && !trans1.being_closed) && !s_plc_error && !s_webrelay_modbus_error)
			{
				// set status
				trans1.being_closed = true;

				if (plc_config.used)
				{
					// stop reading flow
					if (plc_config.fill_points_used)
					{
						if (!trans2.in_progress)
						{
							if (thr_ev_913.get())
								thr_ev_913->interrupt(); // update_app_flow
							if (thr_ev_97.get())
								thr_ev_97->interrupt(); // ab_plc_read_flow_acc
						}
					}
					else
					{
						if (thr_ev_97.get())
							thr_ev_97->interrupt(); // ab_plc_read_flow_acc
					}

					// close transaction
					events.push(102); // ab_plc_close_trans1
				}
				else if (webrelay_config.used)
				{
					if (thr_ev_69.get())
						thr_ev_69->interrupt(); // webrelay_read_flow_acc
					if (thr_ev_72.get())
						thr_ev_72->interrupt(); // webrelay_read_input_1
					events.push(71);			// webrelay_close_trans
				}
				else if (modbus_plc_config.used)
				{
					if (thr_ev_113.get())
						thr_ev_113->interrupt(); // modbus_plc_read_flow_acc
					events.push(117);			 // modbus_plc_close_trans
				}
				else
				{
					ERROR << "controller type not handled";
				}
			}
			else
			{
				INFO << "CONTR_CLOSE_TRANS_1 >> do not close transaction; trans1.in_progress = " << trans1.in_progress << "; trans1.being_closed = " << trans1.being_closed << "; trans2.in_progress = " << trans2.in_progress << "; trans2.being_closed = " << trans2.being_closed << "; s_plc_error = " << s_plc_error << "; s_webrelay_modbus_error = " << s_webrelay_modbus_error;
			}
			break;
		}
		case CONTR_CLOSE_TRANS_2: // 20
		{
			INFO << "CONTR_CLOSE_TRANS_2";
			if ((trans2.in_progress && !trans2.being_closed) && !s_plc_error && !s_webrelay_modbus_error)
			{
				// set status
				trans2.being_closed = true;

				if (plc_config.used)
				{
					// stop reading flow
					if (plc_config.fill_points_used)
					{
						if (!trans1.in_progress)
						{
							if (thr_ev_913.get())
								thr_ev_913->interrupt(); // update_app_flow
							if (thr_ev_97.get())
								thr_ev_97->interrupt(); // ab_plc_read_flow_acc
						}
					}
					else
					{
						if (thr_ev_97.get())
							thr_ev_97->interrupt(); // ab_plc_read_flow_acc
					}

					// close transaction
					events.push(104); // ab_plc_close_trans2
				}
				else if (webrelay_config.used)
				{
					if (thr_ev_69.get())
						thr_ev_69->interrupt(); // webrelay_read_flow_acc
					if (thr_ev_72.get())
						thr_ev_72->interrupt(); // webrelay_read_input_1
					events.push(71);			// webrelay_close_trans
				}
				else if (modbus_plc_config.used)
				{
					if (thr_ev_113.get())
						thr_ev_113->interrupt(); // modbus_plc_read_flow_acc
					events.push(117);			 // modbus_plc_close_trans
				}
				else
				{
					ERROR << "controller type not handled";
				}
			}
			else
			{
				INFO << "CONTR_CLOSE_TRANS_1 >> do not close transaction; trans1.in_progress = " << trans1.in_progress << "; trans1.being_closed = " << trans1.being_closed << "; trans2.in_progress = " << trans2.in_progress << "; trans2.being_closed = " << trans2.being_closed << "; s_plc_error = " << s_plc_error << "; s_webrelay_modbus_error = " << s_webrelay_modbus_error;
			}
			break;
		}
		case CONTR_SAMPLER_FULL: // 17
		{
			INFO << "CONTR_SAMPLER_FULL";
			if (modbus_plc_config.used)
			{
				events.push(120); // modbus_plc_sampler_full
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_SAMPLER_FAULT: // 18
		{
			INFO << "CONTR_SAMPLER_FAULT";
			if (modbus_plc_config.used)
			{
				events.push(121); // modbus_plc_sampler_fault
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_SAMPLER_FAULT_RESET: // 19
		{
			INFO << "CONTR_SAMPLER_FAULT_RESET";
			if (modbus_plc_config.used)
			{
				events.push(122); // modbus_plc_reset_sampler
			}
			else if (plc_config.used)
			{
				events.push(95); // ab_plc_reset_sampler
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_READ_ORDER_SAVED: // 22
		{
			INFO << "CONTR_READ_ORDER_SAVED";
			if (plc_config.used)
			{
				events.push(101); // ab_plc_read_order_saved
			}
			else if (modbus_plc_config.used && !plc_config.custom_scada_used)
			{
				events.push(118); // modbus_plc_read_order_saved
			}
			else if (webrelay_config.used && !plc_config.custom_scada_used)
			{
				// do nothing
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_ENABLE_BYPASS_MODE: // 23
		{
			INFO << "CONTR_ENABLE_BYPASS_MODE";
			if (modbus_plc_config.used)
			{
				events.push(123); // modbus_plc_enable_bypass_mode
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		case CONTR_DISABLE_BYPASS_MODE: // 24
		{
			INFO << "CONTR_DISABLE_BYPASS_MODE";
			if (modbus_plc_config.used)
			{
				events.push(124); // modbus_plc_disable_bypass_mode
			}
			else
			{
				ERROR << "controller type not handled";
			}
			break;
		}
		default:
		{
			ERROR << "command unhandled = " << command;
			break;
		}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}

	if (debug)
		INFO << "ended";

	return;
}

void portalogic::event_dispatcher(void)
{
	INFO << "started";

	int event_element = 0;

	try
	{
	loop:

		// wait for an event
		for (;;)
		{
			if (events.pop(event_element))
				break; // returns true if the queue is not empty
			boost::this_thread::sleep(boost::posix_time::milliseconds(100));
		}
		INFO << "event_element = " << event_element << "; screen = " << screen << " (" << get_screen_descr(screen) << ")";
		;
		update_system_status();

		// dispatch event handler
		switch (event_element)
		{
		/*************************** Tasks ***************************/

		// Database Tasks
		case 22: // check_station_status
		{
			if (!s_mysql_error && mysql_config.used)
			{
				if (thr_ev_22.get())
					thr_ev_22->interrupt();
				thr_ev_22.reset(new boost::thread(boost::bind(&portalogic::check_station_status, this)));
			}
			else
			{
				WARNING << "check_station_status >> not launched";
			}
			break;
		}
		case 27: // update_from_app
		{
			if (!s_mysql_error && mysql_config.used)
			{
				if (thr_ev_27.get())
					thr_ev_27->interrupt();
				thr_ev_27.reset(new boost::thread(boost::bind(&portalogic::update_from_app, this)));
			}
			else
			{
				WARNING << "update_from_app >> not launched";
			}
			break;
		}

		/*************************** Hardware ***************************/

// Printer
#ifdef PRINTER_USED
		case 41: // print_order_receipt
		{
			if (printer_config.used && !s_printer_error)
			{
				if (thr_ev_41.get())
					thr_ev_41->interrupt();
				thr_ev_41.reset(new boost::thread(boost::bind(&portalogic::print_order_receipt, this)));
			}
			else
			{
				WARNING << "print_order_receipt >> not launched";
			}
			break;
		}
		case 42: // print_last_truck_receipt
		{
			if (printer_config.used && !s_printer_error)
			{
				if (thr_ev_42.get())
					thr_ev_42->interrupt();
				thr_ev_42.reset(new boost::thread(boost::bind(&portalogic::print_last_truck_receipt, this)));
			}
			else
			{
				WARNING << "print_last_truck_receipt >> not launched";
			}
			break;
		}
		case 46: // get_printer_status
		{
			if (printer_config.used && !s_printer_error)
			{
				if (thr_ev_46.get())
					thr_ev_46->interrupt();
				thr_ev_46.reset(new boost::thread(boost::bind(&portalogic::get_printer_status, this)));
			}
			else
			{
				WARNING << "get_printer_status >> not launched";
			}
			break;
		}
		case 47: // print_receipt_trans1
		{
			if (printer_config.used && !s_printer_error)
			{
				if (thr_ev_47.get())
					thr_ev_47->interrupt();
				thr_ev_47.reset(new boost::thread(boost::bind(&portalogic::print_receipt_trans1, this)));
			}
			else
			{
				WARNING << "print_receipt_trans1 >> not launched";
			}
			break;
		}
		case 48: // print_receipt_trans2
		{
			if (printer_config.used && !s_printer_error)
			{
				if (thr_ev_47.get())
					thr_ev_47->interrupt();
				thr_ev_47.reset(new boost::thread(boost::bind(&portalogic::print_receipt_trans2, this)));
			}
			else
			{
				WARNING << "print_receipt_trans2 >> not launched";
			}
			break;
		}
#endif

// ePort
#ifdef EPORT_USED
		case 51: // eport_wait_for_card_swipe
		{
			if (eport_config.used)
			{
				if (thr_ev_51.get())
					thr_ev_51->interrupt();
				thr_ev_51.reset(new boost::thread(boost::bind(&portalogic::eport_wait_for_card_swipe, this)));
			}
			else
			{
				WARNING << "eport_wait_for_card_swipe >> not launched";
			}
			break;
		}
		case 52: // eport_process_transaction
		{
			if (eport_config.used)
			{
				if (thr_ev_52.get())
					thr_ev_52->interrupt();
				thr_ev_52.reset(new boost::thread(boost::bind(&portalogic::eport_process_transaction, this)));
			}
			else
			{
				WARNING << "eport_process_transaction >> not launched";
			}
			break;
		}
		case 53: // get_eport_status
		{
			if (eport_config.used)
			{
				if (thr_ev_53.get())
					thr_ev_53->interrupt();
				thr_ev_53.reset(new boost::thread(boost::bind(&portalogic::get_eport_status, this)));
			}
			else
			{
				WARNING << "get_eport_status >> not launched";
			}
			break;
		}
#endif

// WebRelay
#ifdef MODBUS_USED
		case 66: // webrelay_station_in_use
		{
			if (!s_webrelay_modbus_error && webrelay_config.used && (enable_drain_valve || dispensing_config.flush_valve_used))
			{
				if (thr_ev_66.get())
					thr_ev_66->interrupt();
				thr_ev_66.reset(new boost::thread(boost::bind(&portalogic::webrelay_station_in_use, this)));
			}
			else
			{
				WARNING << "webrelay_station_in_use >> not launched";
			}
			break;
		}
		case 67: // webrelay_control_pump
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_67.get())
					thr_ev_67->interrupt();
				thr_ev_67.reset(new boost::thread(boost::bind(&portalogic::webrelay_control_pump, this)));
			}
			else
			{
				WARNING << "webrelay_control_pump >> not launched";
			}
			break;
		}
		case 68: // webrelay_reset_flow_acc
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_68.get())
					thr_ev_68->interrupt();
				thr_ev_68.reset(new boost::thread(boost::bind(&portalogic::webrelay_reset_flow_acc, this)));
			}
			else
			{
				WARNING << "webrelay_reset_flow_acc >> not launched";
			}
			break;
		}
		case 69: // webrelay_read_flow_acc
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_69.get())
					thr_ev_69->interrupt();
				thr_ev_69.reset(new boost::thread(boost::bind(&portalogic::webrelay_read_flow_acc, this)));
			}
			else
			{
				WARNING << "webrelay_read_flow_acc >> not launched";
			}
			break;
		}
		case 70: // webrelay_read_status
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_70.get())
					thr_ev_70->interrupt();
				thr_ev_70.reset(new boost::thread(boost::bind(&portalogic::webrelay_read_status, this)));
			}
			else
			{
				WARNING << "webrelay_read_status >> not launched";
			}
			break;
		}
		case 71: // webrelay_close_trans
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_71.get())
					thr_ev_71->interrupt();
				thr_ev_71.reset(new boost::thread(boost::bind(&portalogic::webrelay_close_trans, this)));
			}
			else
			{
				WARNING << "webrelay_close_trans >> not launched";
			}
			break;
		}
		case 72: // webrelay_read_input_1
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_72.get())
					thr_ev_72->interrupt();
				thr_ev_72.reset(new boost::thread(boost::bind(&portalogic::webrelay_read_input_1, this)));
			}
			else
			{
				WARNING << "webrelay_read_input_1 >> not launched";
			}
			break;
		}
		case 73: // webrelay_read_input_4
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_73.get())
					thr_ev_73->interrupt();
				thr_ev_73.reset(new boost::thread(boost::bind(&portalogic::webrelay_read_input_4, this)));
			}
			else
			{
				WARNING << "webrelay_read_input_4 >> not launched";
			}
			break;
		}
		case 74: // webrelay_control_relay_4
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_74.get())
					thr_ev_74->interrupt();
				thr_ev_74.reset(new boost::thread(boost::bind(&portalogic::webrelay_control_relay_4, this)));
			}
			else
			{
				WARNING << "webrelay_control_relay_4 >> not launched";
			}
			break;
		}
		case 75: // webrelay_read_input_5
		{
			if (!s_webrelay_modbus_error && webrelay_config.used)
			{
				if (thr_ev_75.get())
					thr_ev_75->interrupt();
				thr_ev_75.reset(new boost::thread(boost::bind(&portalogic::webrelay_read_input_5, this)));
			}
			else
			{
				WARNING << "webrelay_read_input_5 >> not launched";
			}
			break;
		}

#endif

// Allen-Bradley PLC
#ifdef PLCTAG_USED
		case 91: // ab_plc_start_trans1
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_91.get())
					thr_ev_91->interrupt();
				thr_ev_91.reset(new boost::thread(boost::bind(&portalogic::ab_plc_start_trans1, this)));
			}
			else
			{
				WARNING << "ab_plc_start_trans1 >> not launched";
			}
			break;
		}
		case 92: // ab_plc_pause_flow
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_92.get())
					thr_ev_92->interrupt();
				thr_ev_92.reset(new boost::thread(boost::bind(&portalogic::ab_plc_pause_flow, this)));
			}
			else
			{
				WARNING << "ab_plc_pause_flow >> not launched";
			}
			break;
		}
		case 93: // ab_plc_stop_flow
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_93.get())
					thr_ev_93->interrupt();
				thr_ev_93.reset(new boost::thread(boost::bind(&portalogic::ab_plc_stop_flow, this)));
			}
			else
			{
				WARNING << "ab_plc_stop_flow >> not launched";
			}
			break;
		}
		case 94: // ab_plc_update_station_status
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_94.get())
					thr_ev_94->interrupt();
				thr_ev_94.reset(new boost::thread(boost::bind(&portalogic::ab_plc_update_station_status, this)));
			}
			else
			{
				WARNING << "ab_plc_update_station_status >> not launched";
			}
			break;
		}
		case 95: // ab_plc_reset_sampler
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_95.get())
					thr_ev_95->interrupt();
				thr_ev_95.reset(new boost::thread(boost::bind(&portalogic::ab_plc_reset_sampler, this)));
			}
			else
			{
				WARNING << "ab_plc_reset_sampler >> not launched";
			}
			break;
		}
		case 96: // ab_plc_write_db_params
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_96.get())
					thr_ev_96->interrupt();
				thr_ev_96.reset(new boost::thread(boost::bind(&portalogic::ab_plc_write_db_params, this)));
			}
			else
			{
				WARNING << "ab_plc_write_db_params >> not launched";
			}
			break;
		}
		case 97: // ab_plc_read_flow_acc
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_97.get())
					thr_ev_97->interrupt();
				thr_ev_97.reset(new boost::thread(boost::bind(&portalogic::ab_plc_read_flow_acc, this)));
			}
			else
			{
				WARNING << "ab_plc_read_flow_acc >> not launched";
			}
			break;
		}
		case 98: // ab_plc_start_trans2
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_98.get())
					thr_ev_98->interrupt();
				thr_ev_98.reset(new boost::thread(boost::bind(&portalogic::ab_plc_start_trans2, this)));
			}
			else
			{
				WARNING << "ab_plc_start_trans2 >> not launched";
			}
			break;
		}
		case 99: // ab_plc_read_controller_ok
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_99.get())
					thr_ev_99->interrupt();
				thr_ev_99.reset(new boost::thread(boost::bind(&portalogic::ab_plc_read_controller_ok, this)));
			}
			else
			{
				WARNING << "ab_plc_read_controller_ok >> not launched";
			}
			break;
		}
		case 100: // ab_plc_write_heart_beat
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_100.get())
					thr_ev_100->interrupt();
				thr_ev_100.reset(new boost::thread(boost::bind(&portalogic::ab_plc_write_heart_beat, this)));
			}
			else
			{
				WARNING << "ab_plc_write_heart_beat >> not launched";
			}
			break;
		}
		case 101: // ab_plc_read_order_saved
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_101.get())
					thr_ev_101->interrupt();
				thr_ev_101.reset(new boost::thread(boost::bind(&portalogic::ab_plc_read_order_saved, this)));
			}
			else
			{
				WARNING << "ab_plc_read_order_saved >> not launched";
			}
			break;
		}
		case 102: // ab_plc_close_trans1
		{
			if (plc_config.used)
			{
				if (thr_ev_102.get())
					thr_ev_102->interrupt();
				thr_ev_102.reset(new boost::thread(boost::bind(&portalogic::ab_plc_close_trans1, this)));
			}
			else
			{
				WARNING << "ab_plc_close_trans1 >> not launched";
			}
			break;
		}
		case 103: // ab_plc_output_1
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_103.get())
					thr_ev_103->interrupt();
				thr_ev_103.reset(new boost::thread(boost::bind(&portalogic::ab_plc_output_1, this)));
			}
			else
			{
				WARNING << "ab_plc_output_1 >> not launched";
			}
			break;
		}
		case 104: // ab_plc_close_trans2
		{
			if (!s_plc_error && plc_config.used)
			{
				if (thr_ev_104.get())
					thr_ev_104->interrupt();
				thr_ev_104.reset(new boost::thread(boost::bind(&portalogic::ab_plc_close_trans2, this)));
			}
			else
			{
				WARNING << "ab_plc_close_trans2 >> not launched";
			}
			break;
		}
#endif

// Sampler
#ifdef SAMPLER_USED
		case 106: // initialize_sampler
		{
			if (sampler_config.used && !s_eport_error)
			{
				if (thr_ev_106.get())
					thr_ev_106->interrupt();
				thr_ev_106.reset(new boost::thread(boost::bind(&portalogic::initialize_sampler, this)));
			}
			else
			{
				WARNING << "initialize_sampler >> not launched";
			}
			break;
		}
		case 107: // take_sample
		{
			if (sampler_config.used && !s_eport_error)
			{
				if (thr_ev_107.get())
					thr_ev_107->interrupt();
				thr_ev_107.reset(new boost::thread(boost::bind(&portalogic::take_sample, this)));
			}
			else
			{
				WARNING << "take_sample >> not launched";
			}
			break;
		}
		case 108: // get_sampler_status
		{
			if (sampler_config.used && !s_eport_error)
			{
				if (thr_ev_108.get())
					thr_ev_108->interrupt();
				thr_ev_108.reset(new boost::thread(boost::bind(&portalogic::get_sampler_status, this)));
			}
			else
			{
				WARNING << "get_sampler_status >> not launched";
			}
			break;
		}
#endif

// Modbus PLC
#ifdef MODBUS_USED
		case 111: // modbus_plc_start_flow
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_111.get())
					thr_ev_111->interrupt();
				thr_ev_111.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_start_flow, this)));
			}
			else
			{
				WARNING << "modbus_plc_start_flow >> not launched";
			}
			break;
		}
		case 112: // modbus_plc_write_db_params
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_112.get())
					thr_ev_112->interrupt();
				thr_ev_112.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_write_db_params, this)));
			}
			else
			{
				WARNING << "modbus_plc_write_db_params >> not launched";
			}
			break;
		}
		case 113: // modbus_plc_read_flow_acc
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_113.get())
					thr_ev_113->interrupt();
				thr_ev_113.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_read_flow_acc, this)));
			}
			else
			{
				WARNING << "modbus_plc_read_flow_acc >> not launched";
			}
			break;
		}
		case 114: // modbus_plc_stop_flow
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_114.get())
					thr_ev_114->interrupt();
				thr_ev_114.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_stop_flow, this)));
			}
			else
			{
				WARNING << "modbus_plc_stop_flow >> not launched";
			}
			break;
		}
		case 115: // modbus_plc_read_controller_ok
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_115.get())
					thr_ev_115->interrupt();
				thr_ev_115.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_read_controller_ok, this)));
			}
			else
			{
				WARNING << "modbus_plc_read_controller_ok >> not launched";
			}
			break;
		}
		case 116: // modbus_plc_write_heart_beat
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_116.get())
					thr_ev_116->interrupt();
				thr_ev_116.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_write_heart_beat, this)));
			}
			else
			{
				WARNING << "modbus_plc_write_heart_beat >> not launched";
			}
			break;
		}
		case 117: // modbus_plc_close_trans
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_117.get())
					thr_ev_117->interrupt();
				thr_ev_117.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_close_trans, this)));
			}
			else
			{
				WARNING << "modbus_plc_close_trans >> not launched";
			}
			break;
		}
		case 118: // modbus_plc_read_order_saved
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_118.get())
					thr_ev_118->interrupt();
				thr_ev_118.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_read_order_saved, this)));
			}
			else
			{
				WARNING << "modbus_plc_read_order_saved >> not launched";
			}
			break;
		}
		case 119: // modbus_plc_get_scada_dispensing_status
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_119.get())
					thr_ev_119->interrupt();
				thr_ev_119.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_get_scada_dispensing_status, this)));
			}
			else
			{
				WARNING << "modbus_plc_get_scada_dispensing_status >> not launched";
			}
			break;
		}
		case 120: // modbus_plc_sampler_full
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_120.get())
					thr_ev_120->interrupt();
				thr_ev_120.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_sampler_full, this)));
			}
			else
			{
				WARNING << "modbus_plc_sampler_full >> not launched";
			}
			break;
		}
		case 121: // modbus_plc_sampler_fault
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_121.get())
					thr_ev_121->interrupt();
				thr_ev_121.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_sampler_fault, this)));
			}
			else
			{
				WARNING << "modbus_plc_sampler_fault >> not launched";
			}
			break;
		}
		case 122: // modbus_plc_reset_sampler
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_122.get())
					thr_ev_122->interrupt();
				thr_ev_122.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_reset_sampler, this)));
			}
			else
			{
				WARNING << "modbus_plc_reset_sampler >> not launched";
			}
			break;
		}
		case 123: // modbus_plc_enable_bypass_mode
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_123.get())
					thr_ev_123->interrupt();
				thr_ev_123.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_enable_bypass_mode, this)));
			}
			else
			{
				WARNING << "modbus_plc_enable_bypass_mode >> not launched";
			}
			break;
		}
		case 124: // modbus_plc_disable_bypass_mode
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_124.get())
					thr_ev_124->interrupt();
				thr_ev_124.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_disable_bypass_mode, this)));
			}
			else
			{
				WARNING << "modbus_plc_disable_bypass_mode >> not launched";
			}
			break;
		}
		case 125: // modbus_plc_update_station_status
		{
			if (!s_plc_error && modbus_plc_config.used)
			{
				if (thr_ev_125.get())
					thr_ev_125->interrupt();
				thr_ev_125.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_update_station_status, this)));
			}
			else
			{
				WARNING << "modbus_plc_update_station_status >> not launched";
			}
			break;
		}
#endif

// Restclient
#ifdef RESTCLIENT_USED
		case 136: // restclient_get_data
		{
			if (restclient_config.used)
			{
				if (!s_restclient_error)
				{
					if (thr_ev_136.get())
						thr_ev_136->interrupt();
					thr_ev_136.reset(new boost::thread(boost::bind(&portalogic::restclient_get_data, this)));
				}
				else
					WARNING << "restclient_get_data not started";
			}
			else
			{
				WARNING << "restclient_get_data >> not launched";
			}
			break;
		}
		case 137: // pulse_webrelay_relay_1
		{
			if (restclient_config.used)
			{
				if (!s_restclient_error)
				{
					if (thr_ev_137.get())
						thr_ev_137->interrupt();
					thr_ev_137.reset(new boost::thread(boost::bind(&portalogic::pulse_webrelay_relay_1, this)));
				}
				else
					WARNING << "pulse_webrelay_relay_1 not started";
			}
			else
			{
				WARNING << "pulse_webrelay_relay_1 >> not launched";
			}
			break;
		}
		case 138: // pulse_webrelay_relay_2
		{
			if (restclient_config.used)
			{
				if (!s_restclient_error)
				{
					if (thr_ev_138.get())
						thr_ev_138->interrupt();
					thr_ev_138.reset(new boost::thread(boost::bind(&portalogic::pulse_webrelay_relay_2, this)));
				}
				else
					WARNING << "pulse_webrelay_relay_2 not started";
			}
			else
			{
				WARNING << "pulse_webrelay_relay_2 >> not launched";
			}
			break;
		}
#endif

// Stream Events
#ifdef STREAM_EVENTS_USED
		case 146: // stream_event_get_prox_card_data
		{
			if (prox_card_config.used)
			{
				if (thr_ev_146.get())
					thr_ev_146->interrupt();
				thr_ev_146.reset(new boost::thread(boost::bind(&portalogic::stream_event_get_prox_card_data, this)));
			}
			else
				ERROR << "stream device not being used";
			break;
		}
		case 148: // stream_event_get_keypad_data
		{
			if (keypad_config.used)
			{
				if (thr_ev_148.get())
					thr_ev_148->interrupt();
				thr_ev_148.reset(new boost::thread(boost::bind(&portalogic::stream_event_get_keypad_data, this)));
			}
			else
				ERROR << "stream device not being used";
			break;
		}
		case 149: // stream_event_get_barcode_data
		{
			if (barcode_reader_config.used)
			{
				if (thr_ev_149.get())
					thr_ev_149->interrupt();
				thr_ev_149.reset(new boost::thread(boost::bind(&portalogic::stream_event_get_barcode_data, this)));
			}
			else
				ERROR << "stream device not being used";
			break;
		}
#endif

// Matrix Display
#ifdef MATRIX_DISPLAY_USED
		case 156: // matrix_display_change_screens
		{
			if (mo_lvk204_25_config.used)
			{
				if (!s_mo_lvk204_25_error)
				{
					if (thr_ev_156.get())
						thr_ev_156->interrupt();
					thr_ev_156.reset(new boost::thread(boost::bind(&portalogic::matrix_display_change_screens, this)));
				}
				else
					WARNING << "matrix_display_change_screens not started";
			}
			else
				ERROR << "matrix display not being used";
			break;
		}
		case 157: // matrix_display_update_flow
		{
			if (mo_lvk204_25_config.used)
			{
				if (!s_mo_lvk204_25_error)
				{
					if (thr_ev_157.get())
						thr_ev_157->interrupt();
					thr_ev_157.reset(new boost::thread(boost::bind(&portalogic::matrix_display_update_flow, this)));
				}
				else
					WARNING << "matrix_display_update_flow not started";
			}
			else
				ERROR << "matrix display not being used";
			break;
		}
		case 158: // matrix_display_change_screen_after_delay
		{
			if (mo_lvk204_25_config.used)
			{
				if (!s_mo_lvk204_25_error)
				{
					if (thr_ev_158.get())
						thr_ev_158->interrupt();
					thr_ev_158.reset(new boost::thread(boost::bind(&portalogic::matrix_display_change_screen_after_delay, this)));
				}
				else
					WARNING << "matrix_display_change_screen_after_delay not started";
			}
			else
				ERROR << "matrix display not being used";
			break;
		}
#endif

// Ethernet Socket
#ifdef ETH_SOCKET_USED
		case 161: // check_eth_socket_events
		{
			if (eth_socket_config.used)
			{
				if (!s_eth_socket_error)
				{
					if (thr_ev_161.get())
						thr_ev_161->interrupt();
					thr_ev_161.reset(new boost::thread(boost::bind(&portalogic::check_eth_socket_events, this)));
				}
				else
					WARNING << "check_eth_socket_events not started";
			}
			else
				ERROR << "ethernet socket not being used";
			break;
		}
		case 162: // check_eth_socket_keep_alive
		{
			if (eth_socket_config.used)
			{
				if (!s_eth_socket_error)
				{
					if (thr_ev_162.get())
						thr_ev_162->interrupt();
					thr_ev_162.reset(new boost::thread(boost::bind(&portalogic::check_eth_socket_keep_alive, this)));
				}
				else
					WARNING << "check_eth_socket_keep_alive not started";
			}
			else
				ERROR << "ethernet socket not being used";
			break;
		}
#endif

// Websocket
#ifdef WEB_SOCKET_USED
		case 166: // check_websocket_events
		{
			if (websocket_config.used)
			{
				if (!s_websocket_error)
				{
					if (thr_ev_166.get())
						thr_ev_166->interrupt();
					thr_ev_166.reset(new boost::thread(boost::bind(&portalogic::check_websocket_events, this)));
				}
				else
					WARNING << "check_websocket_events not started";
			}
			else
				ERROR << "ethernet socket not being used";
			break;
		}
#endif

		/*************************** Errors ***************************/

		// Database
		case 502: // mysql_error
		{
			if (mysql_config.used && !s_mysql_error)
			{
				ERROR << "DATABASE 1 ERROR";
				if (thr_ev_501.get())
					thr_ev_501->interrupt();
				thr_ev_501.reset(new boost::thread(boost::bind(&portalogic::mysql_error, this)));
			}
			break;
		}

// Modbus PLC
#ifdef MODBUS_USED
		case 507: // modbus_plc_error
		{
			if (modbus_plc_config.used && !s_plc_error)
			{
				ERROR << "MODBUS PLC ERROR";
				if (thr_ev_507.get())
					thr_ev_507->interrupt();
				thr_ev_507.reset(new boost::thread(boost::bind(&portalogic::modbus_plc_error, this)));
			}
			else
				WARNING << "modbus_plc_error not launched";
			break;
		}
#endif

// Allen-Bradley PLC
#ifdef PLCTAG_USED
		case 518: // ab_plc_error
		{
			if (plc_config.used && !s_plc_error)
			{
				ERROR << "ALLEN-BRADLEY PLC ERROR";
				if (thr_ev_518.get())
					thr_ev_518->interrupt();
				thr_ev_518.reset(new boost::thread(boost::bind(&portalogic::ab_plc_error, this)));
			}
			else
				WARNING << "ab_plc_error not launched";
			break;
		}
#endif

// ePort
#ifdef EPORT_USED
		case 521: // eport_error
		{
			if (eport_config.used && !s_eport_error)
			{
				ERROR << "EPORT ERROR";
				if (thr_ev_521.get())
					thr_ev_521->interrupt();
				thr_ev_521.reset(new boost::thread(boost::bind(&portalogic::eport_error, this)));
			}
			else
				WARNING << "eport_error not launched";
			break;
		}
#endif

// Matrix Orbital
#ifdef MATRIX_DISPLAY_USED
		case 522: // mo_lvk204_error
		{
			if (mo_lvk204_25_config.used && !s_mo_lvk204_25_error)
			{
				ERROR << "MATRIX ORBITAL ERROR";
				if (thr_ev_522.get())
					thr_ev_522->interrupt();
				thr_ev_522.reset(new boost::thread(boost::bind(&portalogic::mo_lvk204_error, this)));
			}
			else
				WARNING << "mo_lvk204_error not launched";
			break;
		}
#endif

// Sampler
#ifdef SAMPLER_USED
		case 523: // sampler_error
		{
			if (sampler_config.used && !s_sampler_error)
			{
				ERROR << "SAMPLER ERROR";
				if (thr_ev_523.get())
					thr_ev_523->interrupt();
				thr_ev_523.reset(new boost::thread(boost::bind(&portalogic::sampler_error, this)));
			}
			else
				WARNING << "sampler_error not launched";
			break;
		}
#endif

// Printer
#ifdef PRINTER_USED
		case 531: // tg2460_print_error
		{
			if (printer_config.used && !s_printer_error)
			{
				ERROR << "PRINTER ERROR";
				if (thr_ev_531.get())
					thr_ev_531->interrupt();
				thr_ev_531.reset(new boost::thread(boost::bind(&portalogic::tg2460_print_error, this)));
			}
			else
			{
				WARNING << "tg2460_print_error >> not launched";
			}
			break;
		}
#endif

// WebRelay Modbus
#ifdef MODBUS_USED
		case 542: // webrelay_modbus_error
		{
			if (webrelay_config.used && !s_webrelay_modbus_error)
			{
				ERROR << "WEBRELAY ERROR";
				if (thr_ev_542.get())
					thr_ev_542->interrupt();
				thr_ev_542.reset(new boost::thread(boost::bind(&portalogic::webrelay_modbus_error, this)));
			}
			else
				WARNING << "webrelay_modbus_error not launched";
			break;
		}
#endif

// Stream Events
#ifdef STREAM_EVENTS_USED
		case 551: // keypad_error
		{
			if (keypad_config.used && !s_keypad_error)
			{
				ERROR << "KEYPAD ERROR";
				if (thr_ev_551.get())
					thr_ev_551->interrupt();
				thr_ev_551.reset(new boost::thread(boost::bind(&portalogic::keypad_error, this)));
			}
			else
				WARNING << "keypad_error not launched";
			break;
		}
		case 552: // prox_card_error
		{
			if (prox_card_config.used && !s_prox_card_error)
			{
				ERROR << "PROXIMITY CARD READER ERROR";
				if (thr_ev_552.get())
					thr_ev_552->interrupt();
				thr_ev_552.reset(new boost::thread(boost::bind(&portalogic::prox_card_error, this)));
			}
			else
				WARNING << "prox_card_error not launched";
			break;
		}
		case 553: // barcode_reader_error
		{
			if (barcode_reader_config.used && !s_barcode_reader_error)
			{
				ERROR << "BARCODE READER ERROR";
				if (thr_ev_553.get())
					thr_ev_553->interrupt();
				thr_ev_553.reset(new boost::thread(boost::bind(&portalogic::barcode_reader_error, this)));
			}
			else
				WARNING << "barcode_reader_error not launched";
			break;
		}
#endif

// Ethernet Socket
#ifdef ETH_SOCKET_USED
		case 556: // eth_socket_error
		{
			if (eth_socket_config.used && !s_eth_socket_error)
			{
				ERROR << "ETHERNET SOCKET ERROR";
				if (thr_ev_556.get())
					thr_ev_556->interrupt();
				thr_ev_556.reset(new boost::thread(boost::bind(&portalogic::eth_socket_error, this)));
			}
			else
				WARNING << "eth_socket_error not launched";
			break;
		}
#endif

// Restclient
#ifdef RESTCLIENT_USED
		case 561: // restclient_error
		{
			if (restclient_config.used && !s_restclient_error)
			{
				ERROR << "RESTCLIENT ERROR";
				if (thr_ev_561.get())
					thr_ev_561->interrupt();
				thr_ev_561.reset(new boost::thread(boost::bind(&portalogic::restclient_error, this)));
			}
			else
				WARNING << "restclient_error not launched";
			break;
		}
#endif

// Websocket
#ifdef WEB_SOCKET_USED
		case 566: // eth_socket_error
		{
			if (websocket_config.used && !s_websocket_error)
			{
				ERROR << "WEBSOCKET ERROR";
				if (thr_ev_566.get())
					thr_ev_566->interrupt();
				thr_ev_566.reset(new boost::thread(boost::bind(&portalogic::websocket_error, this)));
			}
			else
				WARNING << "websocket_error not launched";
			break;
		}
#endif

			/*************************** Other ***************************/

		case 904: // handle_screen_number
		{
			if (!s_mysql_error && mysql_config.used && screen_config.screen_used)
			{
				if (thr_ev_904.get())
					thr_ev_904->interrupt();
				thr_ev_904.reset(new boost::thread(boost::bind(&portalogic::handle_screen_number, this)));
			}
			else
				WARNING << "thread handle_screen_number did not start";
			break;
		}
		case 909: // update_station_in_use
		{
			if (!s_mysql_error && mysql_config.used)
			{
				if (thr_ev_909.get())
					thr_ev_909->interrupt();
				thr_ev_909.reset(new boost::thread(boost::bind(&portalogic::update_station_in_use, this)));
			}
			else
			{
				WARNING << "update_station_in_use >> not launched";
			}
			break;
		}
		case 910: // check_no_flow_logoff
		{
			if (enable_no_flow_time_limit && (plc_config.used || webrelay_config.used))
			{
				if (thr_ev_910.get())
					thr_ev_910->interrupt();
				thr_ev_910.reset(new boost::thread(boost::bind(&portalogic::check_no_flow_logoff, this)));
			}
			else
			{
				WARNING << "check_no_flow_logoff >> not launched";
			}
			break;
		}
		case 911: // inactivity_logoff
		{
			if (thr_ev_911.get())
				thr_ev_911->interrupt();
			thr_ev_911.reset(new boost::thread(boost::bind(&portalogic::inactivity_logoff, this)));
			break;
		}
		case 913: // update_app_flow
		{
			if (general_config.node_app_used)
			{
				if (thr_ev_913.get())
					thr_ev_913->interrupt();
				thr_ev_913.reset(new boost::thread(boost::bind(&portalogic::update_app_flow, this)));
			}
			else
			{
				WARNING << "update_app_flow >> not launched";
			}
			break;
		}
		case 914: // shutdown_station
		{
			if (webrelay_config.ups_used)
			{
				if (thr_ev_914.get())
					thr_ev_914->interrupt();
				thr_ev_914.reset(new boost::thread(boost::bind(&portalogic::shutdown_station, this)));
			}
			else
			{
				WARNING << "shutdown_station >> not launched";
			}
			break;
		}

			/*************************** Sequence ***************************/

		case 985: // sequence_of_operation
		{
			if (thr_ev_985.get())
				thr_ev_985->interrupt();
			thr_ev_985.reset(new boost::thread(boost::bind(&portalogic::sequence_of_operation, this)));
			break;
		}
		case 999: // check_task
		{
			if (!s_mysql_error && mysql_config.used)
			{
				if (thr_ev_999.get())
					thr_ev_999->interrupt();
				thr_ev_999.reset(new boost::thread(boost::bind(&portalogic::check_task, this)));
			}
			else
			{
				WARNING << "check_task >> not launched";
			}
			break;
		}
		default:
		{
			ERROR << "INVALID EVENT = " << event_element;
			break;
		}
		}

		// loop
		goto loop;
	}
	catch (const std::exception &e)
	{
		FATAL << "e.what() = " << e.what();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(1, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}

	INFO << "ended";

	return;
}

int main(void)
{
	INFO << "******* Program Started *******";

	int fd, timeout, boot_status;
	bool watchdog_in_use = true;

	try
	{
		// call portalogic constructor
		portalogic _portalogic;

		// start portalogic event dispatcher
		boost::thread thr(boost::bind(&portalogic::event_dispatcher, &_portalogic));
		thr.detach();

		if (watchdog_in_use)
		{
			// open watchdog
			if ((fd = open("/dev/watchdog", O_RDWR | O_NOCTTY)) < 0)
			{
				ERROR << "watchdog open error = " << std::strerror(errno);
				goto loop;
			}

			// set watchdog timeout
			timeout = 20; // seconds
			ioctl(fd, WDIOC_SETTIMEOUT, &timeout);
			ioctl(fd, WDIOC_GETTIMEOUT, &timeout);
			INFO << "watchdog timeout set to " << timeout << " seconds";

			// check if last boot is caused by watchdog
			if (ioctl(fd, WDIOC_GETBOOTSTATUS, &boot_status) == 0)
			{
				if (boot_status)
				{
					INFO << "Last boot was caused by watchdog";
				}
				else
				{
					INFO << "Last boot was caused by Power-On-Reset";
				}
			}
			else
			{
				WARNING << "watchdog read status error = " << std::strerror(errno);
			}
			INFO << "******* Program Initialized *******";

			INFO << "keep watchdog alive";
			while (true)
			{
				ioctl(fd, WDIOC_KEEPALIVE, 0);
				sleep(4);
			}
		}
		else
		{
			INFO << "******* Program Initialized *******";
		loop:
			while (true)
			{
				pause(); // wait until kill signal received
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		return EXIT_FAILURE;
	}

	FATAL << "ended";

	std::exit(EXIT_SUCCESS); // call portalogic destructor
}

/* Saved Code
****************************************************************************************************************************************
		case :	//
		{
			if (_used)
			{
				if (_ok)
				{
					if (thr_ev_.get()) thr_ev_->interrupt();
					thr_ev_.reset(new boost::thread (boost::bind(&portalogic::, this)));
				}
				else WARNING << " not started";
			}
			else ERROR << " not being used";
			break;
		}
****************************************************************************************************************************************
		switch (command)
		{
			case 1:
			{

				break;
			}
			default:
			{
				ERROR << "command unhandled >> command = " << command;
				break;
			}
		}
****************************************************************************************************************************************

*/
