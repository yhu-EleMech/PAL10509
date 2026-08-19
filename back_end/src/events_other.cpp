/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/main.hpp"

void portalogic::handle_screen_number(void) // 904
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	std::vector<float> fvec;

	try
	{
	loop:

		// handle screen number
		switch (screen)
		{
		/********************************************* Matrix Orbital *********************************************/
		/* #region */
		case 1: // enter access number
		{
			check_user_screen(false);
			break;
		}
		case 3: // display current access code volume
		{
			check_user_screen(true);
			break;
		}
		case 4: // enter volume needed
		{
			check_user_screen(true);
			break;
		}
		case 5: // review purchase
		{
			check_user_screen(true);
			break;
		}
		case 6: // dispensing: ready
		{
			check_user_screen(true);
			break;
		}
		case 7: // dispensing: on
		{
			check_user_screen(true);
			break;
		}
		case 8: // dispensing: paused
		{
			check_user_screen(true);
			break;
		}
		case 9: // sale recorded
		{
			check_user_screen(true);
			break;
		}
		case 10: // receipt done
		{
			check_user_screen(true);
			break;
		}
		case 11: // thank you
		{
			check_user_screen(true);
			break;
		}
		case 12: // station closed
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			break;
		}
		case 13: // station fault
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			break;
		}
		case 14: // auth declined
		{
			check_user_screen(true);
		}
		case 15: // volume entered is too high
		{
			check_user_screen(true);
			break;
		}
		case 16: // swipe credit card
		{
			check_user_screen(true);
			break;
		}
		case 17: // wrong activation code
		{
			check_user_screen(false);
			break;
		}
		case 18: // wrong access number
		{
			check_user_screen(false);
			break;
		}
		case 19: // enter truck number
		{
			check_user_screen(false);
			break;
		}
		case 20: // start screen
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			if (station_closed_on_hold)
			{
				station_closed_on_hold = false;
				seq_events.push(11); // station closed
			}
			break;
		}
		case 21: // enter PIN
		{
			check_user_screen(false);
			break;
		}
		case 22: // select filling area
		{
			check_user_screen(true);
			break;
		}
		case 23: // dispensing: ready
		{
			check_user_screen(true);
			break;
		}
		case 24: // proceed to fill area
		{
			check_user_screen(true);
			break;
		}
		case 25: // invalid login
		{
			check_user_screen(false);
			break;
		}
		case 26: // all areas used
		{
			check_user_screen(false);
			break;
		}
		case 27: // truck inactive
		{
			check_user_screen(false);
			break;
		}
		case 28: // requested volume higher than truck's capacity
		{
			check_user_screen(true);
			break;
		}
		case 29: // requested volume higher than truck account's balance
		{
			check_user_screen(true);
			break;
		}
		case 30: // account inactive
		{
			check_user_screen(false);
			break;
		}
		case 31: // bill pay debit account: insufficient balance
		{
			check_user_screen(true);
			break;
		}
		case 32: // display current truck account volume
		{
			check_user_screen(true);
			break;
		}
		case 33: // enter destination code (waste type)
		{
			check_user_screen(true);
			break;
		}
		case 34: // 2nd valve choice
		{
			check_user_screen(true);
			break;
		}
		case 35: // admin screen
		{
			check_user_screen(false);
			break;
		}
		case 36: // disable access code
		{
			check_user_screen(false);
			break;
		}
		case 37: // save USB data
		{
			check_user_screen(false);
			break;
		}
		case 38: // credit card authorizing
		{
			check_user_screen(true);
			break;
		}
		case 39: // credit card approved
		{
			check_user_screen(true);
			break;
		}
		case 40: // water stop pulled
		{
			check_user_screen(true);
			break;
		}
		case 41: // swipe prox screen
		{
			check_user_screen(false);
			if (station_closed_on_hold)
			{
				station_closed_on_hold = false;
				seq_events.push(11); // station closed
			}
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			break;
		}
		case 42: // press start to begin
		{
			check_user_screen(false);
			break;
		}
		case 43: // matrix orbital setup
		{
			check_user_screen(false);
			break;
		}
		case 44: // matrix orbital setup - brightness
		{
			check_user_screen(false);
			break;
		}
		case 45: // matrix orbital setup - contrast
		{
			check_user_screen(false);
			break;
		}
		case 46: // enter access number PIN
		{
			check_user_screen(false);
			break;
		}
		case 47: // wrong access number PIN
		{
			check_user_screen(false);
			break;
		}
		case 48: // inactive access number
		{
			check_user_screen(false);
			break;
		}
		case 49: // credit card timeout
		{
			check_user_screen(true);
			break;
		}
		case 50: // add coins
		{
			check_user_screen(true);
			break;
		}
		case 51: // insufficient station volume
		{
			check_user_screen(true);
			break;
		}
		case 52: // insufficient customer volume
		{
			check_user_screen(true);
			break;
		}
		case 53: // add cash
		{
			check_user_screen(true);
			break;
		}
		case 58: // payment method
		{
			check_user_screen(false);
			break;
		}
		case 59: // auto/manual fill
		{
			check_user_screen(true);
			break;
		}
		case 60: // nozzle type
		{
			check_user_screen(true);
			break;
		}
		case 61: // stop key help
		{
			check_user_screen(false);
			break;
		}
		case 62: // enter key help
		{
			check_user_screen(false);
			break;
		}
		case 63: // sel key help
		{
			check_user_screen(false);
			break;
		}
		case 64: // review help
		{
			check_user_screen(false);
			break;
		}
		case 65: // ready help
		{
			check_user_screen(false);
			break;
		}
		case 66: // matrix orbital setup - network
		{
			check_user_screen(false);
			break;
		}
		/* #endregion */
		/********************************************* Node App *********************************************/
		/* #region */
		case 100: // home screen
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			if (station_closed_on_hold)
			{
				station_closed_on_hold = false;
				seq_events.push(11); // station closed
			}
			break;
		}
		case 101: // select language screen
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			if (station_closed_on_hold)
			{
				station_closed_on_hold = false;
				seq_events.push(11); // station closed
			}
			break;
		}
		case 102: // swipe proximity card screen
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			if (station_closed_on_hold)
			{
				station_closed_on_hold = false;
				seq_events.push(11); // station closed
			}
			break;
		}
		case 103: // enter truck number screen
		{
			check_user_screen(false);
			break;
		}
		case 104: // enter pin screen
		{
			check_user_screen(false);
			break;
		}
		case 105: // select product type screen
		{
			check_user_screen(true);
			break;
		}
		case 106: // enter manifest screen
		{
			check_user_screen(true);
			break;
		}
		case 107: // add waste generator pickup screen
		{
			check_user_screen(true);
			break;
		}
		case 108: // add pickup screen
		{
			check_user_screen(true);
			break;
		}
		case 109: // edit pickup screen
		{
			check_user_screen(true);
			break;
		}
		case 110: // manifest details screen
		{
			check_user_screen(true);
			break;
		}
		case 111: // select single pickup screen
		{
			check_user_screen(true);
			break;
		}
		case 112: // confirm single pickup screen
		{
			check_user_screen(true);
			break;
		}
		case 113: // dispensing screen
		{
			check_user_screen(true);
			break;
		}
		case 114: // print receipt screen
		{
			check_user_screen(true);
			break;
		}
		case 115: // thank you
		{
			check_user_screen(true);
			break;
		}
		case 116: // station hardware fault screen
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			break;
		}
		case 117: // station closed screen
		{
			check_user_screen(false);
			break;
		}
		case 118: // display truck volume screen
		{
			check_user_screen(true);
			break;
		}
		case 119: // enter volume screen
		{
			check_user_screen(true);
			break;
		}
		case 120: // scan barcode screen
		{
			check_user_screen(true);
			break;
		}
		case 121: // manifest details keypad screen
		{
			check_user_screen(true);
			break;
		}
		case 122: // administrator screen
		{
			check_user_screen(false);
			break;
		}
		case 123: // enter account number screen
		{
			check_user_screen(false);
			break;
		}
		case 124: // account volume screen
		{
			check_user_screen(true);
			break;
		}
		case 125: // credit card transaction screen
		{
			check_user_screen(true);
			break;
		}
		case 126: // select login type screen
		{
			check_user_screen(false);
			break;
		}
		case 127: // enter waste generator volume screen
		{
			check_user_screen(true);
			break;
		}
		case 128: // field entry screen
		{
			// can work for being logged in and not being logged in
			break;
		}
		case 129: // confirm screen
		{
			check_user_screen(true);
			break;
		}
		case 130: // enter order spare1 screen
		{
			check_user_screen(true);
			break;
		}
		case 131: // network screen
		{
			check_user_screen(false);
			break;
		}
		case 132: // please wait
		{
			check_user_screen(false);
			break;
		}
		case 133: // enter order spare12
		{
			check_user_screen(true);
			break;
		}
		case 134: // enter order spare13
		{
			check_user_screen(true);
			break;
		}
		case 135: // enter order spare14
		{
			check_user_screen(true);
			break;
		}
		case 136: // confirm dispensing
		{
			check_user_screen(true);
			break;
		}
		case 137: // enter order spare1
		{
			check_user_screen(true);
			break;
		}
		case 138: // enter order spare2
		{
			check_user_screen(true);
			break;
		}
		case 139: // enter order spare3
		{
			check_user_screen(true);
			break;
		}
		case 140: // enter order spare4
		{
			check_user_screen(true);
			break;
		}
		case 141: // enter order spare5
		{
			check_user_screen(true);
			break;
		}
		case 142: // tank flush
		{
			check_user_screen(true);
			break;
		}
		case 143: // countdown
		{
			check_user_screen(true);
			break;
		}
		/* #endregion */
		/********************************************* PLC / OIU *********************************************/
		/* #region */
		case 201: // system starting screen
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			if (station_closed_on_hold)
			{
				station_closed_on_hold = false;
				seq_events.push(11); // station closed
			}
			break;
		}
		case 202: // swipe access card
		{
			check_user_screen(false);
			if (update_from_app_on_hold)
			{
				update_from_app_on_hold = false;
				events.push(27); // update_from_app
			}
			if (station_closed_on_hold)
			{
				station_closed_on_hold = false;
				seq_events.push(11); // station closed
			}
			break;
		}
		case 203: // select waste type
		{
			check_user_screen(true);
			break;
		}
		case 204: // enter waste generator ID
		{
			check_user_screen(true);
			break;
		}
		case 205: // dispensing
		{
			check_user_screen(true);
			break;
		}
		case 206: // thank you
		{
			check_user_screen(true);
			break;
		}
		case 207: // truck inactive
		{
			check_user_screen(false);
			break;
		}
		case 208: // station fault
		{
			check_user_screen(false);
		}
		/* #endregion */
		default:
		{
			ERROR << "screen unhandled >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
			break;
		}
		}

		// sleep
		boost::this_thread::yield();
		boost::this_thread::sleep(boost::posix_time::seconds(1));

		// loop
		goto loop;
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

	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

