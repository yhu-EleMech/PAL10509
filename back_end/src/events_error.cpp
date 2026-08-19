/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/main.hpp"

// MySQL
void portalogic::mysql_error(void) // 502
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	mysql_db::mysql_conn _mysql_conn;
	_mysql_conn.host = mysql_config.host;
	_mysql_conn.user_name = mysql_config.user_name;
	_mysql_conn.password = mysql_config.password;
	_mysql_conn.database = mysql_config.database;
	std::string query;

	s_mysql_error = true;

	update_system_status();

	try
	{
		// raise alarm
		alarm_code = 51;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "MySQL local database error", "Check log files for details.");

		while (true)
		{
			// sleep
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			// connect
			try
			{
				_mysql_db.reset();
				_mysql_db.reset(new mysql_db(_mysql_conn));
			}
			catch (int error)
			{
				ERROR << "_mysql_db() >> error = " << error;
				insert_alarm_history(2, "MySQL connection error", "");
				continue;
			}

			// query
			try
			{
				query = "select Val from Parameters where ID = 0";
				_mysql_db->float_from_mysql(query, "Val");
			}
			catch (int error)
			{
				ERROR << "_mysql_db->float_from_mysql >> error = " << error << "; query = " << query;
				insert_alarm_history(2, "MySQL query error", "");
				continue;
			}

			break;
		}

		// recover
		s_mysql_error = false;
		update_system_status();
		insert_alarm_history(3, "Recovered from a MySQL error from " + mysql_config.host, "");
		if (screen_config.screen_used && !plc_config.hmi_used && (station_type != SCALE))
		{
			events.push(22);  // check_station_status
			events.push(904); // handle_screen_number
			if (!general_config.node_app_used)
			{
				events.push(911); // inactivity_logoff
			}
			events.push(999); // check_task
		}

		alarm_code_cleared = 51;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

// Modbus PLC
#ifdef MODBUS_USED
void portalogic::modbus_plc_error(void) // 507
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	if (thr_ev_113.get())
		thr_ev_113->interrupt(); // modbus_plc_read_flow_acc
	if (thr_ev_115.get())
		thr_ev_115->interrupt(); // modbus_plc_read_controller_ok
	if (thr_ev_116.get())
		thr_ev_116->interrupt(); // modbus_plc_write_heart_beat

	bool latch = false;

	s_plc_error = true;
	trans1.being_closed = false;
	update_system_status();

	try
	{
		// raise alarm
		alarm_code = 53;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Modbus PLC error", "Check log files for details.");

		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));
			if (!test_connection(contr_ip_addr, 3))
			{
				insert_alarm_history(2, "Cannot ping PLC at IP Address " + contr_ip_addr, "Check PLC power, fault status, and network connections/configuration.");
				if (!latch)
				{
					latch = true;
					alarm_code = 1;		 // PLC Communication Lost
					seq_events.push(34); // station fault
				}
				continue;
			}
			else if (latch)
			{ // clear fault with delay
				alarm_code_cleared = 1;
				seq_events.push(35); // alarm cleared
				boost::this_thread::sleep(boost::posix_time::seconds(3));
			}

			try
			{
				_libmodbus.reset();
				_libmodbus.reset(new libmodbus(contr_ip_addr, modbus_plc_config.port, modbus_plc_config.timeout, modbus_plc_config.debug, modbus_plc_config.adv_debug));
			}
			catch (int error)
			{
				ERROR << "_libmodbus() >> error = " << error;
				insert_alarm_history(2, "PLC error", "Check PLC power and fault status.");
				continue;
			}

			break;
		}

		// recover
		s_plc_error = false;
		update_system_status();
		exe_controller_command(CONTR_READ_STATUS);
		exe_controller_command(CONTR_WRITE_HEART_BEAT);
		insert_alarm_history(3, "Recovered from a PLC error", "");
		alarm_code_cleared = 53;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// Allen-Bradley PLC
