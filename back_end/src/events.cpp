/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/main.hpp"

// Database
void portalogic::check_station_status(void) // 22
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  std::string query;

  try {
    while (true) {
      // get station open/closed
      try {
        if (!s_mysql_error) {
          query = "select StationOpenClosed from LocalPLC";
          fvec = _mysql_db->float_from_mysql(query, "StationOpenClosed");
        }
      } catch (int error) {
        ERROR << "_mysql_db->float_from_mysql >> error = " << error
              << "; query = " << query;
        events.push(502); // mysql_query_error
        return;
      }

      // handle station open/closed
      if (fvec.at(0) == 1 && !station_closed) {
        INFO << "station is closed";
        station_closed = true; // closed
        seq_events.push(11);   // station closed
      } else if (!fvec.at(0) && station_closed) {
        INFO << "station is open";
        station_closed = false; // open
        seq_events.push(12);    // station open
      }

      // sleep
      boost::this_thread::sleep(boost::posix_time::seconds(10));
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::update_from_app(void) // 27
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  std::vector<std::string> svec;
  std::string query;
  bool get_data = false;

  try {
    // determine if update should be executed
    if (first_boot) {
      get_data = true;
    } else if (station_in_use) {
      INFO << "station in use, changes will take affect once done";
      update_from_app_on_hold = true;
      get_data = false;
    } else {
      get_data = true;
    }

    // execute update
    if (get_data) {
      try {
        // sleep in case update command was given faster than database was
        // updated
        boost::this_thread::sleep(boost::posix_time::seconds(1));

        if (!s_mysql_error) {
          // query LookUpInt
          query = "select Val from LookUpInt";
          fvec = _mysql_db->float_from_mysql(query, "Val");
          volume_type_full_num = fvec.at(1);
          inactivity_logoff_timer = fvec.at(2);
          block_acct_login = fvec.at(9);
          switch (volume_type_full_num) {
          case 1: { // gallon
            volume_type = "GAL";
            volume_type_full = "GALLONS";
            volume_type_per_min = "GPM";
            break;
          }
          case 2: { // liter (1,000 m^3 = 1 L)
            volume_type = "L";
            volume_type_full = "LITERS";
            volume_type_per_min = "LPM";
            break;
          }
          case 3: { // barrel
            volume_type = "BBL";
            volume_type_full = "BARRELS";
            volume_type_per_min = "BPM";
            break;
          }
          case 4: { // imperial gallon
            volume_type = "IGAL";
            volume_type_full = "IGALLONS"; //
            volume_type_per_min = "IGALPM";
            break;
          }
          case 5: { // cubic meter
            volume_type = "M^3";
            volume_type_full = "METER^3";
            volume_type_per_min = "M^3PM";
            break;
          }
          default: {
            ERROR << "volume_type_full_num unhandled >> volume_type_full_num = "
                  << volume_type_full_num;
            break;
          }
          }
          INFO << "volume_type = " << volume_type
               << "; volume_type_full = " << volume_type_full
               << "; volume_type_per_min = " << volume_type_per_min
               << "; inactivity_logoff_timer = " << inactivity_logoff_timer
               << "; block_acct_login = " << block_acct_login;

          // get PLC parameters
          query = "select Val from Parameters where ID between 100 and 130";
          fvec = _mysql_db->float_from_mysql(query, "Val");
          volume_pulse = fvec.at(0);
          enable_drain_valve = fvec.at(1);
          enable_no_flow_time_limit = fvec.at(2);
          no_flow_time_limit = fvec.at(3);     // minutes
          drain_valve_open_delay = fvec.at(4); // seconds
          trans_time_limit = fvec.at(9);       // minutes
          valve_close_vol_lost = fvec.at(23);  // seconds
          flush_run_time = fvec.at(27);        // seconds
          INFO << "enable_drain_valve = " << enable_drain_valve
               << "; enable_no_flow_time_limit = " << enable_no_flow_time_limit
               << "; volume_pulse = " << volume_pulse
               << "; no_flow_time_limit = " << no_flow_time_limit
               << "; drain_valve_open_delay = " << drain_valve_open_delay
               << "; trans_time_limit = " << trans_time_limit
               << "; valve_close_vol_lost = " << valve_close_vol_lost << " "
               << volume_type << "; flush_run_time = " << flush_run_time;
          // Note: "Drain Valve Open Duration" is for PLC use and not used with
          // WebRelay

          // get and set Controller IP Address
          query = "select ControllerIpAddress from LocalPLC";
          svec = _mysql_db->string_from_mysql(query, "ControllerIpAddress");
          contr_ip_addr = svec.at(0);
          INFO << "contr_ip_addr = " << contr_ip_addr;
          if (plc_config.used || modbus_plc_config.used) {
            modbus_plc_config.host = contr_ip_addr;

            if (!first_boot && !s_plc_error && (station_type != GATE) &&
                (station_type != SCALE)) {
              // Note: do not call this if it is first boot, as plctag has not
              // been initialized yet
              exe_controller_command(CONTR_WRITE_DB_PARAMS);
            }
          } else if (webrelay_config.used) {
#ifdef MODBUS_USED
            webrelay_config.host = contr_ip_addr;
#endif
          }

          // get Reader IP Address
          query = "select ReaderIPAddress from LocalPLC";
          svec = _mysql_db->string_from_mysql(query, "ReaderIPAddress");
          reader_ip_addr = svec.at(0);
          INFO << "reader_ip_addr = " << reader_ip_addr;
          if (eth_socket_config.used) {
            eth_socket_config.host = reader_ip_addr;
          }
        }
      } catch (int error) {
        ERROR << "_mysql_db->float_from_mysql >> error = " << error
              << "; query = " << query;
        events.push(502); // mysql_query_error
        return;
      }
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

// thermal printer
#ifdef PRINTER_USED
void portalogic::print_order_receipt(void) // 41
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string query, product_type_descr, alarm_descr;
  std::vector<std::string> svec;

  try {
    // query text
    try {
      if (!s_mysql_error) {
        // product type description
        query = "select Description from ProductType where ProductTypeID = " +
                std::to_string(_web_socket->order_receipt.ProductTypeID);
        svec = _mysql_db->string_from_mysql(query, "Description");
        product_type_descr = svec.at(0);

        // alarm description
        query = "select FaultDescAbbrev from StationFaultLookup where ID = " +
                std::to_string(_web_socket->order_receipt.fkAlarm);
        svec = _mysql_db->string_from_mysql(query, "FaultDescAbbrev");
        alarm_descr = svec.at(0);
      }
    } catch (int error) {
      ERROR << "_mysql_db->truck_receipt(" << user1.truck_number << ")";
      events.push(502); // mysql_query_error
      return;
    }

    // print order receipt
    try {
      if (!s_printer_error) {
        for (int i = 0; i < printer_config.num_receipts; i++) {
#ifdef WEB_SOCKET_USED
          _tg2460->print_order_receipt(
              (station_type == WATER), (station_type == DUMP),
              (station_type == SCALE), volume_type_full,
              _web_socket->order_receipt, product_type_descr, alarm_descr);
#endif
        }
      }
    } catch (int error) {
      ERROR << "error = " << error << " >> _tg2460->print_order_receipt";
      events.push(531); // tg2460_print_error
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::print_last_truck_receipt(void) // 42
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<std::vector<std::string>> receipt_data;
  std::vector<float> fvec;
  bool debug = false;
  float truck_number = 0;
  std::string query;

  try {
    if (general_config.trucks_used) {
      // get truck number from last order
      try {
        if (!s_mysql_error) {
          query = "select TruckNumber from Orders where StationID = " +
                  std::to_string(station_ID) +
                  " order by pkOrders desc limit 1";
          fvec = _mysql_db->float_from_mysql(query, "TruckNumber");
          if (fvec.size()) {
            truck_number = fvec.at(0);
          } else {
            WARNING << "there are no Orders to print the receipt from";
            return;
          }
        }
      } catch (int error) {
        ERROR << "_mysql_db->float_from_mysql >> query = " << query;
        events.push(502); // mysql_query_error
        return;
      }

      // query data (GetPrintOrder)
      try {
        if (!s_mysql_error) {
          INFO << "truck_number = " << truck_number;
          receipt_data = _mysql_db->truck_receipt(truck_number);
        }
      } catch (int error) {
        ERROR << "_mysql_db->truck_receipt(" << truck_number << ")";
        events.push(502); // mysql_query_error
        return;
      }

      // set data
      /* Target Data:
                      0 'Dump Station Receipt', ''
                      1 'Station No.', '1'
                      2 'Receipt No.', '3'
                      3 'Truck No.', '2'
                      4 'Volume Entered', '0'
                      5 'Dispensed', '80'
                      6 'Units', 'GALLONS'
                      7 'Volume Balance', ''
                      8 'Product Type', 'Septic'
                      9 'Manifest', '200'
                      10 'pH', '5.50'
                      11 'uS/cm', '0.00'
                      12 'Load Type', 'Mixed'
                      13 'Elapsed Time', '5'
                      14 'Alarm', ''
                      15 'Contact Information:', ''
                      16 'Proctors Creek WWTP', ''
                      17 '(987) 654-3210', ''
                      18 'Customer Service', ''
              */
      if (station_type == DUMP) {
        receipt_data.at(4).at(1) = ""; // Volume Entered
      }
      if (printer_config.hide_flow) {
        receipt_data.at(5).at(1) = ""; // Dispensed
      }
      if (!printer_config.show_manifest) {
        receipt_data.at(9).at(1) = ""; // Manifest
      }
      if (!plc_config.flow_ph_used || printer_config.hide_ph) {
        receipt_data.at(10).at(1) = ""; // pH
      }
      if (!plc_config.flow_cond_used) {
        receipt_data.at(11).at(1) = ""; // µS/cm
      }
      if (!plc_config.used) {
        receipt_data.at(13).at(1) = ""; // Elapsed Time
      }
      if (manual_stop_used) {
        receipt_data.at(4).at(1) = ""; // Volume Entered
      }
      if (!plc_config.order_spare9_used) {
        receipt_data.at(12).at(1) = ""; // Load Type
      }

      // log receipt data
      if (debug) {
        for (size_t i = 0; i < receipt_data.size(); i++) {
          INFO << "receipt_data.at(" + std::to_string(i) +
                      ") = " + receipt_data.at(i).at(0) + ", " +
                      receipt_data.at(i).at(1);
        }
      }

      // print receipt
      try {
        if (!s_printer_error) {
          for (size_t i = 0; i < (size_t)printer_config.num_receipts; i++) {
            _tg2460->truck_receipt_print(receipt_data);
          }
        }
      } catch (int error) {
        ERROR << "error = " << error << " >> _tg2460.truck_receipt_print";
        events.push(531); // tg2460_print_error
      }
    } else {
      ERROR << "sequence of operation not handled";
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::get_printer_status(void) // 46
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string stream_read_data;
  tg2460::Printer_Status printer_status;
  float timer = 0;

  try {
    // wait for status return
    while (true) {
      // get status
      _tg2460->get_status();

      // reset timer
      timer = 0;

      // wait for data
      while (!_tg2460->stream_read_data_queue.pop(stream_read_data)) {
        // sleep
        boost::this_thread::sleep(boost::posix_time::seconds(1));

        // check for errors
        if (_tg2460->callback_error) {
          ERROR << "callback_error = true";
          throw -1;
        } else if (timer >= printer_config.conn_lost_timeout) {
          ERROR << "status not received from the printer within "
                << printer_config.conn_lost_timeout << " seconds";
          throw -2;
        }

        // increase timer
        timer += 1;
      }

      // parse status
      printer_status = _tg2460->parse_status(stream_read_data);

      // insert alarm

      /// paper
      if (printer_status.paper_not_present) {
        insert_alarm_history(
            3, "Printer is out of paper or it came out of the feed.",
            "Put a new roll of paper into the printer and/or refeed it.");
      }
      if (printer_status.paper_low) {
        insert_alarm_history(3, "Printer is almost out of paper.",
                             "Put a new roll of paper on the printer.");
      }
      /// user
      if (printer_status.printing_head_up_error) {
        insert_alarm_history(3,
                             "Printer is out of paper or it came out of the "
                             "feed and the inspection door is up.",
                             "Put a new roll of paper into the printer and/or "
                             "refeed it and put the cover back down.");
      }
      if (printer_status.cover_open) {
        insert_alarm_history(3, "Printer cover is open.",
                             "Close the printer cover.");
      }
      /// recoverable errors
      if (printer_status.head_temp_error) {
        insert_alarm_history(
            2, "Printer error: Head temperature (green LED x2)",
            "Print diagnostic sheet: unplug the power cable from the printer, "
            "plug it back in while holding the FEED button, then press the "
            "FEED button fast after the sheet prints.");
      }
      if (printer_status.RS232_com_error) {
        insert_alarm_history(
            2, "Printer error: RS232",
            "Print diagnostic sheet: unplug the power cable from the printer, "
            "plug it back in while holding the FEED button, then press the "
            "FEED button fast after the sheet prints.");
      }
      if (printer_status.power_supply_voltage_error) {
        insert_alarm_history(
            2, "Printer error: Power supply voltage (green LED x4)",
            "Print diagnostic sheet: unplug the power cable from the printer, "
            "plug it back in while holding the FEED button, then press the "
            "FEED button fast after the sheet prints.");
      }
      if (printer_status.not_ack_command_error) {
        insert_alarm_history(
            2, "Printer error: Not ack command (green LED x6)",
            "Print diagnostic sheet: unplug the power cable from the printer, "
            "plug it back in while holding the FEED button, then press the "
            "FEED button fast after the sheet prints.");
      }
      if (printer_status.paper_jam) {
        insert_alarm_history(1, "Printer error: paper jam (green LED x9)",
                             "Remove the paper jam, refeed the paper, and "
                             "close the black inspection door.");
      }
      /// unrecoverable errors
      if (printer_status.autocutter_error) {
        insert_alarm_history(1, "Printer error: Cutter (green LED x11)",
                             "Replace printer (not recoverable).");
      }
      if (printer_status.autocutter_cover_open) {
        insert_alarm_history(1, "Printer error: Cutter Cover is Open",
                             "Replace printer (not recoverable).");
      }
      if (printer_status.RAM_error) {
        insert_alarm_history(
            2, "Printer error: RAM",
            "Print diagnostic sheet: unplug the power cable from the printer, "
            "plug it back in while holding the FEED button, then press the "
            "FEED button fast after the sheet prints.");
      }
      if (printer_status.EEPROM_error) {
        insert_alarm_history(
            2, "Printer error: EEPROM",
            "Print diagnostic sheet: unplug the power cable from the printer, "
            "plug it back in while holding the FEED button, then press the "
            "FEED button fast after the sheet prints.");
      }

      // sleep
      boost::this_thread::sleep(boost::posix_time::seconds(20));
    }
  } catch (int error) {
    ERROR << "error = " << error
          << "; thread ID = " << boost::this_thread::get_id();
    events.push(531); // tg2460_print_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    events.push(531); // tg2460_print_error
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::print_receipt_trans1(void) // 47
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string access_number_temp;
  std::vector<std::vector<std::string>> receipt_data;
  bool debug = false;
  size_t num_hide = 0;
  User user1_local;
  Transaction trans1_local;

  try {
    // copy user and transaction
    user1_local = user1;
    trans1_local = trans1;

    // reset user and transaction in case the printer code hangs and this code
    // does not run, preventing another login
    reset_user(1);
    reset_trans(1);

    if (general_config.accounts_used) {
      // set data
      account_balance_before_trans = user1_local.account_balance;
      user1_local.account_balance =
          user1_local.account_balance - (int)trans1_local.accumulation;
      if (user1_local.account_type != 2) {
        calculate_purchase_amount(1, trans1_local.accumulation);
      }
      INFO << "account_balance_before_trans = " << account_balance_before_trans
           << "; user1_local.account_balance = " << user1_local.account_balance
           << "; trans1_local.accumulation = " << trans1_local.accumulation
           << "; trans1_local.purchase_amount = "
           << trans1_local.purchase_amount
           << "; user1_local.account_type = " << user1_local.account_type;

      // get receipt data
      try {
        if (!s_mysql_error) {
          INFO << "trans1_local.access_number = " << trans1_local.access_number;
          receipt_data =
              _mysql_db->access_number_receipt(trans1_local.access_number, 1);
        }
      } catch (int error) {
        ERROR << "_mysql_db->access_number_receipt >> error = " << error;
        events.push(502); // mysql_query_error
        return;
      }

      // set data
      /* Target data
                      0 'Water Station Receipt', ''
                      1 'Station No.', '1'
                      2 'Receipt No.', '7'
                      3 'Volume Entered', '100'
                      4 'Dispensed', '100'
                      5 'Units', 'GALLONS'
                      6 'Volume Balance', ''
                      7 'Product Type', '1'
                      8 'Trans No.', ''
                      9 'Serial No.', 'VJ300156392'
                      10 'Access No.', '999999'
                      11 'Credit Card', ''
                      12 'Orig. Balance', ''
                      13 'Amount Charged', ''
                      14 'New Balance', ''
                      15 'Alarm', ''
                      16 'Contact Information:', ''
                      17 'Midland WTP', ''
                      18 '(987) 654-3210', ''
                      19 'Customer Service', ''
                      */
      switch (user1_local.account_type) {
      case 1: // bill pay
      {
        if (user1_local.account_debit) {
          receipt_data.at(6).at(1) =
              std::to_string(user1_local.account_balance); // Volume Balance
        }
        receipt_data.at(9).at(1) = ""; // Serial No.
        break;
      }
      case 2: // credit pay
      {
        // wait for ePort to receive eport_trans_num
        if (trans1_local.credit_card_payment) {
          receipt_data.at(8).at(1) =
              std::to_string(trans1_local.eport_trans_num); // Trans No.
          receipt_data.at(10).at(1) = ""; // Access No. (i.e. 999999)
          receipt_data.at(11).at(1) =
              "XXXX " + trans1_local.cc_last_4; // Credit Card
          receipt_data.at(13).at(1) =
              "$" +
              money_format(trans1_local.purchase_amount); // Amount Charged
        } else {
          receipt_data.at(9).at(1) = ""; // Serial No.
          if (screen_config.bill_acceptor_used) {
            receipt_data.at(10).at(1) = "CASH"; // Access No. (i.e. 999999)
          } else if (screen_config.coins_used) {
            receipt_data.at(10).at(1) = "COINS"; // Access No. (i.e. 999999)
          } else {
            ERROR << "case unhandled";
          }
          receipt_data.at(13).at(1) =
              "$" + money_format(trans1_local.cash_balance); // Amount Charged
        }
        break;
      }
      case 3: // pre-pay
      {
        receipt_data.at(6).at(1) =
            std::to_string(user1_local.account_balance); // Volume Balance
        if (account_reloaded) {
          receipt_data.at(8).at(1) =
              std::to_string(trans1_local.eport_trans_num); // Trans No.
          receipt_data.at(10).at(1) = mask_acc_number(
              std::to_string(user1_local.account_number)); // Account No.
          receipt_data.at(11).at(1) =
              "XXXX " + trans1_local.cc_last_4; // Credit Card
          receipt_data.at(12).at(1) =
              std::to_string(account_balance_before_reload); // Orig. Balance
          receipt_data.at(13).at(1) =
              "$" +
              money_format(trans1_local.purchase_amount); // Amount Charged
          receipt_data.at(14).at(1) =
              std::to_string(account_balance_before_trans); // New Balance
        } else {
          receipt_data.at(9).at(1) = ""; // Serial No.
        }
        break;
      }
      default: {
        ERROR << "user1_local.account_type unhandled >> "
                 "user1_local.account_type = "
              << user1_local.account_type;
        break;
      }
      }

      // handle receipt conditions
      if (manual_stop_used) {
        receipt_data.at(3).at(1) = ""; // Volume Entered
      }
      if (station_type == DUMP) {
        receipt_data.at(0).at(0) = "Dump Station Receipt";
        receipt_data.at(3).at(1) = ""; // Volume Entered
        receipt_data.at(6).at(1) =
            ""; // Volume Balance (hide this b/c it may not be accurate with
                // multiple product types)
      }
      if (station_type == WATER) {
        receipt_data.at(7).at(1) = ""; // Product Type
      }
      if (printer_config.conceal_access_number) {
        access_number_temp = receipt_data.at(10).at(1);
        if ((int)access_number_temp.size() >
            printer_config.access_number_num_show) {
          num_hide =
              access_number_temp.size() - printer_config.access_number_num_show;
          std::string access_number_concealed =
              access_number_temp.substr(num_hide);
          access_number_concealed.insert(
              0, num_hide, '*'); // insert asterisks at front of string
          receipt_data.at(10).at(1) = access_number_concealed;
        }
      }

      // PAL8742 - New Town, ND
      // receipt_data.at(10).at(0) = "Company ID"; // Access No.

      // print receipt
      try {
        if (!s_printer_error) {
          for (int i = 0; i < printer_config.num_receipts; i++) {
            _tg2460->access_number_receipt_print(receipt_data);
          }
        }
      } catch (int error) {
        ERROR << "error = " << error
              << " >> _tg2460->access_number_receipt_print";
        events.push(531); // tg2460_print_error
      }
    } else if (general_config.trucks_used) {
      // query data (GetPrintOrder)
      try {
        if (!s_mysql_error) {
          INFO << "user1_local.truck_number = " << user1_local.truck_number;
          receipt_data = _mysql_db->truck_receipt(user1_local.truck_number);
        }
      } catch (int error) {
        ERROR << "_mysql_db->truck_receipt(" << user1_local.truck_number << ")";
        events.push(502); // mysql_query_error
        return;
      }

      // set data
      /* Target Data:
                      0 'Dump Station Receipt', ''
                      1 'Station No.', '1'
                      2 'Receipt No.', '3'
                      3 'Truck No.', '2'
                      4 'Volume Entered', '0'
                      5 'Dispensed', '80'
                      6 'Units', 'GALLONS'
                      7 'Volume Balance', ''
                      8 'Product Type', 'Septic'
                      9 'Manifest', '200'
                      10 'pH', '5.50'
                      11 'uS/cm', '0.00'
                      12 'Load Type', 'Mixed'
                      13 'Elapsed Time', '5'
                      14 'Alarm', ''
                      15 'Contact Information:', ''
                      16 'Proctors Creek WWTP', ''
                      17 '(987) 654-3210', ''
                      18 'Customer Service', ''
              */
      if (station_type == DUMP) {
        receipt_data.at(4).at(1) = ""; // Volume Entered
      }
      if (printer_config.hide_flow) {
        receipt_data.at(5).at(1) = ""; // Dispensed
      }
      if (user1_local.account_debit &&
          (station_type == WATER)) // do not show balance for waste stations
      {
        receipt_data.at(7).at(1) =
            std::to_string(user1_local.account_balance); // Vol Balance
      }
      if (!printer_config.show_manifest) {
        receipt_data.at(9).at(1) = ""; // Manifest
      }
      if (!plc_config.flow_ph_used || printer_config.hide_ph) {
        receipt_data.at(10).at(1) = ""; // pH
      }
      if (!plc_config.flow_cond_used) {
        receipt_data.at(11).at(1) = ""; // µS/cm
      }
      if (!plc_config.used) {
        receipt_data.at(13).at(1) = ""; // Elapsed Time
      }
      if (manual_stop_used) {
        receipt_data.at(4).at(1) = ""; // Volume Entered
      }
      if (!plc_config.order_spare9_used) {
        receipt_data.at(12).at(1) = ""; // Load Type
      }

      // log receipt data
      if (debug) {

        for (size_t i = 0; i < receipt_data.size(); i++) {
          INFO << "receipt_data.at(" + std::to_string(i) +
                      ") = " + receipt_data.at(i).at(0) + ", " +
                      receipt_data.at(i).at(1);
        }
      }

      // print receipt
      try {
        if (!s_printer_error) {
          for (int i = 0; i < printer_config.num_receipts; i++) {
            _tg2460->truck_receipt_print(receipt_data);
          }
        }
      } catch (int error) {
        ERROR << "error = " << error << " >> _tg2460->truck_receipt_print";
        events.push(531); // tg2460_print_error
      }
    } else {
      ERROR << "sequence of operation not handled";
    }

    // send websocket event to skip receipt yes/no screen
    if (websocket_config.used && general_config.node_app_used) {
      // send websocket event
      try {
        if (!s_websocket_error) {
#ifdef WEB_SOCKET_USED
          if (trans1_local.alarm == 4) {
            _web_socket->send_event("no_flow_logoff");
          } else if (trans1_local.alarm == 8) {
            _web_socket->send_event("transaction_time_limit");
          } else if (trans1_local.alarm == 9) {
            _web_socket->send_event("low_ph");
          } else if (trans1_local.alarm == 10) {
            _web_socket->send_event("high_ph");
          }
#endif
        }
      } catch (int error) {
        ERROR << "error = " << error;
        events.push(566); // websocket_error
        return;
      }
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::print_receipt_trans2(void) // 48
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string access_number_temp;
  std::vector<std::vector<std::string>> receipt_data;
  size_t num_hide = 0;
  User user2_local;
  Transaction trans2_local;

  try {
    // copy user and transaction
    user2_local = user2;
    trans2_local = trans2;

    // reset user and transaction in case the printer code hangs and this code
    // does not run, preventing another login
    reset_user(2);
    reset_trans(2);

    // set data
    account_balance_before_trans = user2_local.account_balance;
    user2_local.account_balance =
        user2_local.account_balance - (int)trans2_local.accumulation;
    if (user2_local.account_type != 2) {
      calculate_purchase_amount(2, trans2_local.accumulation);
    }
    INFO << "account_balance_before_trans = " << account_balance_before_trans
         << "; user2_local.account_balance = " << user2_local.account_balance
         << "; trans2_local.accumulation = " << trans2_local.accumulation
         << "; trans2_local.purchase_amount = " << trans2_local.purchase_amount
         << "; user2_local.account_type = " << user2_local.account_type;

    // get receipt data
    try {
      if (!s_mysql_error) {
        INFO << "trans2_local.access_number = " << trans2_local.access_number;
        receipt_data =
            _mysql_db->access_number_receipt(trans2_local.access_number, 2);
      }
    } catch (int error) {
      ERROR << "_mysql_db->access_number_receipt >> error = " << error;
      events.push(502); // mysql_query_error
      return;
    }

    // set data
    /* Target data
                    0 'Water Station Receipt', ''
                    1 'Station No.', '1'
                    2 'Receipt No.', '7'
                    3 'Volume Entered', '100'
                    4 'Dispensed', '100'
                    5 'Units', 'GALLONS'
                    6 'Volume Balance', ''
                    7 'Product Type', '1'
                    8 'Trans No.', ''
                    9 'Serial No.', 'VJ300156392'
                    10 'Access No.', '999999'
                    11 'Credit Card', ''
                    12 'Orig. Balance', ''
                    13 'Amount Charged', ''
                    14 'New Balance', ''
                    15 'Alarm', ''
                    16 'Contact Information:', ''
                    17 'Midland WTP', ''
                    18 '(987) 654-3210', ''
                    19 'Customer Service', ''
                    */
    switch (user2_local.account_type) {
    case 1: // bill pay
    {
      if (user2_local.account_debit) {
        receipt_data.at(6).at(1) =
            std::to_string(user2_local.account_balance); // Volume Balance
      }
      receipt_data.at(9).at(1) = ""; // Serial No.
      break;
    }
    case 2: // credit pay
    {
      // wait for ePort to receive eport_trans_num
      if (trans2_local.credit_card_payment) {
        receipt_data.at(8).at(1) =
            std::to_string(trans2_local.eport_trans_num); // Trans No.
        receipt_data.at(10).at(1) = ""; // Access No. (i.e. 999999)
        receipt_data.at(11).at(1) =
            "XXXX " + trans2_local.cc_last_4; // Credit Card
        receipt_data.at(13).at(1) =
            "$" + money_format(trans2_local.purchase_amount); // Amount Charged
      } else {
        receipt_data.at(9).at(1) = ""; // Serial No.
        if (screen_config.bill_acceptor_used) {
          receipt_data.at(10).at(1) = "CASH"; // Access No. (i.e. 999999)
        } else if (screen_config.coins_used) {
          receipt_data.at(10).at(1) = "COINS"; // Access No. (i.e. 999999)
        } else {
          ERROR << "case unhandled";
        }
        receipt_data.at(13).at(1) =
            "$" + money_format(trans2_local.cash_balance); // Amount Charged
      }
      break;
    }
    case 3: // pre-pay
    {
      receipt_data.at(6).at(1) =
          std::to_string(user2_local.account_balance); // Volume Balance
      if (account_reloaded) {
        receipt_data.at(8).at(1) =
            std::to_string(trans2_local.eport_trans_num); // Trans No.
        receipt_data.at(10).at(1) = mask_acc_number(
            std::to_string(user2_local.account_number)); // Account No.
        receipt_data.at(11).at(1) =
            "XXXX " + trans2_local.cc_last_4; // Credit Card
        receipt_data.at(12).at(1) =
            std::to_string(account_balance_before_reload); // Orig. Balance
        receipt_data.at(13).at(1) =
            "$" + money_format(trans2_local.purchase_amount); // Amount Charged
        receipt_data.at(14).at(1) =
            std::to_string(account_balance_before_trans); // New Balance
      } else {
        receipt_data.at(9).at(1) = ""; // Serial No.
      }
      break;
    }
    default: {
      ERROR
          << "user2_local.account_type unhandled >> user2_local.account_type = "
          << user2_local.account_type;
      break;
    }
    }

    // handle receipt conditions
    if (manual_stop_used) {
      receipt_data.at(3).at(1) = ""; // Volume Entered
    }
    if (station_type == DUMP) {
      receipt_data.at(0).at(0) = "Dump Station Receipt";
      receipt_data.at(3).at(1) = ""; // Volume Entered
      receipt_data.at(6).at(1) = ""; // Volume Balance (hide this b/c it may not
                                     // be accurate with multiple product types)
    }
    if (station_type == WATER) {
      receipt_data.at(7).at(1) = ""; // Product Type
    }
    if (printer_config.conceal_access_number) {
      access_number_temp = receipt_data.at(10).at(1);
      if ((int)access_number_temp.size() >
          printer_config.access_number_num_show) {
        num_hide =
            access_number_temp.size() - printer_config.access_number_num_show;
        std::string access_number_concealed =
            access_number_temp.substr(num_hide);
        access_number_concealed.insert(
            0, num_hide, '*'); // insert asterisks at front of string
        receipt_data.at(10).at(1) = access_number_concealed;
      }
    }

    // PAL8742 - New Town, ND
    // receipt_data.at(10).at(0) = "Company ID"; // Access No.

    // print receipt
    try {
      if (!s_printer_error) {
        for (int i = 0; i < printer_config.num_receipts; i++) {
          _tg2460->access_number_receipt_print(receipt_data);
        }
      }
    } catch (int error) {
      ERROR << "error = " << error
            << " >> _tg2460->access_number_receipt_print";
      events.push(531); // tg2460_print_error
    }

    // send websocket event to skip receipt yes/no screen
    if (websocket_config.used && general_config.node_app_used) {
      // send websocket event
      try {
        if (!s_websocket_error) {
#ifdef WEB_SOCKET_USED
          if (trans1.alarm == 4) {
            _web_socket->send_event("no_flow_logoff");
          } else if (trans1.alarm == 8) {
            _web_socket->send_event("transaction_time_limit");
          } else if (trans1.alarm == 9) {
            _web_socket->send_event("low_ph");
          } else if (trans1.alarm == 10) {
            _web_socket->send_event("high_ph");
          }
#endif
        }
      } catch (int error) {
        ERROR << "error = " << error;
        events.push(566); // websocket_error
        return;
      }
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

#endif

#ifdef EPORT_USED
void portalogic::eport_wait_for_card_swipe(void) // 51
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  int get_status_delay = 1; // seconds
  float timer = 0;
  bool latch = false;

  try {
    // reset variables
    eport_waiting_for_card_swipe = true;
    _eport_edge->s_ePort_authorizing = false;
    _eport_edge->s_ePort_auth_ok = false;
    _eport_edge->s_ePort_auth_decl = false;
    _eport_edge->s_ePort_session_to = false;
    _eport_edge->s_ePort_invalid_cmd = false;

    hid_device *handle = hid_open(
        0x0acd, 0x4450, nullptr); // Replace with your device's VID and PID
    if (handle == NULL) {
      ERROR << "Error opening device" << std::endl;
    }
    // enable ePort with pre-authorized amount
    eport_item_price =
        floor(round(trans1.purchase_amount * 100)); // decimals not allowed for eport
    INFO << "eport_item_price = " << eport_item_price;
    _eport_edge->pre_authorize_amount(eport_item_price, handle);
    _eport_edge->check_authorize_status(handle);

    //	boost::this_thread::sleep(boost::posix_time::seconds(1));

    INFO << "s_ePort_auth_ok:     " << _eport_edge->s_ePort_auth_ok;
    INFO << "s_ePort_auth_decl:   " << _eport_edge->s_ePort_auth_decl;
    INFO << "s_ePort_session_to:  " << _eport_edge->s_ePort_session_to;
    INFO << "s_ePort_invalid_cmd: " << _eport_edge->s_ePort_invalid_cmd;
    INFO << "s_ePort_authorizing: " << _eport_edge->s_ePort_authorizing;
    // wait for card swipe
    ///	while (!_eport_edge->s_ePort_auth_decl &&
    ///!_eport_edge->s_ePort_session_to && !_eport_edge->s_ePort_invalid_cmd)

    while (!_eport_edge->s_ePort_auth_ok && !_eport_edge->s_ePort_auth_decl &&
           !_eport_edge->s_ePort_session_to &&
           !_eport_edge->s_ePort_invalid_cmd) {
      _eport_edge->write_basic_command(_eport_edge->C_STATUS);
      // boost::this_thread::sleep(boost::posix_time::seconds(get_status_delay));

      // Check for authorizing
      if (_eport_edge->s_ePort_authorizing && !latch) {
        latch = true;
        _eport_edge->s_ePort_authorizing = false;
        _web_socket->send_cc_trans_authorizing();
        seq_events.push(23); // credit card transaction authorizing
        _eport_edge->read_result(
            handle); // read the reply until approval or declined
        if (_eport_edge->s_ePort_auth_ok || _eport_edge->s_ePort_auth_decl) {
          
          break;
        }
      }
      boost::this_thread::sleep(boost::posix_time::seconds(get_status_delay));

      // Check for timeout
      timer += get_status_delay; // increase timer
      if (timer >= eport_config.card_swipe_timeout) {
        INFO << "card not swiped in time >> card_swipe_timeout = "
             << eport_config.card_swipe_timeout;
        // cancel transaction
        _eport_edge->write_basic_command(_eport_edge->C_RESET);
        seq_events.push(19); // credit card transaction timeout
        eport_waiting_for_card_swipe = false;
        return;
      }
    }

    // handle statuses
    if (_eport_edge->s_ePort_auth_ok) {
     // eport_waiting_for_card_swipe = false;
      _eport_edge->s_ePort_auth_ok = false;
      seq_events.push(21); // credit card transaction authorization OK
    } else if (_eport_edge->s_ePort_auth_decl) {
      _eport_edge->s_ePort_auth_decl = false;
      eport_waiting_for_card_swipe = true;
      #ifdef WEB_SOCKET_USED 
        _web_socket->send_cc_trans_auth_decline();
      #endif
      seq_events.push(20); // credit card transaction authorization declined
      boost::this_thread::sleep(boost::posix_time::seconds(3));
      _eport_edge->write_basic_command(_eport_edge->C_DISABLE);
    } else if (_eport_edge->s_ePort_session_to) {
      _eport_edge->s_ePort_session_to = false; // timeout
      eport_waiting_for_card_swipe = false;
      seq_events.push(19); // credit card transaction timeout
      boost::this_thread::sleep(boost::posix_time::seconds(3));
      _eport_edge->write_basic_command(_eport_edge->C_DISABLE);
    } else if (_eport_edge->s_ePort_invalid_cmd) {
      _eport_edge->s_ePort_invalid_cmd = false; // timeout
      eport_waiting_for_card_swipe = false;
      seq_events.push(24); // credit card transaction error
      boost::this_thread::sleep(boost::posix_time::seconds(3));
      _eport_edge->write_basic_command(_eport_edge->C_DISABLE);
    } else {
      ERROR << "eport status unhandled";
      eport_waiting_for_card_swipe = false;
      seq_events.push(24); // credit card transaction error
      boost::this_thread::sleep(boost::posix_time::seconds(3));
      _eport_edge->write_basic_command(_eport_edge->C_DISABLE);
      return;
    }
    hid_close(handle);
    hid_exit();

  } catch (int error) {
    ERROR << "error = " << error;
    events.push(521); // eport_error
    eport_waiting_for_card_swipe = false;
    
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    eport_waiting_for_card_swipe = false;
    events.push(521); // eport_error
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    try {
      _eport_edge->write_basic_command(_eport_edge->C_RESET);
    } catch (...) {
    }

    eport_waiting_for_card_swipe = false;
    return;
  }

  eport_waiting_for_card_swipe = false;

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();
  return;
}

void portalogic::eport_process_transaction(void) // 52
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  float timer = 0;
  int timeout = 30;

  try { // Do not reset this variable has been set to up after approved.
        // reset variables
        //	_eport_edge->s_ePort_trans_id = false;
    INFO << "s_ePort_trans_id: " << _eport_edge->s_ePort_trans_id;
    // send transaction
    eport_item_descr = "WaterStation #" + std::to_string(station_ID) + "; " +
                       std::to_string(trans1.requested_volume) + " " +
                       volume_type_full; // for USA Technologies reports
    eport_item_price =
        floor(round(trans1.purchase_amount * 100)); // decimals not allowed for eport
    INFO << "eport_item_descr = " << eport_item_descr
         << "; trans1.purchase_amount = " << trans1.purchase_amount
         << "; eport_item_price = " << eport_item_price;
    _eport_edge->send_transaction_result(1, eport_item_qty, eport_item_price, 1,
                                         eport_item_descr);
    boost::this_thread::sleep(boost::posix_time::seconds(1));

    // get transaction ID
    _eport_edge->write_basic_command(_eport_edge->C_ACQUIRE_TRANSACTION_ID);
    boost::this_thread::sleep(boost::posix_time::seconds(1));
    _eport_edge->write_basic_command(_eport_edge->C_STATUS);
    while (!_eport_edge->s_ePort_trans_id) {
      boost::this_thread::sleep(boost::posix_time::milliseconds(250));
      timer += 0.25;
      if (timer >= timeout) {
        WARNING << "ePort transaction ID not acquired in " << timeout
                << " seconds";
        _eport_edge->write_basic_command(_eport_edge->C_DISABLE);
        seq_events.push(24); // credit card transaction error
        goto end;
      } else if (_eport_edge->s_ePort_auth_decl) {
        _eport_edge->s_ePort_auth_decl = false;
        seq_events.push(20); // credit card transaction authorization declined
        boost::this_thread::sleep(boost::posix_time::seconds(3));
        _eport_edge->write_basic_command(_eport_edge->C_DISABLE);
        goto end;
      }
    }
    _eport_edge->s_ePort_trans_id = false;
    trans1.eport_trans_num = _eport_edge->transaction_id;
    trans1.cc_last_4 = _eport_edge->cc_last_4;
    transaction_id_acquired = true;
    INFO << "eport_trans_num = " << trans1.eport_trans_num
         << "; cc_last_4 = " << trans1.cc_last_4;
    seq_events.push(22); // credit card transaction processed
    #ifdef WEB_SOCKET_USED
      screen = 113; // send screen for event 22 to call InsertPayment
    #endif
    // disable ePort
    boost::this_thread::sleep(boost::posix_time::seconds(3));
    _eport_edge->write_basic_command(_eport_edge->C_DISABLE);
  } catch (int error) {
    ERROR << "error = " << error;
    events.push(521); // eport_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    events.push(521); // eport_error
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

end:

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::get_eport_status(void) // 53
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  try {
    while (true) {
      boost::this_thread::sleep(boost::posix_time::seconds(20));

      if (!s_eport_error) {
        _eport_edge->write_basic_command(_eport_edge->C_STATUS);
      }
      if (_eport_edge->conn_lost) {
        events.push(521); // eport_error
        break;
      }
    }
  } catch (int error) {
    ERROR << "error = " << error;
    events.push(521); // eport_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    events.push(521); // eport_error
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}
#endif

// WebRelay
#ifdef MODBUS_USED
void portalogic::webrelay_station_in_use(void) // 66
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;

  try {
    fvec.push_back(drain_valve_state);

    if (!drain_valve_state && enable_drain_valve) {
      INFO << "wait " << drain_valve_open_delay
           << " seconds before opening drain valve";
      boost::this_thread::sleep(
          boost::posix_time::seconds((int)drain_valve_open_delay));
    }

    if (!s_webrelay_modbus_error) {
      if (webrelay_config.x410_used) {
        _libmodbus->write_bits(4, fvec);
      } else {
        _libmodbus->write_bits(0, fvec);
      }
    }

    if (drain_valve_state && dispensing_config.flush_valve_used) {
      INFO << "wait " << flush_run_time
           << " seconds before closing flush valve";
      boost::this_thread::sleep(
          boost::posix_time::seconds((int)flush_run_time));

      fvec.clear();
      drain_valve_state = false;
      fvec.push_back(drain_valve_state);
      if (!s_webrelay_modbus_error) {
        if (webrelay_config.x410_used) {
          _libmodbus->write_bits(4, fvec);
        } else {
          _libmodbus->write_bits(0, fvec);
        }
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_bits >> " << error;
    events.push(542); // webrelay_modbus_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_control_pump(void) // 67
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;

  try {
    fvec.push_back(pump_state);
    if (!s_webrelay_modbus_error) {
      if (webrelay_config.x410_used) {
        if (screen_config.nozzle_type_screen_used) {
          switch ((int)trans1.spare5) {
          case 1: // bottom fill
          {
            _libmodbus->write_bits(5, fvec); // relay 2
            break;
          }
          case 2: // top loader
          {
            _libmodbus->write_bits(7, fvec); // relay 4
            break;
          }
          default: {
            ERROR << "spare5 unhandled >> spare5 = " << trans1.spare5;
            break;
          }
          }
        } else {
          _libmodbus->write_bits(5, fvec); // relay 2
        }
      } else {
        if (screen_config.nozzle_type_screen_used) {
          switch ((int)trans1.spare5) {
          case 1: // bottom fill
          {
            _libmodbus->write_bits(0, fvec); // relay 1
            break;
          }
          case 2: // top loader
          {
            _libmodbus->write_bits(1, fvec); // relay 2
            break;
          }
          default: {
            ERROR << "spare5 unhandled >> spare5 = " << trans1.spare5;
            break;
          }
          }
        } else {
          _libmodbus->write_bits(1, fvec); // relay 2
        }
      }
    }

    // handle timer for simulating flow
    if (dispensing_config.simulate_flow) {
      // resume timer if the valve was told to open
      if (pump_state) {
        sim_flow_timer.resume();
      } else // stop timer if the valve was told to close
      {
        sim_flow_timer.stop();
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_bits >> " << error;
    events.push(542); // webrelay_modbus_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_reset_flow_acc(void) // 68
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_reset(2, 0), fvec_reset1(1, 0);

  try {
    if (!s_webrelay_modbus_error) {
      if (webrelay_config.x410_used) {
        _libmodbus->write_floats1(1024, fvec_reset,
                                  false); // clear both counters
        if (screen_config.bill_acceptor_used) {
          _libmodbus->write_floats1(1030, fvec_reset1, false);
        }
        if (screen_config.coins_used) {
          _libmodbus->write_floats1(1046, fvec_reset1, false);
        }
      } else {
        _libmodbus->write_floats1(528, fvec_reset, false);
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats1 >> " << error;
    events.push(542); // webrelay_modbus_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_read_flow_acc(void) // 69
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  float ftimer = 0, flow_acc_prev = 0, sim_flow = 0;
  bool latch = false, latch1 = false;

  // start transaction timer
  boost::timer::cpu_timer timer;

  try {
    // start timer
    if (dispensing_config.simulate_flow) {
      sim_flow_timer.start();
    }

    while (true) {
      switch (screen) {
      case 1 ... 6:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      case 7 ... 8:
      case 113: { // dispensing: on/paused
        // read counter
        if (dispensing_config.simulate_flow) {
          boost::timer::cpu_times times = sim_flow_timer.elapsed();
          sim_flow =
              (times.wall / 1000000000); // convert nanoseconds to seconds

          // add to flow
          trans1.accumulation = volume_pulse * sim_flow;
        } else {
          if (!s_webrelay_modbus_error) {
            if (webrelay_config.x410_used) {
              fvec = _libmodbus->read_floats1(1026, 1);
            } else {
              fvec = _libmodbus->read_floats(265, 1, true);
            }
            trans1.accumulation = fvec.at(0) * volume_pulse;
          }
        }

        // handle sampler
        if (user1.sample_volume_level && sampler_config.used && !latch) {
          if (user1.sample_volume_level >= trans1.accumulation) {
            // events.push(107);	// take_sample
            latch = true;
          }
        }

        // calculate flow rate per minute
        if (std::fmod(ftimer, 1.0) == 0) // remainder is 0
        {
          trans1.flow_rate =
              60.0 * (trans1.accumulation - flow_acc_prev); // flow / minute
          flow_acc_prev = trans1.accumulation;
        }

        // close valve early (if used)
        if (valve_close_vol_lost &&
            (trans1.requested_volume > valve_close_vol_lost) && !latch1) {
          if ((trans1.requested_volume - trans1.accumulation) <=
              valve_close_vol_lost) {
            latch1 = true;
            INFO << "valve_close_vol_lost limit reached; simulate stop button "
                    "pressed >> valve_close_vol_lost = "
                 << valve_close_vol_lost
                 << "; trans1.requested_volume = " << trans1.requested_volume
                 << "; trans1.accumulation = " << trans1.accumulation;
            seq_events.push(28); // F2 Pressed (STOP)
          }
        }

        // calculate transaction time
        boost::timer::cpu_times times = timer.elapsed();
        trans1.time =
            (times.wall / 1000000000) / 60; // convert nanoseconds to minutes

        // log flow
        ftimer += 0.25;  // relative to sleep time
        if (ftimer >= 3) // log flow every 3 seconds
        {
          INFO << "trans1.accumulation = " << trans1.accumulation
               << " trans1.flow_rate = " << trans1.flow_rate << " "
               << volume_type_per_min << "; trans1.time = " << trans1.time
               << " minutes";
          ftimer = 0;
        }

        // check against requested volume
        if (manual_stop_used) {
          if (user1.account_debit) {
            if (trans1.accumulation >= user1.account_balance) {
              INFO << "account balance limit reached >> trans1.accumulation = "
                   << trans1.accumulation
                   << "; user1.account_balance = " << user1.account_balance
                   << "; trans1.time = " << trans1.time;
              trans1.closing = true;
              seq_events.push(7); // transaction complete
              break;
            }
          }
        } else {
          if (trans1.accumulation >= trans1.requested_volume) {
            INFO << "requested volume limit reached >> trans1.accumulation = "
                 << trans1.accumulation
                 << "; trans1.requested_volume = " << trans1.requested_volume
                 << "; trans1.time = " << trans1.time;
            trans1.closing = true;
            seq_events.push(7); // transaction complete
            break;
          }
        }

        // check if transaction time limit has been reached
        if (trans_time_limit) {
          if (trans1.time >= trans_time_limit) {
            INFO << "transaction time limit reached >> trans1.accumulation = "
                 << trans1.accumulation
                 << "; trans_time_limit = " << trans_time_limit
                 << "; trans1.time = " << trans1.time;
            alarm_code = 8;   // transaction timeout
            trans1.alarm = 8; // transaction timeout
            trans1.closing = true;
            seq_events.push(7); // transaction complete
            break;
          }
        }

        // sleep
        if (webrelay_config.x410_used) {
          boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        } else {
          // Note: x301 will give a read error eventually if read from too fast
          boost::this_thread::sleep(boost::posix_time::seconds(1));
        }
        continue;
      }
      case 9 ... 112:
      case 114 ... 300: {
        INFO << "stop reading flow";
        if (dispensing_config.simulate_flow) {
          sim_flow_timer.stop();
        }
        break;
      }
      default: {
        ERROR << "screen unhandled >> screen = " << screen << " ("
              << get_screen_descr(screen) << ")";
        break;
      }
      }
      break;
    }
  } catch (int error) {
    ERROR << "_libmodbus->read_floats >> " << error;
    events.push(542); // webrelay_modbus_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    boost::timer::cpu_times times = timer.elapsed();
    trans1.time =
        (times.wall / 1000000000) / 60; // convert nanoseconds to minutes
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_read_status(void) // 70
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  bool debug = false;
  std::vector<float> fvec;
  std::string query;
  bool latch = false, latch1 = false, latch2 = false;
  bool hamsing_shutdown = false;
  bool input_4_alarm = false;

  try {
    // initial offset in case of immediate MCP false
    boost::this_thread::sleep(boost::posix_time::seconds(5));

    while (true) {
      // read just to keep modbus connection open
      if (!webrelay_config.ups_used && !webrelay_config.input_4_alarm_used &&
          !webrelay_config.mcp_used) {
        if (!s_webrelay_modbus_error) {
          fvec = _libmodbus->read_input_bits(0, 1);
        }
      } else {
        // read input 3
        if (webrelay_config.ups_used && webrelay_config.x410_used) {
          if (!s_webrelay_modbus_error) {
            // read UPS AC OK
            fvec = _libmodbus->read_input_bits(2, 1);
            ups_ac_ok = fvec.at(0);
            if (debug) {
              INFO << "ups_ac_ok = " << ups_ac_ok;
            }

            // read Hamsing Shutdown
            fvec = _libmodbus->read_floats1(20, 1);
            hamsing_shutdown = fvec.at(0);
            if (hamsing_shutdown) {
              INFO << "received hamsing shutdown command";
              events.push(914); // shutdown_station
            }
          }
        }

        // read input 4 (or 1 on X-301)
        if (webrelay_config.input_4_alarm_used && webrelay_config.x410_used) {
          if (!s_webrelay_modbus_error) {
            // input 4
            fvec = _libmodbus->read_input_bits(3, 1);
            input_4_alarm = fvec.at(0);
            if (debug) {
              INFO << "input_4_alarm = " << input_4_alarm;
            }
          }
        } else if (webrelay_config.mcp_used) {
          if (!s_webrelay_modbus_error) {
            if (webrelay_config.x410_used) {
              fvec = _libmodbus->read_input_bits(3, 1);
              controller_ok = fvec.at(0);
            } else {
              fvec = _libmodbus->read_input_bits(0, 1);
              controller_ok = fvec.at(0);
            }
          }
        }

        // handle input 3
        if (webrelay_config.ups_used) {
          // handle UPS AC power lost
          if (!ups_ac_ok && !latch) {
            // use error level so that an email will send from PDS
            insert_alarm_history(2, "UPS lost AC Power OK input",
                                 "Restore AC power to panel.");
            WARNING << "UPS AC POWER LOST";
            alarm_code = 67; // UPS AC Power Lost
            latch = true;
            seq_events.push(34); // station fault
          }
          if (ups_ac_ok && latch) {
            // stop shutdown thread
            if (thr_ev_914.get())
              thr_ev_914->interrupt();

            // recover
            insert_alarm_history(4, "UPS AC Power restored.", "");
            latch = false;
            alarm_code_cleared = 67;
            seq_events.push(35); // alarm cleared
          }
        }

        // handle input 4
        if (webrelay_config.input_4_alarm_used) {
          // handle special alarm
          if (input_4_alarm && !latch1) {
            // get local time
            time_t t = std::time(nullptr);
            auto tm = *std::localtime(&t);
            std::ostringstream oss;
            oss << std::put_time(&tm, "%m/%d/%Y %H:%M:%S");

            // insert alarm with time so it is unique; use error level so that
            // an email will send from PDS
            insert_alarm_history(
                2, webrelay_config.input_4_alarm_name + " (" + oss.str() + ")",
                "Investigate cause.");
            WARNING << webrelay_config.input_4_alarm_name;
            latch1 = true;
          }
          if (!input_4_alarm && latch1) {
            WARNING << webrelay_config.input_4_alarm_name +
                           " >> input 4 is low";
            latch1 = false;
          }
        } else if (webrelay_config.mcp_used) {
          if (!controller_ok && !latch2) {
            WARNING << "STATION FAULT";
            latch2 = true;

            // insert alarm
            if (webrelay_config.x410_used) {
              insert_alarm_history(
                  2, "Station lost MCP",
                  "Diagnose why input 4 was lost on the WebRelay.");
            } else {
              insert_alarm_history(
                  2, "Station lost MCP",
                  "Diagnose why input 1 was lost on the WebRelay.");
            }

            // push sequence event
            alarm_code = 2;      // system permissive lost
            seq_events.push(34); // station fault
          }
          if (controller_ok && latch2) {
            // recover
            insert_alarm_history(4, "Station MCP restored.", "");
            latch2 = false;
            alarm_code_cleared = 2; // system permissive lost
            seq_events.push(35);    // alarm cleared
          }
        }
      }

      // sleep
      boost::this_thread::sleep(boost::posix_time::seconds(3));
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  } catch (int error) {
    ERROR << "_libmodbus->read_input_bits >> " << error;
    events.push(542); // webrelay_modbus_error
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_close_trans(void) // 71
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  std::string query;

  try {
    // read flow
    if (!dispensing_config.simulate_flow) {
      if (!s_webrelay_modbus_error) {
        if (webrelay_config.x410_used) {
          fvec = _libmodbus->read_floats1(1026, 1);
        } else {
          fvec = _libmodbus->read_floats(265, 1, true);
        }
        trans1.accumulation = fvec.at(0) * volume_pulse;
      }
    }

    // handle data
    if ((station_type == WATER) && !manual_stop_used &&
        (trans1.accumulation > trans1.requested_volume)) {
      trans1.accumulation = trans1.requested_volume;
    }
    if (!user1.default_product_type) {
      user1.default_product_type = 1; // water (default)
    }
    trans1.alarm = alarm_code;

    // insert order
    if (general_config.accounts_used) {
      try {
        if (!s_mysql_error) {
          INFO << "InsertWaterWithAccessCode >> access_number = "
               << user1.access_number
               << ", trans1.requested_volume = " << trans1.requested_volume
               << ", trans1.accumulation = " << trans1.accumulation
               << ", alarm_code = " << alarm_code
               << "; trans1.spare5 = " << trans1.spare5
               << ", user1.default_product_type = "
               << user1.default_product_type
               << "; trans1.time = " << trans1.time
               << "; trans1.cash_payment = " << trans1.cash_payment
               << "; trans1.cash_balance = " << trans1.cash_balance
               << "; trans1.spare12 = " << trans1.spare12
               << "; trans1.spare13 = " << trans1.spare13
               << "; trans1.spare14 = " << trans1.spare14;

          _mysql_db->InsertWaterWithAccessCode(
              user1.access_number, trans1.requested_volume, trans1.accumulation,
              alarm_code, trans1.spare5, user1.default_product_type,
              trans1.time, trans1.cash_payment, trans1.cash_balance,
              trans1.spare12, trans1.spare13, trans1.spare14, 1);
        }
      } catch (int error) {
        ERROR << "_mysql_db->InsertWaterWithAccessCode(" << user1.access_number
              << ", " << trans1.requested_volume << ", " << trans1.accumulation
              << ", " << alarm_code << ", " << trans1.spare5 << ", "
              << user1.default_product_type << ", " << trans1.time << ", "
              << trans1.cash_payment << ", " << trans1.cash_balance << ", "
              << trans1.spare12 << ", " << trans1.spare13 << ", "
              << trans1.spare14 << ", 1)";
        events.push(502); // mysql_query_error
        return;
      }
    } else {
      ERROR << "sequence of operation not handled";
    }
    trans1.in_progress = false;

    // print receipt
    if (printer_config.used &&
        (printer_config.auto_print_receipt || trans1.alarm)) {
      events.push(47); // print_receipt_trans1
    } else {
      trans1.being_closed = false;
    }

    // open flush valve
    if (dispensing_config.flush_valve_used && flush_run_time) {
      drain_valve_state = true; // normally closed valve, so open it
      exe_controller_command(CONTR_DRAIN_VALVE);
    }

    // reset
    events.push(68); // webrelay_reset_flow_acc
    alarm_code = 0;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  } catch (int error) {
    ERROR << "_libmodbus->read_input_bits >> " << error;
    events.push(542); // webrelay_modbus_error
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_read_input_1(void) // 72
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec_reset(1, 0);
  float ftemp = 0;
  int cash_pulses_prev = 0;
  bool debug = false;

  try {
    while (true) {
      switch (screen) {
      case 1 ... 6:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      case 7 ... 8:
      case 113: { // dispensing: on
        // get data
        try {
          if (!s_webrelay_modbus_error) {
            if (webrelay_config.x410_used) {
              fvec = _libmodbus->read_floats1(1024, 1);
            } else {
              fvec = _libmodbus->read_floats1(528, 1);
            }
          }
        } catch (int error) {
          ERROR << "_libmodbus->read_input_bits >> " << error;
          events.push(542); // webrelay_modbus_error
          return;
        }
        ftemp = fvec.at(0);
        if (debug)
          INFO << "trans1.complete = " << trans1.complete;

        // handle data
        if (ftemp) {
          INFO << "water stop pressed";
          seq_events.push(25); // water stop pressed

          // reset input
          try {
            if (!s_webrelay_modbus_error) {
              if (webrelay_config.x410_used) {
                _libmodbus->write_floats1(1024, fvec_reset, true);
              } else {
                _libmodbus->write_floats1(528, fvec_reset, true);
              }
            }
          } catch (int error) {
            ERROR << "_libmodbus->write_floats1 >> " << error;
            events.push(542); // webrelay_modbus_error
            return;
          }

          // wait for input to be reset
          boost::this_thread::sleep(boost::posix_time::seconds(1));
        }

        // sleep
        if (webrelay_config.x410_used) {
          boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        } else {
          // Note: x301 will give a read error eventually if read from too fast
          boost::this_thread::sleep(boost::posix_time::seconds(1));
        }
        continue;
      }
      case 9 ... 49:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      case 50: // add coins
      {
        // read counter
        if (!s_webrelay_modbus_error) {
          if (webrelay_config.x410_used) {
            fvec = _libmodbus->read_floats1(1025, 1);
          } else {
            fvec = _libmodbus->read_floats1(264, 1);
          }
        }
        cash_pulses = fvec.at(0);

        // handle counter
        if ((cash_pulses > 0) && (cash_pulses != cash_pulses_prev)) {
          seq_events.push(33); // coin inserted
          INFO << "cash_pulses = " << cash_pulses;
        }
        cash_pulses_prev = cash_pulses;

        // sleep
        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        continue;
      }
      case 51 ... 112:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      case 114 ... 300:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      default: {
        ERROR << "screen unhandled >> screen = " << screen << " ("
              << get_screen_descr(screen) << ")";
        break;
      }
      }
      break;
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_read_input_4(void) // 73
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec_reset(1, 0);
  int cash_pulses_prev = 0;

  try {
    while (true) {
      switch (screen) {
      case 1 ... 52:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      case 53: // add cash
      {
        // read counter
        if (!s_webrelay_modbus_error) {
          if (webrelay_config.x410_used) {
            fvec = _libmodbus->read_floats1(1030, 1);
          } else {
            ERROR << "case unhandled";
          }
        }
        cash_pulses = fvec.at(0);

        // handle counter
        if ((cash_pulses > 0) && (cash_pulses != cash_pulses_prev)) {
          seq_events.push(38); // cash inserted
          INFO << "cash_pulses = " << cash_pulses;
        }
        cash_pulses_prev = cash_pulses;

        // sleep
        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        continue;
      }
      case 54 ... 300:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      default: {
        ERROR << "screen unhandled >> screen = " << screen << " ("
              << get_screen_descr(screen) << ")";
        break;
      }
      }
      break;
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_control_relay_4(void) // 74
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  std::vector<float> fvec_reset(1, 0);

  try {
    fvec.push_back(relay_4_state);

    if (!s_webrelay_modbus_error) {
      if (webrelay_config.x410_used) {
        _libmodbus->write_bits(7, fvec); // relay 4
        if (screen_config.bill_acceptor_used &&
            relay_4_state) // reset bill count
        {
          _libmodbus->write_floats1(1030, fvec_reset, true);
        }
      } else {
        ERROR << "case unhandled";
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_bits >> " << error;
    events.push(542); // webrelay_modbus_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::webrelay_read_input_5(void) // 75
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec_reset(1, 0);
  int coin_pulses_prev = 0;

  try {
    while (true) {
      switch (screen) {
      case 1 ... 52:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      case 53: // add cash
      {
        // read counter
        if (!s_webrelay_modbus_error) {
          if (webrelay_config.x410_used) {
            fvec = _libmodbus->read_floats1(1046, 1);
          } else {
            ERROR << "case unhandled";
          }
        }
        coin_pulses = fvec.at(0);

        // handle counter
        if ((coin_pulses > 0) && (coin_pulses != coin_pulses_prev)) {
          seq_events.push(33); // coin inserted
          INFO << "coin_pulses = " << coin_pulses;
        }
        coin_pulses_prev = coin_pulses;

        // sleep
        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        continue;
      }
      case 54 ... 300:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      default: {
        ERROR << "screen unhandled >> screen = " << screen << " ("
              << get_screen_descr(screen) << ")";
        break;
      }
      }
      break;
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

#endif

// Allen-Bradley PLC
#ifdef PLCTAG_USED
void portalogic::ab_plc_start_trans1(void) // 91
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec_true(1, 1), fvec_false(1, 0);
  bool debug = false;

  try {
    if (flow_restarted) {
      flow_restarted = false;
      if (!s_plc_error) {
        _plctag->write_tag(8, 5000, plctag::ELE_FLOAT,
                           fvec_true); // flow_restarted
      }
    } else {
      if (plc_config.custom_scada_used) {
        // push back access/truck number
        if (general_config.accounts_used) {
          fvec.push_back(user1.access_code_id); // 161
        } else if (general_config.trucks_used) {
          fvec.push_back(user1.truck_number); // 161
        }

        // push back product type
        if (station_type == WATER) {
          fvec.push_back(user1.default_product_type); // 162
        } else {
          fvec.push_back(trans1.product_type); // 162
        }

        // pubh back requested volume
        if (station_type == WATER) {
          fvec.push_back(trans1.requested_volume); // 163
        }

        // log data
        INFO << "user1.truck_number = " << user1.truck_number
             << "; user1.access_number = " << user1.access_number
             << "; user1.account_number = " << user1.account_number
             << "; trans1.product_type = " << trans1.product_type
             << "; user1.sample_volume_level = " << user1.sample_volume_level
             << "; trans1.requested_volume = " << trans1.requested_volume
             << "; trans1.product_type_sub_type = "
             << trans1.product_type_sub_type
             << "; trans1.spare5 = " << trans1.spare5
             << "; user1.account_balance = " << user1.account_balance
             << "; trans1.manifest_number = " << trans1.manifest_number;
        if (debug) {
          for (size_t i = 0; i < fvec.size(); i++) {
            INFO << "fvec.at(" << i << ") = " << fvec.at(i);
          }
        }

        // write data
        if (!s_plc_error) {
          _plctag->write_tag(5, 5000, plctag::ELE_FLOAT, fvec);
        }
      } else {
        // push back access/truck number (141)
        if (general_config.accounts_used) {
          fvec.push_back(user1.access_code_id); // 141
        } else if (general_config.trucks_used) {
          fvec.push_back(user1.truck_number); // 141
        }

        // push back product type (142)
        if (station_type == WATER) {
          fvec.push_back(user1.default_product_type); // 142
        } else {
          fvec.push_back(trans1.product_type); // 142
        }

        // push back
        // sample_volume_level/manifest_number/truck_capacity/requested volume
        // (143)
        if (plc_config.sampling_used) {
          INFO << "user1.sample_volume_level = " << user1.sample_volume_level;
          fvec.push_back(user1.sample_volume_level); // 143
        } else if (station_type == DUMP) {
          if (dispensing_config.flow_acc_equals_requested_volume) {
            fvec.push_back(trans1.requested_volume); // 143
          } else {
            fvec.push_back(user1.truck_capacity); // 143
          }
        } else if (station_type == WATER) {
          fvec.push_back(trans1.requested_volume); // 143
        }

        // push back trans1.product_type_sub_type (144)
        fvec.push_back(trans1.product_type_sub_type); // 144

        // push back nozzle type number (145)
        // fvec.push_back(trans1.spare5); // 145

        // push back gravity/pump dispense or single/mixed load (146)
        // fvec.push_back(trans1.spare9); // 146

        // log data
        INFO << "user1.truck_number = " << user1.truck_number
             << "; user1.access_number = " << user1.access_number
             << "; user1.account_number = " << user1.account_number
             << "; trans1.product_type = " << trans1.product_type
             << "; user1.sample_volume_level = " << user1.sample_volume_level
             << "; trans1.requested_volume = " << trans1.requested_volume
             << "; trans1.product_type_sub_type = "
             << trans1.product_type_sub_type
             << "; trans1.spare5 = " << trans1.spare5
             << "; trans1.spare9 = " << trans1.spare9
             << "; user1.account_balance = " << user1.account_balance
             << "; trans1.manifest_number = " << trans1.manifest_number;
        if (debug) {
          for (size_t i = 0; i < fvec.size(); i++) {
            INFO << "fvec.at(" << i << ") = " << fvec.at(i);
          }
        }

        // write data
        if (!s_plc_error) {
          _plctag->write_tag(5, 5000, plctag::ELE_FLOAT, fvec);
        }
      }
    }
  } catch (int error) {
    ERROR << "_plctag->write_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_pause_flow(void) // 92
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1);

  try {
    if (!s_plc_error && !plc_config.fill_points_used) {
      _plctag->write_tag(6, 5000, plctag::ELE_FLOAT, fvec_true);
    }
  } catch (int error) {
    ERROR << "_plctag->write_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_stop_flow(void) // 93
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1), fvec_false(1, 0);

  try {
    if (plc_config.custom_scada_used) {
      if (!s_plc_error) {
        _plctag->write_tag(7, 5000, plctag::ELE_FLOAT, fvec_true); // flow_stop
      }
    } else {
      if (!s_plc_error) {
        _plctag->write_tag(7, 5000, plctag::ELE_FLOAT, fvec_true); // flow_stop
      }
    }
  } catch (int error) {
    ERROR << "_plctag->write_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_update_station_status(void) // 94
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec_true(1, 1), fvec_false(1, 0);

  try {
    INFO << "station_ok = " << station_ok
         << "; station_closed = " << station_closed;

    if (plc_config.custom_scada_used) {
      // // fill vector
      // if (station_ok) {
      // 	fvec.push_back(0);
      // } else {
      // 	fvec.push_back(1);
      // }
      // if (station_closed) {
      // 	fvec.push_back(1);
      // } else {
      // 	fvec.push_back(0);
      // }

      // // write vector
      // if (!s_plc_error) {
      // 	_plctag->write_tag(3, 5000, plctag::ELE_FLOAT, fvec);	//
      // station fault, station closed
      // }
    } else {
      // ebox faulted (tag 14)
      if (station_ok) {
        if (!s_plc_error) {
          _plctag->write_tag(14, 5000, plctag::ELE_FLOAT,
                             fvec_false); // ebox faulted
        }
      } else {
        if (!s_plc_error) {
          _plctag->write_tag(14, 5000, plctag::ELE_FLOAT,
                             fvec_true); // ebox faulted
        }
      }
    }
  } catch (int error) {
    ERROR << "_plctag->write_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_reset_sampler(void) // 95
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1);

  try {
    if (!s_plc_error) {
      _plctag->write_tag(15, 5000, plctag::ELE_FLOAT,
                         fvec_true); // reset_bottles
    }
  } catch (int error) {
    ERROR << "_plctag->write_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_write_db_params(void) // 96
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  std::string query;
  bool debug = false;

  try {
    // get parameters from database
    try {
      if (!s_mysql_error) {
        query = "select Val from Parameters where ID between 100 and 130";
        fvec = _mysql_db->float_from_mysql(query, "Val");
      }
    } catch (int error) {
      ERROR << "_mysql_db->float_from_mysql >> error = " << error
            << "; query = " << query;
      events.push(502); // mysql_query_error
      return;
    }

    // print vector
    if (debug) {
      for (size_t i = 0; i < fvec.size(); i++) {
        INFO << "fvec.at(" << i << ") = " << fvec.at(i);
      }
    }

    // write to PLC
    try {
      if (plc_config.custom_scada_used) {
        if (!s_plc_error) {
          _plctag->write_tag(3, 5000, plctag::ELE_FLOAT, fvec);
        }
      } else {
        if (!s_plc_error) {
          _plctag->write_tag(3, 5000, plctag::ELE_FLOAT, fvec);
        }
      }
    } catch (int error) {
      ERROR << "_plctag->write_tag >> error = " << error;
      events.push(518); // ab_plc_error
      return;
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_read_flow_acc(void) // 97
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec_false(1, 0);
  int cash_pulses_prev = 0;
  float fval = 0;
  std::string output_str;
  bool latch = false;

  // start transaction timer
  boost::timer::cpu_timer timer;

  try {
    if (screen_config.coins_used || screen_config.bill_acceptor_used) {
      cash_pulses_prev = cash_pulses;
    }

    // read from PLC
    while (true) {
      // read data
      if (plc_config.custom_scada_used) {
        if (!s_plc_error) {
          fvec = _plctag->read_tag(2, 5000, plctag::ELE_FLOAT, 3);
          trans1.accumulation = fvec.at(0);
          trans1.flow_rate = fvec.at(1);
          trans1.complete = fvec.at(2);
        }
      } else {
        // read from PLC
        if (!s_plc_error) {
          fvec = _plctag->read_tag(2, 5000, plctag::ELE_FLOAT, 6);
          trans1.accumulation = fvec.at(0);
          trans1.flow_rate = fvec.at(1);
          trans1.complete = fvec.at(2);
          if (plc_config.flow_ph_used) {
            trans1.ph = fvec.at(3);
          }
          if (plc_config.flow_cond_used) {
            // trans1.spare1 = fvec.at(4);
          }
          if (plc_config.high_level_used) {
            trans1.high_level = fvec.at(5);
          }

          // read from fill point two
          if (plc_config.fill_points_used) {
            fvec = _plctag->read_tag(11, 5000, plctag::ELE_FLOAT, 6);
            trans2.accumulation = fvec.at(0);
            trans2.flow_rate = fvec.at(1);
            trans2.complete = fvec.at(2);
            if (plc_config.flow_ph_used) {
              trans2.ph = fvec.at(3);
            }
            if (plc_config.flow_cond_used) {
              trans2.spare1 = fvec.at(4);
            }
            if (plc_config.high_level_used) {
              trans2.high_level = fvec.at(5);
            }
          }
        }
      }

      // take sample
      if (user1.sample_volume_level && !latch &&
          (sampler_config.used || sampler_config.used)) {
        if (trans1.accumulation >= user1.sample_volume_level) {
          INFO << "### user1.sample_volume_level reached, start sample >> "
                  "trans1.accumulation = "
               << trans1.accumulation
               << "; user1.sample_volume_level = " << user1.sample_volume_level;
          events.push(107); // take_sample
          latch = true;
        }
      }

      // handle cash
      if (user1.account_type == 2) {
        // read pulses
        if (screen_config.coins_used) {
          if (!s_plc_error) {
            fvec = _plctag->read_tag(0, 5000, plctag::ELE_FLOAT, 1);
          }
          cash_pulses = fvec.at(0);
        } else if (screen_config.bill_acceptor_used) {
          ERROR << "case unhandled";
        }

        // give PLC new requested volume if more quarters were entered
        if ((cash_pulses > 0) && (cash_pulses != cash_pulses_prev)) {
          // i. recalculate requested volume
          trans1.requested_volume =
              (2500 / ((trans1.purchase_rate / 1000) * 10000)) * cash_pulses;
          INFO << "coin inserted during transaction; new "
                  "trans1.requested_volume = "
               << trans1.requested_volume;

          // ii. write to PLC
          fvec.clear();
          fvec.push_back(trans1.requested_volume);
          if (!s_plc_error) {
            _plctag->write_tag(13, 5000, plctag::ELE_FLOAT,
                               fvec); // trans1.requested_volume
          }
        }
        cash_pulses_prev = cash_pulses;
      }

      // handle transaction complete
      if (trans1.complete && trans1.in_progress && !trans1.closing &&
          !trans2.closing) {
        INFO << "transaction 1 complete";
        trans1.closing = true;
        seq_events.push(7); // transaction 1 complete
        if (!trans2.in_progress) {
          break;
        }
      } else if (trans2.complete && trans2.in_progress && !trans1.closing &&
                 !trans2.closing) {
        INFO << "transaction 2 complete";
        trans2.closing = true;
        seq_events.push(43); // transaction 2 complete
        if (!trans1.in_progress) {
          break;
        }
      }

      // print data
      fval += 0.25;
      boost::this_thread::sleep(boost::posix_time::milliseconds(250));
      if (fval >= 3) // log information every 3 seconds
      {
        if (trans1.in_progress) {
          output_str +=
              "trans1.accumulation = " + std::to_string(trans1.accumulation) +
              "; trans1.flow_rate = " + std::to_string(trans1.flow_rate);
          if (plc_config.flow_ph_used) {
            output_str += "; trans1.ph = " + std::to_string(trans1.ph);
          }
          if (plc_config.flow_cond_used) {
            output_str += "; trans1.spare1 = " + std::to_string(trans1.spare1);
          }
          if (plc_config.high_level_used) {
            output_str +=
                "; trans1.high_level = " + std::to_string(trans1.high_level);
          }
        }
        if (trans2.in_progress) {
          output_str +=
              "; trans2.accumulation = " + std::to_string(trans2.accumulation) +
              "; trans2.flow_rate = " + std::to_string(trans2.flow_rate);
        }
        INFO << output_str;
        output_str.clear();
        fval = 0;
      }
    }
  } catch (int error) {
    ERROR << "_plctag->read_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    boost::timer::cpu_times times = timer.elapsed();
    trans1.time = (times.wall / 1000000000) / 60; // nanoseconds
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_start_trans2(void) // 98
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec_true(1, 1), fvec_false(1, 0);
  bool debug = false;

  try {
    if (flow_restarted) {
      flow_restarted = false;
      if (!s_plc_error) {
        _plctag->write_tag(8, 5000, plctag::ELE_FLOAT,
                           fvec_true); // flow_restarted
      }
    } else {
      // push back access/truck number (141)
      if (general_config.accounts_used) {
        fvec.push_back(user2.access_code_id); // 141
      } else if (general_config.trucks_used) {
        fvec.push_back(user2.truck_number); // 141
      }

      // push back product type (142)
      if (station_type == WATER) {
        fvec.push_back(user2.default_product_type); // 142
      } else {
        fvec.push_back(trans2.product_type); // 142
      }

      // push back sample_volume_level/manifest_number/requested volume (143)
      if (plc_config.sampling_used) {
        INFO << "user2.sample_volume_level = " << user2.sample_volume_level;
        fvec.push_back(user2.sample_volume_level); // 143
      } else if (station_type == DUMP) {
        fvec.push_back(0); // 143
      } else if (station_type == WATER) {
        fvec.push_back(trans2.requested_volume); // 143
      }

      // push back trans2.product_type_sub_type (144)
      fvec.push_back(trans2.product_type_sub_type); // 144

      // push back nozzle type number (145)
      fvec.push_back(trans2.spare5); // 145

      // push back gravity/pump dispense or single/mixed load (146)
      fvec.push_back(trans2.spare9); // 146

      // log data
      INFO << "user2.truck_number = " << user2.truck_number
           << "; user2.access_number = " << user2.access_number
           << "; user2.account_number = " << user2.account_number
           << "; trans2.product_type = " << trans2.product_type
           << "; user2.sample_volume_level = " << user2.sample_volume_level
           << "; trans2.requested_volume = " << trans2.requested_volume
           << "; trans2.product_type_sub_type = "
           << trans2.product_type_sub_type
           << "; trans2.spare5 = " << trans2.spare5
           << "; trans2.spare9 = " << trans2.spare9
           << "; user2.account_balance = " << user2.account_balance
           << "; trans2.manifest_number = " << trans2.manifest_number;
      if (debug) {
        for (size_t i = 0; i < fvec.size(); i++) {
          INFO << "fvec.at(" << i << ") = " << fvec.at(i);
        }
      }

      // write data
      if (!s_plc_error) {
        _plctag->write_tag(13, 5000, plctag::ELE_FLOAT, fvec);
      }
    }
  } catch (int error) {
    ERROR << "_plctag->write_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_read_controller_ok(void) // 99
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  std::vector<float> fvec_reset(1, 0), fvec_false(1, 0);
  std::string var, all_errors, query;
  int cash_pulses_prev = 0;
  float plc_alarm_code = 0, prev_plc_alarm_code = 0;
  // int system_not_ready = 0;
  bool debug = false;
  bool latch = false;

  try {
    // initial delay to allow PLC to see heartbeat
    boost::this_thread::sleep(boost::posix_time::seconds(3));

    while (true) {
      // read
      if (plc_config.custom_scada_used) {
        // read controller OK
        try {
          if (!s_plc_error) {
            fvec = _plctag->read_tag(0, 5000, plctag::ELE_FLOAT,
                                     1); // controller OK
          }
        } catch (int error) {
          ERROR << "_plctag->read_tag >> error = " << error;
          events.push(518); // ab_plc_error
          return;
        }
        controller_ok = fvec.at(0) == 1 ? true : false;

        // get alarm code
        if (!controller_ok) {
          // read
          try {
            if (!s_plc_error) {
              fvec =
                  _plctag->read_tag(12, 5000, plctag::ELE_FLOAT, 8); // alarms
            }
          } catch (int error) {
            ERROR << "_plctag->read_tag >> error = " << error;
            events.push(518); // ab_plc_error
            return;
          }
          if (debug) {
            for (size_t i = 0; i < fvec.size(); i++) {
              INFO << "fvec.at(" << i << ") = " << fvec.at(i);
            }
          }

          // set PLC alarm code
          if (fvec.at(0)) // station heartbeat lost
          {
            INFO << "station heartbeat lost";
            plc_alarm_code = 1;
          } else if (fvec.at(1)) // station permissive lost
          {
            INFO << "station permissive lost";
            plc_alarm_code = 2;
          } else if (fvec.at(3)) // no flow logoff
          {
            INFO << "no flow logoff";
            plc_alarm_code = 4;
          } else if (fvec.at(7)) // transaction timeout
          {
            INFO << "transaction timeout";
            plc_alarm_code = 8;
          } else {
            ERROR << "case unhandled";
          }

          // set previous PLC alarm code
          if (plc_alarm_code) {
            prev_plc_alarm_code = plc_alarm_code;
          }
        } else {
          plc_alarm_code = 0;
        }
      } else if (screen_config.coins_used) {
        try {
          if (!s_plc_error) {
            fvec = _plctag->read_tag(0, 5000, plctag::ELE_FLOAT,
                                     2); // cash_pulses, controller_ok
          }
        } catch (int error) {
          ERROR << "_plctag->read_tag >> error = " << error;
          events.push(518); // ab_plc_error
          return;
        }
        cash_pulses = fvec.at(0);
        controller_ok = fvec.at(1);
        if ((cash_pulses > 0) && (cash_pulses != cash_pulses_prev)) {
          seq_events.push(33); // coin inserted
          INFO << "cash_pulses = " << cash_pulses
               << "; controller_ok = " << controller_ok;
        } else if (screen != 50) { // add coins
          INFO << "cash_pulses = " << cash_pulses
               << "; controller_ok = " << controller_ok;
        }
        cash_pulses_prev = cash_pulses;
      } else if (screen_config.bill_acceptor_used) {
        ERROR << "case unhandled";
      } else {
        try {
          if (!s_plc_error) {
            fvec = _plctag->read_tag(0, 5000, plctag::ELE_FLOAT,
                                     1); // main alarm code
          }
        } catch (int error) {
          ERROR << "_plctag->read_tag >> error = " << error;
          events.push(518); // ab_plc_error
          return;
        }
        plc_alarm_code = fvec.at(0);
        if (plc_alarm_code) {
          prev_plc_alarm_code = plc_alarm_code;
        }
        controller_ok = plc_alarm_code == 0 ? true : false;
        // INFO << "controller_ok = " << controller_ok;
      }

      // handle alarm
      if (plc_alarm_code && !latch) {
        WARNING << "STATION FAULT";
        latch = true;

        // reset alarms not received
        if (plc_config.custom_scada_used) {
          try {
            if (!s_plc_error) {
              _plctag->write_tag(11, 5000, plctag::ELE_FLOAT, fvec_false);
            }
          } catch (int error) {
            ERROR << "_plctag->write_tag >> error = " << error;
            events.push(518); // ab_plc_error
            return;
          }
        }

        // insert alarm
        if ((plc_alarm_code <= 32) || (plc_alarm_code >= 33) ||
            (plc_alarm_code == 34) ||
            (plc_alarm_code ==
             35)) // Station 1,2,3 in use, system cleanup (not actual alarms)
        {
          // do nothing
        } else if ((plc_alarm_code == 4) || (plc_alarm_code == 8) ||
                   (plc_alarm_code ==
                    13)) // warning alarms: no flow logoff (4), transaction
                         // timeout (8), vehicle gone (13)
        {
          insert_alarm_history(
              3, "PLC Alarm = " + station_errors.at(plc_alarm_code),
              station_error_solutions.at(plc_alarm_code));
        } else {
          insert_alarm_history(
              2, "PLC Alarm = " + station_errors.at(plc_alarm_code),
              station_error_solutions.at(plc_alarm_code));
        }

        // push sequence event
        alarm_code = plc_alarm_code;
        seq_events.push(34); // station fault
      }
      if (controller_ok && latch) {
        latch = false;
        alarm_code_cleared = prev_plc_alarm_code;
        // seq_events.push(35); // alarm cleared (pushed by `check_user_screen`)
      }

      // sleep
      if ((screen_config.coins_used && (screen == 50)) ||
          (screen_config.bill_acceptor_used && (screen == 53))) {
        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
      } else {
        boost::this_thread::sleep(boost::posix_time::seconds(3));
      }
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_write_heart_beat(void) // 100
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1);

  try {
    while (true) {
      // write heart beat
      if (plc_config.custom_scada_used) {
        if (!s_plc_error) {
          _plctag->write_tag(4, 5000, plctag::ELE_FLOAT, fvec_true);
        }
      } else {
        if (!s_plc_error) {
          _plctag->write_tag(4, 5000, plctag::ELE_FLOAT, fvec_true);
        }
      }

      // sleep
      boost::this_thread::sleep(boost::posix_time::seconds(3));
    }
  } catch (int error) {
    ERROR << "_plctag->write_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_read_order_saved(void) // 101
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec1;

  try {
    if (!s_plc_error) {
      if (plc_config.fill_points_used) {
        // read
        fvec = _plctag->read_tag(2, 5000, plctag::ELE_FLOAT, 3);
        fvec1 = _plctag->read_tag(11, 5000, plctag::ELE_FLOAT, 3);

        // get data
        trans1.complete = fvec.at(2);
        trans2.complete = fvec1.at(2);

        // set statuses
        if (trans1.complete) {
          INFO << "close open transaction one";
          trans1.in_progress = true;
          trans1.closing = true;
          trans1.power_loss_saved = true;
          events.push(102); // ab_plc_close_trans1
        }
        if (trans2.complete) {
          INFO << "close open transaction two";
          trans2.in_progress = true;
          trans2.closing = true;
          trans2.power_loss_saved = true;
          events.push(104); // ab_plc_close_trans2
        }
      } else if (plc_config.custom_scada_used) {
        // read
        fvec = _plctag->read_tag(13, 5000, plctag::ELE_FLOAT, 1); // order saved

        // get data
        trans1.complete = fvec.at(0);

        // set statuses
        if (trans1.complete) {
          INFO << "close open transaction one";
          trans1.in_progress = true;
          trans1.closing = true;
          trans1.power_loss_saved = true;
          events.push(102); // ab_plc_close_trans1
        }
      } else {
        // read
        fvec = _plctag->read_tag(2, 5000, plctag::ELE_FLOAT, 3);

        // get data
        trans1.complete = fvec.at(2);

        // set statuses
        if (trans1.complete) {
          INFO << "close open transaction one";
          trans1.in_progress = true;
          trans1.closing = true;
          trans1.power_loss_saved = true;
          events.push(102); // ab_plc_close_trans1
        }
      }
    }
  } catch (int error) {
    ERROR << "_plctag->read_tag >> error = " << error;
    events.push(518); // ab_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_close_trans1(void) // 102
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec1, fvec_reset(1, 0), fvec_true(1, 1);
  std::vector<std::string> svec;
  float temp_num = 0;
  int alarms_not_received = 0, plc_alarm_code = 0;
  std::string query, all_errors;
  bool debug = false;

  try {
    // create order
    if (general_config.accounts_used) {
      // get order details from PLC
      try {
        // log
        INFO << "closing transaction one";

        // read
        if (!s_plc_error) {
          fvec = _plctag->read_tag(1, 5000, plctag::ELE_FLOAT, 8);
          fvec1 = _plctag->read_tag(2, 5000, plctag::ELE_FLOAT, 6);
        }

        trans1.access_code_id = fvec.at(0);
        trans1.product_type = fvec.at(1);
        trans1.time = fvec.at(2);
        trans1.requested_volume = fvec.at(3);
        trans1.alarm = fvec.at(5);
        trans1.spare5 = fvec.at(6);
        trans1.accumulation = fvec1.at(0);
        trans1.flow_rate = fvec1.at(1);
        trans1.complete = fvec1.at(2);
      } catch (int error) {
        ERROR << "_plctag->read_tag >> error = " << error;
        events.push(518); // ab_plc_error
        return;
      }

      // check PLC for an alarm
      if (plc_config.custom_scada_used) {
        // get transaction details from PLC
        try {
          // check for alarms
          try {
            if (!s_plc_error) {
              fvec = _plctag->read_tag(10, 5000, plctag::ELE_FLOAT,
                                       1); // alarms not received
            }
          } catch (int error) {
            ERROR << "_plctag->read_tag >> error = " << error;
            events.push(518); // ab_plc_error
            return;
          }
          alarms_not_received = fvec.at(0);

          // handle alarms
          if (alarms_not_received) {
            // read alarms
            try {
              if (!s_plc_error) {
                fvec =
                    _plctag->read_tag(11, 5000, plctag::ELE_FLOAT, 8); // alarms
              }
            } catch (int error) {
              ERROR << "_plctag->read_tag >> error = " << error;
              events.push(518); // ab_plc_error
              return;
            }

            // set alarm
            if (fvec.at(0)) {
              plc_alarm_code = 1; // PLC Communication Lost
            }
            if (fvec.at(1)) {
              plc_alarm_code = 2; // station permissive lost
            }
            if (fvec.at(2)) {
              plc_alarm_code = 3; // Power Loss / E-Stop
            }
            if (fvec.at(3)) {
              plc_alarm_code = 4; // No Flow Logoff
            }
            if (fvec.at(4)) {
              plc_alarm_code = 5; // Valve Fault
            }
            if (fvec.at(5)) {
              plc_alarm_code = 3; // E-Stop
            }
            if (fvec.at(7)) {
              plc_alarm_code = 8; // Transaction Timeout
            }

            // reset alarms not received
            try {
              if (!s_plc_error) {
                _plctag->write_tag(10, 5000, plctag::ELE_FLOAT,
                                   fvec_reset); // alarms not received
              }
            } catch (int error) {
              ERROR << "_plctag->write_tag >> error = " << error;
              events.push(518); // ab_plc_error
              return;
            }
          }

          trans1.alarm = plc_alarm_code;
        } catch (int error) {
          ERROR << "_plctag->read_tag >> error = " << error;
          events.push(518); // ab_plc_error
          return;
        }
      }

      // get access_number from access_number_id
      try {
        if (!s_mysql_error) {
          query = "select AccessNumber from AccessCode where AccessCodeID = " +
                  std::to_string(trans1.access_code_id);
          svec = _mysql_db->string_from_mysql(query, "AccessNumber");
        }
      } catch (int error) {
        ERROR << "_mysql_db->string_from_mysql >> error = " << error;
        events.push(502); // mysql_query_error
        return;
      }

      // handle
      if (!svec.size()) {

        ERROR << "trans1.access_code_id (" +
                     std::to_string(trans1.access_code_id) + ") does not exist";
        trans1.access_number = "0";
      } else {
        trans1.access_number = svec.at(0);
        if (trans1.power_loss_saved) {
          user_logged_in(trans1.access_number, 1);
        }
      }

      // handle data
      if ((trans1.accumulation > trans1.requested_volume) &&
          (station_type == WATER) && !manual_stop_used) {
        trans1.accumulation = trans1.requested_volume;
      }

      // set transaction alarm if main alarm code is not zero (override PLC
      // fault)
      if (alarm_code) {
        trans1.alarm = alarm_code;
      }

      // insert Order
      if (station_type == WATER) {
        // insert
        try {
          if (!s_mysql_error) {
            INFO << "InsertWaterWithAccessCode >> access_number = "
                 << user1.access_number
                 << ", trans1.requested_volume = " << trans1.requested_volume
                 << ", trans1.accumulation = " << trans1.accumulation
                 << ", trans1.alarm = " << trans1.alarm
                 << "; trans1.spare5 = " << trans1.spare5
                 << ", trans1.product_type = " << trans1.product_type
                 << "; trans1.time = " << trans1.time
                 << "; trans1.cash_payment = " << trans1.cash_payment
                 << "; trans1.cash_balance = " << trans1.cash_balance
                 << "; trans1.spare12 = " << trans1.spare12
                 << "; trans1.spare13 = " << trans1.spare13
                 << "; trans1.spare14 = " << trans1.spare14;

            _mysql_db->InsertWaterWithAccessCode(
                user1.access_number, trans1.requested_volume,
                trans1.accumulation, trans1.alarm, trans1.spare5,
                trans1.product_type, trans1.time, trans1.cash_payment,
                trans1.cash_balance, trans1.spare12, trans1.spare13,
                trans1.spare14, 1);
          }
        } catch (int error) {
          ERROR << "_mysql_db->InsertWaterWithAccessCode("
                << user1.access_number << ", " << trans1.requested_volume
                << ", " << trans1.accumulation << ", " << trans1.alarm << ", "
                << trans1.spare5 << ", " << trans1.product_type << ", "
                << trans1.time << ", " << trans1.cash_payment << ", "
                << trans1.cash_balance << ", " << trans1.spare12 << ", "
                << trans1.spare13 << ", " << trans1.spare14 << ", 1)";
          events.push(502); // mysql_query_error
          return;
        }
      } else {
        ERROR << "case unhandled";
      }
    } else if (general_config.trucks_used) {
      if (plc_config.custom_scada_used) {
        // get transaction details from PLC
        // check for alarms
        try {
          if (!s_plc_error) {
            fvec = _plctag->read_tag(11, 5000, plctag::ELE_FLOAT,
                                     1); // alarms not received
          }
        } catch (int error) {
          ERROR << "_plctag->read_tag >> error = " << error;
          events.push(518); // ab_plc_error
          return;
        }
        alarms_not_received = fvec.at(0);
        INFO << "alarms_not_received = " << alarms_not_received;

        // handle alarms
        if (alarms_not_received) {
          // read alarms
          try {
            if (!s_plc_error) {
              fvec =
                  _plctag->read_tag(12, 5000, plctag::ELE_FLOAT, 8); // alarms
            }
          } catch (int error) {
            ERROR << "_plctag->read_tag >> error = " << error;
            events.push(518); // ab_plc_error
            return;
          }
          if (debug) {
            for (size_t i = 0; i < fvec.size(); i++) {
              INFO << "fvect.at(" << i << ") = " << fvec.at(i);
            }
          }

          // set PLC alarm code
          if (fvec.at(0)) {
            plc_alarm_code = 1; // PLC Communication Lost
          } else if (fvec.at(1)) {
            plc_alarm_code = 2; // station permissive lost
          } else if (fvec.at(2)) {
            plc_alarm_code = 3; // Power Loss / E-Stop
          } else if (fvec.at(3)) {
            plc_alarm_code = 4; // No Flow Logoff
          } else if (fvec.at(4)) {
            plc_alarm_code = 5; // Valve Fault
          } else if (fvec.at(5)) {
            plc_alarm_code = 3; // E-Stop
          } else if (fvec.at(7)) {
            plc_alarm_code = 8; // Transaction Timeout
          } else {
            ERROR << "case unhandled";
          }

          // reset alarms not received
          try {
            if (!s_plc_error) {
              _plctag->write_tag(11, 5000, plctag::ELE_FLOAT,
                                 fvec_reset); // alarms not received
            }
          } catch (int error) {
            ERROR << "_plctag->write_tag >> error = " << error;
            events.push(518); // ab_plc_error
            return;
          }
        }
        trans1.alarm = plc_alarm_code;

        // read order
        if (!s_plc_error) {
          fvec = _plctag->read_tag(1, 5000, plctag::ELE_FLOAT, 3);
        }
        user1.truck_number = fvec.at(0);
        trans1.product_type = fvec.at(1);
        trans1.time = fvec.at(2);

        // read flow
        if (!s_plc_error) {
          fvec = _plctag->read_tag(2, 5000, plctag::ELE_FLOAT, 3);
        }
        trans1.accumulation = fvec.at(0);
        INFO << "user1.truck_number = " << user1.truck_number
             << "; trans1.product_type = " << trans1.product_type
             << "; trans1.time = " << trans1.time
             << "; trans1.requested_volume = " << trans1.requested_volume
             << "; trans1.spare4 = " << trans1.spare4
             << "; trans1.alarm = " << trans1.alarm
             << "; trans1.accumulation = " << trans1.accumulation
             << "; trans1.ph = " << trans1.ph
             << "; trans1.spare1 = " << trans1.spare1
             << "; trans1.manifest_number = " << trans1.manifest_number
             << "; trans1.spare9 = " << trans1.spare9;
      } else {
        // get transaction details from PLC
        try {
          // read order
          if (!s_plc_error) {
            fvec = _plctag->read_tag(1, 5000, plctag::ELE_FLOAT, 8);
          }
          user1.truck_number = fvec.at(0);
          trans1.product_type = fvec.at(1);
          trans1.time = fvec.at(2);
          if (fvec.at(
                  3)) // do not set a value of 0 over what came from touchscreen
          {
            trans1.requested_volume = fvec.at(3);
          }
          // trans1.spare4 = fvec.at(4);
          trans1.alarm = fvec.at(5);
          // trans1.spare5 = fvec.at(6);
          // trans1.spare9 = fvec.at(7);

          // read flow
          if (!s_plc_error) {
            fvec = _plctag->read_tag(2, 5000, plctag::ELE_FLOAT, 5);
          }
          trans1.accumulation = fvec.at(0);
          trans1.ph = fvec.at(3);
          // trans1.spare1 = fvec.at(4);
          INFO << "user1.truck_number = " << user1.truck_number
               << "; trans1.product_type = " << trans1.product_type
               << "; trans1.time = " << trans1.time
               << "; trans1.requested_volume = " << trans1.requested_volume
               << "; trans1.spare4 = " << trans1.spare4
               << "; trans1.alarm = " << trans1.alarm
               << "; trans1.accumulation = " << trans1.accumulation
               << "; trans1.ph = " << trans1.ph
               << "; trans1.spare1 = " << trans1.spare1
               << "; trans1.manifest_number = " << trans1.manifest_number
               << "; trans1.spare9 = " << trans1.spare9;
        } catch (int error) {
          ERROR << "_plctag->read_tag >> error = " << error;
          events.push(518); // ab_plc_error
          return;
        }
      }

      // handle data
      if (dispensing_config.flow_acc_equals_truck_capacity) {
        // cannot set two atomic variables equal to each other
        temp_num = user1.truck_capacity;
        trans1.accumulation = temp_num;
      }
      if (dispensing_config.flow_acc_equals_requested_volume) {
        temp_num = trans1.requested_volume;
        trans1.accumulation = temp_num;
      }

      // set transaction alarm if main alarm code is not zero (override PLC
      // fault)
      if (alarm_code) {
        trans1.alarm = alarm_code;
      }

      // insert order into database
      if (station_type == DUMP) {
        if (general_config.manifest_pickup_used) {
          // check if manifest exists
          try {
            if (!s_mysql_error) {
              query = "select count(*) as col1 from Manifest where Processed = "
                      "0 and TruckNumber = " +
                      std::to_string(user1.truck_number);
              fvec = _mysql_db->float_from_mysql(query, "col1");
            }
          } catch (int error) {
            ERROR << "_mysql_db->float_from_mysql >> error = " << error
                  << "; query = " << query;
            events.push(502); // mysql_query_error
            return;
          }
          temp_num = fvec.at(0);

          // insert order
          if (temp_num) // manifest exists
          {
            try {
              if (!s_mysql_error) {
                INFO << "InsertWasteWithManifest >> user1.truck_number = "
                     << user1.truck_number
                     << "; trans1.accumulation = " << trans1.accumulation
                     << "; trans1.alarm = " << trans1.alarm
                     << "; trans1.time = " << trans1.time
                     << "; trans1.spare9 = " << trans1.spare9
                     << "; trans1.ph = " << trans1.ph
                     << "; trans1.product_type = " << trans1.product_type;
                _mysql_db->InsertWasteWithManifest(
                    user1.truck_number, trans1.accumulation, trans1.alarm,
                    trans1.time, trans1.spare9, trans1.ph, trans1.product_type);
              }
            } catch (int error) {
              ERROR << "_mysql_db->InsertWasteWithManifest >> error = "
                    << error;
              events.push(502); // mysql_query_error
              return;
            }
          } else // manifest does not exist
          {
            INFO << "manifest does not exist, so call InsertWasteWithTruck";
            try {
              if (!s_mysql_error) {
                INFO << "InsertWasteWithTruck >> user1.truck_number = "
                     << user1.truck_number << "; trans1.requested_volume = "
                     << trans1.requested_volume
                     << "; trans1.accumulation = " << trans1.accumulation
                     << "; user1.sample_next_load = " << user1.sample_next_load
                     << "; trans1.ph = " << trans1.ph
                     << "; trans1.spare1 = " << trans1.spare1
                     << "; trans1.spare2 = " << trans1.spare2
                     << "; trans1.spare3 = " << trans1.spare3
                     << "; trans1.product_type = " << trans1.product_type
                     << "; trans1.alarm = " << trans1.alarm
                     << "; trans1.spare4 = " << trans1.spare4
                     << "; trans1.time = " << trans1.time
                     << "; trans1.manifest_number = " << trans1.manifest_number
                     << "; trans1.spare5 = " << trans1.spare5;
                _mysql_db->InsertWasteWithTruck(
                    user1.truck_number, trans1.requested_volume,
                    trans1.accumulation, (int)user1.sample_next_load, trans1.ph,
                    trans1.spare1, trans1.spare2, trans1.spare3,
                    trans1.product_type, trans1.spare4, trans1.alarm,
                    trans1.time, trans1.spare9, trans1.manifest_number,
                    trans1.spare5);
              }
            } catch (int error) {
              ERROR << "_mysql_db->InsertWasteWithTruck >> " << error;
              events.push(502); // mysql_query_error
              return;
            }
          }
        } else if (station_type == SCALE) {
          if (!s_mysql_error) {
            try {
              if (!s_mysql_error) {
                INFO << "insertScaleDumpRecord >> user1.truck_number = "
                     << user1.truck_number
                     << "; trans1.product_type = " << trans1.product_type
                     << "; trans1.alarm = " << trans1.alarm
                     << "; trans1.accumulation = " << trans1.accumulation
                     << "; trans1.time = " << trans1.time
                     << "; trans1.spare9 = " << trans1.spare9;
                _mysql_db->insertScaleDumpRecord(
                    user1.truck_number, trans1.product_type, trans1.alarm,
                    trans1.accumulation, trans1.time, trans1.spare9);
              }
            } catch (int error) {
              ERROR << "_mysql_db->insertScaleDumpRecord >> error = " << error;
              events.push(502); // mysql_query_error
              return;
            }
          }
          screen = 102; // swipe proximity card screen
        } else if (station_type == SCALE_DUMP) {
          // do not insert order
        } else {
          try {
            if (!s_mysql_error) {
              INFO << "InsertWasteWithTruck >> user1.truck_number = "
                   << user1.truck_number
                   << "; trans1.requested_volume = " << trans1.requested_volume
                   << "; trans1.accumulation = " << trans1.accumulation
                   << "; user1.sample_next_load = " << user1.sample_next_load
                   << "; trans1.ph = " << trans1.ph
                   << "; trans1.spare1 = " << trans1.spare1
                   << "; trans1.spare2 = " << trans1.spare2
                   << "; trans1.spare3 = " << trans1.spare3
                   << "; trans1.product_type = " << trans1.product_type
                   << "; trans1.alarm = " << trans1.alarm
                   << "; trans1.spare4 = " << trans1.spare4
                   << "; trans1.time = " << trans1.time
                   << "; trans1.manifest_number = " << trans1.manifest_number
                   << "; trans1.spare5 = " << trans1.spare5;
              _mysql_db->InsertWasteWithTruck(
                  user1.truck_number, trans1.requested_volume,
                  trans1.accumulation, (int)user1.sample_next_load, trans1.ph,
                  trans1.spare1, trans1.spare2, trans1.spare3,
                  trans1.product_type, trans1.spare4, trans1.alarm, trans1.time,
                  trans1.spare9, trans1.manifest_number, trans1.spare5);
            }
          } catch (int error) {
            ERROR << "_mysql_db->InsertWasteWithTruck >> " << error;
            events.push(502); // mysql_query_error
            return;
          }
        }
      } else {
        ERROR << "sequence of operation not handled";
      }
    }

    // handle closing
    trans1.in_progress = false;

    // recalculate based on what was dispensed
    if (user1.account_type != 2) {
      calculate_purchase_amount(1, trans1.accumulation);
    }

    // write order_received high
    try {
      INFO << "write trans 1 order_received high";
      if (!s_plc_error) {
        _plctag->write_tag(9, 5000, plctag::ELE_FLOAT,
                           fvec_true); // order_received
      }
    } catch (int error) {
      ERROR << "_plctag->write_tag >> error = " << error;
      events.push(518); // ab_plc_error
      return;
    }

    // reset after a transaction for the scale
    if (station_type == SCALE) {
      reset_user(1);
      reset_trans(1);
    }

    // print receipt (always if alarm)
    if (printer_config.used &&
        (printer_config.auto_print_receipt || trans1.alarm)) {
      events.push(47); // print_receipt_trans1
    } else {
      trans1.being_closed = false;
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_output_1(void) // 103
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1);

  try {
    if (!s_plc_error) {
      _plctag->write_tag(
          0, 5000, plctag::ELE_FLOAT,
          fvec_true); // tell scale to start looking to measure a truck's weight
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::ab_plc_close_trans2(void) // 104
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec1, fvec_reset(1, 0), fvec_true(1, 1);
  std::vector<std::string> svec;
  std::string query, all_errors;

  try {
    // create order
    if (general_config.accounts_used) {
      // get order details from PLC
      try {
        // log
        INFO << "closing transaction two";

        // read
        if (!s_plc_error) {
          fvec = _plctag->read_tag(10, 5000, plctag::ELE_FLOAT, 8);
          fvec1 = _plctag->read_tag(11, 5000, plctag::ELE_FLOAT, 6);
        }

        trans2.access_code_id = fvec.at(0);
        trans2.product_type = fvec.at(1);
        trans2.time = fvec.at(2);
        trans2.requested_volume = fvec.at(3);
        trans2.alarm = fvec.at(5);
        trans2.spare5 = fvec.at(6);
        trans2.accumulation = fvec1.at(0);
        trans2.flow_rate = fvec1.at(1);
        trans2.complete = fvec1.at(2);
      } catch (int error) {
        ERROR << "_plctag->read_tag >> error = " << error;
        events.push(518); // ab_plc_error
        return;
      }

      // get access_number from access_number_id
      try {
        if (!s_mysql_error) {
          query = "select AccessNumber from AccessCode where AccessCodeID = " +
                  std::to_string(trans2.access_code_id);
          svec = _mysql_db->string_from_mysql(query, "AccessNumber");
        }
      } catch (int error) {
        ERROR << "_mysql_db->string_from_mysql >> error = " << error;
        events.push(502); // mysql_query_error
        return;
      }

      // handle
      if (!svec.size()) {
        ERROR << "trans2.access_code_id (" +
                     std::to_string(trans2.access_code_id) + ") does not exist";
        trans2.access_number = "0";
      } else {
        trans2.access_number = svec.at(0);
        if (trans2.power_loss_saved) {
          user_logged_in(trans2.access_number, 2);
        }
      }

      // handle data
      if ((trans2.accumulation > trans2.requested_volume) &&
          (station_type == WATER) && !manual_stop_used) {
        trans2.accumulation = trans2.requested_volume;
      }

      // set transaction alarm if main alarm code is not zero (override PLC
      // fault)
      if (alarm_code) {
        trans2.alarm = alarm_code;
      }

      // insert Order
      if (station_type == WATER) {
        // insert
        try {
          if (!s_mysql_error) {
            INFO << "InsertWaterWithAccessCode >> access_number = "
                 << user2.access_number
                 << ", trans2.requested_volume = " << trans2.requested_volume
                 << ", trans2.accumulation = " << trans2.accumulation
                 << ", trans2.alarm = " << trans2.alarm
                 << "; trans2.spare5 = " << trans2.spare5
                 << ", trans2.product_type = " << trans2.product_type
                 << "; trans2.time = " << trans2.time
                 << "; trans2.cash_payment = " << trans2.cash_payment
                 << "; trans2.cash_balance = " << trans2.cash_balance
                 << "; trans2.spare12 = " << trans2.spare12
                 << "; trans2.spare13 = " << trans2.spare13
                 << "; trans2.spare14 = " << trans2.spare14;

            _mysql_db->InsertWaterWithAccessCode(
                user2.access_number, trans2.requested_volume,
                trans2.accumulation, trans2.alarm, trans2.spare5,
                trans2.product_type, trans2.time, trans2.cash_payment,
                trans2.cash_balance, trans2.spare12, trans2.spare13,
                trans2.spare14, 2);
          }
        } catch (int error) {
          ERROR << "_mysql_db->InsertWaterWithAccessCode("
                << user2.access_number << ", " << trans2.requested_volume
                << ", " << trans2.accumulation << ", " << trans2.alarm << ", "
                << trans2.spare5 << ", " << trans2.product_type << ", "
                << trans2.time << ", " << trans2.cash_payment << ", "
                << trans2.cash_balance << ", " << trans2.spare12 << ", "
                << trans2.spare13 << ", " << trans2.spare14 << ", 2)";
          events.push(502); // mysql_query_error
          return;
        }
      } else {
        ERROR << "case unhandled";
      }
    } else {
      ERROR << "case unhandled";
    }

    // handle closing
    trans2.in_progress = false;

    // recalculate based on what was dispensed
    if (user2.account_type != 2) {
      calculate_purchase_amount(2, trans2.accumulation);
    }

    // write order_received high
    try {
      INFO << "write trans 2 order_received high";
      if (!s_plc_error) {
        _plctag->write_tag(12, 5000, plctag::ELE_FLOAT,
                           fvec_true); // order_received
      }
    } catch (int error) {
      ERROR << "_plctag->write_tag >> error = " << error;
      events.push(518); // ab_plc_error
      return;
    }

    // print receipt (always if alarm)
    if (printer_config.used &&
        (printer_config.auto_print_receipt || trans2.alarm)) {
      events.push(48); // print_receipt_trans2
    } else {
      trans2.being_closed = false;
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}
#endif

// Sampler
#ifdef SAMPLER_USED
void portalogic::initialize_sampler(void) // 106
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  float timer = 0;

  try {
    sampler_initialized = false;

    // initialize sampler
    do {
      if (!s_eport_error) {
        _sampler->initialize_sampler();
      }
      INFO << "trying to initialize sampler";
      boost::this_thread::sleep(boost::posix_time::seconds(3));
      timer += 3;
      // re-open connection if sampler has not initialized in one minute
      if (timer >= 60) {
        ERROR << "cannot initialize sampler, it may be turned off";
        insert_alarm_history(
            3, "Cannot initialize sampler.  It may be turned off.",
            "Ensure sampler is turned on and the USB connections are tight.");
        throw -1;
      }
    } while (!_sampler->s_model_info);

    // turn sampler on
    if (!s_eport_error) {
      _sampler->energize_sampler();
    }
    while (!_sampler->s_status_recv) {
      boost::this_thread::sleep(boost::posix_time::seconds(1));
    }

    sampler_initialized = true;
  } catch (int error) {
    ERROR << "error = " << error;
    events.push(523); // sampler_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, "Station code fail >> Sampler >> " + error,
                         "Contact EleMech about this bug.");
    events.push(523); // sampler_error
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::take_sample(void) // 107
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  int next_bottle_sample = 0;

  trans1.spare4 = 0;

  try {
    trans1.sample_in_progress = true;

    if (!sampler_initialized) {
      trans1.sample_in_progress = false;
      WARNING << "sampler not initialized >> will not take sample";
      return;
    }

    next_bottle_sample = trans1.spare4 + 1;
    if (sample_reset) {
      INFO << "sampler bottle reset";
      sample_reset = false;
      next_bottle_sample = 1;
    } else if (next_bottle_sample > sampler_config.total_num_bottles) {
      trans1.sample_in_progress = false;
      WARNING << "sampler is full";
      insert_alarm_history(
          3, "Sampler is full.  Will not sample until bottles are reset.",
          "Reset bottles from HMI administrator screen.");
      return;
    }

    INFO << "### take sample for " << sampler_config.sample_vol
         << "mL into bottle " << next_bottle_sample;
    if (!s_eport_error) {
      _sampler->take_sample(next_bottle_sample);
    }
    boost::this_thread::sleep(boost::posix_time::seconds(3));

    INFO << "### get new status";
    _sampler->get_sampler_status();
    boost::this_thread::sleep(boost::posix_time::seconds(3));

    INFO << "### wait for sample to complete";
    while (_sampler->s_sample_in_progress && !_sampler->s_error &&
           !_sampler->ss_sample_error && !_sampler->s_conn_lost) {
      _sampler->get_sampler_status();
      boost::this_thread::sleep(boost::posix_time::seconds(3));
    }
    if (_sampler->s_conn_lost) { // sampler was powered off
      trans1.sample_in_progress = false;
      _sampler->s_conn_lost = false;
      ERROR << "SERIAL PORT CONNECTION LOST";
      insert_alarm_history(
          3, "Sampler >> Serial Port Connection Lost",
          "Ensure sampler is powered and that cables are tight");
      sampler_fault_code = 11;
      trans1.spare4 = -11;
      events.push(521); // eport_error
      if (plc_config.hmi_used) {
        exe_controller_command(CONTR_SAMPLER_FAULT);
      }
      return;
    }

    INFO << "### handle sample status";
    switch (_sampler->sample_status) {
    case 0: // SAMPLE OK
    {
      INFO << "### SAMPLE OK >> trans1.spare4 = " << trans1.spare4;
      _sampler->get_sample_data();
      boost::this_thread::sleep(boost::posix_time::seconds(3));
      sampler_fault_code = 0;
      trans1.spare4 = _sampler->bottle_sample_1;
      break;
    }
    case 1: // NO LIQUID FOUND
    {
      WARNING << "NO LIQUID FOUND";
      insert_alarm_history(3, "Sampler >> No Liquid Found",
                           "Ensure that hose is not plugged");
      sampler_fault_code = 1;
      trans1.spare4 = -1;
      break;
    }
    case 2: // LIQUID LOST
    {
      WARNING << "LIQUID LOST";
      insert_alarm_history(
          3, "Sampler >> Liquid Lost",
          "Not enough liquid was sampled.  Ensure that hose is not plugged");
      sampler_fault_code = 2;
      trans1.spare4 = -2;
      break;
    }
    case 3: // USER STOPPED
    {
      WARNING << "USER STOPPED";
      insert_alarm_history(3, "Sampler >> User Stopped Sample",
                           "Do not press Stop Key in the middle of a sample");
      sampler_fault_code = 3;
      trans1.spare4 = -3;
      break;
    }
    case 4: // POWER FAILED
    {
      WARNING << "POWER FAILED";
      insert_alarm_history(3, "Sampler >> Power Failed",
                           "Ensure sampler is properly powered");
      sampler_fault_code = 4;
      trans1.spare4 = -4;
      break;
    }
    case 5: // PUMP JAMMED
    {
      WARNING << "PUMP JAMMED";
      insert_alarm_history(3, "Sampler >> Pump jammed", "Clean pump");
      sampler_fault_code = 5;
      trans1.spare4 = -5;
      break;
    }
    case 6: // DISTRIBUTOR JAMMED
    {
      WARNING << "DISTRIBUTOR JAMMED";
      insert_alarm_history(3, "Sampler >> Distributor Jammed",
                           "Check distributor arm.");
      sampler_fault_code = 6;
      trans1.spare4 = -6;
      break;
    }
    case 8: // PUMP LATCH OPEN
    {
      WARNING << "PUMP LATCH OPEN";
      insert_alarm_history(3, "Sampler >> Pump Latch Open",
                           "Close pump latch.");
      sampler_fault_code = 7;
      trans1.spare4 = -7;
      break;
    }
    case 9: // SAMPLER SHUT OFF
    {
      WARNING << "SAMPLER SHUT OFF";
      insert_alarm_history(
          3, "Sampler >> Sampler Shut Off",
          "Sampler was shut off while sampling.  Check power.");
      sampler_fault_code = 8;
      trans1.spare4 = -8;
      break;
    }
    case 11: // NO DISTRIBUTOR
    {
      WARNING << "NO DISTRIBUTOR";
      insert_alarm_history(3, "Sampler >> No Distributor",
                           "Install distributor arm.");
      sampler_fault_code = 9;
      trans1.spare4 = -9;
      break;
    }
    case 12: // SAMPLE IN PROGRESS
    {
      INFO << "SAMPLE IN PROGRESS";
      sampler_fault_code = 0;
      break;
    }
    default: {
      ERROR << "sample_status unhandled = " << _sampler->sample_status;
      insert_alarm_history(3, "sample_status unhandled",
                           "Contact EleMech about this bug.");
      break;
    }
    }

    trans1.spare4 = trans1.spare4;
    if (trans1.spare4 >=
        sampler_config.total_num_bottles) { // if all bottles are full
      INFO << "sampler is full";
      insert_alarm_history(
          3, "Sampler is full.  Will not sample until bottles are reset.",
          "Reset bottles from HMI administrator screen.");
      if (plc_config.hmi_used) {
        exe_controller_command(CONTR_SAMPLER_FULL);
      }
    }
    if ((trans1.spare4 < 0) &&
        plc_config.hmi_used) { // tell PLC there was a sampler fault
      exe_controller_command(CONTR_SAMPLER_FAULT);
    }

    trans1.sample_in_progress = false;
  } catch (int error) {
    trans1.sample_in_progress = false;
    ERROR << "sampler fault >> error = " << error;
    sampler_fault_code = 10;
    trans1.spare4 = -10;
    events.push(523); // sampler_error
    if (plc_config.hmi_used) {
      exe_controller_command(CONTR_SAMPLER_FAULT);
    }
    return;
  } catch (const std::exception &e) {
    trans1.sample_in_progress = false;
    _sampler->current_status = 10;
    trans1.spare4 = -10;
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, "Station code fail >> Sampler >> " + error, "");
    events.push(523); // sampler_error
    if (plc_config.hmi_used) {
      exe_controller_command(CONTR_SAMPLER_FAULT);
    }
    return;
  } catch (boost::thread_interrupted) {
    trans1.sample_in_progress = false;
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::get_sampler_status(void) // 108
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  try {
    while (true) {
      if (!trans1.sample_in_progress) {
        // get status
        if (!s_eport_error) {
          _sampler->get_sampler_status();
        }

        // wait for status
        boost::this_thread::sleep(boost::posix_time::seconds(3));

        // handle status
        switch (_sampler->current_status) {
        case -1: // C++ ERROR
        {
          sampler_fault_code = 10;
          WARNING << "sampler C++ ERROR";
          insert_alarm_history(3, "Sampler >> C++ Error", "");
          break;
        }
        case 0:
          break;
        case 1: // WAITING TO SAMPLE
        {
          INFO << "WAITING TO SAMPLE";
          sampler_fault_code = 0;
          break;
        }
        case 4: // POWER FAILED
        {
          sampler_fault_code = 4;
          WARNING << "POWER FAILED";
          insert_alarm_history(3, "Sampler >> Power Failed",
                               "Ensure sampler is powered.");
          break;
        }
        case 5: // PUMP JAMMED
        {
          sampler_fault_code = 5;
          WARNING << "PUMP JAMMED";
          insert_alarm_history(3, "Sampler >> Pump Jammed", "Clear pump.");
          break;
        }
        case 6: // DISTRIBUTOR JAMMED
        {
          sampler_fault_code = 6;
          WARNING << "DISTRIBUTOR JAMMED";
          insert_alarm_history(3, "Sampler >> Distributor Jammed",
                               "Check Sampler distributor arm");
          break;
        }
        case 9: // SAMPLER OFF
        {
          sampler_fault_code = 8;
          WARNING << "SAMPLER OFF";
          insert_alarm_history(3, "Sampler >> Sampler Off", "Power sampler on");
          break;
        }
        case 12: // SAMPLE IN PROGRESS
        {
          INFO << "SAMPLE IN PROGRESS";
          sampler_fault_code = 0;
          break;
        }
        case 20: // INVALID COMMAND
        {
          sampler_fault_code = 10;
          WARNING << "INVALID COMMAND";
          insert_alarm_history(3, "Sampler >> Invalid Command",
                               "Contact EleMech about this bug.");
          break;
        }
        case 21: // CHECKSUM MISMATCH
        {
          sampler_fault_code = 10;
          WARNING << "CHECKSUM MISMATCH";
          insert_alarm_history(3, "Sampler >> Checksum Mismatch",
                               "Contact EleMech about this bug.");
          break;
        }
        case 22: // INVALID BOTTLE
        {
          sampler_fault_code = 10;
          WARNING << "INVALID BOTTLE";
          insert_alarm_history(3, "Sampler >> Invalid Bottle",
                               "Contact EleMech about this bug.");
          break;
        }
        case 23: // VOLUME OUT OF RANGE
        {
          sampler_fault_code = 10;
          WARNING << "VOLUME OUT OF RANGE";
          insert_alarm_history(3, "Sampler >> Volume Out of Range",
                               "Contact EleMech about this bug.");
          break;
        }
        default: {
          sampler_fault_code = 10;
          ERROR << "_sampler->current_status unhandled = "
                << _sampler->current_status;
          insert_alarm_history(3, "Sampler >> Status Unhandled",
                               "Contact EleMech about this bug.");
          break;
        }
        }

        // check for connection timeout
        if (_sampler->s_conn_lost) // sampler was powered off
        {
          _sampler->s_conn_lost = false;
          ERROR << "SERIAL PORT CONNECTION LOST";
          insert_alarm_history(
              3, "Sampler >> Serial Port Connection Lost",
              "Ensure sampler is powered and that cables are tight");
          sampler_fault_code = 11;
          events.push(521); // eport_error
          if (plc_config.hmi_used) {
            exe_controller_command(CONTR_SAMPLER_FAULT);
          }
          return;
        }

        // tell PLC about error
        if (sampler_fault_code && plc_config.hmi_used) {
          exe_controller_command(CONTR_SAMPLER_FAULT);
        }

        // if menu exits from user interaction, re-establish connection
        if (_sampler->s_menu_exit) {
          WARNING << "sampler exited programming mode";
          insert_alarm_history(
              3, "Sampler >> Menu Exit",
              "Program will automatically re-enter programming mode");
          _sampler->s_menu_exit = false;
          events.push(106); // initialize_sampler
        }
      }
      boost::this_thread::sleep(boost::posix_time::seconds(17));
    }
  } catch (int error) {
    ERROR << "sampler fault >> error = " << error;
    sampler_fault_code = 10;
    events.push(523); // sampler_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, "Station code fail >> Sampler >> " + error,
                         "Contact EleMech about this bug.");
    events.push(523); // sampler_error
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}
#endif

// Modbus PLC
#ifdef MODBUS_USED
void portalogic::modbus_plc_start_flow(void) // 111
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec_true(1, 1);

  try {
    if (plc_config.custom_scada_used) {
      // push back variables
      fvec.push_back(user1.truck_capacity);
      if (user1.access_number.at(0) ==
          '-') // negative means there is an issue with the login
      {
        fvec.push_back(-1);
      } else {
        fvec.push_back(user1.truck_number);
      }
      if (user1.sample_next_load) {
        fvec.push_back(user1.sample_volume_level);
      } else {
        fvec.push_back(0);
      }

      // print data
      INFO << "user1.truck_capacity = " << user1.truck_capacity
           << "; user1.truck_number = " << user1.truck_number
           << "; user1.sample_next_load = " << user1.sample_next_load
           << "; user1.sample_volume_level = " << user1.sample_volume_level;

      // write to PLC
      if (!s_plc_error) {
        _libmodbus->write_floats1(322, fvec, false);
      }
    } else {
      // create data to write
      fvec.push_back(user1.truck_number);  // 141
      fvec.push_back(trans1.product_type); // 142
      INFO << "user1.truck_number = " << user1.truck_number
           << "; trans1.product_type = " << trans1.product_type;
      if (plc_config.sampling_used) {
        INFO << "user1.sample_volume_level = " << user1.sample_volume_level;
        fvec.push_back(user1.sample_volume_level); // 143
      }

      // write to PLC
      if (!s_plc_error) {
        _libmodbus->write_floats1(282, fvec, false);
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats1 >> " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_write_db_params(void) // 112
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec1;
  std::string query;

  try {
    // get parameters from database
    try {
      if (!s_mysql_error) {
        query = "select Val from Parameters where ID between 100 and 130";
        fvec = _mysql_db->float_from_mysql(query, "Val");
      }
    } catch (int error) {
      ERROR << "_mysql_db->float_from_mysql >> error = " << error
            << "; query = " << query;
      events.push(502); // mysql_query_error
      return;
    }

    // write to PLC
    if (plc_config.custom_scada_used) {
      // re-organize data
      //   PLC    |  database
      fvec1.push_back(fvec.at(2));  // 0: enable_no_flow_logoff
      fvec1.push_back(fvec.at(12)); // 1: pH_analog_min
      fvec1.push_back(fvec.at(13)); // 2: pH_analog_max
      fvec1.push_back(fvec.at(10)); // 3: pH_min
      fvec1.push_back(fvec.at(11)); // 4: pH_max
      fvec1.push_back(fvec.at(14)); // 5: pH_fault_Delay
      fvec1.push_back(fvec.at(18)); // 6: conductivity_analog_min
      fvec1.push_back(fvec.at(19)); // 7: conductivity_analog_max
      fvec1.push_back(0);           // 8: conductivity_min
      fvec1.push_back(fvec.at(20)); // 9: conductivity_max
      fvec1.push_back(fvec.at(21)); // 10: conductivity_fault_Delay
      fvec1.push_back(0.1);         // 11: acoustic_analog_min
      fvec1.push_back(12.7);        // 12: acoustic_analog_max
      fvec1.push_back(0);           // 13: acoustic_min
      fvec1.push_back(10);          // 14: acoustic_max
      fvec1.push_back(10);          // 15: acoustic_fault_Delay
      fvec1.push_back(15);          // 16: unexpected_flow_fault_Delay
      fvec1.push_back(fvec.at(6));  // 17: volume_analog_min
      fvec1.push_back(fvec.at(7));  // 18: volume_analog_max
      fvec1.push_back(fvec.at(3));  // 19: no_flow_logoff_time

      // write data
      try {
        if (!s_plc_error) {
          _libmodbus->write_floats1(280, fvec1, false);
        }
      } catch (int error) {
        ERROR << "_libmodbus->write_floats1 >> " << error;
        events.push(507); // modbus_plc_error
        return;
      }
    } else {
      try {
        if (!s_plc_error) {
          _libmodbus->write_floats1(200, fvec, false);
        }
      } catch (int error) {
        ERROR << "_libmodbus->write_floats1 >> " << error;
        events.push(507); // modbus_plc_error
        return;
      }
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_read_flow_acc(void) // 113
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  std::string output_str;
  float fval = 0;

  // start transaction timer
  boost::timer::cpu_timer timer;

  try {
    while (true) {
      // read data
      if (plc_config.custom_scada_used) {
        if (!s_plc_error) {
          // read transaction_complete
          fvec = _libmodbus->read_floats1(342, 1);
          trans1.complete = fvec.at(0);

          fvec = _libmodbus->read_floats1(90, 6);
          trans1.accumulation = fvec.at(0);
          trans1.ph = fvec.at(3);
          trans1.spare1 = fvec.at(4); // average conductivity
          trans1.spare2 = fvec.at(5); // average acoustic
        }
      } else {
        if (!s_plc_error) {
          fvec = _libmodbus->read_floats1(20, 6);
          trans1.accumulation = fvec.at(0);
          trans1.flow_rate = fvec.at(1);
          trans1.complete = fvec.at(2);
          if (plc_config.flow_ph_used) {
            trans1.ph = fvec.at(3);
          }
          if (plc_config.flow_cond_used) {
            trans1.spare1 = fvec.at(4);
          }
          if (plc_config.high_level_used) {
            trans1.high_level = fvec.at(5);
          }
        }
      }

      // handle transaction complete
      if (trans1.complete && trans1.in_progress && !trans1.closing) {
        INFO << "transaction 1 complete";
        trans1.closing = true;
        seq_events.push(7); // transaction 1 complete
        break;
      }

      // print data
      fval += 0.25;
      boost::this_thread::sleep(boost::posix_time::milliseconds(250));
      if (fval >= 3) // log information every 3 seconds
      {
        if (trans1.in_progress) {
          output_str +=
              "trans1.accumulation = " + std::to_string(trans1.accumulation) +
              "; trans1.flow_rate = " + std::to_string(trans1.flow_rate);
          if (plc_config.flow_ph_used) {
            output_str += "; trans1.ph = " + std::to_string(trans1.ph);
          }
          if (plc_config.flow_cond_used) {
            output_str += "; trans1.spare1 = " + std::to_string(trans1.spare1);
          }
          if (plc_config.high_level_used) {
            output_str +=
                "; trans1.high_level = " + std::to_string(trans1.high_level);
          }
        }
        INFO << output_str;
        output_str.clear();
        fval = 0;
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->read_floats = " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_stop_flow(void) // 114
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1), fvec_false(1, 0);

  try {
    if (plc_config.custom_scada_used) {
      ERROR << "case unhandled";
    } else {
      if (!s_plc_error) {
        _libmodbus->write_floats1(302, fvec_true, false);
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats = " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_read_controller_ok(void) // 115
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec1;
  std::vector<float> fvec_reset(1, 0), fvec_false(1, 0);
  std::string var, all_errors, query;
  float plc_alarm_code = 0, prev_plc_alarm_code = 0;
  // int system_not_ready = 0;
  bool latch = false;

  try {
    // initial delay to allow PLC to see heartbeat
    boost::this_thread::sleep(boost::posix_time::seconds(3));

    while (true) {
      // read
      if (plc_config.custom_scada_used) {
        ERROR << "case unhandled";
      } else {
        if (!s_plc_error) {
          fvec = _libmodbus->read_floats1(0, 1); // main_alarm_code
        }

        plc_alarm_code = fvec.at(0);
        if (plc_alarm_code) {
          prev_plc_alarm_code = plc_alarm_code;
        }
        controller_ok = plc_alarm_code == 0 ? true : false;
        // INFO << "controller_ok = " << controller_ok;
      }

      // handle alarm
      if (plc_alarm_code && !latch) {
        WARNING << "STATION FAULT";
        latch = true;

        // insert alarm
        if ((plc_alarm_code <= 32) || (plc_alarm_code >= 33) ||
            (plc_alarm_code == 34) ||
            (plc_alarm_code ==
             35)) // Station 1,2,3 in use, system cleanup (not actual alarms)
        {
          // do nothing
        } else if ((plc_alarm_code == 4) || (plc_alarm_code == 8) ||
                   (plc_alarm_code ==
                    13)) // warning alarms: no flow logoff (4), transaction
                         // timeout (8), vehicle gone (13)
        {
          insert_alarm_history(
              3, "PLC Alarm = " + station_errors.at(plc_alarm_code),
              station_error_solutions.at(plc_alarm_code));
        } else {
          insert_alarm_history(
              2, "PLC Alarm = " + station_errors.at(plc_alarm_code),
              station_error_solutions.at(plc_alarm_code));
        }

        // push sequence event
        alarm_code = plc_alarm_code;
        seq_events.push(34); // station fault
      }
      if (controller_ok && latch) {
        latch = false;
        alarm_code_cleared = prev_plc_alarm_code;
        // seq_events.push(35); // alarm cleared (pushed by `check_user_screen`)
      }

      // sleep
      boost::this_thread::sleep(boost::posix_time::seconds(3));
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats = " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_write_heart_beat(void) // 116
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1);

  try {
    while (true) {
      if (!s_plc_error) {
        if (plc_config.custom_scada_used) {
          _libmodbus->write_floats1(328, fvec_true, false);
        } else {
          _libmodbus->write_floats1(280, fvec_true, false);
        }
      }

      // sleep
      boost::this_thread::sleep(boost::posix_time::seconds(3));
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats = " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_close_trans(void) // 117
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec, fvec1, fvec_reset(1, 0), fvec_true(1, 1);
  std::vector<std::string> svec;
  float temp_num = 0;
  std::string query, all_errors;

  try {
    // create order
    if (general_config.trucks_used) {
      if (plc_config.custom_scada_used) {
        ERROR << "case unhandled";
      } else {
        // get transaction details from PLC
        try {
          // read order
          if (!s_plc_error) {
            fvec = _libmodbus->read_floats1(2, 8);
          }
          user1.truck_number = fvec.at(0);
          trans1.product_type = fvec.at(1);
          trans1.time = fvec.at(2);
          if (fvec.at(
                  3)) // do not set a value of 0 over what came from touchscreen
          {
            trans1.requested_volume = fvec.at(3);
          }
          trans1.spare4 = fvec.at(4); // bottle number
          trans1.alarm = fvec.at(5);
          trans1.spare5 = fvec.at(6);
          trans1.spare9 = fvec.at(7);

          // read flow
          if (!s_plc_error) {
            fvec = _libmodbus->read_floats1(20, 5);
          }
          trans1.accumulation = fvec.at(0);
          trans1.ph = fvec.at(3);
          trans1.spare1 = fvec.at(4);
          INFO << "user1.truck_number = " << user1.truck_number
               << "; trans1.product_type = " << trans1.product_type
               << "; trans1.time = " << trans1.time
               << "; trans1.requested_volume = " << trans1.requested_volume
               << "; trans1.spare4 = " << trans1.spare4
               << "; trans1.alarm = " << trans1.alarm
               << "; trans1.accumulation = " << trans1.accumulation
               << "; trans1.ph = " << trans1.ph
               << "; trans1.spare1 = " << trans1.spare1
               << "; trans1.manifest_number = " << trans1.manifest_number
               << "; trans1.spare9 = " << trans1.spare9;
        } catch (int error) {
          ERROR << "_libmodbus->read_floats1 >> " << error;
          events.push(507); // modbus_plc_error
          return;
        }
      }

      // handle data
      if (dispensing_config.flow_acc_equals_truck_capacity) {
        // cannot set two atomic variables equal to each other
        temp_num = user1.truck_capacity;
        trans1.accumulation = temp_num;
      }
      if (dispensing_config.flow_acc_equals_requested_volume) {
        temp_num = trans1.requested_volume;
        trans1.accumulation = temp_num;
      }

      // set transaction alarm if main alarm code is not zero (override PLC
      // fault)
      if (alarm_code) {
        trans1.alarm = alarm_code;

        // insert access number into black list
        if (general_config.black_list_used) {
          if ((trans1.alarm == 9) || (trans1.alarm == 10)) // low/high pH
          {
            if (user1.access_code_id != 0) {
              _mysql_db->insertBlackListRecord(user1.access_code_id);
            }
          }
        }
      }

      // insert order into database
      if (station_type == DUMP) {
        if (general_config.manifest_pickup_used) {
          // check if manifest exists
          try {
            if (!s_mysql_error) {
              query = "select count(*) as col1 from Manifest where Processed = "
                      "0 and TruckNumber = " +
                      std::to_string(user1.truck_number);
              fvec = _mysql_db->float_from_mysql(query, "col1");
            }
          } catch (int error) {
            ERROR << "_mysql_db->float_from_mysql >> error = " << error
                  << "; query = " << query;
            events.push(502); // mysql_query_error
            return;
          }
          temp_num = fvec.at(0);

          // insert order
          if (temp_num) // manifest exists
          {
            try {
              if (!s_mysql_error) {
                INFO << "InsertWasteWithManifest >> user1.truck_number = "
                     << user1.truck_number
                     << "; trans1.accumulation = " << trans1.accumulation
                     << "; trans1.alarm = " << trans1.alarm
                     << "; trans1.time = " << trans1.time
                     << "; trans1.spare9 = " << trans1.spare9
                     << "; trans1.ph = " << trans1.ph
                     << "; trans1.product_type = " << trans1.product_type;
                _mysql_db->InsertWasteWithManifest(
                    user1.truck_number, trans1.accumulation, trans1.alarm,
                    trans1.time, trans1.spare9, trans1.ph, trans1.product_type);
              }
            } catch (int error) {
              ERROR << "_mysql_db->InsertWasteWithManifest >> error = "
                    << error;
              events.push(502); // mysql_query_error
              return;
            }
          } else // manifest does not exist
          {
            INFO << "manifest does not exist, so call InsertWasteWithTruck";
            try {
              if (!s_mysql_error) {
                INFO << "InsertWasteWithTruck >> user1.truck_number = "
                     << user1.truck_number << "; trans1.requested_volume = "
                     << trans1.requested_volume
                     << "; trans1.accumulation = " << trans1.accumulation
                     << "; user1.sample_next_load = " << user1.sample_next_load
                     << "; trans1.ph = " << trans1.ph
                     << "; trans1.spare1 = " << trans1.spare1
                     << "; trans1.spare2 = " << trans1.spare2
                     << "; trans1.spare3 = " << trans1.spare3
                     << "; trans1.product_type = " << trans1.product_type
                     << "; trans1.alarm = " << trans1.alarm
                     << "; trans1.spare4 = " << trans1.spare4
                     << "; trans1.time = " << trans1.time
                     << "; trans1.manifest_number = " << trans1.manifest_number
                     << "; trans1.spare5 = " << trans1.spare5;
                _mysql_db->InsertWasteWithTruck(
                    user1.truck_number, trans1.requested_volume,
                    trans1.accumulation, (int)user1.sample_next_load, trans1.ph,
                    trans1.spare1, trans1.spare2, trans1.spare3,
                    trans1.product_type, trans1.spare4, trans1.alarm,
                    trans1.time, trans1.spare9, trans1.manifest_number,
                    trans1.spare5);
              }
            } catch (int error) {
              ERROR << "_mysql_db->InsertWasteWithTruck >> " << error;
              events.push(502); // mysql_query_error
              return;
            }
          }
        } else if (station_type == SCALE) {
          if (!s_mysql_error) {
            try {
              if (!s_mysql_error) {
                INFO << "insertScaleDumpRecord >> user1.truck_number = "
                     << user1.truck_number
                     << "; trans1.product_type = " << trans1.product_type
                     << "; trans1.alarm = " << trans1.alarm
                     << "; trans1.accumulation = " << trans1.accumulation
                     << "; trans1.time = " << trans1.time
                     << "; trans1.spare9 = " << trans1.spare9;
                _mysql_db->insertScaleDumpRecord(
                    user1.truck_number, trans1.product_type, trans1.alarm,
                    trans1.accumulation, trans1.time, trans1.spare9);
              }
            } catch (int error) {
              ERROR << "_mysql_db->insertScaleDumpRecord >> error = " << error;
              events.push(502); // mysql_query_error
              return;
            }
          }
          screen = 102; // swipe proximity card screen
        } else if (station_type == SCALE_DUMP) {
          // do not insert order
        } else {
          try {
            if (!s_mysql_error) {
              INFO << "InsertWasteWithTruck >> user1.truck_number = "
                   << user1.truck_number
                   << "; trans1.requested_volume = " << trans1.requested_volume
                   << "; trans1.accumulation = " << trans1.accumulation
                   << "; user1.sample_next_load = " << user1.sample_next_load
                   << "; trans1.ph = " << trans1.ph
                   << "; trans1.spare1 = " << trans1.spare1
                   << "; trans1.spare2 = " << trans1.spare2
                   << "; trans1.spare3 = " << trans1.spare3
                   << "; trans1.product_type = " << trans1.product_type
                   << "; trans1.alarm = " << trans1.alarm
                   << "; trans1.spare4 = " << trans1.spare4
                   << "; trans1.time = " << trans1.time
                   << "; trans1.manifest_number = " << trans1.manifest_number
                   << "; trans1.spare5 = " << trans1.spare5;
              _mysql_db->InsertWasteWithTruck(
                  user1.truck_number, trans1.requested_volume,
                  trans1.accumulation, (int)user1.sample_next_load, trans1.ph,
                  trans1.spare1, trans1.spare2, trans1.spare3,
                  trans1.product_type, trans1.spare4, trans1.alarm, trans1.time,
                  trans1.spare9, trans1.manifest_number, trans1.spare5);
            }
          } catch (int error) {
            ERROR << "_mysql_db->InsertWasteWithTruck >> " << error;
            events.push(502); // mysql_query_error
            return;
          }
        }
      } else {
        ERROR << "case unhandled";
      }
    } else {
      ERROR << "case unhandled";
    }

    // handle closing
    trans1.in_progress = false;

    // recalculate based on what was dispensed
    if (user1.account_type != 2) {
      calculate_purchase_amount(1, trans1.accumulation);
    }

    // write order_received high
    try {
      INFO << "write trans 1 order_received high";
      if (!s_plc_error) {
        _libmodbus->write_floats1(310, fvec_true, false);
      }
    } catch (int error) {
      ERROR << "_libmodbus->write_floats1 >> " << error;
      events.push(507); // modbus_plc_error
      return;
    }

    // print receipt (always if alarm)
    if (printer_config.used &&
        (printer_config.auto_print_receipt || trans1.alarm)) {
      events.push(47); // print_receipt_trans1
    } else {
      trans1.being_closed = false;
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_read_order_saved(void) // 118
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;

  try {
    if (plc_config.custom_scada_used) {
      ERROR << "case unhandled";
    } else {
      // read
      if (!s_plc_error) {
        fvec = _libmodbus->read_floats1(24, 1);
      }

      // get data
      trans1.complete = fvec.at(0);

      // set statuses
      if (trans1.complete) {
        INFO << "close open transaction one";
        trans1.in_progress = true;
        trans1.closing = true;
        trans1.power_loss_saved = true;
        events.push(117); // modbus_plc_close_trans
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->read_floats1 >> error = " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_get_scada_dispensing_status(void) // 119
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;
  std::string query;
  bool dispensing_ready = false, dispensing_fail = false;
  float timer = 0;

  try {
    if (plc_config.custom_scada_used) {
      ERROR << "case unhandled";
    } else {
    }

    INFO << "trans1.requested_volume = " << trans1.requested_volume;
    fvec.push_back(trans1.requested_volume); // 163
    if (!s_plc_error)
      _libmodbus->write_floats1(163, fvec, false);

    while (true) {
      // read statuses
      if (!s_plc_error)
        fvec = _libmodbus->read_floats1(170, 2);
      dispensing_ready = fvec.at(0); // 170
      dispensing_fail = fvec.at(1);  // 171

      // handle statuses
      if (dispensing_ready) {
        INFO << "dispensing is ready";

        // clear register on PLC
        boost::this_thread::sleep(boost::posix_time::seconds(1));
        fvec.clear();
        fvec.push_back(0);
        if (!s_plc_error)
          _libmodbus->write_floats1(170, fvec, false);
        break;
      } else if (dispensing_fail) {
        INFO << "dispensing is not ready";

        // clear register on PLC
        boost::this_thread::sleep(boost::posix_time::seconds(1));
        fvec.clear();
        fvec.push_back(0);
        if (!s_plc_error)
          _libmodbus->write_floats1(171, fvec, false);
        break;
      } else if (timer >= plc_config.scada_wait_timeout) {
        INFO
            << "dispensing status timed out >> plc_config.scada_wait_timeout = "
            << plc_config.scada_wait_timeout << " seconds";
        break;
      }

      // sleep
      boost::this_thread::sleep(boost::posix_time::milliseconds(250));
      timer += 0.25;
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats = " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_sampler_full(void) // 120
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1);

  try {
    if (plc_config.custom_scada_used) {
      ERROR << "case unhandled";
    } else {
      if (!s_plc_error) {
        _libmodbus->write_floats1(141, fvec_true, false);
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats1 >> " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_sampler_fault(void) // 121
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;

  try {
    if (plc_config.custom_scada_used) {
      ERROR << "case unhandled";
    } else {
      INFO << "sampler_fault_code = " << sampler_fault_code;
      fvec.push_back(sampler_fault_code);
      if (!s_plc_error) {
        _libmodbus->write_floats1(142, fvec, false);
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats1 >> " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_reset_sampler(void) // 122
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1);

  try {
    if (plc_config.custom_scada_used) {
      ERROR << "case unhandled";
    } else {
      if (!s_plc_error) {
        _libmodbus->write_floats1(308, fvec_true, false);
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats1 >> " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_enable_bypass_mode(void) // 123
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_true(1, 1);

  try {
    if (plc_config.custom_scada_used) {
      ERROR << "case unhandled";
    } else {
      if (!s_plc_error) {
        _libmodbus->write_floats1(306, fvec_true, false);
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats1 >> " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_disable_bypass_mode(void) // 124
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec_false(1, 0);

  try {
    if (plc_config.custom_scada_used) {
      ERROR << "case unhandled";
    } else {
      if (!s_plc_error) {
        _libmodbus->write_floats1(306, fvec_false, false);
      }
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats1 >> " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::modbus_plc_update_station_status(void) // 125
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::vector<float> fvec;

  try {
    if (plc_config.custom_scada_used) {
      INFO << "station_closed = " << station_closed;

      // Station closed
      if (station_closed) {
        fvec.push_back(1);
      } else {
        fvec.push_back(0);
      }

      // write vector
      if (!s_plc_error) {
        _libmodbus->write_floats1(200, fvec, false); // station fault
      }
    } else {
#ifdef WEB_SOCKET_USED
      INFO << "flush_tank = " << _web_socket->flush_tank;

      if (_web_socket->flush_tank) {
        fvec.push_back(1); // yes
      } else {
        fvec.push_back(2); // no
      }

      // write vector
      if (!s_plc_error) {
        _libmodbus->write_floats1(312, fvec, false); // tank_flush_selection
      }
#endif
    }
  } catch (int error) {
    ERROR << "_libmodbus->write_floats1 >> " << error;
    events.push(507); // modbus_plc_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

#endif

#ifdef RESTCLIENT_USED
void portalogic::restclient_get_data(void) // 136
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string url;

  try {
    url = restclient_base_url + restclient_url;
    _restclient->get_data(url);
  } catch (int error) {
    ERROR << "error >> " << error << "; url = " << url;
#ifdef MODBUS_USED
    test_connection(webrelay_config.host, 3);
#endif
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::pulse_webrelay_relay_1(void) // 137
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string url;

  try {
    // build URL
    if (restclient_config.webrelay_single_used) {
      url = "http://" + contr_ip_addr + "/state.xml?relayState=2";
    } else {
      url = "http://" + contr_ip_addr + "/state.xml?relay1State=2";
    }
    INFO << "url = " << url;

    // call URL
    _restclient->get_data(url);
  } catch (int error) {
    ERROR << "error >> " << error;
    events.push(561); // restclient_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::pulse_webrelay_relay_2(void) // 138
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string url;

  try {
    // build URL
    url = "http://" + contr_ip_addr + "/state.xml?relay2State=2";
    INFO << "url = " << url;

    // call URL
    _restclient->get_data(url);
  } catch (int error) {
    ERROR << "error >> " << error;
    events.push(561); // restclient_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}
#endif

#ifdef STREAM_EVENTS_USED
void portalogic::stream_event_get_prox_card_data(void) // 146
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  size_t pos, pos1;
  std::string device_data_queue_ret, build_str, shift_key_str;
  int temp_num = 0;
  bool debug = false;

  try {
    while (true) {
      // wait for data
      while (!_stream_events_vect.at(1)->device_data_queue.pop(
          device_data_queue_ret)) {
        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        if (_stream_events_vect.at(1)->callback_error) {
          ERROR << "callback_error = true";
          // try to recover after a delay
          boost::this_thread::sleep(boost::posix_time::seconds(10));
          try {
            _stream_events_vect.at(1)->reset_usb_device_hardware(
                prox_card_config.vid, prox_card_config.pid, false);
            _stream_events_vect.at(1).reset();
            _stream_events_vect.at(1).reset(new stream_events(
                prox_card_config.vid, prox_card_config.pid,
                prox_card_config.delimiter, prox_card_config.debug));
            _stream_events_vect.at(1)
                ->async_read_some_stream(); // this function will always check
                                            // for data
          } catch (int error) {
            ERROR << "error = " << error;
            events.push(552); // prox_card_error
            return;
          }
          INFO << "recovered";
        }
      }

      // build data
      if (debug) {
        INFO << "device_data_queue_ret = " << device_data_queue_ret;
      }
      build_str += device_data_queue_ret;
      if (debug) {
        INFO << "build_str = " << build_str;
      }

      // look for new line (end of read)
      pos = build_str.find("__ENTER__", 0);

      // handle string
      if (pos != std::string::npos) {
        INFO << "build_str = " << build_str;

        build_str.erase(pos, build_str.size()); // erase __ENTER__ from string

        // handle old way of programming cards
        if (prox_card_config.non_standard_card_format) {
          // old prox card format = %001^6756? (truck number, job number)
          pos = build_str.find("%");
          pos1 = build_str.find("^");
          if ((pos != std::string::npos) && (pos1 != std::string::npos)) {
            build_str = build_str.substr(pos + 1, pos1 - (pos + 1));

            // remove leading zeroes
            try {
              temp_num = stoi(build_str);
            } catch (const std::exception &e) {
              ERROR << "e.what() = " << e.what();
              build_str.clear();
              continue;
            }
            build_str = std::to_string(temp_num);

            // set data
            stream_event_read_data = build_str;
            seq_events.push(1); // Proximity Card Swipe - Port 1
            INFO << "stream_event_read_data = " << stream_event_read_data;

            // clear build string
            build_str.clear();
            continue;
          }
        } else if (prox_card_config.non_swipe_card) {
          // set data
          stream_event_read_data = build_str;
          seq_events.push(1); // Proximity Card Swipe - Port 1
          INFO << "stream_event_read_data = " << stream_event_read_data;

          // clear build string
          build_str.clear();
          continue;
        }

        // look for ? (from magnetic stripe cards): %1?
        pos = build_str.find("?", 0);
        if (pos != std::string::npos) {
          build_str.erase(build_str.begin()); // remove %
          build_str.pop_back();               // remove ?

          // set data
          stream_event_read_data = build_str;
          seq_events.push(1); // Proximity Card Swipe - Port 1
          INFO << "stream_event_read_data = " << stream_event_read_data;

          // clear build string
          build_str.clear();
          continue;
        }

        WARNING << "card is not programmed in the correct Portalogic format";
        build_str.clear();
      } else if (device_data_queue_ret.empty()) {
        build_str.clear();
      }
    }
  } catch (int error) {
    ERROR << "error = " << error;
    events.push(552); // prox_card_error
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    events.push(552); // prox_card_error
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::stream_event_get_keypad_data(void) // 148
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string device_data_queue_ret;

  try {
    while (true) {
      // wait for data
      while (!_stream_events_vect.at(0)->device_data_queue.pop(
          device_data_queue_ret)) {
        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        if (_stream_events_vect.at(0)->callback_error) {
          ERROR << "callback_error = true";

          // try to recover after a delay
          boost::this_thread::sleep(boost::posix_time::seconds(10));
          try {
            _stream_events_vect.at(0)->reset_usb_device_hardware(
                keypad_config.vid, keypad_config.pid, false);
            _stream_events_vect.at(0).reset();
            _stream_events_vect.at(0).reset(new stream_events(
                keypad_config.vid, keypad_config.pid, keypad_config.delimiter,
                keypad_config.debug));
            _stream_events_vect.at(0)
                ->async_read_some_stream(); // this function will always check
                                            // for data
          } catch (int error) {
            ERROR << "error = " << error;
            events.push(551); // keypad_error
            return;
          }
        } else if (!_stream_events_vect.at(0)->check_port_status()) {
          ERROR << "port is not open";
          // try to recover after a delay
          boost::this_thread::sleep(boost::posix_time::seconds(10));
          try {
            _stream_events_vect.at(0)->reset_usb_device_hardware(
                keypad_config.vid, keypad_config.pid, false);
            _stream_events_vect.at(0).reset();
            _stream_events_vect.at(0).reset(new stream_events(
                keypad_config.vid, keypad_config.pid, keypad_config.delimiter,
                keypad_config.debug));
            _stream_events_vect.at(0)
                ->async_read_some_stream(); // this function will always check
                                            // for data
          } catch (int error) {
            ERROR << "error = " << error;
            events.push(551); // keypad_error
            return;
          }
        }
      }

      // handle data
      if (device_data_queue_ret == "l") // clear button pressed
      {
        seq_events.push(30); // F4 Pressed (Backspace/Down Arrow)
      } else if ((device_data_queue_ret == "r") ||
                 (device_data_queue_ret == "__ENTER__")) // enter button pressed
      {
        seq_events.push(15);                    // keypad enter button pressed
      } else if (device_data_queue_ret == "F1") // start button pressed
      {
        seq_events.push(27);                    // F1 Pressed
      } else if (device_data_queue_ret == "F2") // stop button pressed
      {
        seq_events.push(28);                    // F2 Pressed
      } else if (device_data_queue_ret == "F3") // pause button pressed
      {
        seq_events.push(29);                    // F3 Pressed
      } else if (device_data_queue_ret == "F4") // backspace button pressed
      {
        seq_events.push(30);                    // F4 Pressed
      } else if (device_data_queue_ret == "F5") // period button pressed
      {
        seq_events.push(31); // F5 Pressed
      } else {
        keypad_number = device_data_queue_ret;
        seq_events.push(16); // keypad number pressed
      }
    }
  } catch (int error) {
    ERROR << "error = " << error;
    events.push(551); // keypad_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    events.push(551); // keypad_error
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::stream_event_get_barcode_data(void) // 149
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string device_data_queue_ret, build_str;
  bool debug = false;

  try {
    while (true) {
      // wait for data
      while (!_stream_events_vect.at(0)->device_data_queue.pop(
          device_data_queue_ret)) {
        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        if (_stream_events_vect.at(0)->callback_error) {
          ERROR << "callback_error = true";

          // try to recover after a delay
          boost::this_thread::sleep(boost::posix_time::seconds(10));
          try {
            _stream_events_vect.at(0).reset();
            _stream_events_vect.at(0).reset(new stream_events(
                barcode_reader_config.vid, barcode_reader_config.pid,
                barcode_reader_config.delimiter, barcode_reader_config.debug));
            _stream_events_vect.at(0)
                ->async_read_some_stream(); // this function will always check
                                            // for data
          } catch (int error) {
            ERROR << "error = " << error;
            events.push(553); // barcode_reader_error
            return;
          }
        } else if (!_stream_events_vect.at(0)->check_port_status()) {
          ERROR << "barcode reader port is not open";
          // try to recover after a delay
          boost::this_thread::sleep(boost::posix_time::seconds(10));
          try {
            _stream_events_vect.at(0).reset();
            _stream_events_vect.at(0).reset(new stream_events(
                barcode_reader_config.vid, barcode_reader_config.pid,
                barcode_reader_config.delimiter, barcode_reader_config.debug));
            _stream_events_vect.at(0)
                ->async_read_some_stream(); // this function will always check
                                            // for data
          } catch (int error) {
            ERROR << "error = " << error;
            events.push(553); // barcode_reader_error
            return;
          }
        }
      }

      // build data
      if (debug)
        INFO << "device_data_queue_ret = " << device_data_queue_ret;
      build_str += device_data_queue_ret;
      if (debug)
        INFO << "build_str = " << build_str;

      // look for new line in string
      if (build_str.back() == '\n') {
        build_str.pop_back(); // remove new line escape sequence
      } else {
        if (debug)
          INFO << "build_str = " << build_str;

        // set data
        stream_event_read_data = build_str;
        seq_events.push(1);
        INFO << "stream_event_read_data = " << stream_event_read_data;

        // clear build string
        build_str.clear();
      }
    }
  } catch (int error) {
    ERROR << "error = " << error;
    events.push(553); // barcode_reader_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    events.push(553); // barcode_reader_error
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}
#endif

#ifdef MATRIX_DISPLAY_USED
void portalogic::matrix_display_change_screens(void) // 156
{
  try {
    // reset screen variables
    /// display
    enable_submit_button = false;
    cursor_moved = false;
    user_activity = true;

    /// keypad
    keypad_entry.clear();
    new_keypad_character = false;
    keypad_enter_pressed = false;
    keypad_clear_pressed = false;

    /// WebRelay
    webrelay_input_1_stop_button = false;

    // change screen
    switch (screen) {
    case 1: // enter access number
    {
      INFO << "changing screen to 1 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen1();
      break;
    }
    case 3: // display current access code volume
    {
      INFO << "changing screen to 3 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen3(std::to_string(user1.account_balance));
      break;
    }
    case 4: // enter volume needed
    {
      INFO << "changing screen to 4 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen4(user1.account_type, volume_type, volume_type_full);
      break;
    }
    case 5: // review purchase
    {
      INFO << "changing screen to 5 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen5(
          user1.account_type, std::to_string(trans1.requested_volume),
          money_format(trans1.purchase_amount),
          std::to_string(trans1.requested_volume + user1.account_balance));
      break;
    }
    case 6: // dispensing: ready
    {
      INFO << "changing screen to 6 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen6(user1.account_type, manual_stop_used,
                             trans1.cash_payment,
                             std::to_string((int)trans1.accumulation));
      break;
    }
    case 7: // dispensing: on
    {
      INFO << "changing screen to 7 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen7(user1.account_type, manual_stop_used,
                             std::to_string((int)trans1.accumulation));
      break;
    }
    case 8: // dispensing: paused
    {
      INFO << "changing screen to 8 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen8(user1.account_type, manual_stop_used,
                             std::to_string((int)trans1.accumulation));
      break;
    }
    case 9: // sale recorded
    {
      INFO << "changing screen to 9 (" << get_screen_descr(screen) << ")";
      if (user1.account_type != 2) {
        calculate_purchase_amount(1, trans1.accumulation);
      }
      _mo_lvk204_25->screen9(
          user1.account_type, std::to_string((int)trans1.accumulation),
          money_format(trans1.purchase_amount),
          std::to_string(user1.account_balance - (int)trans1.accumulation),
          printer_config.used, printer_config.auto_print_receipt, volume_type,
          user1.account_debit, trans1.cash_payment, manual_stop_used,
          money_format(trans1.cash_balance));
      break;
    }
    case 10: // receipt done
    {
      INFO << "changing screen to 10 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen10();
      break;
    }
    case 11: // thank you
    {
      INFO << "changing screen to 11 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen11();
      break;
    }
    case 12: // station closed
    {
      INFO << "changing screen to 12 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen12();
      break;
    }
    case 13: // station fault
    {
      INFO << "changing screen to 13 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen13(station_errors_abbrv.at(alarm_code));
      break;
    }
    case 14: // auth declined
    {
      INFO << "changing screen to 14 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen14();
      break;
    }
    case 16: // swipe credit card
    {
      INFO << "changing screen to 16 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen16(user1.account_type);
      break;
    }
    case 17: // wrong activation code
    {
      INFO << "changing screen to 17 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen17();
      break;
    }
    case 18: // wrong access number
    {
      INFO << "changing screen to 18 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen18();
      break;
    }
    case 20: // start screen
    {
      INFO << "changing screen to 20 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen20();
      break;
    }
    case 27: // truck inactive
    {
      INFO << "changing screen to 27 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen27();
      break;
    }
    case 28: // requested volume higher than truck's capacity
    {
      INFO << "changing screen to 28 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen28();
      break;
    }
    case 30: // account inactive
    {
      INFO << "changing screen to 30 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen30();
      break;
    }
    case 31: // bill pay debit account: insufficient balance
    {
      INFO << "changing screen to 31 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen31();
      break;
    }
    case 38: // credit card authorizing
    {
      INFO << "changing screen to 38 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen38();
      break;
    }
    case 41: // swipe prox screen
    {
      INFO << "changing screen to 41 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen41(screen_config.key_fob_used,
                              screen_config.prox_card_used, eport_config.used);
      break;
    }
    case 43: // matrix orbital setup
    {
      INFO << "changing screen to 43 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen43();
      break;
    }
    case 44: // matrix orbital setup - brightness
    {
      INFO << "changing screen to 44 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen44();
      break;
    }
    case 45: // matrix orbital setup - contrast
    {
      INFO << "changing screen to 45 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen45();
      break;
    }
    case 46: // enter access number PIN
    {
      INFO << "changing screen to 46 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen46();
      break;
    }
    case 47: // wrong access number PIN
    {
      INFO << "changing screen to 47 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen47();
      break;
    }
    case 48: // inactive access number
    {
      INFO << "changing screen to 48 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen48();
      break;
    }
    case 49: // credit card timeout
    {
      INFO << "changing screen to 49 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen49();
      break;
    }
    case 50: // add coins
    {
      INFO << "changing screen to 50 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen50(volume_type, money_format(trans1.cash_balance),
                              trans1.requested_volume);
      break;
    }
    case 51: // insufficient station volume
    {
      INFO << "changing screen to 51 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen51(user1.station_vol_limit, volume_type);
      break;
    }
    case 52: // insufficient customer volume
    {
      INFO << "changing screen to 52 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen52(user1.customer_vol_limit, volume_type);
      break;
    }
    case 53: // add cash
    {
      INFO << "changing screen to 53 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen53(volume_type, money_format(trans1.cash_balance),
                              trans1.requested_volume,
                              screen_config.coins_used);
      break;
    }
    case 58: // payment method
    {
      INFO << "changing screen to 58 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen58(payment_type_string);
      break;
    }
    case 59: // auto/manual fill
    {
      INFO << "changing screen to 59 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen59(fill_mode_string);
      break;
    }
    case 60: // nozzle type
    {
      INFO << "changing screen to 60 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen60(nozzle_type_string);
      break;
    }
    case 61: // stop key help
    {
      INFO << "changing screen to 61 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen61();
      break;
    }
    case 62: // enter key help
    {
      INFO << "changing screen to 62 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen62();
      break;
    }
    case 63: // sel key help
    {
      INFO << "changing screen to 63 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen63();
      break;
    }
    case 64: // review help
    {
      INFO << "changing screen to 64 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen64();
      break;
    }
    case 65: // ready help
    {
      INFO << "changing screen to 65 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen65();
      break;
    }
    case 66: // matrix orbital setup - network
    {
      INFO << "changing screen to 66 (" << get_screen_descr(screen) << ")";
      // get network
      try {
        // get network
        netplan_info = _yaml->get_network();
      } catch (int error) {
        ERROR << "error (" << get_screen_descr(screen) << ")";
      }

      // display screen
      _mo_lvk204_25->screen66(
          netplan_info.network_ip, netplan_info.network_subnet,
          netplan_info.network_gateway, netplan_info.network_dns);

      // reset cursor position
      mo_cursor_x = 6; // 1-20
      mo_cursor_y = 1; // 1-4
      break;
    }
    case 67: // please wait
    {
      INFO << "changing screen to 67 (" << get_screen_descr(screen) << ")";
      _mo_lvk204_25->screen67();
      break;
    }
    default: {
      ERROR << "screen unhandled >> screen = " << screen << " ("
            << get_screen_descr(screen) << ")";
      break;
    }
    }
  } catch (int error) {
    ERROR << "error = " << error << "; screen = " << screen << " ("
          << get_screen_descr(screen) << ")";
    events.push(522); // mo_lvk204_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::matrix_display_update_flow(void) // 157
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  int flow_acc_prev = 0;
  std::string flow_acc_str;

  try {
    while (true) {
      switch (screen) {
      case 1 ... 6:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      case 7 ... 8: // dispensing: on/paused
      {
        if (trans1.accumulation != flow_acc_prev) {
          flow_acc_str = std::to_string((int)trans1.accumulation);
          _mo_lvk204_25->call_write_text(15, 3, flow_acc_str);
        }
        flow_acc_prev = trans1.accumulation;

        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
        continue;
      }
      case 9 ... 100:
        INFO << "no action taken >> screen = " << screen << " ("
             << get_screen_descr(screen) << ")";
        break;
      default: {
        ERROR << "screen unhandled >> screen = " << screen << " ("
              << get_screen_descr(screen) << ")";
        break;
      }
      }
      break;
    }
  } catch (int error) {
    ERROR << "error = " << error << "; screen = " << screen << " ("
          << get_screen_descr(screen) << ")";
    events.push(522); // mo_lvk204_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::matrix_display_change_screen_after_delay(void) // 158
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  bool debug = false;

  if (debug) {
    INFO << "screen = " << screen << " (" << get_screen_descr(screen) << ")";
  }

  try {
    switch (screen) {
    case 9: // sale recorded (receipt)
    {
      boost::this_thread::sleep(boost::posix_time::seconds(10));

      if (screen_config.card_swipe_login) {
        screen = 41; // swipe prox screen
      } else {
        screen = 20; // start screen
      }
      matrix_display_change_screens();
      break;
    }
    case 10: // receipt done
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      if (screen_config.card_swipe_login) {
        screen = 41; // swipe prox screen
      } else {
        screen = 20; // start screen
      }
      matrix_display_change_screens();
      break;
    }
    case 11: // thank you
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (station_ok && controller_ok) {
        if (screen_config.card_swipe_login) {
          screen = 41; // swipe prox screen
        } else {
          screen = 20; // start screen
        }
        matrix_display_change_screens();
      }
      break;
    }
    case 14: // auth declined
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      screen = 5; // review purchase
      matrix_display_change_screens();
      break;
    }
    case 18: // wrong access number
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      if (screen_config.card_swipe_login) {
        screen = 41; // swipe prox screen
      } else {
        screen = 1; // enter access number
      }
      matrix_display_change_screens();
      break;
    }
    case 27: // truck inactive
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      if (screen_config.card_swipe_login) {
        screen = 41; // swipe prox screen
      } else {
        screen = 20; // start screen
      }
      matrix_display_change_screens();
      break;
    }
    case 28: // requested volume higher than truck's capacity
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      screen = 4; // enter volume needed
      matrix_display_change_screens();
      break;
    }
    case 29: // requested volume higher than truck account's balance
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      screen = 4; // enter volume needed
      matrix_display_change_screens();
      break;
    }
    case 30: // account inactive
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      if (screen_config.card_swipe_login) {
        screen = 41; // swipe prox screen
      } else {
        screen = 1; // enter access number
      }
      matrix_display_change_screens();
      break;
    }
    case 31: // bill pay debit account: insufficient balance
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      screen = 4; // enter volume needed
      matrix_display_change_screens();
      break;
    }
    case 47: // wrong access number PIN
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      screen = 46; // enter access number PIN
      matrix_display_change_screens();
      break;
    }
    case 48: // inactive access number
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      if (screen_config.card_swipe_login) {
        screen = 41; // swipe prox screen
      } else {
        screen = 1; // enter access number
      }
      matrix_display_change_screens();
      break;
    }
    case 49: // credit card timeout
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) { // station fault
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      screen = 5; // review purchase
      matrix_display_change_screens();
      break;
    }
    case 51 ... 52: // insufficient station volume, insufficient customer volume
    {
      boost::this_thread::sleep(boost::posix_time::seconds(5));
      if (screen == 13) // station fault
      {
        INFO << "do not change screen because the screen is currently 13";
        break;
      }
      if (manual_stop_used) {
        // logout, no volume left
        if (screen_config.card_swipe_login) {
          screen = 41; // swipe prox screen
        } else {
          screen = 20; // start screen
        }
      } else {
        screen = 4; // enter volume needed
      }
      matrix_display_change_screens();
      break;
    }
    default: {
      ERROR << "screen unhandled >> screen = " << screen << " ("
            << get_screen_descr(screen) << ")";
      break;
    }
    }
  } catch (int error) {
    ERROR << "error = " << error << "; screen = " << screen << " ("
          << get_screen_descr(screen) << ")";
    events.push(522); // mo_lvk204_error
    return;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}
#endif

// Ethernet Socket
#ifdef ETH_SOCKET_USED
void portalogic::check_eth_socket_events(void) // 161
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  int seq_event = 0;

  try {
    while (true) {
      if (_eth_socket->seq_events.pop(seq_event)) {
        INFO << "_eth_socket >> seq_event = " << seq_event;
        seq_events.push(seq_event);
      }
      boost::this_thread::yield();
      boost::this_thread::sleep(boost::posix_time::milliseconds(100));
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

void portalogic::check_eth_socket_keep_alive(void) // 162
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  std::string write_data;

  try {
    while (true) {
      // initial delay after connection is made
      boost::this_thread::sleep(boost::posix_time::seconds(5));

      if (eth_socket_config.use_keep_alive) {
        // reset keep alive
        _eth_socket->keep_alive_rec = false;

        // write keep alive
        write_data = "KEEPALIVE\n"; // keep alive
        _eth_socket->write_data(write_data);

        // wait for response
        boost::this_thread::sleep(boost::posix_time::seconds(5));

        // check keep alive status
        if (!_eth_socket->keep_alive_rec) {
          ERROR << "ethernet socket keep alive not received";
          events.push(556); // eth_socket_error
          return;
        }
      } else {
        if (!test_connection(eth_socket_config.host, 3)) {
          ERROR << "cannot ping card reader";
          events.push(556); // eth_socket_error
          break;
        } else if (!_eth_socket->check_socket_status()) {
          ERROR << "socket error";
          events.push(556); // eth_socket_error
          break;
        }
      }

      // sleep
      boost::this_thread::sleep(
          boost::posix_time::seconds(eth_socket_config.keep_alive_interval));
    }
  } catch (int error) {
    ERROR << "error = " << error;
    events.push(556); // eth_socket_error
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}
#endif

// Websocket
#ifdef WEB_SOCKET_USED
void portalogic::check_websocket_events(void) // 166
{
  INFO << "thread started >> thread ID = " << boost::this_thread::get_id();

  int event = 0, seq_event = 0, new_screen = 0;

  try {
    while (true) {
      if (_web_socket->events.pop(event)) {
        INFO << "_web_socket >> event = " << event;
        events.push(event);
      }
      if (_web_socket->seq_events.pop(seq_event)) {
        INFO << "_web_socket >> seq_event = " << seq_event;
        seq_events.push(seq_event);
      }
      if (_web_socket->current_screen.pop(new_screen)) {
        screen = new_screen;
        INFO << "_web_socket >> new_screen = " << new_screen;
      }
      boost::this_thread::yield();
      boost::this_thread::sleep(boost::posix_time::milliseconds(100));
    }
  } catch (int error) {
    ERROR << "error = " << error;
    events.push(566); // websocket_error
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what()
          << "; thread ID = " << boost::this_thread::get_id();
    std::string error = e.what(), function = __FUNCTION__;
    insert_alarm_history(2, function + " >> " + error,
                         "Contact EleMech about this bug.");
    return;
  } catch (boost::thread_interrupted) {
    INFO << "interrupted >> thread ID = " << boost::this_thread::get_id();
    return;
  }

  INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

  return;
}

#endif

/* Saved Code
****************************************************************************************************************************************
void portalogic:: (void) {	//
        INFO << "thread started >> thread ID = " <<
boost::this_thread::get_id();

        try {

        }
        catch (const std::exception &e) {
                ERROR << "e.what() = " << e.what() << "; thread ID = " <<
boost::this_thread::get_id(); std::string error = e.what(), function =
__FUNCTION__; insert_alarm_history(2, function + " >> " + error, "Contact
EleMech about this bug."); return;
        }
        catch (boost::thread_interrupted) {
                INFO << "interrupted >> thread ID = " <<
boost::this_thread::get_id(); return;
        }

        INFO << "thread ended >> thread ID = " << boost::this_thread::get_id();

        return;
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
                                ERROR << "command unhandled >> command = " <<
command; break;
                        }
                }
****************************************************************************************************************************************
*/