void portalogic::update_station_in_use(void) // 909
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	std::string query;
	int station_in_use_int = station_in_use; // convert bool to int

	try
	{
		if (!s_mysql_error)
		{
			query = "update LocalPLC set InUse = " + std::to_string(station_in_use_int);
			_mysql_db->execute_mysql_query(query);
			INFO << "station_in_use = " << station_in_use;
		}
	}
	catch (int error)
	{
		ERROR << "_mysql_db->execute_mysql_query >> error = " << error;
		events.push(502); // mysql_query_error
		return;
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

	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

void portalogic::check_no_flow_logoff(void) // 910
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	double no_flow_time_limit_sec = no_flow_time_limit * 60;
	double elapsed_seconds = 0;
	float prev_flow_acc;

	try
	{
		while (true)
		{
			// check for no flow
			switch (screen)
			{
			case 1 ... 5:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 7 ... 8: // dispensing: on/paused
			{
				prev_flow_acc = trans1.accumulation;
				boost::this_thread::sleep(boost::posix_time::seconds(1));
				if (prev_flow_acc == trans1.accumulation)
				{
					elapsed_seconds++;
					if (elapsed_seconds >= no_flow_time_limit_sec)
					{
						WARNING << "NO FLOW LOG OFF >> no_flow_time_limit_sec = " << no_flow_time_limit_sec << "; elapsed_seconds = " << elapsed_seconds;
						alarm_code = 4;	  // no flow logoff
						trans1.alarm = 4; // no flow logoff
						trans1.closing = true;
						seq_events.push(7); // transaction complete

						// send websocket event
						if (websocket_config.used)
						{
							try
							{
								if (!s_websocket_error)
								{
#ifdef WEB_SOCKET_USED
									_web_socket->send_event("no_flow_logoff");
#endif
								}
							}
							catch (int error)
							{
								ERROR << "error = " << error;
								events.push(566); // websocket_error
							}
						}

						break;
					}
				}
				else
				{
					// reset after seeing flow
					elapsed_seconds = 0;
				}

				continue;
			}
			case 9 ... 112:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 113:
prev_flow_acc = trans1.accumulation;
				boost::this_thread::sleep(boost::posix_time::seconds(1));
				if (prev_flow_acc == trans1.accumulation)
				{
					elapsed_seconds++;
					if (elapsed_seconds >= no_flow_time_limit_sec)
					{
						WARNING << "NO FLOW LOG OFF >> no_flow_time_limit_sec = " << no_flow_time_limit_sec << "; elapsed_seconds = " << elapsed_seconds;
						alarm_code = 4;	  // no flow logoff
						trans1.alarm = 4; // no flow logoff
						trans1.closing = true;
						seq_events.push(7); // transaction complete

						// send websocket event
						if (websocket_config.used)
						{
							try
							{
								if (!s_websocket_error)
								{
#ifdef WEB_SOCKET_USED
									_web_socket->send_event("no_flow_logoff");
#endif
								}
							}
							catch (int error)
							{
								ERROR << "error = " << error;
								events.push(566); // websocket_error
							}
						}

						break;
					}
				}
				else
				{
					// reset after seeing flow
					elapsed_seconds = 0;
				}

				continue;
			case 114 ... 500:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			default:
			{
				ERROR << "screen unhandled >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			}
			}

			break;
		}
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		return;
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

	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

void portalogic::inactivity_logoff(void) // 911
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	boost::this_thread::sleep(boost::posix_time::seconds(5)); // delay for inactivity_logoff_timer to be set

	float inactivity_logoff_timer_sec = 0, elapsed_seconds = 0;

	try
	{
		while (true)
		{
			inactivity_logoff_timer_sec = inactivity_logoff_timer * 60; // recalculate logoff time in case of app update
			boost::this_thread::sleep(boost::posix_time::seconds(1));
			if (mo_lvk204_25_config.used)
			{
				if (!user_activity)
				{
					elapsed_seconds++;
					if (elapsed_seconds >= inactivity_logoff_timer_sec)
					{
						seq_events.push(26); // inactivity limit reached
						elapsed_seconds = 0;
					}
				}
				else
				{
					user_activity = false;
					elapsed_seconds = 0;
				}
			}
			else
			{
				ERROR << "sequence of operation not handled";
			}
		}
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

	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

void portalogic::update_app_flow(void) // 913
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	bool debug = false;
	std::string query;
	float cntr = 0;

	try
	{
		while (true)
		{
			// update app
			if (websocket_config.used)
			{
#ifdef WEB_SOCKET_USED
				try
				{
					if (!s_websocket_error)
					{
						if (trans1.in_progress && !trans1.complete)
						{
							_web_socket->send_flow_updated(1, trans1.accumulation, trans1.flow_rate, trans1.ph, trans1.spare1, trans1.high_level, trans1.sample_in_progress);
						}
						if (trans2.in_progress && !trans2.complete)
						{
							_web_socket->send_flow_updated(2, trans2.accumulation, trans2.flow_rate, trans2.ph, trans2.spare1, trans2.high_level, trans2.sample_in_progress);
						}
					}
				}
				catch (int error)
				{
					ERROR << "_web_socket->send_flow_updated >> error = " << error;
					events.push(566); // websocket_error
					return;
				}
#endif
			}

			// sleep
			boost::this_thread::sleep(boost::posix_time::milliseconds(200));

			// log
			if (debug)
			{
				cntr += 0.2;
				if (cntr >= 3)
				{
					INFO << "trans1.in_progress = " << trans1.in_progress << "; trans1.complete = " << trans1.complete << "; trans2.in_progress = " << trans2.in_progress << "; trans2.complete = " << trans2.complete;
					cntr = 0;
				}
			}
		}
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

	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

void portalogic::shutdown_station(void) // 914
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	std::vector<float> fvec_reset(1, 0);

	try
	{
		// log shutdown
		WARNING << "Station is shutting down";
		insert_alarm_history(1, "Station is shutting down", "Restore AC power to panel.");

		// shutdown the station
		int ret = system("shutdown now");

		INFO << "ret = " << ret;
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

	INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

/* Saved Code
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