#ifdef PLCTAG_USED
void portalogic::ab_plc_error(void) // 518
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	if (thr_ev_97.get())
		thr_ev_97->interrupt(); // ab_plc_read_flow_acc
	if (thr_ev_99.get())
		thr_ev_99->interrupt(); // ab_plc_read_controller_ok
	if (thr_ev_100.get())
		thr_ev_100->interrupt(); // ab_plc_write_heart_beat
	if (thr_ev_913.get())
		thr_ev_913->interrupt(); // update_app_flow

	s_plc_error = true;
	trans1.being_closed = false;
	bool latch = false;
	update_system_status();

	try
	{
		// raise alarm
		alarm_code = 54;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Allen-Bradley PLC error", "Check log files for details.");

		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			// ping PLC
			if (!test_connection(contr_ip_addr, 3))
			{
				insert_alarm_history(2, "Cannot ping PLC at IP Address " + contr_ip_addr, "Check PLC power, fault status, and network connections/configuration.");
				if (!latch)
				{
					latch = true;
					alarm_code = 1;		 // PLC Communication Lost
					seq_events.push(34); // station fault
				}
				continue;
			}
			else if (latch)
			{ // clear fault with delay
				if (websocket_config.used)
				{
					alarm_code_cleared = 1;
					seq_events.push(35); // alarm cleared
					boost::this_thread::sleep(boost::posix_time::seconds(3));
				}
			}

			// recreate class
			try
			{
				_plctag.reset();
				_plctag.reset(new plctag(plc_config.ab_prot, contr_ip_addr, plc_config.debug, station_ID, plc_config.custom_scada_used, plc_config.multi_station_plc_used, plc_config.multi_station_plc_second));
			}
			catch (int error)
			{
				ERROR << "_plctag.get() >> error = " << error;
				insert_alarm_history(2, "PLC error", "Check PLC power and fault status.");
				continue;
			}

			break;
		}

		// recover
		s_plc_error = false;
		update_system_status();
		exe_controller_command(CONTR_READ_STATUS);
		if (station_type != GATE)
		{
			exe_controller_command(CONTR_WRITE_HEART_BEAT);
		}
		insert_alarm_history(3, "Recovered from a PLC error", "");
		alarm_code_cleared = 54;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// ePort
#ifdef EPORT_USED
void portalogic::eport_error(void) // 521
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	s_eport_error = true;
	update_system_status();

	// reset
	alarm_code = 55;
	insert_alarm_history(2, "ePort error", "Check log files for details.");
	seq_events.push(34); // station fault
	if (thr_ev_53.get())
		thr_ev_53->interrupt(); // get_eport_status

	try
	{
		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(20));

			try
			{
				_eport_edge.reset();
				_eport_edge.reset(new eport_edge(eport_config.device_name, eport_config.baud_rate, eport_config.delimiter, eport_config.conn_lost_timeout, eport_config.testing, eport_config.debug));
			}
			catch (int error)
			{
				ERROR << "_eport_edge() >> error = " << error;
				insert_alarm_history(2, "ePort connection error", "Check serial connection and device status.  Reference ePort troubleshooting in the Portalogic user manual.");
				continue;
			}

			break;
		}

		// recover
		s_eport_error = false;
		update_system_status();

		events.push(53); // get_eport_status
		insert_alarm_history(3, "Recovered from an ePort error", "");

		alarm_code_cleared = 55;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// Matrix Orbital
#ifdef MATRIX_DISPLAY_USED
void portalogic::mo_lvk204_error(void) // 522
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	s_mo_lvk204_25_error = true;
	update_system_status();

	// reset
	alarm_code = 56;
	insert_alarm_history(2, "Matrix Orbital error", "Check log files for details.");
	seq_events.push(34); // station fault
	if (thr_ev_156.get())
		thr_ev_156->interrupt(); // matrix_display_change_screens
	if (thr_ev_157.get())
		thr_ev_157->interrupt(); // matrix_display_update_flow
	if (thr_ev_158.get())
		thr_ev_158->interrupt(); // matrix_display_change_screen_after_delay

	try
	{
		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			try
			{
				_mo_lvk204_25.reset();
				_mo_lvk204_25.reset(new mo_lvk204_25(mo_lvk204_25_config.device_name, mo_lvk204_25_config.baud_rate, mo_lvk204_25_config.delimiter, mo_lvk204_25_config.conn_lost_timeout, mo_lvk204_25_config.testing, mo_lvk204_25_config.debug, mo_lvk204_25_config.adv_debug));
			}
			catch (int error)
			{
				ERROR << "_mo_lvk204_25() >> error = " << error;
				insert_alarm_history(2, "Matrix Orbital connection error", "Check serial connection and device status.");
				continue;
			}

			break;
		}

		// recover
		s_mo_lvk204_25_error = false;
		update_system_status();

		insert_alarm_history(3, "Recovered from a Matrix Orbital error", "");

		alarm_code_cleared = 56;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// Sampler
