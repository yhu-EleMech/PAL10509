/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/main.hpp"

void portalogic::sequence_of_operation(void) // 985
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	std::vector<float> fvec, fvec_true(1, 1), fvec_reset(1, 0);
	std::string query, keypad_entry_padded, params, json_str,
		nozzle_type_string = screen_config.nozzle_type_string_1;
	std::vector<std::string> svec;
	std::vector<std::string>::iterator iter;
	int event_element = 0;
	boost::property_tree::ptree pt;
	std::stringstream ss;
	bool debug = false;

loop:

	try
	{
		// wait for an event
		for (;;)
		{
			if (seq_events.pop(event_element))
				break; // returns true if the queue is not empty
			boost::this_thread::sleep(boost::posix_time::milliseconds(100));
		}
		update_system_status();
		fvec.clear();

		// handle sequence event
		switch (event_element)
		{
#ifdef STREAM_EVENTS_USED
		case 1: // Proximity Card Swipe
		{
			INFO << "### Proximity Card Swipe; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 40:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 41: // swipe prox screen
			{
				reset_user(1);
				reset_trans(1);

				user1.access_number = stream_event_read_data;
				INFO << "access_number = " << user1.access_number;

				user_logged_in(user1.access_number, 1);
				switch (user1.account_status)
				{
				case -1: // wrong activation code
				{
					INFO << "wrong activation code";
					screen = 18; // wrong access number
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries++;
					break;
				}
				case 0: // wrong access number
				{
					INFO << "wrong access number";
					screen = 18; // wrong access number
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries++;
					break;
				}
				case 1: // account activated (not bill pay debit account)
				{
					INFO << "account activated";

					// handle credit pay
					if (user1.account_type == 2)
					{
						if (screen_config.bill_acceptor_used)
						{
							screen = 53; // add cash
							if (webrelay_config.used)
							{
								events.push(73);	  // webrelay_read_input_4
								relay_4_state = true; // enable bill acceptor
								events.push(74);	  // webrelay_control_relay_4

								if (screen_config.coins_used)
								{
									events.push(75); // webrelay_read_input_5
								}
							}
						}
						else if (screen_config.coins_used)
						{
							screen = 50; // add coins
							if (webrelay_config.used)
							{
								events.push(73); // webrelay_read_input_4
							}
						}
						else if (eport_config.used)
						{
							screen = 4; // enter volume needed
						}
						else
						{
							ERROR << "condition unhandled";
						}
					}
					else
					{
						screen = 46; // enter access number PIN
					}

					// change screen
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
					}
					login_retries = 0;
					break;
				}
				case 2: // account inactive
				{
					INFO << "account inactive";
					screen = 30; // account inactive
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries = 0;
					break;
				}
				case 3: // bill pay debit account
				{
					INFO << "bill pay debit account";

					// change screen
					screen = 46; // enter access number PIN
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
					login_retries = 0;
					break;
				}
				case 4: // access number inactive
				{
					INFO << "access number inactive";
					screen = 48; // inactive access number
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries = 0;
					break;
				}
				case 5: // truck missing (-5)
				{
					INFO << "there is no truck assigned to access number "
						 << user1.access_number;
					screen = 27; // truck inactive
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries = 0;
					break;
				}
				case 6: // truck inactive (-6)
				{
					INFO << "truck is inactive >> user1.truck_number = "
						 << user1.truck_number;
					screen = 27; // truck inactive
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries = 0;
					break;
				}
				case 7: // account blocked (-7)
				{
					INFO << "this account is blocked from logging in >> user1.truck_number = "
						 << user1.truck_number;
					break;
				}
				default:
				{
					ERROR << "user1.account_status unhandled >> user1.account_status = "
						  << user1.account_status;
					break;
				}
				}
				if (login_retries >= 10)
				{
					insert_alarm_history(
						3, "A user has swiped an incorrect card ten times in a row.",
						"This behaviour is odd.");
					login_retries = 0;
				}

				if (plc_config.hmi_used)
				{
					events.push(111); // modbus_plc_start_flow
				}
				break;
			}
			case 42 ... 99:
			case 101:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100:
			case 102:
			case 202: // home_screen, swipe proximity card, PLC OIU: swipe card
			{
				if (trans1.in_progress || trans2.in_progress)
				{
					INFO << "transaction in progress; take no action";
					break;
				}

				// check if station is closed
				if (station_closed)
				{
					INFO << "station is closed; take no action";
					break;
				}

				// check if system is ready and PLC is OK
				if (!controller_ok || !station_ok)
				{
					INFO << "controller or station are not OK; take no action";
					break;
				}

				reset_user(1);
				user1.access_number = stream_event_read_data;
				INFO << "access_number = " << user1.access_number;

				// log user in
				user_logged_in(user1.access_number, 1);
				switch (user1.account_status)
				{
				case -1: // wrong activation code (-1)
				{
					INFO << "wrong activation code";
					user1.access_number = "-1";
					break;
				}
				case 0: // wrong access number (-1)
				{
					INFO << "wrong access number";
					user1.access_number = "-1";
					break;
				}
				case 1: // account activated (not bill pay debit account)
				{
					INFO << "account activated";

					// open gate
					if ((station_type == GATE) && restclient_config.used)
					{
						events.push(137); // pulse_webrelay_relay_1
					}
					break;
				}
				case 2: // account inactive (-2)
				{
					INFO << "account inactive";
					user1.access_number = "-2";
					break;
				}
				case 3: // bill pay debit account (-3: non-positive balance)
				{
					INFO << "bill pay debit account";
					if (user1.account_balance <= 0)
					{
						user1.access_number = "-3";
						INFO << " user1.account_balance is less than or equal to 0; take no action";
					}
					else if ((station_type == GATE) && restclient_config.used) // open gate
					{
						events.push(137); // pulse_webrelay_relay_1
					}
					break;
				}
				case 4: // access number inactive (-4)
				{
					INFO << "access number inactive";
					user1.access_number = "-4";
					break;
				}
				case 5: // truck missing (-5)
				{
					INFO << "there is no truck assigned to access number "
						 << user1.access_number;
					user1.access_number = "-5";
					break;
				}
				case 6: // truck inactive (-6)
				{
					INFO << "truck is inactive >> user1.truck_number = "
						 << user1.truck_number;
					user1.access_number = "-6";
					break;
				}
				case 7: // account blocked (-7)
				{
					INFO << "this account is blocked from logging in >> user1.truck_number = "
						 << user1.truck_number;
					user1.access_number = "-7";
					break;
				}
				default:
				{
					ERROR << "user1.account_status unhandled >> user1.account_status = "
						  << user1.account_status;
					break;
				}
				}

				// handle custom SCADA
				if (plc_config.custom_scada_used && modbus_plc_config.used)
				{
					if ((user1.account_status == 1) || (user1.account_status == 3))
					{
						events.push(111); // modbus_plc_start_flow
					}
					else if (user1.access_number.at(0) == '-') // show error screen
					{
						events.push(111); // modbus_plc_start_flow
					}
				}

				// notify app
				if (websocket_config.used && general_config.node_app_used)
				{
#ifdef WEB_SOCKET_USED
					try
					{
						if (!s_websocket_error)
						{
							_web_socket->send_event_data("card_scanned", "accessNumber",
														 user1.access_number);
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
				break;
			}
			case 103 ... 201:
			case 203 ... 300:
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
#endif
		case 2: // Node App: trans 1 start flow
		{
			INFO << "### Node App: trans 1 start flow; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143:
			{
				if (websocket_config.used)
				{
// set data from touchscreen
#ifdef WEB_SOCKET_USED
					trans1.product_type = _web_socket->trans1_started_data.product_type;
					trans1.product_type_sub_type =
						_web_socket->trans1_started_data.product_type_sub_type;
					trans1.requested_volume =
						_web_socket->trans1_started_data.requested_volume;
					trans1.manifest_number =
						_web_socket->trans1_started_data.manifest_number;
					trans1.spare1 = _web_socket->trans1_started_data.spare1;
					trans1.spare2 = _web_socket->trans1_started_data.spare2;
					trans1.spare3 = _web_socket->trans1_started_data.spare3;
					trans1.spare4 = _web_socket->trans1_started_data.spare4;
					trans1.spare5 = _web_socket->trans1_started_data.spare5;
					trans1.spare9 = _web_socket->trans1_started_data.spare9;
					trans1.spare12 = _web_socket->trans1_started_data.spare12;
					trans1.spare13 = _web_socket->trans1_started_data.spare13;
					trans1.spare14 = _web_socket->trans1_started_data.spare14;
#endif
				}

				exe_controller_command(CONTR_START_TRANS_1);
				events.push(913); // update_app_flow
				break;
			}
			case 144 ... 300:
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
		case 3: // Node App: trans 2 start flow
		{
			INFO << "### Node App: trans 2 start flow; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143:
			{
				if (websocket_config.used)
				{
// set data from touchscreen
#ifdef WEB_SOCKET_USED
					trans2.product_type = _web_socket->trans2_started_data.product_type;
					trans2.product_type_sub_type =
						_web_socket->trans2_started_data.product_type_sub_type;
					trans2.requested_volume =
						_web_socket->trans2_started_data.requested_volume;
					trans2.manifest_number =
						_web_socket->trans2_started_data.manifest_number;
					trans2.spare9 = _web_socket->trans2_started_data.spare9;
					trans2.spare12 = _web_socket->trans2_started_data.spare12;
					trans2.spare13 = _web_socket->trans2_started_data.spare13;
					trans2.spare14 = _web_socket->trans2_started_data.spare14;
#endif
				}

				exe_controller_command(CONTR_START_TRANS_2);
				events.push(913); // update_app_flow
				break;
			}
			case 144 ... 300:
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
		case 6: // Node App: print receipt
		{
			INFO << "### Node App: print receipt; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143:
			{
				events.push(47); // print_receipt_trans1
				break;
			}
			case 144 ... 300:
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
		case 7: // transaction 1 complete
		{
			INFO << "### transaction 1 complete; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 6:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 7 ... 8: // dispensing: on/pause
			{
				exe_controller_command(CONTR_STOP_FLOW);

				// subtract dispensed amount for correct screen display
				if ((station_type == WATER) && !manual_stop_used &&
					(trans1.accumulation > trans1.requested_volume))
				{
					trans1.accumulation = trans1.requested_volume;
				}

				// change screens if there is no alarm
				if (controller_ok)
				{
					// recalculate purchase amount
					if (user1.account_type != 2)
					{
						calculate_purchase_amount(1, trans1.accumulation);
					}

					// set screen
					if (trans1.alarm)
					{
						// go home for alarm
						if (screen_config.card_swipe_login)
						{
							screen = 41; // swipe prox screen
						}
						else if (station_closed)
						{
							screen = 12; // station closed
						}
						else
						{
							screen = 20; // start screen
						}

						// change screens
						if (mo_lvk204_25_config.used)
						{
							events.push(156); // matrix_display_change_screens
						}
					}
					else
					{
						screen = 9; // sale recorded

						// change screens
						if (mo_lvk204_25_config.used)
						{
							events.push(156); // matrix_display_change_screens
						}

						// after a delay, change screen if there is no receipt yes/no selection
						if (!printer_config.used)
						{
							if (mo_lvk204_25_config.used)
							{
								events.push(158); // matrix_display_change_screen_after_delay
							}
						}
					}
				}

				exe_controller_command(CONTR_CLOSE_TRANS_1);
				try
						{
							if (!s_websocket_error)
							{
#ifdef WEB_SOCKET_USED
								_web_socket->send_event("transaction_complete");
#endif
							}
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(566); // websocket_error
						}
				break;
			}
			case 9 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143: // node app
			case 201 ... 208: // PLC/OIU
			{
				// stop flow and close the transaction
				if (plc_config.fill_points_used)
				{
					exe_controller_command(CONTR_CLOSE_TRANS_1);
				}
				else
				{
					if (thr_ev_913.get())
						thr_ev_913->interrupt(); // update_app_flow

					if (!trans1.complete)
					{
						exe_controller_command(CONTR_STOP_FLOW);
					}

					exe_controller_command(CONTR_CLOSE_TRANS_1);
				}

				// send event
				if (websocket_config.used)
				{
					if (plc_config.fill_points_used)
					{
						try
						{
							if (!s_websocket_error)
							{
#ifdef WEB_SOCKET_USED
								_web_socket->send_event("fill_point_1_complete");
#endif
							}
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(566); // websocket_error
						}
					}
					else
					{
						try
						{
							if (!s_websocket_error)
							{
#ifdef WEB_SOCKET_USED
								_web_socket->send_event("transaction_complete");
#endif
							}
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(566); // websocket_error
						}
					}
				}
				break;
			}
			case 144 ... 200:
			case 209 ... 300:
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
		case 8: // Node App: user 1 logged in
		{
			INFO << "### Node App: user 1 logged in; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143:
			{
				if (websocket_config.used)
				{
// set data
#ifdef WEB_SOCKET_USED
					reset_user(1);
					reset_trans(1);

					user1.access_number = _web_socket->user1.access_number;
					user1.truck_number = _web_socket->user1.truck_number;
					trans1.access_number = _web_socket->user1.access_number;

					user_logged_in(user1.access_number, 1);

					switch (user1.account_status)
					{
					case -1: // wrong activation code
					{
						INFO << "wrong activation code";
						break;
					}
					case 0: // wrong access number
					{
						INFO << "wrong access number";
						break;
					}
					case 1: // account activated (not bill pay debit account)
					{
						switch (user1.account_type)
						{
						case 1: // bill pay
						{
							INFO << "account activated >> bill pay";
							break;
						}
						case 2: // credit pay
						{
							INFO << "account activated >> credit pay";
							break;
						}
						case 3: // pre-pay
						{
							INFO << "account activated >> pre-pay";
							break;
						}
						default:
						{
							ERROR << "user1.account_type unhandled >> user1.account_type = "
								  << user1.account_type;
							break;
						}
						}
						break;
					}
					case 2: // account inactive
					{
						INFO << "account inactive";
						break;
					}
					case 3: // bill pay debit account
					{
						INFO << "bill pay debit account";
						break;
					}
					case 4: // access number inactive
					{
						INFO << "access number inactive";
						break;
					}
					case 5: // truck missing
					{
						INFO << "there is no truck assigned to access number "
							 << user1.access_number;
						break;
					}
					case 6: // truck inactive
					{
						INFO << "truck is inactive >> user1.truck_number = "
							 << user1.truck_number;
						break;
					}
					case 7: // account blocked
					{
						INFO << "this account is blocked from logging in >> user1.truck_number = "
							 << user1.truck_number;
						break;
					}
					default:
					{
						ERROR
							<< "user1.account_status unhandled >> user1.account_status = "
							<< user1.account_status;
						break;
					}
					}
#endif
				}
				break;
			}
			case 144 ... 300:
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
		case 9: // Node App: user 1 logged out
		{
			INFO << "### Node App: user 1 logged out; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 300:
			{
				if (!trans1.in_progress)
				{
					reset_user(1);
				}

				if (eport_config.used)
				{
					eport_waiting_for_card_swipe = false;
					try
					{
#ifdef EPORT_USED
						_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(521); // eport_error
						throw -1;
					}
				}
				break;
			}
			default:
			{
				ERROR << "screen unhandled >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			}
			}
			break;
		}
		case 10: // initial screen setup
		{
			INFO << "### initial screen setup; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 19:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 20: // start screen
			{
				if (station_closed)
				{
					seq_events.push(11); // station closed
					break;
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 21 ... 40:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 41: // swipe prox screen
			{
				if (station_closed)
				{
					seq_events.push(11); // station closed
					break;
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 42 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 102: // home screen, select language screen, swipe proximity
							  // card screen
			{
				if (station_closed)
				{
					seq_events.push(11); // station closed
					break;
				}
				break;
			}
			case 103 ... 128:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 129: // confirm screen
			{
				if (station_closed)
				{
					seq_events.push(11); // station closed
					break;
				}
				break;
			}
			case 130 ... 300:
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
		case 11: // station closed
		{
			INFO << "### station closed; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 19:
			{
				INFO << "station closed on hold";
				station_closed_on_hold = true;
				break;
			}
			case 20: // start screen
			{
				screen = 12; // station closed
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens

				if (websocket_config.used && general_config.node_app_used)
				{
					try
					{
						if (!s_websocket_error)
						{
#ifdef WEB_SOCKET_USED
							_web_socket->send_event("station_closed");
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
			case 21 ... 40:
			{
				INFO << "station closed on hold";
				station_closed_on_hold = true;
				break;
			}
			case 41: // swipe prox screen
			{
				screen = 12; // station closed
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				if (plc_config.custom_scada_used)
				{
					exe_controller_command(CONTR_UPDATE_STATION_STATUS);
				}
				if (websocket_config.used)
				{
					try
					{
						if (!s_websocket_error)
						{
#ifdef WEB_SOCKET_USED
							_web_socket->send_event("station_closed");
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
			case 42 ... 99:
			{
				INFO << "station closed on hold";
				station_closed_on_hold = true;
				break;
			}
			case 100 ... 102: // home screen, select language screen, swipe proximity card screen
			case 202:		  // PLC OIU: swipe card
			{
				// notify app
				if (websocket_config.used && general_config.node_app_used)
				{
					try
					{
						if (!s_websocket_error)
						{
#ifdef WEB_SOCKET_USED
							_web_socket->send_event("station_closed");
#endif
						}
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(566); // websocket_error
					}
				}

				// notify PLC
				// exe_controller_command(CONTR_UPDATE_STATION_STATUS);

				break;
			}
			case 103 ... 128:
			{
				INFO << "station closed on hold";
				station_closed_on_hold = true;
				break;
			}
			case 129: // confirm screen
			{
				// notify app
				if (websocket_config.used && general_config.node_app_used)
				{
					try
					{
						if (!s_websocket_error)
						{
#ifdef WEB_SOCKET_USED
							_web_socket->send_event("station_closed");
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
			case 130 ... 201:
			case 203 ... 300:
			{
				INFO << "station closed on hold";
				station_closed_on_hold = true;
				break;
			}
			default:
			{
				ERROR << "screen unhandled >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			}
			}
			break;
		}
		case 12: // station open
		{
			INFO << "### station open; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 11:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 12: // station closed screen
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens

				if (plc_config.custom_scada_used)
				{
					exe_controller_command(CONTR_UPDATE_STATION_STATUS);
				}
				break;
			}
			case 13 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 300:
			{
				// notify app
				if (websocket_config.used && general_config.node_app_used)
				{
					try
					{
						if (!s_websocket_error)
						{
#ifdef WEB_SOCKET_USED
							_web_socket->send_event("station_open");
#endif
						}
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(566); // websocket_error
					}
				}

				// notify PLC
				// exe_controller_command(CONTR_UPDATE_STATION_STATUS);

				break;
			}
			default:
			{
				ERROR << "screen unhandled >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			}
			}
			break;
		}
#if defined(MATRIX_DISPLAY_USED)
		case 15: // keypad enter button pressed
		{
			INFO << "### keypad enter button pressed; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1: // enter access number
			{
				if (!enable_submit_button)
					break;

				user1.access_number = keypad_entry;
				INFO << "user1.access_number = " << user1.access_number;

				user_logged_in(user1.access_number, 1);
				switch (user1.account_status)
				{
				case -1: // wrong activation code
				{
					INFO << "wrong activation code";
					screen = 18; // wrong access number
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries++;
					break;
				}
				case 0: // wrong access number
				{
					INFO << "wrong access number";
					screen = 18; // wrong access number
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries++;
					break;
				}
				case 1: // account activated (not bill pay debit account)
				{
					INFO << "account activated";

					// handle credit pay
					if (user1.account_type == 2)
					{
						if (screen_config.bill_acceptor_used)
						{
							screen = 53; // add cash
							if (webrelay_config.used)
							{
								events.push(73);	  // webrelay_read_input_4
								relay_4_state = true; // enable bill acceptor
								events.push(74);	  // webrelay_control_relay_4

								if (screen_config.coins_used)
								{
									events.push(75); // webrelay_read_input_5
								}
							}
						}
						else if (screen_config.coins_used)
						{
							screen = 50; // add coins
							if (webrelay_config.used)
							{
								events.push(73); // webrelay_read_input_4
							}
						}
						else if (eport_config.used)
						{
							if (eport_config.enter_PIN_used)
							{
								screen = 46; // enter access number PIN
							}
							else if (screen_config.nozzle_type_screen_used)
							{
								screen = 60; // nozzle type
							}
							else
							{
								screen = 4; // enter volume needed
							}
						}
						else
						{
							ERROR << "condition unhandled";
						}
					}
					else
					{
						screen = 46; // enter access number PIN
					}

					// change screen
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
					}
					login_retries = 0;
					break;
				}
				case 2: // account inactive
				{
					INFO << "account inactive";
					screen = 30; // account inactive
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries = 0;
					break;
				}
				case 3: // bill pay debit account
				{
					INFO << "bill pay debit account";

					// change screen
					screen = 46; // enter access number PIN
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
					login_retries = 0;
					break;
				}
				case 4: // access number inactive
				{
					INFO << "access number inactive";
					screen = 48; // inactive access number
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries = 0;
					break;
				}
				case 5: // truck missing (-5)
				{
					INFO << "there is no truck assigned to access number "
						 << user1.access_number;
					screen = 27; // truck inactive
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries = 0;
					break;
				}
				case 6: // truck inactive (-6)
				{
					INFO << "truck is inactive >> user1.truck_number = "
						 << user1.truck_number;
					screen = 27; // truck inactive
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
					login_retries = 0;
					break;
				}
				case 7: // account blocked
				{
					INFO << "this account is blocked from logging in >> user1.truck_number = "
						 << user1.truck_number;
					break;
				}
				default:
				{
					ERROR << "user1.account_status unhandled >> user1.account_status = "
						  << user1.account_status;
					break;
				}
				}
				if (login_retries >= 10)
				{
					insert_alarm_history(
						3, "A user has tried to enter their access number 10 times.",
						"This behaviour is suspicious.  They could be trying to guess a "
						"valid access number.");
					login_retries = 0;
				}

				break;
			}
			case 3: // display current access code volume
			{
				// Note: do not allow  manual fill for debit accounts
				if (screen_config.nozzle_type_screen_used)
				{
					screen = 60; // nozzle type
				}
				else
				{
					screen = 4; // enter volume needed
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 4: // enter volume needed
			{
				if (!enable_submit_button)
					break;

				trans1.requested_volume = stoi(keypad_entry);
				calculate_purchase_amount(1, trans1.requested_volume);
				INFO << "trans1.requested_volume = " << trans1.requested_volume
					 << "; trans1.purchase_amount = " << trans1.purchase_amount;

				// check volume limits
				if (user1.station_vol_limit_enabled)
				{
					if (trans1.requested_volume > user1.station_vol_limit)
					{
						INFO << "trans1.requested_volume is higher than "
								"user1.station_vol_limit >> user1.station_vol_limit = "
							 << user1.station_vol_limit;
						screen = 51; // insufficient station volume
						if (mo_lvk204_25_config.used)
						{
							events.push(156); // matrix_display_change_screens
							events.push(158); // matrix_display_change_screen_after_delay
						}
						break;
					}
				}
				if (user1.customer_vol_limit_enabled && (user1.account_type != 2))
				{
					if (trans1.requested_volume > user1.customer_vol_limit)
					{
						INFO << "trans1.requested_volume is higher than "
								"user1.customer_vol_limit >> trans1.requested_volume = "
							 << trans1.requested_volume << "; user1.customer_vol_limit = "
							 << user1.customer_vol_limit;
						screen = 52; // insufficient customer volume
						if (mo_lvk204_25_config.used)
						{
							events.push(156); // matrix_display_change_screens
							events.push(158); // matrix_display_change_screen_after_delay
						}
						break;
					}
				}

				// change screens
				if ((user1.account_type == 2) && eport_config.used) // credit pay
				{
					trans1.cash_balance = trans1.purchase_amount;
					screen = 5; // reload screen
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
				}
				else if (general_config.trucks_used && user1.account_debit &&
						 (trans1.requested_volume > user1.account_balance))
				{
					INFO << "truck " << user1.truck_number << " (debit) has asked for "
						 << trans1.requested_volume << " to be dispensed, but only has "
						 << user1.account_balance << " in their account";
					screen = 31; // insufficient balance
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
				}
				else if (general_config.accounts_used &&
						 (trans1.requested_volume > user1.account_balance))
				{
					if (user1.account_debit) // bill pay debit account
					{
						INFO << "account " << user1.account_number
							 << " (debit) has asked for " << trans1.requested_volume
							 << " to be dispensed, but their account balance is "
							 << user1.account_balance;
						screen = 31; // insufficient balance
						if (mo_lvk204_25_config.used)
						{
							events.push(156); // matrix_display_change_screens
							events.push(158); // matrix_display_change_screen_after_delay
						}
					}
					else if (user1.account_type == 1) // bill pay
					{
						INFO << "account " << user1.account_number
							 << " (bill pay) has asked for " << trans1.requested_volume
							 << " to be dispensed, and their account balance is "
							 << user1.account_balance;
						screen = 6; // dispensing ready screen
						if (mo_lvk204_25_config.used)
							events.push(156); // matrix_display_change_screens
						if (webrelay_config.used)
							events.push(68); // webrelay_reset_flow_acc
					}
					else if (user1.account_type == 3) // pre-pay
					{
						INFO << "account " << user1.account_number
							 << " (pre-pay) has asked for " << trans1.requested_volume
							 << " to be dispensed, but their account balance is "
							 << user1.account_balance;
						screen = 15; // volume entered is too high
						if (mo_lvk204_25_config.used)
							events.push(156); // matrix_display_change_screens
					}
					else
						ERROR << "user1.account_type unhandled; user1.account_type = "
							  << user1.account_type;
				}
				else if (general_config.trucks_used &&
						 (trans1.requested_volume > user1.truck_capacity))
				{
					INFO << "truck " << user1.truck_number
						 << " (not debit) has asked for " << trans1.requested_volume
						 << " to be dispensed, but their truck capacity is "
						 << user1.truck_capacity;
					screen = 28; // requested volume higher than truck's capacity
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
				}
				else // go to dispensing screen
				{
					screen = 6; // dispensing ready screen
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
					if (webrelay_config.used)
						events.push(68); // webrelay_reset_flow_acc
				}
				break;
			}
			case 5: // review purchase
			{
				seq_events.push(17); // start credit card transaction
				break;
			}
			case 6 ... 7:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 8 ... 9: // sale recorded
			{
				if (printer_config.used && !printer_config.auto_print_receipt)
				{
					events.push(47); // print_receipt_trans1
					screen = 10;	 // receipt done
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
						events.push(158); // matrix_display_change_screen_after_delay
					}
				}
				break;
			}
			case 10 ... 12:
			case 14 ... 19:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 13:
			case 20: // start screen
			{
				INFO << "keypad_entry = " << keypad_entry
					 << "; admin_code = " << admin_code;
				if (!keypad_entry.empty())
				{
					try
					{
						if (stoi(keypad_entry) == admin_code)
						{
							if (mo_lvk204_25_config.used)
							{
								screen = 43;	  // matrix orbital setup
								events.push(156); // matrix_display_change_screens
							}
							else
							{
								WARNING << "admin code correct, but not handled";
							}
						}
						else
						{
							INFO << "entry is wrong";
							keypad_entry.clear();
						}
					}
					catch (const std::exception &e)
					{
						ERROR << "admin code entry failed >> e.what() = " << e.what()
							  << "; keypad_entry = " << keypad_entry;
						keypad_entry.clear();
					}
				}
				else if (station_ok && controller_ok && !station_closed)
				{
					screen = 61;	  // stop key help
					events.push(156); // matrix_display_change_screens
				}
				break;
			}
			case 21 ... 40:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 41: // swipe prox screen
			{
				INFO << "keypad_entry = " << keypad_entry
					 << "; admin_code = " << admin_code;
				if (!keypad_entry.empty() && station_ok && controller_ok &&
					!station_closed)
				{
					try
					{
						if (stoi(keypad_entry) == admin_code)
						{
							screen = 43; // matrix orbital setup
							if (mo_lvk204_25_config.used)
								events.push(156); // matrix_display_change_screens
						}
						else
						{
							INFO << "entry is wrong";
							keypad_entry.clear();
						}
					}
					catch (const std::exception &e)
					{
						ERROR << "admin code entry failed >> e.what() = " << e.what()
							  << "; keypad_entry = " << keypad_entry;
						keypad_entry.clear();
					}
				}
				else
				{
					screen = 61; // stop key help
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
				}
				break;
			}
			case 42:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 43: // matrix orbital setup
			{
				if (!enable_submit_button)
					break;

				if (keypad_entry == "1") // reboot
				{
					if (mo_lvk204_25_config.used)
					{
						_mo_lvk204_25->screen67(); // please wait
					}

					INFO << "reboot command given by user";
					int ret = system("reboot");
					INFO << "reboot >> ret = " << ret;
				}
				else if (keypad_entry == "2") // shutdown
				{
					if (mo_lvk204_25_config.used)
					{
						_mo_lvk204_25->screen67(); // please wait
					}

					INFO << "shutdown command given by user";
					int ret = system("shutdown now");
					INFO << "shutdown >> ret = " << ret;
				}
				else if (keypad_entry == "3") // network
				{
					screen = 66; // matrix orbital setup - brightness
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
				}
				else if (keypad_entry == "4") // contrast
				{
					screen = 45; // matrix orbital setup - contrast
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
				}
				else if (keypad_entry == "5") // brightness
				{
					screen = 44; // matrix orbital setup - brightness
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
				}
				else
				{
					ERROR << "case unhandled >> keypad_entry = " << keypad_entry;
				}

				break;
			}
			case 44 ... 45:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 46: // enter access number PIN
			{
				if (!enable_submit_button)
					break;

				int entered_access_pin = stoi(keypad_entry);
				INFO << "entered_access_pin = " << entered_access_pin
					 << "; user1.access_pin = " << user1.access_pin;

				if (user1.access_pin == entered_access_pin)
				{
					if (user1.account_debit)
					{
						screen = 3; // display current access code volume
						if (mo_lvk204_25_config.used)
							events.push(156); // matrix_display_change_screens
					}
					else
					{
						switch (user1.account_type)
						{
						case 1: // bill pay
						{
							if (screen_config.auto_manual_fill_screen_used)
							{
								screen = 59; // auto/manual fill
							}
							else if (screen_config.nozzle_type_screen_used)
							{
								screen = 60; // nozzle type
							}
							else
							{
								screen = 4; // enter volume needed
							}
							if (mo_lvk204_25_config.used)
								events.push(156); // matrix_display_change_screens
							break;
						}
						case 2: // credit pay
						{
							if (screen_config.nozzle_type_screen_used)
							{
								screen = 60; // nozzle type
							}
							else
							{
								screen = 4; // enter volume needed
							}
							if (mo_lvk204_25_config.used)
								events.push(156); // matrix_display_change_screens
							break;
						}
						case 3: // pre-pay
						{
							screen = 3; // display current access code volume
							if (mo_lvk204_25_config.used)
								events.push(156); // matrix_display_change_screens
							break;
						}
						default:
						{
							ERROR << "user1.account_type unhandled >> user1.account_type = "
								  << user1.account_type;
							break;
						}
						}
					}
					login_retries = 0;
				}
				else // wrong PIN
				{
					if (login_retries >= 10)
					{
						insert_alarm_history(
							3, "A user has tried to enter their PIN 10 times.",
							"This behaviour is suspicious.  They could be trying to guess "
							"a valid PIN.");
						login_retries = 0;
						if (screen_config.card_swipe_login)
						{
							screen = 41; // swipe prox screen
						}
						else
						{
							screen = 20; // start screen
						}
						if (mo_lvk204_25_config.used)
							events.push(156); // matrix_display_change_screens
					}
					else
					{
						screen = 47; // wrong access number PIN
						if (mo_lvk204_25_config.used)
						{
							events.push(156); // matrix_display_change_screens
							events.push(158); // matrix_display_change_screen_after_delay
						}
						login_retries++;
					}
				}
				break;
			}
			case 47 ... 49:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 50: // add coins
			{
				// verify that a coin was entered
				if (!enable_submit_button)
					break;

				// change screens
				screen = 6; // dispensing: ready
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 51 ... 52:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 53: // add cash
			{
				// verify that a bill was inserted
				if (!enable_submit_button)
					break;

				// change screens
				screen = 6; // dispensing: ready
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 54 ... 57:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 58: // payment method
			{
				switch (payment_type_num)
				{
				case 1: // account
				{
					screen = 1; // enter access number
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
					break;
				}
				case 2: // credit card
				{
					user1.access_number = "999999";
					user_logged_in(user1.access_number, 1);
					trans1.credit_card_payment = true;

					if (eport_config.enter_PIN_used)
					{
						screen = 46; // enter access number PIN
					}
					else if (screen_config.nozzle_type_screen_used)
					{
						screen = 60; // nozzle type
					}
					else
					{
						screen = 4; // enter volume needed
					}

					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
					}
					break;
				}
				case 3: // cash
				{
					user1.access_number = "999999";
					user_logged_in(user1.access_number, 1);
					trans1.cash_payment = true;
					if (screen_config.nozzle_type_screen_used)
					{
						screen = 60; // nozzle type
					}
					else if (screen_config.bill_acceptor_used)
					{
						screen = 53; // add cash
						if (webrelay_config.used)
						{
							events.push(73);	  // webrelay_read_input_4
							relay_4_state = true; // enable bill acceptor
							events.push(74);	  // webrelay_control_relay_4

							if (screen_config.coins_used)
							{
								events.push(75); // webrelay_read_input_5
							}
						}
					}
					else if (screen_config.coins_used)
					{
						screen = 50; // add coins
						if (webrelay_config.used)
						{
							events.push(73); // webrelay_read_input_4
						}
					}

					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
					break;
				}
				default:
				{
					ERROR << "payment_type_num unhandled >> payment_type_num = "
						  << payment_type_num;
					break;
				}
				}
				break;
			}
			case 59: // auto/manual fill
			{
				switch (fill_mode_num)
				{
				case 1: // auto
				{
					manual_stop_used = false;
					if (screen_config.nozzle_type_screen_used)
					{
						screen = 60; // nozzle type
					}
					else
					{
						screen = 4; // enter volume needed
					}

					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
					break;
				}
				case 2: // manual
				{
					manual_stop_used = true;

					// check volume limits
					if (user1.station_vol_limit_enabled)
					{
						if (user1.station_vol_limit <= 0)
						{
							INFO << "user1.station_vol_limit is not positive >> "
									"user1.station_vol_limit = "
								 << user1.station_vol_limit;
							screen = 51; // insufficient station volume
							if (mo_lvk204_25_config.used)
							{
								events.push(156); // matrix_display_change_screens
								events.push(158); // matrix_display_change_screen_after_delay
							}
							break;
						}
					}
					if (user1.customer_vol_limit_enabled && (user1.account_type != 2))
					{
						if (trans1.requested_volume <= 0)
						{
							INFO << "user1.customer_vol_limit is not positive >> "
									"user1.customer_vol_limit = "
								 << user1.customer_vol_limit;
							screen = 52; // insufficient customer volume
							if (mo_lvk204_25_config.used)
							{
								events.push(156); // matrix_display_change_screens
								events.push(158); // matrix_display_change_screen_after_delay
							}
							break;
						}
					}

					if (screen_config.nozzle_type_screen_used)
					{
						screen = 60; // nozzle type
					}
					else
					{
						screen = 6; // dispensing: ready
					}

					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
					break;
				}
				default:
				{
					ERROR << "fill_mode_num unhandled >> fill_mode_num = "
						  << fill_mode_num;
					break;
				}
				}
				break;
			}
			case 60: // nozzle type
			{
				if (manual_stop_used)
				{
					screen = 6; // dispensing: ready
				}
				else if (payment_type_num == 3)
				{
					// set screen
					if (screen_config.bill_acceptor_used)
					{
						screen = 53; // add cash
					}
					if (screen_config.coins_used)
					{
						screen = 50; // add coins
					}
					else
					{
						ERROR << "case unhandled";
					}

					// read pulses from webrelay
					if (webrelay_config.used)
					{
						events.push(73);	  // webrelay_read_input_4
						relay_4_state = true; // enable bill acceptor
						events.push(74);	  // webrelay_control_relay_4
					}
				}
				else
				{
					screen = 4; // enter volume needed
				}

				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 61:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 62: // enter key help
			{
				screen = 63; // sel key help

				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 63:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 64: // review help
			{
				screen = 65; // ready help
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 65:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 66: // matrix orbital setup - network
			{
				// save and apply network
				try
				{
					_yaml->set_network(netplan_info);
					_yaml->apply_network();
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					break;
				}

				// change screens
				screen = 43; // matrix orbital setup screens
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 67 ... 300:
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
		case 16: // keypad number pressed
		{
			INFO << "### keypad number pressed >> keypad_number = " << keypad_number << "; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1: // enter access number
			{
				if (keypad_entry.size() < 6)
				{
					keypad_entry.append(keypad_number);
					if (keypad_entry == "0") // make sure number is above minimum
					{
						keypad_entry.clear();
						break;
					}
					else if (keypad_entry.size())
					{
						enable_submit_button = true;
					}

					if (mo_lvk204_25_config.used)
					{
						try
						{
#ifdef MATRIX_DISPLAY_USED
							_mo_lvk204_25->call_write_text(13, 3, keypad_entry);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(522); // mo_lvk204_error
							break;
						}
					}
					INFO << "keypad_entry = " << keypad_entry;
				}
				break;
			}
			case 2 ... 3:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 4: // enter volume needed
			{
				if (keypad_entry.size() < 5)
				{
					keypad_entry.append(keypad_number);
					if (keypad_entry == "0") // make sure number is above minimum
					{
						keypad_entry.clear();
						break;
					}
					else
					{
						enable_submit_button = true;
					}

					if (mo_lvk204_25_config.used)
					{
						try
						{
#ifdef MATRIX_DISPLAY_USED
							_mo_lvk204_25->call_write_text(12, 3, keypad_entry);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(522); // mo_lvk204_error
							break;
						}
					}
					INFO << "keypad_entry = " << keypad_entry;
				}
				break;
			}
			case 5 ... 12:
			case 14 ... 19:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 13:
			case 20: // station fault, start screen
			{
				keypad_entry.append(keypad_number);
				INFO << "keypad_entry = " << keypad_entry;
				break;
			}
			case 21 ... 40:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 41: // swipe prox screen
			{
				keypad_entry.append(keypad_number);
				INFO << "keypad_entry = " << keypad_entry;
				break;
			}
			case 42:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 43: // matrix orbital setup
			{
				if (keypad_entry.size() < 1)
				{
					keypad_entry.append(keypad_number);
					if ((stoi(keypad_entry) <= 0) ||
						(stoi(keypad_entry) > 5)) // make sure number is above minimum
					{
						keypad_entry.clear();
						break;
					}
					else if (keypad_entry.size() == 1)
					{
						enable_submit_button = true;
					}

					try
					{
#ifdef MATRIX_DISPLAY_USED
						_mo_lvk204_25->call_write_text(7, 4, keypad_entry);
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(522); // mo_lvk204_error
						break;
					}

					INFO << "keypad_entry = " << keypad_entry;
				}
				break;
			}
			case 44 ... 45:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 46: // enter access number PIN
			{
				if (keypad_entry.size() < 4)
				{
					keypad_entry.append(keypad_number);
					if (keypad_entry == "0") // make sure number is above minimum
					{
						keypad_entry.clear();
						break;
					}
					else if (keypad_entry.size() == 4)
					{
						enable_submit_button = true;
					}

					if (mo_lvk204_25_config.used)
					{
						try
						{
#ifdef MATRIX_DISPLAY_USED
							_mo_lvk204_25->call_write_text(13, 3, keypad_entry);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(522); // mo_lvk204_error
							break;
						}
					}
					INFO << "keypad_entry = " << keypad_entry;
				}
				break;
			}
			case 47 ... 65:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 66: // matrix orbital setup - network
			{
				// update saved value
				switch (mo_cursor_y)
				{
				case 1: // ip address
				{
					netplan_info.network_ip.at(mo_cursor_x - 6) = keypad_number.front();
					break;
				}
				case 2: // subnet
				{
					netplan_info.network_subnet.at(mo_cursor_x - 6) = keypad_number.front();
					break;
				}
				case 3: // gateway
				{
					netplan_info.network_gateway.at(mo_cursor_x - 6) = keypad_number.front();
					break;
				}
				case 4: // DNS
				{
					netplan_info.network_dns.at(mo_cursor_x - 6) = keypad_number.front();
					break;
				}
				default:
				{
					ERROR << "case unhandled >> mo_cursor_y = " << mo_cursor_y;
					break;
				}
				}

				// write text
				try
				{
#ifdef MATRIX_DISPLAY_USED
					if (true)
					{
						INFO << "mo_cursor_x = " << mo_cursor_x << "; mo_cursor_y = " << mo_cursor_y << "; keypad_entry = " << keypad_entry;
						INFO << "IP = " << netplan_info.network_ip << "; SUBNET = " << netplan_info.network_subnet << "; GATEWAY = " << netplan_info.network_gateway << "; DNS1 = " << netplan_info.network_dns;
					}
					_mo_lvk204_25->call_write_text(mo_cursor_x, mo_cursor_y, keypad_number);

					// increase cursor position by one
					mo_cursor_x++;

					// if the cursor is on a period, skip it
					if ((mo_cursor_x == 9) || (mo_cursor_x == 13) || (mo_cursor_x == 17))
					{
						mo_cursor_x++;
					}

					// reset cursor to beggining if at end
					if (mo_cursor_x >= 21)
					{
						mo_cursor_x = 6;
					}

					// move cursor
					_mo_lvk204_25->call_write_command(
						_mo_lvk204_25->C_SET_CURSOR_POSITION, mo_cursor_x, mo_cursor_y);
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}

				break;
			}
			case 67 ... 300:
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
#endif
#ifdef EPORT_USED
		case 17: // start credit card transaction
		{
			INFO << "### start credit card transaction; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 3:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 4: // confirm purchase
			{
				trans1.product_type = _web_socket->trans1_started_data.product_type;
				trans1.product_type_sub_type =
					_web_socket->trans1_started_data.product_type_sub_type;
				trans1.requested_volume =
					_web_socket->trans1_started_data.requested_volume;
				trans1.manifest_number =
					_web_socket->trans1_started_data.manifest_number;
				trans1.spare1 = _web_socket->trans1_started_data.spare1;
				trans1.spare2 = _web_socket->trans1_started_data.spare2;
				trans1.spare3 = _web_socket->trans1_started_data.spare3;
				trans1.spare4 = _web_socket->trans1_started_data.spare4;
				trans1.spare5 = _web_socket->trans1_started_data.spare5;
				trans1.spare9 = _web_socket->trans1_started_data.spare9;
				trans1.spare12 = _web_socket->trans1_started_data.spare12;
				trans1.spare13 = _web_socket->trans1_started_data.spare13;
				trans1.spare14 = _web_socket->trans1_started_data.spare14;
				
				// calculate trans1.purchase_amount
				calculate_purchase_amount(1, trans1.requested_volume);

				// send purchase amount to touchscreen
				_web_socket->send_event_data("confirm_purchase", "purchaseAmount",
														std::to_string(trans1.purchase_amount));
				break;
			}
			case 5: // start purchase
			{
				trans1.product_type = _web_socket->trans1_started_data.product_type;
				trans1.product_type_sub_type =
					_web_socket->trans1_started_data.product_type_sub_type;
				trans1.requested_volume =
					_web_socket->trans1_started_data.requested_volume;
				trans1.manifest_number =
					_web_socket->trans1_started_data.manifest_number;
				trans1.spare1 = _web_socket->trans1_started_data.spare1;
				trans1.spare2 = _web_socket->trans1_started_data.spare2;
				trans1.spare3 = _web_socket->trans1_started_data.spare3;
				trans1.spare4 = _web_socket->trans1_started_data.spare4;
				trans1.spare5 = _web_socket->trans1_started_data.spare5;
				trans1.spare9 = _web_socket->trans1_started_data.spare9;
				trans1.spare12 = _web_socket->trans1_started_data.spare12;
				trans1.spare13 = _web_socket->trans1_started_data.spare13;
				trans1.spare14 = _web_socket->trans1_started_data.spare14;
				
				// calculate trans1.purchase_amount
				calculate_purchase_amount(1, trans1.requested_volume);

				// communicate to ePort
				INFO << "trans1.requested_volume = " << trans1.requested_volume
					 << "; trans1.purchase_amount = " << trans1.purchase_amount
					 << "; trans1.purchase_rate = " << trans1.purchase_rate;
				events.push(51); // eport_wait_for_card_swipe

				screen = 16;
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens

				break;
			}
			case 6 ... 124:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 125: // credit card transaction screen
			{
				// get sequence event parameters
				try
				{
					if (!s_mysql_error)
					{
						query = "select Params from Task where pkTask = 9";
						svec = _mysql_db->string_from_mysql(query, "Params");
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->string_from_mysql >> error = "
						  << error;
					events.push(502); // mysql_query_error
					throw -1;
				}
				params = svec.at(0);

				// read JSON
				try
				{
					ss.str(std::string()); // clear
					ss << params;		   // load params
					boost::property_tree::read_json(ss, pt);
					trans1.requested_volume = pt.get<int>("trans1.requested_volume");
					user1.account_debit = pt.get<bool>("account_debit");
				}
				catch (const boost::property_tree::ptree_error &e)
				{
					ERROR << "e.what() = " << e.what();
					insert_alarm_history(2, "JSON parse error",
										 "Contact EleMech about this bug.");
				}

				// calculate trans1.purchase_amount
				calculate_purchase_amount(1, trans1.requested_volume);

				// push event
				INFO << "trans1.requested_volume = " << trans1.requested_volume
					 << "; user1.account_debit = " << user1.account_debit
					 << "; trans1.purchase_amount = " << trans1.purchase_amount
					 << "; trans1.purchase_rate = " << trans1.purchase_rate;
				events.push(51); // eport_wait_for_card_swipe
				break;
			}
			case 126 ... 300:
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
		case 18: // cancel credit card transaction (used by front end)
		{
			INFO << "### cancel credit card transaction; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 15:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				if (thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				screen = 5;					// review purchase
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 17 ... 112:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 113: // dispensing screen
			{
				if (thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				break;
			}
			case 114 ... 118:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 119: // enter volume screen
			{
				if (thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				break;
			}
			case 120 ... 124:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 125: // credit card transaction screen
			{
				if (thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				break;
			}
			case 126 ... 300:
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
		case 19: // credit card transaction timeout
		{
			INFO << "### credit card transaction timeout; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 4:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 5: // review purchase
			{
				eport_waiting_for_card_swipe = false;
				screen = 49; // credit card timeout
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
				break;
			}
			case 6 ... 15:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				screen = 49; // credit card timeout
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
				break;
			}
			case 17 ... 37:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 38: // credit card processing
			{
				screen = 49; // credit card timeout
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
				break;
			}
			case 39 ... 124:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 125 ... 300:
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
		case 20: // credit card transaction authorization declined
		{
			INFO << "### credit card transaction authorization declined; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 4:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 5: // review purchase
			{
				eport_waiting_for_card_swipe = false;
				screen = 14; // auth declined
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
			}
			case 6 ... 15:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				screen = 14; // auth declined
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
				break;
			}
			case 17 ... 37:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 38: // credit card processing
			{
				screen = 14; // auth declined
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
				break;
			}
			case 39 ... 124:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 125 ... 300:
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
		case 21: // credit card transaction authorization OK
		{
			INFO << "### credit card transaction authorization OK; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 4:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 5: // reload screen
			{
				eport_waiting_for_card_swipe = false;
				screen = 6; // dispensing: ready
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 6 ... 15:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				events.push(52); // eport_process_transaction
				break;
			}
			case 17 ... 37:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 38: // credit card processing
			{
				events.push(52); // eport_process_transaction
				break;
			}
			case 39 ... 124:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 125 ... 300:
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
		case 22: // credit card transaction processed
		{
			INFO << "### credit card transaction processed; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 4:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 5: // review purchase
			{
				screen = 6; // dispensing: ready
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 6 ... 15:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				screen = 6; // dispensing: ready
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 17 ... 37:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 38: // credit card processing
			{
				screen = 6; // dispensing: ready
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 39 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 126:
			{
				// insert payment
				try
				{
					if (!s_mysql_error)
					{
						INFO << "InsertPayment >> user1.account_number = "
							 << user1.account_number
							 << "; eport_trans_num = " << trans1.eport_trans_num
							 << "; trans1.purchase_amount = " << trans1.purchase_amount
							 << "; cc_last_4 = " << trans1.cc_last_4;
						_mysql_db->InsertPayment(user1.account_number, trans1.eport_trans_num,
												 trans1.purchase_amount, trans1.cc_last_4);
					}
					#ifdef WEB_SOCKET_USED
						_web_socket->send_cc_trans_auth_ok();
					#endif
				}
				catch (int error)
				{
					ERROR << "_mysql_db->InsertPayment >> error = " << error;
					events.push(502); // mysql_query_error
				}

				break;
			}
			case 127 ... 300:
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
		case 23: // credit card transaction authorizing
		{
			INFO << "### credit card transaction authorizing; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 15:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				screen = 38; // credit card processing
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 17 ... 124:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 125 ... 300:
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
		case 24: // credit card transaction error
		{
			INFO << "### credit card transaction error; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 4:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 5: // review purchase
			{
				eport_waiting_for_card_swipe = false;
				screen = 14; // auth declined
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
			}
			case 6 ... 15:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				screen = 14; // auth declined
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
				break;
			}
			case 17 ... 37:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 38: // credit card processing
			{
				screen = 14; // auth declined
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(158); // matrix_display_change_screen_after_delay
				}
				break;
			}
			case 39 ... 124:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 125 ... 300:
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
#endif
		case 25: // water stop pressed
		{
			INFO << "### water stop pressed; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 6:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 7: // dispensing on
			{
				seq_events.push(28); // F2 Pressed (STOP)
				break;
			}
			case 8: // dispensing paused
			{
				seq_events.push(28); // F2 Pressed (STOP)
				break;
			}
			case 9 ... 112:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 113: // dispensing screen
			{
				// send websocket event
				if (websocket_config.used && general_config.node_app_used)
				{
					try
					{
						if (!s_websocket_error)
						{
#ifdef WEB_SOCKET_USED
							_web_socket->send_event("water_stop_pressed");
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
			case 114 ... 300:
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
		case 26: // inactivity limit reached
		{
			user_activity = false;
			switch (screen)
			{
			case 1 ... 6:
			{
				INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
				if (eport_config.used && thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 7 ... 8:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break;
			case 9 ... 11:
			{
				INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
				if (eport_config.used && thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 12 ... 13:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break;
			case 14 ... 19:
			{
				INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
				if (eport_config.used && thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 20:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break;
			case 21 ... 40:
			{
				INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
				if (eport_config.used && thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 41:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break;
			case 42 ... 99:
			{
				INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 100 ... 102:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break; // dispensing screen
			case 103 ... 112:
			{ // enter truck number screen ... confirm single pickup screen
				if (!trans1.in_progress || trans2.in_progress)
				{
					INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
					// reset ePort
					if ((user1.account_type == 2) && trans1.credit_card_payment) // credit pay
					{
						try
						{
#ifdef EPORT_USED
							_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(521); // eport_error
							break;
						}
					}
				}
				break;
			}
			case 113:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break; // dispensing screen
			case 114 ... 115:
			{ // print receipt screen, finished screen
				if (!trans1.in_progress || trans2.in_progress)
				{
					INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
					// reset ePort
					if ((user1.account_type == 2) && trans1.credit_card_payment) // credit pay
					{
						try
						{
#ifdef EPORT_USED
							_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(521); // eport_error
							break;
						}
					}
				}
				break;
			}
			case 116 ... 117:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break; // station hardware fault screen, station closed screen
			case 118 ... 124:
			{ // display truck volume screen ... account volume screen
				if (!trans1.in_progress || trans2.in_progress)
				{
					INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
					// reset ePort
					if ((user1.account_type == 2) && trans1.credit_card_payment) // credit pay
					{
						try
						{
#ifdef EPORT_USED
							_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(521); // eport_error
							break;
						}
					}
				}
				break;
			}
			case 125:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break; // credit card transaction screen
			case 126 ... 128:
			{ // select login type screen, enter waste generator volume screen, field entry screen
				if (!trans1.in_progress || trans2.in_progress)
				{
					INFO << "### inactivity limit reached >> inactivity_logoff_timer = " << inactivity_logoff_timer << " mins; screen = " << screen << " (" << get_screen_descr(screen) << ")";
					// reset ePort
					if ((user1.account_type == 2) && trans1.credit_card_payment) // credit pay
					{
						try
						{
#ifdef EPORT_USED
							_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(521); // eport_error
							break;
						}
					}
				}
				break;
			}
			case 129 ... 300:
				if (debug)
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break;
			default:
			{
				ERROR << "screen unhandled = " << screen;
				break;
			}
			}
			break;
		}
		case 27: // F1 Pressed (START)
		{
			INFO << "### F1 Pressed (START); screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 5:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 6: // dispensing: ready
			{
				trans1.access_number = user1.access_number;
				exe_controller_command(CONTR_START_TRANS_1);
				screen = 7; // dispensing: on
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(157); // matrix_display_update_flow
				}
				break;
			}
			case 7:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 8: // dispensing: paused
			{
				exe_controller_command(CONTR_RESTART_FLOW);
				screen = 7; // dispensing: on
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
					events.push(157); // matrix_display_update_flow
				}
				break;
			}
			case 9 ... 19:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 20: // start screen
			{
				if (station_ok && controller_ok && !station_closed)
				{
					reset_user(1);
					reset_trans(1);

					if (eport_config.used || screen_config.coins_used || screen_config.bill_acceptor_used)
					{
						screen = 58; // payment method screen
					}
					else
					{
						screen = 1; // enter access number
					}
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens

					// make sure flush valve is closed
					if (dispensing_config.flush_valve_used && flush_run_time)
					{
						drain_valve_state = false; // normally closed valve
						exe_controller_command(CONTR_DRAIN_VALVE);
					}
				}
				else
				{
					INFO << "no action taken >> station_ok = " << station_ok << "; controller_ok = " << controller_ok << "; station_closed = " << station_closed;
				}
				break;
			}
			case 21 ... 40:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 41: // swipe prox screen
			{
				if (eport_config.used || screen_config.coins_used || screen_config.bill_acceptor_used)
				{
					reset_user(1);
					reset_trans(1);

					keypad_entry = "999999";
					enable_submit_button = true;
					screen = 1;			 // enter access number (CREDIT)
					seq_events.push(15); // keypad enter button pressed
				}
				else
				{
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				}
				break;
			}
			case 42 ... 112:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 113: // dispensing screen
			{
				if (trans1.in_progress)
				{
					exe_controller_command(CONTR_RESTART_FLOW);
				}
				else
				{
					trans1.access_number = user1.access_number;
					exe_controller_command(CONTR_START_TRANS_1);
				}
				break;
			}
			case 114 ... 300:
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
		case 28: // F2 Pressed (STOP)
		{
			INFO << "### F2 Pressed (STOP); screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 5:
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 6: // dispensing: ready
			{
				// end credit card transaction
				if ((user1.account_type == 2) && trans1.credit_card_payment) // credit pay
				{
					try
					{
#ifdef EPORT_USED
						_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(521); // eport_error
						break;
					}
				}

				// change screens
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 7: // dispensing: on
			{
				exe_controller_command(CONTR_PAUSE_FLOW);
				screen = 8; // dispensing: paused
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 8: // dispensing: paused
			{
				// stop transaction
				trans1.closing = true;
				exe_controller_command(CONTR_STOP_FLOW);

				// limit accumulation to requested volume
				if ((station_type == WATER) && !manual_stop_used &&
					(trans1.accumulation > trans1.requested_volume))
				{
					INFO << "set trans1.accumulation equal to trans1.requested_volume >> "
							"trans1.accumulation = "
						 << trans1.accumulation
						 << "; trans1.requested_volume = " << trans1.requested_volume;
					trans1.accumulation = trans1.requested_volume;
				}
				if (user1.account_type != 2)
				{
					calculate_purchase_amount(1, trans1.accumulation);
				}

				// change screens
				screen = 9; // sale recorded
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
				}

				// print receipt
				if (printer_config.used && (printer_config.auto_print_receipt || trans1.alarm))
				{
					events.push(47); // print_receipt_trans1
					if (mo_lvk204_25_config.used)
					{
						events.push(158); // matrix_display_change_screen_after_delay
					}
				}
				else if (!printer_config.used)
				{
					if (mo_lvk204_25_config.used)
					{
						events.push(158); // matrix_display_change_screen_after_delay
					}
				}

				// close transaction
				exe_controller_command(CONTR_CLOSE_TRANS_1);
				break;
			}
			case 9: // sale recorded
			{
				if (printer_config.used)
				{
					// No receipt
					if (screen_config.card_swipe_login)
					{
						screen = 41; // swipe prox screen
					}
					else
					{

						screen = 20; // start screen
					}
					if (mo_lvk204_25_config.used)
					{
						events.push(156); // matrix_display_change_screens
					}
				}
				else
				{
					INFO << "no action taken >> screen = " << screen;
					// change_screen_after_delay will change the screen for them
				}
				break;
			}
			case 10 ... 15:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				if (thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 17 ... 19:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 20: // start screen
			{
				INFO << "clear admin code entry";
				keypad_entry.clear();
				break;
			}
			case 21 ... 42:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 43: // matrix orbital setup screens
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 44 ... 45: // matrix orbital setup screens
			{
				screen = 43; // matrix orbital setup screens
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 46: // enter access number PIN
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 47 ... 49:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 50 ... 52:
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 53: // add cash
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 54 ... 60:
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 61: // stop key help
			{
				screen = 62; // enter key help
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 62 ... 63:
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 64: // review help
			{
				screen = 65; // ready help screen
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 65: // ready help screen
			{
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else
				{
					screen = 20; // start screen
				}

				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 66: // matrix orbital setup - network
			{
				screen = 43; // matrix orbital setup screens
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 67 ... 112:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 113 ... 115: // dispensing screen
			{
				// stop flow
				// trans1.closing = true;
				// exe_controller_command(CONTR_STOP_FLOW);

				// close transaction
				// exe_controller_command(CONTR_CLOSE_TRANS_1);

				// disable ePort if the transaction is not open
				if (eport_config.used && (!trans1.in_progress || trans2.in_progress))
				{
					if (user1.account_type == 2) // credit pay
					{
						try
						{
#ifdef EPORT_USED
							_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(521); // eport_error
							break;
						}
					}
				}
				exe_controller_command(CONTR_PAUSE_FLOW);
				screen = 8; // dispensing: paused

				break;
			}
			case 116 ... 300:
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
		case 29: // F3 Pressed (<-SEL-> or (old: PAUSE) [water], CLEAR [waste])
		{
			INFO << "### F3 Pressed (<-SEL-> [water], CLEAR [dump]); screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 3:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 4: // enter volume needed
			{
				if (user1.account_debit)
				{
					screen = 3; // display current access code volume
					if (mo_lvk204_25_config.used)
						events.push(156); // matrix_display_change_screens
				}
				else
					INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
				break;
			}
			case 5 ... 57:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 58: // payment method
			{
				// clear current entry
				if (mo_lvk204_25_config.used)
				{
					try
					{
#ifdef MATRIX_DISPLAY_USED
						_mo_lvk204_25->call_write_text(0, 2, "                    ");
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(522); // mo_lvk204_error
						break;
					}
				}

				// get new payment type
				switch (payment_type_num)
				{
				case 1: // account
				{
					if (eport_config.used)
					{
						payment_type_string = "CREDIT CARD";
						payment_type_num = 2;
					}
					else if (screen_config.bill_acceptor_used)
					{
						payment_type_string = "CASH";
						payment_type_num = 3;
					}
					else if (screen_config.coins_used)
					{
						payment_type_string = "COINS";
						payment_type_num = 3;
					}
					break;
				}
				case 2: // credit card
				{
					if (screen_config.bill_acceptor_used)
					{
						payment_type_string = "CASH";
						payment_type_num = 3;
					}
					else if (screen_config.coins_used)
					{
						payment_type_string = "COINS";
						payment_type_num = 3;
					}
					else
					{
						payment_type_string = "ACCOUNT";
						payment_type_num = 1;
					}
					break;
				}
				case 3: // cash
				{
					payment_type_string = "ACCOUNT";
					payment_type_num = 1;
					break;
				}
				default:
				{
					ERROR << "payment_type_num unhandled >> payment_type_num = "
						  << payment_type_num;
					break;
				}
				}

				// display new payment type
				if (mo_lvk204_25_config.used)
				{
					try
					{
#ifdef MATRIX_DISPLAY_USED
						_mo_lvk204_25->call_write_text(
							floor((20 - payment_type_string.size()) / 2) + 1, 2,
							payment_type_string);
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(522); // mo_lvk204_error
						break;
					}
				}
				break;
			}
			case 59: // auto/manual fill
			{
				// clear current entry
				if (mo_lvk204_25_config.used)
				{
					try
					{
#ifdef MATRIX_DISPLAY_USED
						_mo_lvk204_25->call_write_text(10, 2, "           ");
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(522); // mo_lvk204_error
						break;
					}
				}

				// get new fill type
				switch (fill_mode_num)
				{
				case 1: // auto
				{
					fill_mode_string = "MANUAL";
					fill_mode_num = 2;
					break;
				}
				case 2: // manual
				{
					fill_mode_string = "AUTO";
					fill_mode_num = 1;
					break;
				}
				default:
				{
					ERROR << "fill_mode_num unhandled >> fill_mode_num = "
						  << fill_mode_num;
					break;
				}
				}

				// display new payment type
				if (mo_lvk204_25_config.used)
				{
					try
					{
#ifdef MATRIX_DISPLAY_USED
						_mo_lvk204_25->call_write_text(10, 2, fill_mode_string);
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(522); // mo_lvk204_error
						break;
					}
				}
				break;
			}
			case 60: // nozzle type
			{
				// clear current entry
				if (mo_lvk204_25_config.used)
				{
					try
					{
#ifdef MATRIX_DISPLAY_USED
						_mo_lvk204_25->call_write_text(6, 2, "              ");
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(522); // mo_lvk204_error
						break;
					}
				}

				// get new fill type
				switch ((int)trans1.spare5)
				{
				case 1: // bottom fill
				{
					nozzle_type_string = screen_config.nozzle_type_string_2;
					trans1.spare5 = 2;
					break;
				}
				case 2: // top loader
				{
					nozzle_type_string = screen_config.nozzle_type_string_1;
					trans1.spare5 = 1;
					break;
				}
				// case 3:
				// {
				// 	nozzle_type_string = screen_config.nozzle_type_string_1;
				// 	trans1.spare5 = 1;
				// 	break;
				// }
				// case 4:
				// {
				// 	nozzle_type_string = screen_config.nozzle_type_string_1;
				// 	trans1.spare5 = 1;
				// 	break;
				// }
				default:
				{
					ERROR << "spare5 unhandled >> spare5 = "
						  << trans1.spare5;
					break;
				}
				}

				// display new payment type
				if (mo_lvk204_25_config.used)
				{
					try
					{
#ifdef MATRIX_DISPLAY_USED
						_mo_lvk204_25->call_write_text(
							7, 2, nozzle_type_string); // default column: 6
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(522); // mo_lvk204_error
						break;
					}
				}
				break;
			}
			case 61 ... 62:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 63: // sel key help
			{
				screen = 64; // review help
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 64: // review help
			{
				screen = 65; // ready help
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 65 ... 112:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 113: // dispensing screen
			{
				exe_controller_command(CONTR_PAUSE_FLOW);
				break;
			}
			case 114 ... 300:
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
		case 30: // F4 Pressed (Backspace/Down Arrow)
		{
			INFO << "### F4 Pressed (Backspace/Down Arrow); screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1: // enter access number
			{
				if (keypad_entry.size())
				{
					keypad_entry.pop_back();

					if (mo_lvk204_25_config.used)
					{
						try
						{
#ifdef MATRIX_DISPLAY_USED
							_mo_lvk204_25->call_write_text(13, 3, keypad_entry + " ",
														   13 + keypad_entry.size(), 3);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(522); // mo_lvk204_error
							break;
						}
					}

					if (keypad_entry.empty())
						enable_submit_button = false;
				}
				break;
			}
			case 2 ... 3:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 4: // enter volume needed
			{
				if (keypad_entry.size())
				{
					keypad_entry.pop_back();

					if (mo_lvk204_25_config.used)
					{
						try
						{
#ifdef MATRIX_DISPLAY_USED
							_mo_lvk204_25->call_write_text(12, 3, keypad_entry + " ",
														   12 + keypad_entry.size(), 3);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(522); // mo_lvk204_error
							break;
						}
					}
					if (!keypad_entry.size())
						enable_submit_button = false;
				}
				break;
			}
			case 5: // review purchase
			{
				screen = 4; // enter volume needed
				if (mo_lvk204_25_config.used)
					events.push(156); // matrix_display_change_screens
				break;
			}
			case 6 ... 14:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 16: // swipe credit card
			{
				if (thr_ev_51.get())
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				screen = 5;					// review purchase
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
				}
				break;
			}
			case 17 ... 42:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 43: // matrix orbital setup
			{
				if (keypad_entry.size())
				{
					keypad_entry.pop_back();

					if (mo_lvk204_25_config.used)
					{
						try
						{
#ifdef MATRIX_DISPLAY_USED
							_mo_lvk204_25->call_write_text(7, 4, " ", 7, 4);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(522); // mo_lvk204_error
							break;
						}
					}
					if (!keypad_entry.size())
						enable_submit_button = false;
				}
				break;
			}
			case 44: // matrix orbital setup - brightness
			{
				// decrease value
				mo_lvk204_25_brightness -= 5;
				if (mo_lvk204_25_brightness < 0)
				{
					mo_lvk204_25_brightness = 0;
				}

				// set value
				try
				{
#ifdef MATRIX_DISPLAY_USED
					_mo_lvk204_25->call_write_command(
						_mo_lvk204_25->C_SET_AND_SAVE_BRIGHTNESS,
						mo_lvk204_25_brightness);
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}

				// save value in database
				try
				{
					if (!s_mysql_error)
					{
						query = "update LookUpInt set Val = " +
								std::to_string(mo_lvk204_25_brightness) + " where ID = 6";
						_mysql_db->execute_mysql_query(query);
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->execute_mysql_query >> error = "
						  << error;
					events.push(502); // mysql_query_error
					throw -1;
				}
				break;
			}
			case 45: // matrix orbital setup - contrast
			{
				// decrease value
				mo_lvk204_25_contrast -= 5;
				if (mo_lvk204_25_contrast < 0)
				{
					mo_lvk204_25_contrast = 0;
				}

				// set value
				try
				{
#ifdef MATRIX_DISPLAY_USED
					_mo_lvk204_25->call_write_command(
						_mo_lvk204_25->C_SET_AND_SAVE_CONTRAST, mo_lvk204_25_contrast);
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}

				// save value in database
				try
				{
					if (!s_mysql_error)
					{
						query = "update LookUpInt set Val = " +
								std::to_string(mo_lvk204_25_contrast) + " where ID = 7";
						_mysql_db->execute_mysql_query(query);
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->execute_mysql_query >> error = "
						  << error;
					events.push(502); // mysql_query_error
					throw -1;
				}
				break;
			}
			case 46: // enter access number PIN
			{
				if (keypad_entry.size())
				{
					keypad_entry.pop_back();

					if (mo_lvk204_25_config.used)
					{
						try
						{
#ifdef MATRIX_DISPLAY_USED
							_mo_lvk204_25->call_write_text(13, 3, keypad_entry + " ",
														   13 + keypad_entry.size(), 3);
#endif
						}
						catch (int error)
						{
							ERROR << "error = " << error;
							events.push(522); // mo_lvk204_error
							break;
						}
					}
					if (keypad_entry.size() < 4)
						enable_submit_button = false;
				}
				break;
			}
			case 47 ... 65:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 66: // matrix orbital setup - network
			{
				// increase cursor position by one
				mo_cursor_x++;

				// if the cursor is on a period, skip it
				if ((mo_cursor_x == 9) || (mo_cursor_x == 13) || (mo_cursor_x == 17))
				{
					mo_cursor_x++;
				}

				// reset cursor to beggining if at end
				if (mo_cursor_x >= 21)
				{
					mo_cursor_x = 6;
				}

				// move cursor
				try
				{
#ifdef MATRIX_DISPLAY_USED
					if (true)
					{
						INFO << "mo_cursor_x = " << mo_cursor_x << "; mo_cursor_y = " << mo_cursor_y;
					}
					_mo_lvk204_25->call_write_command(
						_mo_lvk204_25->C_SET_CURSOR_POSITION, mo_cursor_x, mo_cursor_y);
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}
				break;
			}
			case 67 ... 300:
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
		case 31: // F5 Pressed (Up Arrow [Waste]/Down Arrow [Water])
		{
			INFO << "### F5 Pressed (Period/Up Arrow); screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 43:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 44: // matrix orbital setup - brightness
			{
				// increase value
				mo_lvk204_25_brightness += 5;
				if (mo_lvk204_25_brightness > 255)
				{
					mo_lvk204_25_brightness = 255;
				}

				// set value
				try
				{
#ifdef MATRIX_DISPLAY_USED
					_mo_lvk204_25->call_write_command(
						_mo_lvk204_25->C_SET_AND_SAVE_BRIGHTNESS,
						mo_lvk204_25_brightness);
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}

				// save value in database
				try
				{
					if (!s_mysql_error)
					{
						query = "update LookUpInt set Val = " +
								std::to_string(mo_lvk204_25_brightness) + " where ID = 6";
						_mysql_db->execute_mysql_query(query);
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->execute_mysql_query >> error = "
						  << error;
					events.push(502); // mysql_query_error
					throw -1;
				}
				break;
			}
			case 45: // matrix orbital setup - contrast
			{
				// increase value
				mo_lvk204_25_contrast += 5;
				if (mo_lvk204_25_contrast > 255)
				{
					mo_lvk204_25_contrast = 255;
				}

				// set value
				try
				{
#ifdef MATRIX_DISPLAY_USED
					_mo_lvk204_25->call_write_command(
						_mo_lvk204_25->C_SET_AND_SAVE_CONTRAST, mo_lvk204_25_contrast);
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}

				// save value in database
				try
				{
					if (!s_mysql_error)
					{
						query = "update LookUpInt set Val = " +
								std::to_string(mo_lvk204_25_contrast) + " where ID = 7";
						_mysql_db->execute_mysql_query(query);
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->execute_mysql_query >> error = "
						  << error;
					events.push(502); // mysql_query_error
					throw -1;
				}
				break;
			}
			case 46 ... 65:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 66: // matrix orbital setup - network
			{
				// increase cursor position by one
				mo_cursor_y++;

				// reset cursor to beginning if at end
				if (mo_cursor_y >= 5)
				{
					mo_cursor_y = 1;
				}

				// reset x cursor to beginning of next line
				mo_cursor_x = 6;

				// move cursor
				try
				{
#ifdef MATRIX_DISPLAY_USED
					if (true)
					{
						INFO << "mo_cursor_x = " << mo_cursor_x << "; mo_cursor_y = " << mo_cursor_y;
					}
					_mo_lvk204_25->call_write_command(
						_mo_lvk204_25->C_SET_CURSOR_POSITION, mo_cursor_x, mo_cursor_y);
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}
				break;
			}
			case 67 ... 300:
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
		case 32: // Node App: get SCADA dispensing status
		{
			INFO << "### Node App: get SCADA dispensing status; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 109:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 110: // manifest details
			{
				// get sequence event parameters
				try
				{
					if (!s_mysql_error)
					{
						query = "select Params from Task where pkTask = 9";
						svec = _mysql_db->string_from_mysql(query, "Params");
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->string_from_mysql >> error = "
						  << error;
					events.push(502); // mysql_query_error
					throw -1;
				}
				params = svec.at(0);
				if (debug)
					INFO << "params = " << params;

				// read JSON
				try
				{
					ss.str(std::string()); // clear
					ss << params;		   // load params
					boost::property_tree::read_json(ss, pt);
					trans1.requested_volume = pt.get<int>("trans1.requested_volume");
				}
				catch (const boost::property_tree::ptree_error &e)
				{
					ERROR << "e.what() = " << e.what();
					insert_alarm_history(2, "JSON parse error",
										 "Contact EleMech about this bug.");
				}
				INFO << "trans1.requested_volume = " << trans1.requested_volume;

				// start event
				events.push(119); // modbus_plc_get_scada_dispensing_status
				break;
			}
			case 111 ... 300:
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
		case 33: // coin inserted
		{
			INFO << "### coin inserted; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 49:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 50: // add coins
			{
				// calculate amounts
				trans1.cash_balance = cash_pulses * 0.25; // only quarters are allowed
				trans1.requested_volume =
					(2500 / ((trans1.purchase_rate / 1000) * 10000)) * cash_pulses;
				INFO << "trans1.cash_balance = " << trans1.cash_balance
					 << "; trans1.requested_volume = " << trans1.requested_volume;

				// handle data
				if (trans1.cash_balance > 0)
				{
					enable_submit_button = true;
				}

				// update coins and water line
				try
				{
#ifdef MATRIX_DISPLAY_USED
					_mo_lvk204_25->call_write_text(
						11, 2,
						_mo_lvk204_25->prepend_string(
							"$" + money_format(trans1.cash_balance) + " ", 10));
					_mo_lvk204_25->call_write_text(
						11, 3,
						_mo_lvk204_25->prepend_string(
							std::to_string(trans1.requested_volume) + " ", 10));
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}

				break;
			}
			case 51 ... 52:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 53: // add cash
			{
				// calculate amounts
				trans1.cash_balance = cash_pulses + (coin_pulses * 0.25);
				trans1.requested_volume = (1000 / trans1.purchase_rate) * trans1.cash_balance;
				INFO << "trans1.cash_balance = " << trans1.cash_balance
					 << "; trans1.requested_volume = " << trans1.requested_volume;

				// handle data
				if (trans1.cash_balance > 0)
				{
					enable_submit_button = true;
				}

				// update amount and volume lines
				try
				{
#ifdef MATRIX_DISPLAY_USED
					_mo_lvk204_25->call_write_text(
						11, 2,
						_mo_lvk204_25->prepend_string(
							"$" + money_format(trans1.cash_balance) + " ", 10));
					_mo_lvk204_25->call_write_text(
						11, 3,
						_mo_lvk204_25->prepend_string(
							std::to_string(trans1.requested_volume) + " ", 10));
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}

				break;
			}
			case 54 ... 300:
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
		case 34: // station fault
		{
			INFO << "### station fault; alarm_code = " << alarm_code << "; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 6:
			{
				// stop ePort wait for card swipe
				if (eport_config.used && thr_ev_51.get())
				{
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				}

				// change screen
				screen = 13; // station fault
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
				}
				break;
			}
			case 7 ... 8: // dispensing: on/paused
			{
				exe_controller_command(CONTR_STOP_FLOW);
				exe_controller_command(CONTR_CLOSE_TRANS_1);

				screen = 13; // station fault
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
				}
				break;
			}
			case 9 ... 99:
			{
				// handle eport
				if (eport_config.used && thr_ev_51.get())
				{
					thr_ev_51->interrupt(); // eport_wait_for_card_swipe
				}

				// stop accepting cash
				if (screen_config.bill_acceptor_used && webrelay_config.used)
				{
					relay_4_state = false; // disable bill acceptor
					events.push(74);	   // webrelay_control_relay_4
				}

				// set screen
				screen = 13; // station fault

				// change screen
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
				}
				break;
			}
			case 100 ... 300: // touchscreen app
			{
				// get alarm_code
				INFO << "alarm_code = " << alarm_code
					 << "; description = " << station_errors.at(alarm_code)
					 << "; controller_ok = " << controller_ok
					 << "; station_ok = " << station_ok;

				// set statuses
				if (trans1.in_progress)
				{
					INFO << "close open transaction one";
					trans1.closing = true;
					trans1.complete = true;
				}
				if (trans2.in_progress)
				{
					INFO << "close open transaction two";
					trans2.closing = true;
					trans2.complete = true;
				}

				// push sequence event
				if (!s_plc_error && !s_webrelay_modbus_error)
				{
					if (trans1.closing)
					{
						seq_events.push(7); // transaction 1 complete
					}
					if (trans2.closing)
					{
						seq_events.push(43); // transaction 2 complete
					}
				}

				// stop reading flow
				if (plc_config.used && plc_config.fill_points_used)
				{
					if (thr_ev_913.get())
						thr_ev_913->interrupt(); // update_app_flow
					if (thr_ev_97.get())
						thr_ev_97->interrupt(); // ab_plc_read_flow_acc
				}

				// notify web app
				if (websocket_config.used && general_config.node_app_used)
				{
					try
					{
						if (!s_websocket_error)
						{
#ifdef WEB_SOCKET_USED
							_web_socket->send_station_fault(station_errors.at(alarm_code));
#endif
						}
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(566); // websocket_error
					}
				}

				// notify PLC
				// exe_controller_command(CONTR_UPDATE_STATION_STATUS);

				break;
			}
			default:
			{
				ERROR << "screen unhandled >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			}
			}
			break;
		}
		case 35: // alarm cleared
		{
			INFO << "### alarm cleared; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 12:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 13: // station fault
			{
				// close transaction
				if (trans1.in_progress)
				{
					INFO << "close open transaction one";
					trans1.closing = true;
				}
				if (trans2.in_progress)
				{
					INFO << "close open transaction two";
					trans2.closing = true;
				}

				if (trans1.closing || trans2.closing)
				{
					exe_controller_command(CONTR_CLOSE_TRANS_1);
				}

				// set new screen
				if (screen_config.card_swipe_login)
				{
					screen = 41; // swipe prox screen
				}
				else if (station_closed)
				{
					screen = 12; // station closed
				}
				else
				{
					screen = 20; // start screen
				}

				// change screens
				if (mo_lvk204_25_config.used)
				{
					events.push(156); // matrix_display_change_screens
				}
				break;
			}
			case 14 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 300: // touchscreen app
			{
				// set statuses
				if (trans1.in_progress)
				{
					INFO << "close open transaction one";
					trans1.closing = true;
				}
				if (trans2.in_progress)
				{
					INFO << "close open transaction two";
					trans2.closing = true;
				}

				// push sequence event
				if (!s_plc_error && !s_webrelay_modbus_error)
				{
					if (trans1.closing)
					{
						seq_events.push(7); // transaction 1 complete
					}
					if (trans2.closing)
					{
						seq_events.push(43); // transaction 2 complete
					}
				}

				if (eport_config.used)
				{ // reset ePort
					try
					{
#ifdef EPORT_USED
						_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(521); // eport_error
						break;
					}
				}

				// notify web app
				if (websocket_config.used && general_config.node_app_used)
				{
					try
					{
						if (!s_websocket_error)
						{
							if (station_ok && controller_ok) // station completely recovered
							{
#ifdef WEB_SOCKET_USED
								_web_socket->send_event("station_recovered");
#endif
							}
							else // clear alarm
							{
#ifdef WEB_SOCKET_USED
								try
								{
									_web_socket->send_station_fault_cleared(
										station_errors.at(alarm_code_cleared));
								}
								catch (const std::exception &e)
								{
									// handle case when PLC gives me a large number
									ERROR << "e.what() = " << e.what()
										  << "; thread ID = " << boost::this_thread::get_id();
									_web_socket->send_station_fault_cleared(
										station_errors.at(31));
								}
#endif
							}
						}
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(566); // websocket_error
					}
				}

				// notify PLC
				// exe_controller_command(CONTR_UPDATE_STATION_STATUS);

				break;
			}
			default:
			{
				ERROR << "screen unhandled >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			}
			}
			break;
		}
		case 36: // sampler bottles reset
		{
			INFO << "### sampler bottles reset; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 40:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 41: // swipe prox screen
			{
				sample_reset = true;
				break;
			}
			case 42 ... 121:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 122: // admin screen
			{
				sample_reset = true;
				if (plc_config.sampling_used)
				{
					exe_controller_command(CONTR_SAMPLER_FAULT_RESET);
				}
				break;
			}
			case 123 ... 300:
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
#ifdef ETH_SOCKET_USED
		case 37: // Proximity Card Scanned (Ethernet)
		{
			INFO << "### Proximity Card Scanned (Ethernet); screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 102:
			{
				if (trans1.in_progress || trans2.in_progress)
				{
					INFO << "transaction in progress; take no action";
					break;
				}

				// check if station is closed
				if (station_closed)
				{
					INFO << "station is closed; take no action";
					break;
				}

				// check if system is ready and PLC is OK
				if (!controller_ok || !station_ok)
				{
					INFO << "controller or station are not OK; take no action";
					break;
				}

				// check for special condition
				if ((station_type == SCALE) && scale_in_use)
				{
					INFO << "scale is already in use, ignore FOB scan";
					break;
				}

				// reset user
				reset_user(1);
				reset_trans(1);

				// get access number
				user1.access_number = _eth_socket->socket_message;
				INFO << "access_number = " << user1.access_number;

				// log user in
				user_logged_in(user1.access_number, 1);
				switch (user1.account_status)
				{
				case -1: // wrong activation code (-1)
				{
					INFO << "wrong activation code";
					user1.access_number = "-1";
					break;
				}
				case 0: // wrong access number (-1)
				{
					INFO << "wrong access number";
					user1.access_number = "-1";
					break;
				}
				case 1: // account activated (not bill pay debit account)
				{
					INFO << "account activated";

					// open gate
					if (station_type == GATE)
					{
						if (plc_config.used && plc_config.custom_scada_used)
						{
							exe_controller_command(CONTR_PULSE_OUTPUT_1);
							scale_in_use = true;
						}
						else if (restclient_config.used)
						{
							events.push(137); // pulse_webrelay_relay_1
						}
					}
					else
					{
						ERROR << "station_type unhandled; station_type = " << station_type;
					}

					break;
				}
				case 2: // account inactive (-2)
				{
					INFO << "account inactive";
					user1.access_number = "-2";
					break;
				}
				case 3: // bill pay debit account (-3: non-positive balance)
				{
					INFO << "bill pay debit account";
					if (user1.account_balance <= 0)
					{
						user1.access_number = "-3";
						INFO << " user1.account_balance is less than or equal to 0; take no action";
					}
					else if (station_type == GATE) // open gate
					{
						if (plc_config.used && plc_config.custom_scada_used)
						{
							exe_controller_command(CONTR_PULSE_OUTPUT_1);
							scale_in_use = true;
						}
						else if (restclient_config.used)
						{
							events.push(137); // pulse_webrelay_relay_1
						}
					}
					else
					{
						ERROR << "station_type unhandled; station_type = " << station_type;
					}
					break;
				}
				case 4: // access number inactive (-4)
				{
					INFO << "access number inactive";
					user1.access_number = "-4";
					break;
				}
				case 5: // truck missing (-5)
				{
					INFO << "there is no truck assigned to access number "
						 << user1.access_number;
					user1.access_number = "-5";
					break;
				}
				case 6: // truck inactive (-6)
				{
					INFO << "truck is inactive >> user1.truck_number = "
						 << user1.truck_number;
					user1.access_number = "-6";
					break;
				}
				case 7: // account blocked (-7)
				{
					INFO << "this account is blocked from logging in >> user1.truck_number = "
						 << user1.truck_number;
					user1.access_number = "-7";
					break;
				}
				default:
				{
					ERROR << "user1.account_status unhandled >> user1.account_status = "
						  << user1.account_status;
					break;
				}
				}

				// start transaction with PLC
				if (!screen_config.screen_used && plc_config.custom_scada_used)
				{
					if (user1.access_number.at(0) != '-')
					{
						exe_controller_command(CONTR_START_TRANS_1);
					}
				}

				break;
			}
			case 103 ... 300:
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
#endif
		case 38: // cash inserted
		{
			INFO << "### cash inserted; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 52:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 53: // add cash
			{
				// calculate amounts
				trans1.cash_balance = cash_pulses;
				trans1.requested_volume = (1000 / trans1.purchase_rate) * cash_pulses;
				INFO << "trans1.cash_balance = " << trans1.cash_balance
					 << "; trans1.requested_volume = " << trans1.requested_volume;

				// handle data
				if (trans1.cash_balance > 0)
				{
					enable_submit_button = true;
				}

				// update cash and water line
				try
				{
#ifdef MATRIX_DISPLAY_USED
					_mo_lvk204_25->call_write_text(
						11, 2,
						_mo_lvk204_25->prepend_string(
							"$" + money_format(trans1.cash_balance) + " ", 10));
					_mo_lvk204_25->call_write_text(
						11, 3,
						_mo_lvk204_25->prepend_string(
							std::to_string(trans1.requested_volume) + " ", 10));
#endif
				}
				catch (int error)
				{
					ERROR << "error = " << error;
					events.push(522); // mo_lvk204_error
					break;
				}

				break;
			}
			case 54 ... 300:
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
		case 39: // get scale weight
		{
			INFO << "### Get Scale Weight; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143:
			{
				if (station_type == SCALE)
				{
					exe_controller_command(CONTR_PULSE_OUTPUT_1);
					scale_in_use = true;
				}
				else
				{
					ERROR << "station_type unhandled; station_type = " << station_type;
				}
				break;
			}
			case 144 ... 300:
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
		case 40: // product type received
		{
			INFO << "### Product Type Received; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143:
			{
// set data from touchscreen
#ifdef WEB_SOCKET_USED
				trans1.product_type = _web_socket->trans1_started_data.product_type;
				trans1.product_type_sub_type =
					_web_socket->trans1_started_data.product_type_sub_type;
#endif
				break;
			}
			case 144 ... 300:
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
		case 41: // Node App: user 2 logged in
		{
			INFO << "### Node App: user 2 logged in; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143:
			{
				if (websocket_config.used)
				{
// set data
#ifdef WEB_SOCKET_USED
					reset_user(2);
					reset_trans(2);

					user2.access_number = _web_socket->user2.access_number;
					user2.truck_number = _web_socket->user2.truck_number;

					user_logged_in(user2.access_number, 2);

					switch (user2.account_status)
					{
					case -1: // wrong activation code
					{
						INFO << "wrong activation code";
						break;
					}
					case 0: // wrong access number
					{
						INFO << "wrong access number";
						break;
					}
					case 1: // account activated (not bill pay debit account)
					{
						switch (user2.account_type)
						{
						case 1: // bill pay
						{
							INFO << "account activated >> bill pay";
							break;
						}
						case 2: // credit pay
						{
							INFO << "account activated >> credit pay";
							break;
						}
						case 3: // pre-pay
						{
							INFO << "account activated >> pre-pay";
							break;
						}
						default:
						{
							ERROR << "user2.account_type unhandled >> user2.account_type = "
								  << user2.account_type;
							break;
						}
						}
						break;
					}
					case 2: // account inactive
					{
						INFO << "account inactive";
						break;
					}
					case 3: // bill pay debit account
					{
						INFO << "bill pay debit account";
						break;
					}
					case 4: // access number inactive
					{
						INFO << "access number inactive";
						break;
					}
					case 5: // truck missing
					{
						INFO << "there is no truck assigned to access number "
							 << user2.access_number;
						break;
					}
					case 6: // truck inactive
					{
						INFO << "truck is inactive >> user2.truck_number = "
							 << user2.truck_number;
						break;
					}
					case 7: // account blocked
					{
						INFO << "this account is blocked from logging in >> user2.truck_number = "
							 << user2.truck_number;
						break;
					}
					default:
					{
						ERROR
							<< "user2.account_status unhandled >> user2.account_status = "
							<< user2.account_status;
						break;
					}
					}
#endif
				}
				break;
			}
			case 144 ... 300:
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
		case 42: // Node App: user 2 logged out
		{
			INFO << "### Node App: user 2 logged out; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 300:
			{
				if (!trans2.in_progress)
				{
					reset_user(2);
				}

				if (eport_config.used)
				{
					eport_waiting_for_card_swipe = false;
					try
					{
#ifdef EPORT_USED
						_eport_edge->write_basic_command(_eport_edge->C_RESET);
#endif
					}
					catch (int error)
					{
						ERROR << "error = " << error;
						events.push(521); // eport_error
						throw -1;
					}
				}
				break;
			}
			default:
			{
				ERROR << "screen unhandled >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			}
			}
			break;
		}
		case 43: // transaction 2 complete
		{
			INFO << "### transaction 2 complete; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			switch (screen)
			{
			case 1 ... 99:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 100 ... 143: // node app
			case 201 ... 208: // PLC/OIU
			{
				// stop flow and close the transaction
				exe_controller_command(CONTR_CLOSE_TRANS_2);

				// send event
				if (websocket_config.used)
				{

					try
					{
						if (!s_websocket_error)
						{
#ifdef WEB_SOCKET_USED
							_web_socket->send_event("fill_point_2_complete");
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
			case 144 ... 200:
			case 209 ... 300:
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
		case 44: // enable bypass mode
		{
			INFO << "### enable bypass mode; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 130:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 131: // network screen
			{
				if (plc_config.used || modbus_plc_config.used)
				{
					exe_controller_command(CONTR_ENABLE_BYPASS_MODE);
				}
				break;
			}
			case 132 ... 300:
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
		case 45: // disable bypass mode
		{
			INFO << "### disable bypass mode; screen = " << screen << " (" << get_screen_descr(screen) << ")";
			user_activity = true;
			switch (screen)
			{
			case 1 ... 130:
				INFO << "no action taken >> screen = " << screen << " (" << get_screen_descr(screen) << ")";
				break;
			case 131: // network screen
			{
				if (plc_config.used || modbus_plc_config.used)
				{
					exe_controller_command(CONTR_DISABLE_BYPASS_MODE);
				}
				break;
			}
			case 132 ... 300:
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
		default:
		{
			ERROR << "INVALID SEQUENCE EVENT = " << event_element;
			break;
		}
		}

		// loop
		goto loop;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		goto loop;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what()
			  << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(1, function + " >> " + error,
							 "Contact EleMech about this bug.");
		goto loop;
	}
	catch (boost::thread_interrupted)
	{
		INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
		goto loop;
	}

	FATAL << "thread ended >> thread ID = " << boost::this_thread::get_id();

	return;
}

void portalogic::check_task(void) // 999
{
	INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

	std::vector<float> fvec, vret_zero(1, 0);
	int task = 0;
	std::string query;

	try
	{
		while (true)
		{
			// get data
			try
			{
				if (!s_mysql_error)
				{
					query = "select Val from Task where pkTask = 1";
					fvec = _mysql_db->float_from_mysql(query, "Val");
					task = fvec.at(0);
				}
			}
			catch (int error)
			{
				ERROR << "_mysql_db->float_from_mysql >> error = " << error
					  << "; query = " << query;
				events.push(502); // mysql_query_error
				return;
			}

			// handle tasks
			if (task)
			{
				INFO << "task = " << task;

				// push task
				events.push(task);

				// reset task
				try
				{
					if (!s_mysql_error)
					{
						query = "update Task set Val = 0 where pkTask = 1";
						_mysql_db->execute_mysql_query(query);
					}
				}
				catch (int error)
				{
					ERROR << "_mysql_db->execute_mysql_query >> error = "
						  << error;
					events.push(502); // mysql_query_error
					return;
				}
			}

			// sleep
			boost::this_thread::sleep(boost::posix_time::seconds(5));
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what()
			  << "; thread ID = " << boost::this_thread::get_id();
		std::string error = e.what(), function = __FUNCTION__;
		insert_alarm_history(2, function + " >> " + error,
							 "Contact EleMech about this bug.");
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