#ifdef SAMPLER_USED
void portalogic::sampler_error(void) // 523
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	if (thr_ev_523.get())
		thr_ev_523->interrupt(); // get_printer_status_loop

	s_printer_error = true;

	std::vector<std::string> svec;

	try
	{
		insert_alarm_history(2, "Sampler error", "Check log files for details.");

		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			try
			{
				// reset connection
				_sampler.reset();
				_sampler.reset(new sampler(sampler_config.device_name, sampler_config.baud_rate, sampler_config.delimiter, sampler_config.conn_lost_timeout, sampler_config.testing, sampler_config.debug, sampler_config.total_num_bottles, sampler_config.sample_vol));
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				insert_alarm_history(2, "Sampler Error", "Check sampler power and status.");
				continue;
			}

			break;
		}

		// recover
		s_printer_error = false;
		insert_alarm_history(3, "Recovered from a sampler error", "");
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// TG2460 printer
#ifdef PRINTER_USED
void portalogic::tg2460_print_error(void) // 531
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	if (thr_ev_49.get())
		thr_ev_49->interrupt(); // get_printer_status_loop

	s_printer_error = true;

	std::vector<std::string> svec;

	try
	{
		insert_alarm_history(2, "Printer error", "Check log files for details.");

		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			try
			{
				// reset connection
				//_tg2460->reset_usb();	// I don't know how helpful using usb_modeswitch will be
				_tg2460.reset();
				_tg2460.reset(new tg2460(printer_config.vid, printer_config.pid, printer_config.testing, printer_config.debug, printer_config.adv_debug));

				// print a test receipt (WARNING: this can result in continuous receipts being printed)
				if (false)
				{
					svec.push_back("Testing Receipt");
					svec.push_back("Testing Line 1");
					svec.push_back("Testing Line 2");
					svec.push_back("Testing Line 3");
					_tg2460->print_test_receipt(svec, station_ID);
				}
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				insert_alarm_history(2, "Printer Print Error", "Check printer power and status.  See user manual for blinking LED status codes.  If the light is solid green, reset the power and USB connection on the printer.");
				continue;
			}

			break;
		}

		// recover
		s_printer_error = false;
		events.push(46); // get_printer_status
		insert_alarm_history(3, "Recovered from a printer error", "");
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// WebRelay Modbus
#ifdef MODBUS_USED
void portalogic::webrelay_modbus_error(void) // 542
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	std::vector<float> fvec_reset(1, 0);

	if (thr_ev_69.get())
		thr_ev_69->interrupt(); // webrelay_read_flow_acc
	if (thr_ev_70.get())
		thr_ev_70->interrupt(); // webrelay_read_status
	if (thr_ev_72.get())
		thr_ev_72->interrupt(); // webrelay_read_input_1

	s_webrelay_modbus_error = true;
	trans1.being_closed = false;
	update_system_status();

	std::vector<float> fvec;

	try
	{
		// raise alarm
		alarm_code = 59;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Webrelay error", "Check log files for details.");

		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(15)); // wait for library function calls to timeout before calling destructor

			if (!test_connection(webrelay_config.host, 3))
			{
				insert_alarm_history(2, "Cannot ping WebRelay at IP Address " + webrelay_config.host, "Check WebRelay power, fault status, and network connection/configuration.");
				continue;
			}

			try
			{
				_libmodbus.reset();
				_libmodbus.reset(new libmodbus(webrelay_config.host, webrelay_config.port, webrelay_config.timeout, webrelay_config.debug, webrelay_config.adv_debug));
				boost::this_thread::sleep(boost::posix_time::seconds(3)); // delay after reconnecting
				// reset all relays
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
			}
			catch (int error)
			{
				ERROR << "_libmodbus->error_recovery >> error = " << error;
				insert_alarm_history(2, "WebRelay error.", "Check WebRelay power, status, and connection.");
				continue;
			}

			// sleep in case of hanging errors triggering after a reconnection
			boost::this_thread::sleep(boost::posix_time::seconds(3));

			break;
		}

		// recover
		s_webrelay_modbus_error = false;
		update_system_status();

		/// close pump valve
		pump_state = false;
		events.push(67); // webrelay_control_pump

		/// open drain valve
		if (enable_drain_valve && !plc_config.used)
		{
			drain_valve_state = false;
			exe_controller_command(CONTR_DRAIN_VALVE);
		}

		/// read status
		exe_controller_command(CONTR_READ_STATUS);

		/// insert alarm
		insert_alarm_history(3, "Recovered from a WebRelay error", "");

		/// send sequence event
		alarm_code_cleared = 59;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// Stream Events
#ifdef STREAM_EVENTS_USED
void portalogic::keypad_error(void) // 551
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	s_keypad_error = true;
	update_system_status();

	// reset
	if (thr_ev_148.get())
		thr_ev_148->interrupt(); // stream_event_get_keypad_data

	try
	{
		// raise alarm
		alarm_code = 61;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Keypad error", "Check log files for details.");

		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			try
			{
				if (_stream_events_vect.at(0).get())
				{
					_stream_events_vect.at(0)->reset_usb_device_hardware(keypad_config.vid, keypad_config.pid, false);
				}
				_stream_events_vect.at(0).reset();
				_stream_events_vect.at(0).reset(new stream_events(keypad_config.vid, keypad_config.pid, keypad_config.delimiter, keypad_config.debug));
				_stream_events_vect.at(0)->async_read_some_stream(); // this function will always check for data
			}
			catch (int error)
			{
				insert_alarm_history(2, "Keypad USB error", "Check USB connection(s) and device status.");
				ERROR << "error = " << error;
				continue;
			}

			break;
		}

		// recover
		s_keypad_error = false;
		update_system_status();

		events.push(148); // stream_event_get_keypad_data
		insert_alarm_history(3, "Recovered from a keypad error", "");

		alarm_code_cleared = 61;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

void portalogic::prox_card_error(void) // 552
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	s_prox_card_error = true;
	update_system_status();

	// reset
	if (thr_ev_146.get())
		thr_ev_146->interrupt(); // stream_event_get_prox_card_data

	try
	{
		// raise alarm
		alarm_code = 62;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Proximity card reader error", "Check log files for details.");

		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			try
			{
				if (_stream_events_vect.at(1).get())
				{
					_stream_events_vect.at(1)->reset_usb_device_hardware(prox_card_config.vid, prox_card_config.pid, false);
				}
				_stream_events_vect.at(1).reset();
				_stream_events_vect.at(1).reset(new stream_events(prox_card_config.vid, prox_card_config.pid, prox_card_config.delimiter, prox_card_config.debug));
				_stream_events_vect.at(1)->async_read_some_stream(); // this function will always check for data
			}
			catch (int error)
			{
				insert_alarm_history(2, "Proximity/Magnetic Card Reader USB error", "Check USB connection(s) and device status.");
				ERROR << "error = " << error;
				continue;
			}

			break;
		}

		// recover
		s_prox_card_error = false;
		update_system_status();

		events.push(146); // stream_event_get_prox_card_data
		insert_alarm_history(3, "Recovered from a proximity card reader error", "");

		alarm_code_cleared = 62;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

void portalogic::barcode_reader_error(void) // 553
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	s_barcode_reader_error = true;
	update_system_status();

	// reset
	if (thr_ev_149.get())
		thr_ev_149->interrupt(); // stream_event_get_barcode_data

	try
	{
		// raise alarm
		alarm_code = 66;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Barcode reader error", "Check log files for details.");

		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			try
			{
				if (_stream_events_vect.at(2).get())
				{
					_stream_events_vect.at(2)->reset_usb_device_hardware(keypad_config.vid, keypad_config.pid, false);
				}
				_stream_events_vect.at(2).reset();
				_stream_events_vect.at(2).reset(new stream_events(keypad_config.vid, keypad_config.pid, keypad_config.delimiter, keypad_config.debug));
				_stream_events_vect.at(2)->async_read_some_stream(); // this function will always check for data
			}
			catch (int error)
			{
				insert_alarm_history(2, "Barcode Reader USB error", "Check USB connection(s) and device status.");
				ERROR << "error = " << error;
				continue;
			}

			break;
		}

		// recover
		s_keypad_error = false;
		update_system_status();

		events.push(149); // stream_event_get_barcode_data
		insert_alarm_history(3, "Recovered from a barcode reader error", "");

		alarm_code_cleared = 66;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// Ethernet Socket
#ifdef ETH_SOCKET_USED
void portalogic::eth_socket_error(void) // 556
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	s_eth_socket_error = true;
	update_system_status();

	// reset
	if (thr_ev_162.get())
		thr_ev_162->interrupt(); // check_eth_socket_keep_alive

	try
	{
		// raise alarm
		alarm_code = 63;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Cannot connect to ethernet socket device.", "Check ethernet device power, status, and connection.");

		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			if (test_connection(eth_socket_config.host, 3))
			{
				INFO << eth_socket_config.host << " successfully pinged";

				try
				{
					_eth_socket.reset();
					_eth_socket.reset(new eth_socket(eth_socket_config.debug, eth_socket_config.host, eth_socket_config.port, eth_socket_config.delimiter, eth_socket_config.timeout, 1));
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					insert_alarm_history(2, "Cannot connect to ethernet socket device.", "Check ethernet device power, status, and connection.");
					continue;
				}
			}
			else
			{
				WARNING << "could not ping " << eth_socket_config.host;
				insert_alarm_history(2, "Cannot ping ethernet socket device at IP Address " + eth_socket_config.host, "Check ethernet device power, status, and connection.");
				continue;
			}

			// recover
			s_eth_socket_error = false;
			update_system_status();
			events.push(162); // check_eth_socket_keep_alive
			insert_alarm_history(3, "Recovered from an ethernet socket error", "");
			break;
		}

		// recover
		alarm_code_cleared = 63;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// Restclient
#ifdef RESTCLIENT_USED
void portalogic::restclient_error(void) // 561
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	s_restclient_error = true;
	update_system_status();

	try
	{
		// raise alarm
		alarm_code = 64;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Cannot connect to restclient device " + contr_ip_addr + ".", "Check device power, status, and connections.");

		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			if (test_connection(contr_ip_addr, 3))
			{
				INFO << contr_ip_addr << " successfully pinged";

				try
				{
					_restclient.reset();
					_restclient.reset(new restclient());
				}
				catch (int error)
				{
					ERROR << "error >> " << error;
					insert_alarm_history(2, "Restclient library error.", "Contact EleMech about this bug.");
					continue;
				}
			}
			else
			{
				WARNING << "could not ping " << contr_ip_addr;
				insert_alarm_history(2, "Cannot ping restclient device at IP Address " + contr_ip_addr, "Check device power, status, and connections.");
				continue;
			}

			// recover
			s_restclient_error = false;
			update_system_status();
			insert_alarm_history(3, "Recovered from a restclient connection error", "");
			break;
		}

		// recover
		alarm_code_cleared = 64;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif

// Websocket
#ifdef WEB_SOCKET_USED
void portalogic::websocket_error(void) // 566
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	s_websocket_error = true;
	update_system_status();

	// reset
	if (thr_ev_166.get())
		thr_ev_166->interrupt(); // check_websocket_events

	try
	{
		// raise alarm
		alarm_code = 65;
		seq_events.push(34); // station fault
		insert_alarm_history(2, "Websocket server error.", "Reboot eBox.  Check log files");

		// handle error
		while (true)
		{
			boost::this_thread::sleep(boost::posix_time::seconds(10));

			try
			{
				_web_socket.reset();
				_web_socket.reset(new web_socket(websocket_config.port, websocket_config.debug));
			}
			catch (int error)
			{
				ERROR << "error = " << error;
				insert_alarm_history(2, "Websocket server error.", "Reboot eBox.  Check log files");
				continue;
			}

			// recover
			s_websocket_error = false;
			update_system_status();
			events.push(166); // check_websocket_events
			insert_alarm_history(3, "Recovered from a web_socket connection error", "");
			break;
		}

		// recover
		alarm_code_cleared = 65;
		seq_events.push(35); // alarm cleared
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what() << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error, "Contact EleMech about this bug.");
		return;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		return;
	}

	INFO << "recovered";
	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}
#endif
