# Portalogic Back End Changelog

## 9.63.0 (12/13/2023) - PAL9094 - Orange county, CA

- `main.hpp` version 10.4.2
  - update ethernet socket code to work with `KEEPALIVE` in TagMaster XT-5
  - add `eth_socket_config.keep_alive_interval`
- `portalogic.py` version 2.5.1
  - add `eth_socket.keep_alive_interval`

## 9.63.0 (12/05/2023) - ELE5721 - Burns, WY

- `main.hpp` version 10.4.1
  - *Bug*: in file `events.cpp` function `webrelay_read_status`, use `latch2` for `webrelay_config.mcp_used` (would unlatch every read)

## 9.63.0 (11/29/2023) - PAL9461 - Roma, TX

- `main.hpp` version 10.4.0
  - allow inserting of cash and coins at the same time
  - add new event `webrelay_read_input_5` #75 to read coin pulses on remote X-410

## 9.62.2 (10/27/2023)

- `portalogic_sp.sql` version 1.18.4
  - *Bug*: in stored procedures `InsertWasteWithTruck`, `InsertWaterWithAccessCode`, `InsertWasteWithManifest`, the value in table `ReceiptNumber` was not being incremented

## 9.62.1 (10/11/2023) - PAL9222 - Wausau, WI - third decimal place in Amount is not rounding up

- `portalogic_sp.sql` version 1.18.3
  - in stored procedures `InsertWasteWithTruck`, `InsertWaterWithAccessCode`, `InsertWasteWithManifest`
    - do not floor `mAmount` and set its type to `decimal(12,4)`
  - remove obsolete stored procedures `InsertWasteWithAccessCode`, `InsertWaterWithTruck`, `InsertWaterWithAccount`
- `main.hpp` version 10.3.1
  - remove obsolete stored procedures `InsertWasteWithAccessCode`, `InsertWaterWithTruck`, `InsertWaterWithAccount`, `RegisterAccount`
  - in `mysql_db` class, remove obsolete functions `getReports`, `ValidateTruck`, `custom_truck_receipt`
  - remove obsolete `STORM` code

## 9.62.0 (9/13/2023) - PAL9106 – Welland, ON

- `main.hpp` version 10.3.0
  - *Bug*: if `printer_config.used` is `false`, do not allow the STOP button (`seq_events` #28) to change from the sale recorded screen (#9).  If they do, and get to the dispensing screen (#7) within 10 seconds, the screen will change to the home screen (#20) with the valve still open and no way to stop it

## 9.61.14 (9/12/2023) - HBR9268 - Caldwell, ID

- `main.hpp` version 10.2.9
  - in file `plctag.cpp`, function `plctag`, allow `multi_station_plc_used` for `plc_prot`: `PROT_AB_MLGX800` or `PROT_AB_LGX`

## 9.61.13 (8/24/2023)

- `pal_start.sh` version 1.50.4
  - add new flags to `google-chrome`: `--suppress-message-center-popups --block-new-web-contents --no-default-browser-check`

## 9.61.12 (8/8/2023) - ELEMISC1 - Wisconsin trade show FS-10

- `portalogic.py` version 2.5.0
  - add `get_last_order`
- `pal_start.sh` version 1.50.3
  - use `unclutter` to hide mouse
  - remove `xdotool` to move mouse

## 9.61.11 (7/25/2023)

- `support.sh` version 1.3.1
  - also create `.code-workspace` file with Job Number in name, and ZIP it

## 9.61.10 (7/10/2023) - PAL9094 - Orange county, CA - shop testing

- `main.hpp` version 10.2.8
  - for all calls to `_libmodbus->write_floats1` for Modbus PLC code, use `little_endianness` = `false` for correct writing in Ubuntu 22
  - add `CONTR_ENABLE_BYPASS_MODE` and `CONTR_DISABLE_BYPASS_MODE` websocket events (sequence events #44 and #45)
- `pal_start.sh` version 1.50.2
  - add `modprobe advantechwdt` for watchdog (`modprobe acquirewdt` no longer works on OnLogic for some reason)

## 9.61.9 (6/13/2023) - PAL9323 - Bella Vista, AR

- `main.hpp` version 10.2.7
  - *Bug*: move `eport_trans_num` and `cc_last_4` to `Transaction` structure
    - when receipt would print, `trans1_local` would not have `eport_trans_num` because it was reset
  - in file `events.cpp` function `print_receipt_trans1`, remove wait for `eport_trans_num` since it should already have been received
  - reduce repetitive logging from ePort

## 9.61.8 (6/12/2023) - PAL9302 - Lake in the Hills, IL

- `pal_start.sh` version 1.50.1
  - add `--ignore-certificate-errors --ignore-ssl-errors` for `google-chrome` command

## 9.61.7 (5/31/2023) - PAL9094 - Orange County, CA

- `portalogic_tables.sql` version 1.1.3
  - in table `Parameters` set #124 to "Inspection Period"
  - in table `StationConfig`, add rows #65-66 for `tankFlushScreenUsed`, `checkBlackListUsed`
  - in table `LookUpInt` add `clearSamplerBottlesCode`
  - create table `BlackList`
- `main.hpp` version 10.2.6
  - *Bug* in file `events.cpp` function `eport_process_transaction`, while waiting for `s_ePort_trans_id`, also check for `s_ePort_auth_decl` in case of a CRC error
    - From: PAL9088 - Fulton County, OH
  - in file `config.yaml` property `general`, add `black_list_removal_delay`, `black_list_removal_delay_used`
  - in file `mysql_db.cpp` add function `insertBlackListRecord`
  - add `tank-flush` (#142) and `countdown` (#143) screens
- `portalogic.py` version 2.4.7
  - in `get_config`, add `black_list_used`, `black_list_removal_delay`, `black_list_removal_delay_used`
  - add `get_black_list`, `delete_black_list_record`, `check_black_list`
- add `black_list.py`
- `logging.sh` version 1.8.1
  - log temperature of each CPU: use `sensors` with `-j` (JSON) option in conjunction with `jq` (command line JSON parser)

## 9.61.6 (5/18/2023) - PAL9159 - Valley, AL

- `main.hpp` version 10.2.5
  - add Allen Bradley tag #14 (ebox faulted) to be used in function `ab_plc_update_station_status` (event #94)

## 9.61.5 (5/9/2023) - ELE5738 - Anne Arundel, MD

- `portalogic_tables.sql` version 1.1.2
  - in table `StationConfig`, add row #60-64 for `enterSpare1ScreenUsed`, `enterSpare2ScreenUsed`, `enterSpare3ScreenUsed`, `enterSpare4ScreenUsed`, `enterSpare5ScreenUsed`
- `portalogic.py` version 2.4.6
  - add `enterSpare1ScreenUsed`, `enterSpare2ScreenUsed`, `enterSpare3ScreenUsed`, `enterSpare4ScreenUsed`, `enterSpare5ScreenUsed` to `SaveStartupInfo`
- `main.hpp` version 10.2.4
  - account for new screens 137-141 (enter spares 1-5)
  - `Transaction` structure
    - remove `sample_bottle` (use `spare4` instead)
    - change spares 1-10 from `int` to `float` to handle 10 digit or higher numbers

## 9.61.4 (5/8/2023) - PAL9243 - Hurricane Services LLC, WY

- `main.hpp` version 10.2.3
  - in file `main.cpp` add function `get_screen_descr` and use throughout code (for log reading)

## 9.61.3 (5/8/2023) - credit card PIN login - PAL9096 - Ukiah, CA

- `main.hpp` version 10.2.2
  - in file `yaml.hpp`, `Eport_config` structure, add `enter_PIN_used`
  - in file `yaml.cpp` function `get_config`, add `enter_PIN_used` to `eport_config`
  - in file `config.yaml` add `enter_PIN_used` to `eport`
  - in file `events_sequence.cpp`function `sequence_of_operation`, handle `eport_config.enter_PIN_used`
  - remove calls to `GetBalance`, replace with `GetBalanceAccessCode`
- `portalogic_sp.sql` version 1.18.2
  - remove obsolete stored procedure `GetBalance` (call `GetBalanceAccessCode` instead)
- `portalogic.py` version 2.4.5
  - in `validate_account`, call `GetBalanceAccessCode`
  - in `get_config`, add `enter_PIN_used` to `eport`

## 9.61.2 (5/3/2023)

- `main.hpp` version 10.2.1
  - in file `events.cpp` function `matrix_display_change_screens`, log screen number's description (for easier log reading)

## 9.61.1 (5/1/2023) - PAL9090 - Wheeling, WV

- `portalogic_sp.sql` version 1.18.1
  - *Bug*: update `InsertWaterWithAccessCode` to allow Bill per 1,000/100 for Credit Card Customer `999999`

## 9.61.0 (4/5/2023)

- `main.hpp` version 10.2.0
  - update the `tg2460` class to get the status of the printer
  - remove the `libCeSmLm.so` library and `tg2460_status` header files
  - add `conn_lost_timeout` to `Printer_config`
  - in file `events.cpp` functions `print_receipt_trans1` and `print_receipt_trans2`, copy user and transaction, then clear them; in case the printer code hangs, preventing another login
- `portalogic.py` version 2.4.4
  - add `printer.conn_lost_timeout`
- `config.yaml` add `printer.conn_lost_timeout`

## 9.60.7 (3/7/2023)

- `main.hpp` version 10.1.6
  - add "please wait" screen for matrix orbital to show after selecting reboot or shutdown from the admin screen

## 9.60.6 (3/2/2023) - PAL9222 - Wausau, WI

- `portalogic_tables.sql` version 1.1.1
  - in table `StationConfig`, add row #25 for `autoFlowEnd`
- `portalogic.py` version 2.4.3
  - update `models.py` class `SaveStartupInfo` with `autoFlowEnd`
  - in `get_startup_info` also return `tankFlushTime`
- `main.hpp` version 10.1.5
  - *Bug*: in file `events.cpp` function `ab_plc_start_trans1`, if `station_type` is `DUMP` and `flow_acc_equals_requested_volume` is `true`, then write `requested_volume` to PLC, not `truck_capacity`

## 9.60.5 (2/14/2023)

- `main.hpp` version 10.1.4
  - in file `yaml.cpp` functions `get_network` and `set_network`, update code to work with `eth0` and `eth1`

## 9.60.4 (1/30/2023) - ELE5350 - Pima County, AZ

- `portalogic.py` version 2.4.2
  - add POST request `getProductType`

## 9.60.3 (1/25/2023) - PAL9137 - Spokane, WA - first use of new OnLogic PC

- `portalogic.py` version 2.4.1
  - add `macaddress` and `set-name` to ethernet interfaces
- `main.hpp` version 10.1.3
  - in file `events_sequence.cpp` function `sequence_of_operation` sequence event 15 & 16, add `reboot` and `shutdown` commands

## 9.60.2 (1/19/2023) - EVC8365 - Altoona, PA - site testing

- `main.hpp` version 10.1.2
  - in `web_socket.cpp` function `on_message`, add event `print_last_truck_receipt`
  - in `events.cpp` add new function `print_last_truck_receipt` (#42)
- `portalogic_tables.sql` version 1.1.0
  - in table `StationConfig`, add row #59 for `homeScreenStartPrintUsed`

## 10.1.1 (11/8/2022) - PAL8742 - New Town, ND

- `main.hpp` version 10.1.1
  - *Bug*: in file `tg2460.cpp` public print functions, call `GetPrinterStatus` to make sure the printer is online before printing and possibly getting stuck

## 10.12 (11/4/2022) - PAL9034 - Hickory, NC

- `main.hpp` version 10.74
  - *Bug* in file `events.cpp` function `update_from_app`, `exe_controller_command(CONTR_WRITE_DB_PARAMS)` was not being called if `plc_config.used` was `false` but `modbus_plc_config.used` was `true`
  - in class `plctag`, update `cpu` in function `create_tag` to use the preferred library names
- `portalogic.py` version 2.4
  - add GET request `link_bridge` for linux-kiosk-admin
- `pal_start.sh` version 1.50
  - call OpenKiosk from debian package

## 10.11 (10/26/2022)

- `pal_start.sh` version 1.49
  - update google chrome start code

## 10.10 (10/4/2022) - PAL9055 - Syracuse City, UT

- `vpn_start.sh` version 1.09
  - do not try to use openvpn service for `aws_client.conf`

## 10.9 (9/26/2022) - HBR8803 - Lexington, KY

- `portalogic_tables.sql` version 1.29
  - in table `StationFaultLookup` add #41-44: Grease Skimmer Fault, Grease Screw Fault, Grease Pump Fault, Tank Screw Fault

## 10.8 (9/12/2022) - MSE9015 - Vineland Growers, ON

- `main.hpp` version 10.73
  - *Bug*: in file `events_error.cpp`, do not call `reset_usb_device_hardware` if the pointer is not defined yet (causes seg fault)
  - change `input_3_alarm_used` to `input_4_alarm_used`
  - add `input_4_alarm_name`
- `portalogic.py` version 2.3
  - change `input_3_alarm_used` to `input_4_alarm_used`
  - add `input_4_alarm_name`

## 10.7 (9/6/2022) - "PAL6756 - Lowell, MA" and "PAL8996 - Hickory, NC"

- `portalogic_sp.sql` version 1.18
  - in `GetPrintOrder`, use `limit 1` for all `select` statements to avoid this error `result consisted of more than one row Error 1172`
- `portalogic.py` version 2.2
  - add `keypad.type` and `prox_card.type` for VID:PID selection
- `main.hpp` version 10.72
  - in file `yaml.cpp` function `get_config`
    - add `keypad_type` to set `keypad_config.vid` and `keypad_config.pid`
    - add `prox_card_type` to set `prox_card_config.vid` and `prox_card_config.pid`
  - in file `events_sequence.cpp` function `sequence_of_operation` reduce unnecessary logging
- `pal_start.sh` version 1.48
  - *Bug*: start REST service from this script instead of through `@reboot pm2 resurrect` in root crontab (this was also starting the `portalogic` EXE immediately on boot causing errors)

## 10.6 (8/30/2022) - R11115 - EVC7292 - Niskayuna, NY

- `portalogic.py` version 2.1
  - *Bug*: `getProductTypes_byAccessCode` was looking for `access_code` instead of `access_number`

## 10.5 (8/25/2022) - R11070 - PAL6756 - Lowell, MA

- test and fix issues with `portalogic.py` using FastAPI

## 10.4 (8/23/2022) - PAL8310 - Haines Borough, AK

- `main.hpp` version 10.71
  - *Bug*: `sim_flow_timer` sometimes does not reset when `start()` is called on it, add additional logic to make sure it is reset and stopped properly

## 10.3 (8/8/2022) - PAL7272 - Occidental County, CA - R9372

- `main.hpp` version 10.70
  - *Bug*: file `main.cpp` function `check_user_screen`, could not stay on change network screen if there was a fault
- `portalogic.py` version 2.0
  - replace `web.py` with `FastAPI`
  - return JSON from requests, not JSON converted to a string
  - change GET requests with a body into POST requests
  - add `check_alive`
- `pal_start.sh` version 1.47
  - remove unused `scada_viewer_used`
  - call `check_alive` to see if webservice is up, and change `curl` options to work with FastAPI
  - run C++ executable using pm2, not gnome-terminal
- `support.sh` version 1.3
  - updates to work with new "Download Portalogic Log Files" button on linux-kiosk-admin

## 10.2 (7/29/2022) - PAPAL6947 - Johnson County, KS

- add `check_rest.sh` to `crontab` folder
  - runs `pkill python3` if `http://localhost:8080/get_startup_info` cannot be reached

## 10.1 (6/28/2022) - PAL8877 - Gillette, WY

- `main.hpp` version 10.69
  - add `debug` to `ping` class and hide logging unless it is `true`
  - in file `eth_socket.cpp` function `check_socket_status` only log if `debug` is `true`
  - if file `events.cpp` function `check_eth_socket_keep_alive` add logic to ping card reader and check socket status instead of writing `KEEPALIVE` and waiting for a response (XT-5 does not have keepalive option)
    - `config.yaml` add `eth_socket.use_keep_alive`

## 10.0 (6/13/2022) - PAL8924 - Pataskala, OH

- **OS Update:** Update OS to Ubuntu 22.04 LTS from 20.04 LTS
- `logging.sh` version 1.8
  - get gateway from `ip route` command, not netplan gateway4
  - add `uptime` column(s)
- `portalogic.py` version 1.31
  - `gateway4` is obsolete in netplan, change code to use `routes[0].via`
  - remove obsolete function `change_interfaces1`
- `main.hpp` version 10.68
  - `gateway4` is obsolete in netplan, change code to use `routes[0].via`
  - in class `libmodbus` function `read_floats1`, remove parameter `little_endianness` and change byte order from `dcba` to `abcd`
    - new OS requires different modbus byte order for some reason?
  - `xprintidle` command no longer works in shell, remove this code from function `inactivity_logoff` in file `events_other.cpp`
- `Makefile` version 1.21
  - add `DBOOST_BIND_GLOBAL_PLACEHOLDERS` to `CFLAGS` and `LIBS`
    - avoids this compile warning: `The practice of declaring the Bind placeholders (_1, _2, ...) in the global namespace is deprecated`
- `pal_start.sh` version 1.46
  - start touchscreen driver with `systemctl start eGTouchD`

## 9.101 (6/3/2022) - PAL8868 - Addison, IL

- `main.hpp` version 10.67
  - *Bug*: in file `main.cpp` function `update_system_status`, add a condition for WebRelay UPS used and UPS AC not OK to set `station_ok` to `false`
    - if UPS AC OK was lost, it would not remain on the fault screen

## 9.100 (5/26/2022) - Tiffin, IA - R10925

- `main.hpp` version 10.66
  - *Bug*: in file `events_other.cpp` function `check_no_flow_logoff`, add `switch` for screen (it was not being stopped before when the transaction ended)

## 9.99 (5/24/2022) - ELE5938 - Naperville, IL

- `main.hpp` version 10.65
  - in file `main.cpp` function `check_user_screen`, handle alarm true/cleared for matrix orbital screens

## 9.98 (5/19/2022)

- `pal_start.sh` version 1.45
  - if `kiosk_app_used` is `true`, also remove this directory `/home/elemech/.cache/mdg` before starting OpenKiosk

## 9.97 (5/5/2022) - PAL6908 - Manhattan, KS (R10878)

- `main.hpp` version 10.64
  - test code with touchscreen and x301 WebRelay
  - remove events `flow_paused` and `restart_flow` and sequence event #4 (Node App: flow paused)
  - add event `water_stop_pressed`

## 9.96 (4/25/2022) - PAL8877 - Gillette, WY

- `main.hpp` version 10.63
  - update Modbus PLC code with new SCADA
  - rename `modbus_plc_read_status` with `modbus_plc_read_controller_ok`
  - remove obsolete function `modbus_plc_clear_latched_alarms`

## 9.95 (4/21/2022)

- `portalogic.py` version 1.30
  - update function `submit_station` to not set `timezoneUTC` in MySQL config file
    - setting the timezone causes `select now();` to return date an hour behind during daylight savings time, use system time instead by not setting the parameter at all

## 9.94 (4/8/2022) - PAL8842 - Garden City, KS

- `portalogic_sp.sql` version 1.17
  - remove stored procedure `GetLatestOrder`
    - eventually the balance returned reaches negative 111+ million and causes errors
  - replace `decimal(12,4)` with `decimal(65,4)` to hold higher values
- `main.hpp` version 10.62
  - `mysql_db.cpp`
    - remove return values from `InsertWaterWithAccount`, `InsertWaterWithAccessCode`, `InsertWaterWithTruck`, `InsertWasteWithManifest`, `InsertWasteWithTruck`, `InsertWasteWithAccessCode`

## 9.93 (4/6/2022) - EVC8551 - Georgetown, KY

- `portalogic_tables.sql` version 1.28
  - in table `StationFaultLookup` add alarm `Conveyor Fault` #40

## 9.92 (3/30/2022) - PAL8856 - Western Grease Recycling LLC, ID

- `vpn_start.sh` version 1.08
  - remove `bridge_used`
  - by default, create bridge and/or add `tap0` to it and set promiscuous mode

## 9.91 (3/18/2022)

- **Version Change**: Portalogic 6.3.0.0
- `portalogic_sp.sql` version 1.15
  - in `UpdateOrInsertTruck`, remove obsolete parameter `8_CardNumber`
  - remove obsolete stored procedures: `UpdateOrInsertIntendedUse`, `InsertWaterWithCustomer`
- `portalogic_tables.sql` version 1.27
  - in table `Truck`, remove obsolete column `CardNumber`
  - remove obsolete tables: `ProxCard`, `EmailSent`, `EmailSetup`, `PanelStatus`, `IntendedUse`, `Alarm`, `LookupFloat`
- `main.hpp` version 10.61
  - `mysql_db.cpp`
    - remove obsolete function `InsertWaterWithCustomer`

## 9.90 (3/15/2022) - PAL6756 - Lowell, MA

- `pal_start.sh` version 1.44
  - add check every minute to make sure chrome is running before exiting script
  - add `--password-store=basic` to chrome startup options

## 9.89 (3/11/2022) - PAL8742 - New Town, ND (startup by EleMech)

- `main.hpp` version 10.60
  - file `events_sequence.cpp`
    - function `check_task` (prevent MySQL query errors)
      - only query first row of table `Task`
      - repeat query every 5 seconds instead of 1 second
    - function `sequence_of_operation`
      - allow going to admin page from station fault screen (#13)
  - *Bug*: file `yaml.cpp` function `apply_network`, command should be `netplan apply`, not `yaml apply`
- `portalogic_tables.sql` version 1.26
  - table `Task`
    - remove unused row inserts
    - remove unused columns

## 9.88 (2/21/2022) - PAL8820 - Valparaiso, IN (station 2 for PAL8530)

- `portalogic_sp.sql` version 1.14
  - stored procedure `InsertWaterWithAccessCode`
    - if `8_CashPayment` is `true` then make `5_spare5` equal to 1 (`open_2nd_valve` repurposed for cash yes/no)
    - if `8_CashPayment` is `false` but `1_Codes` is `999999`, calculate amount from `2_VolumeRequested` and not from `3_Volume`
- `main.hpp` version 10.59
  - when a credit card is authorized, do not go to dispensing screen until the transacation has been processed (in case of errors)

## 9.87 (2/8/2022) - PAL8755 - Watkins, CO

- `main.hpp` version 10.58
  - in file `events.cpp` function `webrelay_close_trans`, read flow again to get an accurate count in case of errors
  - *Bug*: in file `events_error.cpp` function `mysql_error`, push event #999 `check_task`, else it will not be running after error recovery

## 9.86 (2/4/2022) - PAL8798 - Napa, CA

- `main.hpp` version 10.57
  - add `multi_station_plc_second` to `config.yaml`

## 9.85 (1/24/2022) - HBR4282 - Niagara, ON

- `portalogic_tables.sql` version 1.25
  - in table `StationConfig` add `enterWgPickupScreenUsed`, `wgPickupVolumeUsed`, `allowedCustomersWgUsed`
- `portalogic.py` version 1.29
  - add `get_wgn` (without allowed customers filtering)

## 9.84 (1/20/2022)

- `portalogic.py` version 1.28
  - add `download_config_yaml` and `download_station_config_insert`
- `pal_start.sh` version 1.43
  - if `kiosk_app_used` call `/usr/bin/eGTouchD`, do not call this from crontab

## 9.83 (1/19/2022) - PAL8685 - Shorewood, IL

- `portalogic.py` version 1.27
  - update function `submit_station` to set `timezoneUTC` in MySQL config file (updating it via SQL query does not work for some reason)
  - remove `region` / `endregion` inside functions now that VSC supports folding them on its own

## 9.82 (1/18/2022) - PAL8694 - Edinburgh, IN

- `main.hpp` version 10.56
  - change `Transaction No.` to `Trans No.` on receipt (it is too long, overflowing the number to the next line, which looks bad)

## 9.81 (1/7/2022)

- `main.hpp` version 10.55
  - add `adv_debug` to constructor in class `mo_lvk204_25`

## 9.80 (1/4/2022) - PAL8742 - New Town, ND

- `main.hpp` version 10.54
  - *Bug*: in file `events.cpp` functions `ab_plc_close_trans1` and `ab_plc_close_trans2`, insert order with `trans1.alarm` / `trans2.alarm` instead of `alarm_code` (was not getting PLC alarms)

## 9.79 (12/20/2021) - PAL6756 - Lowell, MA (6.2.0.4 Upgrade)

- `portalogic.py` version 1.26
  - add `get_wgn_by_allowed_customers`, `update_fog`
  - change log file name to `portalogic_rest.log`
- `portalogic_tables.sql` version 1.24
  - in table `StationConfig` add `selectSingleWasteGenScreenUsed`, `confirmSingleWasteGenScreenUsed`
- `pal_start.sh` version 1.42
  - update app start for Google Chrome

## 9.78 (12/13/2021) - PAL8749 - Watertown, NY

- `main.hpp` version 10.53
  - set `trans1.in_progress` to `true` in `exe_controller_command` for `CONTR_START_TRANS_1`
  - *Bug*: `check_station_status` was not being called

## 9.78 (12/13/2021) - PAL8674 - Barnstable, MA

- `main.hpp` version 10.52
  - add `initial_nozzle_type_num` to `Screen_config`
- `portalogic_sp.sql`
  - for all stored procedures, add `FillPointNum` for insertion into the table `Orders`
- remove unused python files in `rest` directory

## 9.77 (12/13/2021) - PAL8742 - New Town, ND

- **Version Change**: Portalogic 6.2.0.4
- `portalogic_tables.sql` version 1.23
  - in table `StationConfig` add rows for `showSpanishTextUsed`, `selectLanguageScreenUsed`, `keypadUsed`, `enterSpare12ScreenUsed`, `enterSpare13ScreenUsed`, `enterSpare14ScreenUsed`, `confirmDispensingScreenUsed`
  - in table `Truck` add column `Spare1`
  - in table `Orders` add columns `Spare11` to `Spare20`, `FillPointNum`
  - stored procedure `InsertWaterWithAccessCode`
    - add `Spare12`, `Spare13`, `Spare14`, `FillPointNum`
    - insert into Orders table with `TruckNumber` (if it exists)
  - in stored procedure `spsPrintOrder` add fill point number as a parameter
- `portalogic.py` version 1.25
  - in function `validate_account` return `truck_spare1`
- `main.hpp` version 10.51
  - remove obosolete `GetCustomerInfo` `GetTruckInfo`
  - add `spare12`, `spare13`, `spare14` to `trans_started_data` structure
  - handle new screens 133-136
  - in `mysql_db` class, function `InsertWaterWithAccessCode` add `Spare12`, `Spare13`, `Spare14`
  - seperate user/transaction sequence events into their own number

## 9.76 (11/30/2021) - PAL8588 - Sedron, WA

- `main.hpp` version 10.50
  - *Bug*: in file `events.cpp` function `update_from_app`, do not get `printer_config.num_receipts` from the `LookUpInt` table anymore, it comes from `config.yaml` now

## 9.75 (11/16/2021) - HBR8351 - Orleans, MA

- `portalogic_tables.sql` version 1.23
  - table `StationFaultLookup` add alarms `Grit Collector Fault` #38 and `Grit Discharge Fault` #39
- `portalogic.py` version 1.24
  - *Bug*: in function `get_startup_info` remove duplicate MySQL database connection

## 9.74 (11/9/2021)

- `portalogic.py` version 1.23
  - allow setting a Time Server Address in `network`
  - add get/set commands for date/time in `commands`
  - `config`
    - add more settings: timezone, hostname, station ID, unit, print lines
    - *Bug*: station type was not being saved

## 9.73 (10/29/2021) - ELE4863 - La Conner, WA

- `main.hpp` version 10.49
  - **Major**: get configuration from `config.yaml`
  - update `tg2460` (printer) and `sampler` class to use refactored code and `unique_ptr` in portalogic
  - use `struct` for general configuration
  - add event `sampler_error`
  - remove obsolete `custom_truck_receipt_used`, `default_waste_type`, `TOUCHSCREEN_USED`, `plc_config.ab_used`
  - rename `netplan` class and files to `yaml`
  - create `modbus_plc_config` to replace `plc_config.modbus_used`
  - *Bug*: in file `main.cpp` function `int main`, `watchdog_in_use` was `false` until about August 2020, set to `true`
  - in file `events.cpp` function `webrelay_read_status` treat input 4 as MCP
- `Makefile` version 1.20
  - add C++ preprocessor defines based on configuration
  - include `Config.mk` for setup of code used
- `portalogic.py` version 1.22
  - add `get_config`, `submit_config`, `save_startup_info`
- `pal_start.sh` version 1.41
  - import config from `config.yaml`
  - do not use `xrandr`
- create file `StationConfigInsert.sql`

## 9.72 (10/26/2021) - PAL8711 - West Plains, MO

- `main.hpp` version 10.48
  - move webrelay configuration variables inside `modbus_config` structure

## 9.71 (10/26/2021)

- `pal_start.sh` version 1.40
  - remove sleep after checking if `apache2` is running
  - add check to see if `http://localhost/pal/index.html` is up before starting OpenKiosk
  - remove OpenKiosk cache before starting it: `rm -r /home/elemech/.mdg/openkiosk`

## 9.70 (10/26/2021) - MSE7042 - East Gwillimbury, ONT

- `main.hpp` version 10.47
  - add `modbus_config.mcp_used`

## 9.69 (10/20/2021) - EVC8631 - Gunnison, CO

- `pal_start.sh` version 1.39
  - add five second sleep after `apache2` is running to avoid "Page Not Found" issues with `OpenKiosk`

## 9.68 (10/18/2021) - PAL8712 - Marshfield, WI

- `main.hpp` version 10.46
  - *Bug*: inactivity logoff was not working because `websocket_config.used` was `true`, but a touchscreen was not being used (`node_app_used` = `false`)

## 9.67 (10/15/2021) - MSE8701 - Glencoe, ON

- `main.hpp` version 10.45
  - in file `main.cpp` function `exe_controller_command`
  - set `trans1.in_progress` to `true` in `CONTR_START_FLOW` case
  - check for `s_webrelay_modbus_error` in `CONTR_CLOSE_TRANS` case

## 9.66 (10/12/2021) - PAL8725 - Screenco, ID

- `main.hpp` version 10.44
  - only use `netplan` when `MATRIX_DISPLAY_USED`
  - define `node_app_used` based on `TOUCHSCREEN_USED`
- `pal_start.sh` version 1.38
  - add some logging to `network` and `apache2` checks

## 9.65 (9/28/2021)

- `remove_old_files.sh` version 1.01
  - remove any files in `/tmp` larger than 100 MB
- `pal_start.sh` version 1.37
  - add check to make sure `apache2` is running if `kiosk_app_used` is `true`
- `main.hpp` version 10.43
  - change the variable type of flow accumulation from `float` to `int` because `Volume` in SQL is retrieved without decimals
  - add screen `66` (matrix orbital setup network screen)
  - add `TOUCHSCREEN_USED` and `ifdef` in `events_sequence.cpp` to reduce long compile times
- `Makefile` version 1.19
  - add reference to build `netplan.cpp`
  - add static library `yaml-cpp`

## 9.64 (9/27/2021) - EVC8570 - Schuylkill County, PA

- `main.hpp` version 10.42
  - prevent duplicate orders from PLC faults

## 9.63 (9/20/2021) - HBR6416 - Mobile, AL

- `main.hpp` version 10.41
  - *Bug*: when the screen is `116` (hardware fault) but `station_ok` and `controller_ok` are true, push `seq_events` #35 (alarm cleared) until the screen changes
- `portalogic_tables.sql` version 1.22
  - in table `StationConfig`
    - add column: `rfidCardsUsed`

## 9.62 (9/15/2021) - MSE8595 - Crowsnest Pass, AB

- `main.hpp` version 10.40
  - *Bug*: when an Allen-Bradley PLC is used, handle it not being connected in the `portalogic` constructor without segmentation faulting

## 9.61 (9/9/2021)

- `pal_start.sh` version 1.36
  - change `openkiosk` to `OpenKiosk` (OpenKiosk version updated from `68.3.0` to `91.1.0`)
  - Chesen keypad VID:PID changed, so remove that check to avoid issues

## 9.60 (8/30/2021) - EVC8365 - Altoona, PA

- **Version Change**: Portalogic 6.2.0.3
- `main.hpp` version 10.39
  - remove obsolete functions `get_keys_from_keypad`, `clear_keypad`, `print_report`, `get_printer_status_loop`
  - add code to print an order receipt at the station from Portalogic via websockets (event = `print_order_receipt`)
  - get `station_type` from `LocalPLC`, add `enum StationTypes`
- `portalogic_sp.sql` version 1.12
  - add `Spare5` to `InsertWasteWithTruck`
  - update `spiScaleDumpRecords` to accept `Spare9`
  - `spiScaleRecords`
    - insert record with 0 for the `Closed` column
    - add parameter `ProductTypeID`
  - create stored procedure `spiScaleOpenRecords`
- `portalogic_tables.sql` version 1.21
  - add column `Spare9` to table `ScaleDumpRecords`
  - add column `Closed` to table `ScaleRecords`
  - create table `ScaleOpenRecords`
- `portalogic.py` version 1.21
  - in `get_startup_info` return `StationType` from table `LocalPLC`
  - create GET functions `checkOpenScaleRecords` and `checkScaleOpenRecords`
  - remove obsolete utlity functions, only use `mysql.connector`

## 9.59 (8/18/2021) - EVC8518 - City of Oneida, NY

- `main.hpp` version 10.38
  - in file `web_socket.cpp` function `send_event`, log `event`

## 9.58 (8/14/2021) - PAL8611 - Heber, UT

- `portalogic_sp.sql` version 1.11
  - *Bug*: in stored procedure `GetBalance` if credit card customer (999999) was trying to login, `col16` was not being returned, causing a C++ error

## 9.57 (8/3/2021) - EVC6913 - Beckley, WV

- `main.hpp` version 10.37
  - in file `events.cpp` function `print_receipt`, send websocket event to skip receipt yes/no screen based on `trans1.alarm` (no flow logoff, transaction timeout, low/high pH)

## 9.56 (7/28/2021) - MSE8601 - Fort St. John, BC

- `main.hpp` version 10.36
  - add `spare5` to `Transaction` structure and use that in place of `open_2nd_valve` and `nozzle_type_num`
  - read/write `spare5` to PLC
  - add `nozzle_type_string_3` and `nozzle_type_string_4`
  - remove unused `simulate_flow_gpm`
  - in file `events_sequence.cpp` function `check_task`, removed unused tasks
  - in file `web_socket.cpp` function `on_message`, add events `restart_flow` and `flow_paused`
- `portalogic.py` version 1.20
  - remove obsolete functions

## 9.55 (7/28/2021) - PAL8644 - Mattawan, MI

- `main.hpp` version 10.35
  - allow for simulating flow, make `volume_pulse` the gallons per second rate while the valve is open

## 9.54 (6/30/2021) - HBR5055 - Pensacola, FL (ECUA)

- **Version Change**: Portalogic 6.2.0.2
- `main.hpp` version 10.34
  - update `eth_socket.cpp` code to be more object oriented
  - update `restclient` class to use `unique_ptr`
  - create `input_3_alarm_used` for special alarm insertion into Portalogic when the input goes high (PAL8515 - Phelan, CA)
  - remove obsolete `CONTR_CLEAR_LATCHED_ALARMS` from `controller_commands`, add `CONTR_PULSE_OUTPUT_1`
  - replace obsolete `ab_plc_clear_latched_alarms` with `ab_plc_output_1`
  - add `block_acct_login` to ignore card scans from this customer
  - add `scale_in_use`, `scale_used`
  - remove obsolete `vehicle_present_used`, `cloud_used`
  - file `mysql_db.cpp`
    - add function `insertScaleRecord`
    - in function `GetBalance`, return truck's tare weight
- `portalogic_tables.sql` version 1.20
  - in table `LookUpInt`, add row for `BlockAccountLogin`
    - to not allow login at the scale/dump stations for customer "ECUA Trucks"
  - add tale `ScaleRecords`
- `portalogic_sp.sql` version 1.10
  - add `spiScaleRecords`
  - in `GetBalanceAccessCode` return truck's tare weight
- `portalogic.py` version 1.19
  - add command `flush_mysql_hosts`

## 9.53 (6/28/2021) - EVC6913 - Beckley, WV

- `vpn_start.sh` version 1.07
  - add variable `bridge_used` to disable bridge creation (causes problems on some networks)

## 9.52 (6/15/2021) - PAL8541 - Tiffin, IA

- `main.hpp` version 10.33
  - *Bug*: properly print ePort transaction number on receipts with new logic
  - *Bug*: if there was an alarm during dispensing, but it is not an error (i.e. no flow or timeout), then go to home screen and automatically print the receipt
    - remove now obsolete `no_flow_logoff` variable
  - add `credit_card_payment` to `Transaction` structure

## 9.51 (6/11/2021) - PAL8515 - Phelan, CA

- `main.hpp` version 10.32
  - print receipt (if printer is used) if there is an error, regardless if `auto_print_receipt` is `true` or not

## 9.50 (6/10/2021) - PAL8393 - Laurel, DE

- `pal_start.sh` version 1.35
  - move `xdotool` code to before opening `OpenKiosk` because calling it afterwards was removing focus from `OpenKiosk`, preventing the start button (F1) from changing the screen

## 9.49 (6/1/2021) - PAL8530 - Valparaiso, IN

- `main.hpp` version 10.31
  - add bill acceptor logic for Matrix Orbital screen and WebRelay X-410
    - `bill_acceptor_used`, `webrelay_read_input_4` (#73), `webrelay_control_relay_4` (#74)
  - add `trans_time_limit` and implement for water station and webrelay
  - add `cash_payment` and `cash_balance` into the `Transaction` structure
  - in file `mysql_db.cpp` function `InsertWaterWithAccessCode`, include `cash_payment` and `cash_balance` in variables
  - process credit card transactions immediately for the full requested amount (authorization timeout causing issues beyond 30 minutes)
  - in file `main.cpp` create function `check_user_screen`, which is called by `handle_screen_number` to avoid duplicate code
- `portalogic_sp.sql` version 1.09
  - in stored procedure `InsertWaterWithAccessCode` add `8_CashPayment` and `9_CashBalance` in variables

## 9.48 (5/14/2021) - ELE3989 - Worton, MD

- `main.hpp` version 10.30
  - in file `web_socket.cpp` function `on_message`, handle `print_receipt` event

## 9.47 (5/12/2021) - PAL7272 - Occidental County, CA

- `pal_start.sh` versin 1.34
  - add `google_chrome_used` to use Google Chrome in kiosk mode instead of OpenKiosk (for older Hamsings that cannot run OpenKiosk)
- `main.hpp` version 10.29
  - add `plc_config.custom_scada_used` code for use in older Allen-Bradley PLC SCADA jobs

## 9.46 (5/4/2021) -  HBR6177 - Regina, SK (R10063)

- `main.hpp` version 10.28
  - add `non_swipe_card` to `prox_card_config`
  - update `stream_event_get_prox_card_data` to read from FOB return without % or ?
  - bench test Regina code with simulated PLC and OIU (was not able to before)
- `portalogic_tables.sql` version 1.19
  - add alarms 23, 24, 25, 36, 37 to table `StationFaultLookup`
- `pal_start.sh` version 1.33
  - do not sleep if `startup_delay` is zero

## 9.45 (4/28/2021) - PAL8480 - Brushy Creek, TX

- `portalogic_tables.sql` version 1.18
  - in table `StationConfig`
    - add columns: `enterVolumeScreenUsed`, `flowMeterUsed`
    - rename `confirmPickupsScreenUsed` to `confirmScreenUsed`

## 9.44 (4/22/2021) - PAL8145 - Procotors Creek, VA (R10167)

- **Version Change**: Portalogic 6.2.0.1
- `main.hpp` version 10.27
  - implement `BillPer100` from table `ProductTypes` for account and credit card payments
- `portalogic_tables.sql` version 1.17
  - add column `BillPer100` to table `ProductTypes`

## 9.43 (4/5/2021) - PAL8488 - Moscow, ID

- `pal_start.sh` version 1.32
  - sleep for 30 seconds if `chesen_keypad_used` is `true` instead of using `startup_delay`

## 9.42 (4/1/2021) - PAL6400 - Millis, MA

- `main.hpp` version 10.26
  - in file `events.cpp` function `webrelay_read_status`, when `modbus_config.x410_used` is `false`, treat input 1 as MCP

## 9.41 (3/29/2021) - PAL8479 - Apex, NC

- `main.hpp` version 10.25
  - test `being_closed` in `Transaction` structure with WebRelay

## 9.40 (3/24/2021) - HBR6590 - Dothan, AL

- `main.hpp` version 10.24
  - in `prox_card_config` change variable name to `check_for_non_standard_card_format`
  - in file `events.cpp` function `stream_event_get_prox_card_data` check for both old way of programming cards and new way (handle both types)
  - add `being_closed` to `Transaction` structure to avoid duplicate receipts during a PLC error

## 9.39 (3/12/2021) - HBR6177 - Regina, SK (R10063)

- `main.hpp` version 10.23
  - update code to work with a modbus PLC and OIU (screens 201 to 208)
  - change name of function: `update_db_flow` to `update_app_flow`
  - make `Transaction.spare9` a `float` instead of an `int`
  - add `spare1` to `spare4` to `Transaction` structure
  - call MySQL stored procedure `InsertWasteWithTruck` with `Transaction` spares 1 - 3
  - remove calls to update table `Statuses` (obsolete, I use web sockets instead now)
- `portalogic_tables.sql` version 1.16
  - remove obsolete table `Statuses`
- `portalogic_sp.sql` version 1.09
  - update `InsertWasteWithTruck` to use Bill by 1,000 feature along with Bill by Capacity
- `portalogic.py` version 1.17
  - remove obsolete functions with `Statuses` table and dispensing

## 9.38 (2/19/2021) - HBR8441 - Warren, OH

- `main.hpp` version 10.22
  - in file `events_other.cpp` function `handle_screen_number` handle `station_ok` and `controller_ok` in every screen
- `portalogic.py` version 1.16
  - add regions to code for collapsing
  - work on `linux-kiosk-admin`, add `submitBridge`, `submitGeneral`, `submitEth1`, `submitEth2`, `submitWiFi`
  - update `delayed_vpn_server_change` to properly restart openvpn server
  - update variable names in `update_station_wifi`
- `portalogic_tables.sql` version 1.16
  - update table `StationWiFi` column `broadcast_type` to `enable_bridge`
- `station_wifi.sh` version 1.02
  - `broadcast_type` is now `enable_bridge`
- in file `crontab.txt` add `@reboot pm2 resurrect`

## 9.37 (1/26/2021) - EVC8326 - Kansas City, KS

- `pal_start.sh` version 1.31
  - add `pkill update-notifier` to prevent update popups when `kiosk_app_used` is true
- `portalogic.py` version 1.15
  - update `getProductTypes_byAccessCode` to return `WType` and `SubType` from the `ProductTypes` MySQL table
- `main.hpp` version 10.21
  - in file `events_error.cpp` function `mysql_error`, remove this line `events.push(985);` after recovering (causes app to stay on fault screen and not recover)
  - in file `events_other.cpp` function `handle_screen_number` case `116`, if `station_ok` and `controller_ok` call `seq_events.push(35);` to get back home
  - in file `events_sequence.cpp` function `sequence_of_operation` case 9 (Node App: user logged out), do not call `reset_user` if a transaction is in progress

## 9.36 (1/11/2021) - PAL8356 - Wheaton, IL

- `vpn_start.sh` version 1.06
  - add Amazon Web Services capability
- `portalogic_tables.sql` version 1.15
  - update table `StationConfig` for pickup screens
  - in table `LocalPLC` change column `LoginType` to `DefaultState`,`EnableInd` to `MaxPickups`
  - in table `LookUpInt` add `NumReceipts`
- `main.hpp` version 10.20
  - add `restclient_config`
  - allow printing of multiple receipts
  - *Bug:* `InsertWasteWithManifest` was using `user1.default_product_type` instead of trans1.product_type
- `portalogic.py` version 1.14
  - select `DefaultState` from `LocalPLC` in function `get_startup_info`
  - replace `has_key` with `in` operator (Python 2 to 3 change)

## 9.35 (1/6/2021) - PAL8301 - Decatur, IN

- **Version Change**: Portalogic 6.2.0.0
  - Portalogic Data Service (PDS) is used for the first time
- `main.hpp` version 10.19
  - in file `mo_lvk204-25.cpp` in function `screen41`, was missing new lines if `eport_used` was false
  - in file `events.cpp` in function `update_from_app`, sleep one second before getting new parameters (PDS is too fast)

## 9.34 (12/17/2020)

- `main.hpp` version 10.18
  - in file `eth_socket.cpp` handle keep alive return from LR-6 TagMaster (different from Arduino)

## 9.33 (10/28/2020) - MSE8285 - Sault Ste Marie, ON

- `main.hpp` version 10.17
  - update plctag tags for AB CompactLogix PLC using new SCADA

## 9.32 (10/26/2020) - PAL8216 - Sanford, ME

- `main.hpp` version 10.16
  - format all code with Visual Studio Code C++ auto-formatter by Microsoft
  - remove function `emit_websocket_event` (#167) in favor of calling `_web_socket->send_event` directly
    - avoid possibility of event changing before function call (remove string `websocket_event`)
- `portalogic.py` version 1.13
  - select `StationOpenClosed` from `LocalPLC` in function `get_startup_info`

## 9.31 (10/8/2020) - PAL8009 - West Rim, NM

- `main.hpp` version 10.15
  - *Bug:* in file `events_sequence.cpp` function `sequence_of_operation` event29 `F3 Pressed`, was not handling screen 3
    - *Bug:* do not call `reset_user` or `reset_trans` for screen `9` in event 28 `F2 Pressed (STOP)`, there is a possiblity it could clear the transaction before it gets inserted if the user presses stop within milliseconds after stopping dispensing

## 9.30 (10/8/2020) - PAL8145 - Proctors Creek, VA

- `main.hpp` version 10.14
  - add `hide_flow`, `hide_ph`, and `show_manifest` to `printer_config`
  - add `spare9` to `Transaction` and `trans_started_data` structures
  - add `spare9` to `web_socket.cpp` `trans_started` event
  - add screen `130`: enter order spare1 screen
  - use `trans1.spare9` instead of 0 to calls of `_mysql_db->InsertWasteWithTruck`
  - update function `truck_receipt_print` in file `tg2460.cpp` to print extra lines on receipt: `Load Type` and `Manifest`
- `portalogic_tables.sql` version 1.14
  - in table `StationConfig` add rows for `enterManifestScreenUsed` and `enterSpare9ScreenUsed`
  - add `System Cleanup in progress.` #35 to table `StationFaultLookup`
  - add `mSpare9Descr` and `mOrderManifestNumber` in return from stored procedure `GetPrintOrder`

## 9.29 (9/25/2020)

- `vpn_start.sh` version 1.05
  - create bridge if it does not exist

## 9.28 (9/22/2020) - ELEMISC - Solar Powered Panel (FS-72S)

- `main.hpp` version 10.13
  - *Bug* screen would not change from 9 if receipt printer was not used

## 9.27 (9/8/2020) - PAL8229 - Cloudcroft, NM

- `main.hpp` version 10.12
  - in `portalogic` constructor use individual `try` `catch` for all class constructors to avoid infinite loop on an error

## 9.26 (9/8/2020) - PAL8269 - Little Rock Creek, CA

- `main.hpp` version 10.11
  - use a timeout of 5 seconds instead of 10 for `modbus_config` (was causing assert fails on quick error re-connects)
  - sleep longer before trying to recover in `webrelay_modbus_error`

## 9.25 (9/2/2020) - EVC8029 - Rome, NY (shop testing)

- `main.hpp` version 10.10
  - in `ab_plc_read_controller_ok` do not insert an alarm for new faults: `Station 1,2,3 in use`
- `portalogic_tables.sql` version 1.13
  - add `Station 1,2,3 in use.` #32-34 to table `StationFaultLookup`

## 9.24 (8/28/2020) - PAL8255 - Spokane, WA

- `main.hpp` version 10.9
  - use `nozzle_type_screen_used` with 2nd valve engergizing relay 4 and not 3 (used for UPS logic now)
  - correctly reset all WebRelay relays on boot and after recovery in `webrelay_modbus_error`
  - change directory `pal5` to `pal`
- `portalogic.py` version 1.12
  - change `pal5` to `pal`
  - change `portalogic_5` exe to `portalogic`
- `pal_start.sh` version 1.30
  - change directory `pal5` to `pal`
- `Makefile` version 1.17
  - change directory `pal5` to `pal`

## 9.23 (8/28/2020) - EVC7891 - Guam

- `pal_start.sh` version 1.29
  - use `openkiosk` instead of `Kiosk` for touchscreen app <https://openkiosk.mozdevgroup.com/>
    - `Kiosk` refuses to change Content URL(s) from `http://localhost/kiosk/index.html` to `http://localhost/pal/index.html`

## 9.22 (8/19/2020) - PAL8225 - Mount Union Municipal Authority, PA

- `Makefile` version 1.16
  - only use `O3` compiler flag on 64 bit cpu's
    - this flag causes seg faults on 32-bit ICOP eBox

## 9.21 (8/7/2020) - EVC8029 - Rome, NY

- `main.hpp` version 10.8
  - in `update_from_app` do not call `exe_controller_command(CONTR_WRITE_DB_PARAMS)` unless `s_plc_error` is false
  - `stream_events.cpp`
    - put `shift_key_pressed` into header file instead of a local variable in `data_received_some_stream` to prevent the state from being lost
  - allow `station hardware fault screen` to trigger `transaction complete` sequence of event

## 9.20 (8/3/2020)

- `main.hpp` version 10.7
  - for `screen = 9`, properly push correct `change screen after delay` for Storm display and Matrix Orbital

## 9.20 (7/24/2020) - PAL8197 - New Castle, CO

- `main.hpp` version 10.6
  - add close/shutdown features for UPS (`modbus_config.ups_used`)
    - add new event #914 `shutdown_station`
  - remove `water_stop_used`, assume it will always be input 1 on the webrelay
  - rename `webrelay_check_mcp` to `webrelay_read_status`
    - `controller_ok` is always true for webrelay, will never use MCP on input 1
  - bench testing `PAL6503` at the same time: bug fixes for using Storm Display and ePort
  - *Bug* in `matrix_display_change_screen_after_delay` screen 9 was waiting minutes for receipt decision but the thread was not being interrupted
    - was causing screen change in middle of dispensing, leaving valve open
- `portalogic_tables.sql` version 1.12
  - add `UPS AC Power Lost` #67 to table `StationFaultLookup`
  - *Bug* insert credit card customer `999999` into `Ticket` table
- `portalogic_sp.sql` version 1.08
  - stored procedure  `CustomGetPrintOrder` (probably obsolete now) was still using obsolete and non-existing stored procedure `GetAlarmDesc`

## 9.19 (7/22/2020)

- `portalogic_tables.sql` version 1.11
  - use camel case instead of snake case for `Description` column in table `StationConfig` and `LookUpInt` to help with REST URL `get_startup_info`
- `portalogic.py` version 1.11
  - in `get_startup_info` also return `unitName` and `unitNamePerMin`

## 9.18 (7/21/2020)

- `main.hpp` version 10.5
  - add card reader login with node app
  - send web socket event `card_scanned` when prox card is read
  - in `web_socket.cpp` update `send_event_data` to take a string for the data value
  - `stream_event_get_prox_card_data` changed to adjust for card read without shift key
- `portalogic_tables.sql` version 1.10
  - add `home_screen_prox_card_used` and `flo_logic_used` to table `StationConfig`

## 9.17 (7/13/2020) - PAL7971 - Wilmington, OH

- `main.hpp` version 10.4
  - account for Help screens on screen 41 (swipe prox screen)

## 9.16 (6/16/2020)

- **Version Change**: Portalogic 6.1.4.1
- `main.hpp` version 10.3
  - implement `BillPer1000` from table `ProductTypes` for account and credit card payments
  - add `floats_from_mysql` to `mysql_db.cpp`
  - create function `calculate_purchase_amount` in `main.cpp`
  - move `purchase_amount` into `Transaction` structure
  - move `purchase_rate` from `User` to `Transaction` structure
  - add `initial_payment_type_num` for screen 58 (payment method)
  - *Bug* add fail safes for screen going to 20 while `trans1.in_progress`
    - observed in log files, cause unknown, but leaves valve open (bug is fixed in version 9.20)
    - add logging for whenever `screen = 20`
    - log: `transaction is open, close it before going home`
- `portalogic_tables.sql` version 1.09
  - add column `BillPer1000` to table `ProductTypes`
- `portalogic_sp.sql` version 1.07
  - update `InsertWaterWithAccessCode` to set `Amount` column correctly when `BillPer1000` is true for the product type

## 9.15 (6/8/2020) - PAL6400 - Millis, MA

- `main.hpp` version 10.2
  - update Storm display and keypad code for latest changes
  - optimize some Matrix Orbital screens

## 9.14 (5/28/2020) - EVC8133 - Harrisonburg Rockingham, VA

- `main.hpp` version 10.1
  - use `plc_config`, `storm_config` structures
  - remove unused `station_status_used`
  - do not call `flush_serial_port` in `~serial_comm`, causes seg fault?
  - use `websocketpp` as a websocket server instead of `socket-io` with node server app
    - `websocket.cpp` renamed to `web_socket.cpp`
  - in `ab_plc_close_trans`, handle `trucks_used` correctly with a power loss
  - correct sequence for using trucks and Allen-Bradley PLC
- `portalogic.py` version 1.10
  - python 3 change: `iteritems` changed to `items` for `mysql.connector`
- `Makefile` version 1.15
  - use `websocketpp` (header only library) instead of `socket-io`
    - `websocket.cpp` renamed to `web_socket.cpp`

## 9.13 (5/18/2020) - PAL8088 - Wauwatosa, WI

- **OS Update:** Update OS to Ubuntu 20.04 LTS from 18.04 LTS
- `main.hpp` version 10.0
  - replace `matrix_display_used` with `modbus_config.used`
  - update ethernet socket code from porter
- update crontab to use `python3` for station schedule
- `pal_start.sh` version 1.28
  - use `python3` instead of `python` for running `portalogic.py`
- `portalogic.py` version 1.09
  - renamed file from `rest7.py`
  - convert code to python 3
  - use `mysql.connector` instead of `pymysql`
  - removed `CheckUSB.py` and `CopyUSB.py`
- crontab: remove `webclient` and `panel_status` folders

## 9.12 (5/13/2020) - PAL8099 - Newtown, PA

- `main.hpp` version 9.9
  - **Major:** use `unique_ptr` for classes `eport_edge` and `mo_lvk204_25`
  - add function `eport_error` and `mo_lvk204_25_error`
  - remove `SERIAL_USED`
- `Makefile` version 1.14
  - remove `SERIAL_USED`
- `portalogic_tables.sql` version 1.08
  - in table `StationFaultLookup` update errors 55-57 for serial devices

## 9.12 (5/13/2020) - MSE7948 - Bond Head, ON

- `main.hpp` version 9.8
  - **Major:** use `unique_ptr` for classes `libmodbus` and `stream_events`
  - add function `barcode_reader_error` (#553), rename functions #551 and #552
  - add status `s_barcode_reader_error`
  - remove unnecessary `.get()` on pointers
  - class `portalogic` now inherits class `ping`
- `portalogic_tables.sql` version 1.07
  - table `StationFaultLookup` add row 66: "Barcode reader error", update errors 61 and 62 to reflect their specific devices

## 9.11 (5/7/2020) - PAL8076 - Las Cruces, NM

- **Version Change**: Portalogic 6.1.4.0
- `main.hpp` version 9.7
  - **Major:** use `unique_ptr` for classes `mysql_db`, `ping`, `websocket`, and `plctag`
  - use `unique_ptr` for threads
  - *Bug*: `InsertWasteWithTruck` was using `user1.default_product_type` instead of `trans1.product_type`
- `pal_start.sh` version 1.27
  - remove unused variables `check_usb_used` and `google_compute_engine_used`
  
## 9.10 (4/23/2020) - update related to MSE7042 - East Gwillimbury, ONT

- `main.hpp` version 9.6
  - add `try {} catch {}` blocks to `events_sequence.cpp` for all `_storm_5100` function calls

## 9.9 (4/22/2020) - PAL8009 - West Rim, NM

- `main.hpp` version 9.5
  - add variable `conceal_access_number` and `access_number_num_show`
  - use `printer_config` structure

## 9.8 (4/1/2020) - PAL7927 - Faribault, MN

- `main.hpp` version 9.4
  - update `seq_event` #2 (Proximity Card Swipe - Port 2) with code from #1
  - move `nozzle_type_num` into `Trans` structure
  - in `webrelay_control_pump` for X-410: if top fill is selected, energize relay 2; if bottom fill is selected, energize relay 3
  - *Bug*: call `reset_user` and `reset_trans` if user does not want receipt also when other logins are used (swipe card or credit card)
  - in `tg2460.cpp` make divider 31 characters instead of 32 and remove seconds from date/time (new printer firmware printing overflow)
    - lessen left margin and correctly center some fields
  - correctly handle `nozzle_type_screen_used` for credit card customer login
  - in `eport_process_transaction` use `floor` on `eport_item_price` instead of `ceil` (rounding high)

## 9.7 (3/19/2020) - PAL8071 - Junius, NY

- tested `Transaction` and `User` structures with FS-20, WebRelay, and ePort
- removed unused variable `valve_closed_early`

## 9.6 (3/17/2020) - PAL8061 - New Haven, CT

- added websocket calling logic to station
- `vpn_start.sh` version 1.04
  - update `google_compute_engine` old IP address (`35.224.228.144`) to new IP Address (`34.70.202.64`)
  - use DNS names instead of IP's for pinging
- `pal_start.sh` version 1.26
  - add python websocket to startup for cloud jobs (`google_compute_engine_used`)

## 9.5 (3/16/2020) - PAL8048 - Bluffton, IN

- `main.hpp` version 9.1
  - replace `transaction_time` with `trans1.time`
  - replace `last_sampled_bottle` with `trans1.spare4`
  - use simplified SCADA with `custom_scada_used` = false

## 9.4 (2/19/2020) - PAL7990 - Comox Valley Rd, BC

- added UpdateCapbalance logic to Crontab
- **MAJOR:** `main.hpp` version 9.0
  - remove obsolete `close_open_transaction_power_loss`
  - simplify PLC SCADA (version 1.38)
  - handle two simultaneous open PLC transactions (fill points)
  - create `Transaction` structure for transactions
  - use `User` structure on applicable variables
- `pal_start.sh` version 1.25
  - restart MySQL service after one minute of not being up

## 9.3 (2/17/2020) - PAL8023 - Grantsville, UT

- `main.hpp` version 8.9
  - when calcultaing `purchase_amount`, multiply by `10000` instead of `100` or `1000` (add more accuracy)
  - `eport_process_transaction`
    - when calculating `eport_item_price`, use `ceil` instead of `floor` (round fractional cents up)
  - `mo_lvk204-25.cpp`
    - replace up arrow with down arrow for contrast/brightness screens
    - show fault on error screen (13)

## 9.2 (2/13/2020) - PAL7933 - Pikeville, KY

- `main.hpp` version 8.8
  - remove obsolete variable `product_type_screen_used`
  - interrupt `update_app_flow` from `ab_plc_error`

## 9.1 (1/20/2020) - PAL8017 - Sonoma County, CA; MET8013 - South Huron, ON

- **Version Change**: Portalogic 6.1.3.9
- `Makefile` version 1.13
  - add `WEBSOCKET_USED`
  - use `-std=c++14` instead of `-std=c++11`
- `main.hpp` version 8.7
  - add `boost::this_thread::get_id()` to thread logging
  - retest `trucks_used` with `fill_station`
  - hide Volume Entered on receipt if `manual_stop_used` and `trucks_used`
  - `controller_fault_code` replaced with `alarm_code` (redundant)
  - `javascript_app_used` renamed to `node_app_used`
  - `events_sequence.cpp`
    - put all `boost::property_tree::read_json` in a `try catch` block to prevent the `sequence_of_operation` function from returning from a JSON parse error
  - `events.cpp`
    - add `check_websocket_events` and `emit_websocket_event`
- `rest7.py` version 1.08
  - add `shutdown_station` command
- `pal_start.sh` version 1.24
  - update Kiosk app from `kiosk-9.2.0-linux-x64` to `kiosk-9.3.0-linux-x64`
  - use `xdotool` to hide cursor for `kiosk_app_used`
- add `.gitkeep` file to `obj` folder for convenience
- add `.gitattributes` file to avoid Linux/Windows re-committing due to line endings
- `portalogic_tables.sql` vers 1.06
  - add table `StationFaultLookup` to fill `station_errors` and `station_error_solutions`
- `portalogic_sp.sql` version 1.06
  - remove procedure `GetAlarmDesc`, query `FaultDescAbbrev` from table `StationFaultLookup` instead

## 9.0 (1/15/2020) - HBR7945 - Livingston, MI (3rd Station)

- `main.hpp` version 8.6
  - update code for when `screen_used` is `false`
  - handle `station_open[140]` and `receipt_number[141]` in `ab_plc_update_station_status`
  - rename `system_ok` to `station_ok`
  - rename `system_ready` to `controller_ok`

## 8.9 (1/9/2020) - PAL7677 - Honouliuli, HI

- `main.hpp` version 8.5
  - update comments
  - handle `seq_event` 37 (Proximity Card Scanned (Ethernet)) for screen `102` (swipe proximity card screen)
  - update `ab_plc_update_station_status` for `station_status_used` and `CONTR_UPDATE_STATION_STATUS`
  - change `account_balance < 0` to `account_balance <= 0` for bill pay account station access
  - add testing overload to `create_connection` in `sampler` class and `open_serial_port` in `serial_comm` class
  - update `station_errors`
  - add event #95 `ab_plc_reset_sampler`
  - add `CONTR_SAMPLER_FAULT_RESET` to `check_task` when admin code is entered
  - replace #6 with `Currently in Bypass Mode`, add #22 `Sampler Full`
  - Remove unused #22-25

## 8.8 (1/2/2020) - PAL7994 - Austin, MN (Station 2)

- `main.hpp` version 8.4
  - remove obsolete function `update_error_codes` (#21)
  - fix bugs with `host_1_mysql_error` vs `s_host_1_mysql_error`
  - check `s_host_1_mysql_error` before performing mysql operations
  - in `mo_lvk204-25.cpp` in `screen44` and `screen45`, up arrow is used, not the down arrow
  - in `events_error.cpp` in `webrelay_modbus_error`, handle `modbus_config.x410_used` when calling `_libmodbus.error_recovery`

## 8.7 (12/12/2019)

- `pal_start.sh` version 1.23
  - use [Kiosk app](https://kiosk.cook.company/) instead of chrome in kiosk mode (shows popups)

## 8.6 (12/4/2019) - PAL7954 - Coachella, CA

- `pal_start.sh` version 1.22
  - remove redundant variable `monitor_used`; use `chrome_kiosk_used` instead
- `main.hpp` version 8.3
  - change code to work with `modbus_plc_used` and `custom_scada_used` for this job
  - use `_libmodbus.write_floats1` instead of `_libmodbus.write_floats`
  - use `_libmodbus.read_floats1` instead of `_libmodbus.read_floats`
- `portalogic_sp.sql` version 1.05
  - add #31 (System not Ready) to `GetAlarmDesc`

## 8.5 (11/18/2019) - ELE6025 - Wheeler, TX

- **Version Change**: Portalogic 6.1.3.8
- `portalogic_tables.sql` vers 1.05
  - add 10 more columns to `LocalPLC` for Volume limit logic
- `portalogic_sp.sql` version 1.04
  - changes to `GetBalance` Logic to return additional columns: `VolumelimiteEnabled`, `Balance`, `CustomerVolumeLimitEnabled` and `Balance`
- `main.hpp` version 8.2
  - Volume Limit: `user_logged_in` handles additional returns from stored procedure `GetBalance`
  - add screen `51` (insufficient station volume ) and screen `52` (insufficient customer volume) to Matrix Orbital
- `rest7.py` version 1.06
  - GET request `validate_account` handles additional returns from stored procedure `GetBalance`

## 8.4 (11/11/2019) - PAL7798 - Blaine, MN

- `main.hpp` version 8.1
  - remove obsolete variable `second_valve_used`

## 8.3 (11/7/2019)

- `rest7.py` version 1.06
  - Station Apache Server
    - allow individual ethernet port configuration

## 8.2 (10/28/2019) - PAL6982 - San Antonio, TX (gate panel and long range reader upgrade)

- **Version Change**: Portalogic 6.1.3.8
- `main.hpp` version 8.0
  - add class `eth_socket`
  - organize `seq_events`
  - add variable `station_status_used`
  - update `restclient` code for gate station and webrelay
  - add function `restclient_error` to `events_error.cpp`
  - insert `Information` alarm for gate station access
- `Makefile` version 1.12
  - add variable `ETH_SOCKET_USED`
- `portalogic_tables.sql` vers 1.04
  - `IPAddress` is now `ReaderIPAddress`
- `portalogic_sp.sql` version 1.03
  - in `InsertAlarmHistory`, always insert `Information` alarms (level 4)
- `rest7.py` version 1.05
  - add `ReaderIPAddress` to `get_interfaces1` and `change_interfaces1`

## 8.1 (10/18/2019)

- `main.hpp` version 7.9
  - log more information in `ab_plc_start_flow`
  - hide `Product Type` in `print_receipt` for `fill_station`
  - in `user_logged_in` set `access_code_id` to `999999` for credit card
  - in `ab_plc_close_trans` handle credit card and print receipt if there was an alarm
  - in `sequence_of_operation` replace `return` with `goto loop`

## 8.0 (10/15/2019) - MSE7814 - Mindemoya, ON

- `portalogic_sp.sql` version 1.02
  - add two new alarms to `GetAlarmDesc` (29, 30)
- `main.hpp` version 7.8
  - add two new alarms to `station_errors` (29, 30)
  - do not write `alarms_not_received` low on PLC if `s_transactin_open` (CompactLogix used)

## 7.9 (10/3/2019)

- `portalogic_sp.sql` version 1.01
  - use product type description instead of ID for `spsPrintOrder` and `GetPrintOrder`
  - add alarms 26-28 in `GetAlarmDesc`
- `main.hpp` version 7.7
  - for plctag, use a `plc_path` of `1,0"` for LGX processor (required)
  - replace `_plctag.plc_1_ip_addr` with `contr_ip_addr`
  - add variable `product_type_screen_used`
  - handle `s_ePort_invalid_cmd` and add sequence event #37 `credit card transaction error`
  - handle `receipt_command` properly with javascript app
  - add three new alarms to `station_errors` (26-28)
- `eport_edge.cpp`
  - change `INFO` TO `WARNING` for `s_auth_decl` and `s_invalid_cmd`
- `portalogic_tables.sql` vers 1.03
  - in table `Statuses`, add row for `cc_trans_error`
- `rest7.py` version 1.04
  - `reset_station` now sets `cc_trans_error` to 0
- `vpn_start.sh` version 1.03
  - add code for OpenVPN tap adapters

## 7.8 (9/29/2019)

- `main.hpp` version 7.6
  - add four new alarms to `station_errors` (22-25)
- `portalogic_sp.sql` version 1.02
  - add four new alarms to `GetAlarmDesc` (22-25)
- `vpn_start.sh` version 1.02
  - add `echo $root_password | sudo -S` to `add route` commands for `modem_gateway_used`

## 7.7. (9/4/2019)

- `main.hpp` version 7.5
  - remove `check_for_non_standard_card_format`; hanlde all card formats in function `stream_event_get_prox_card_data`

## 7.6 (8/29/2019)

- `main.hpp` version 7.4
  - add option `flush_valve_used`
  - change receipt text on screen 9 (sale recorded) to `RECEIPT? PRESS ENTER`
- `res7.py` version 1.03
  - add `get_vpn_server_bridge` and `update_vpn_server_bridge`

## 7.5 (8/2/2019)

- `vpn_start.sh` version 1.1
  - correct server bridging
- add testing option to `stream_events.cpp`

## 7.4 (7/18/2019)

- **Version Change**: Portalogic 6.1.3.7
- `main.hpp` version 7.3
  - tested Yes/No for receipt
  - do not push `error_recovery` from `serial_port_1_error` or `mo_lvk204_error` if sampler is used (sampler does not affect `station_ok`)
  - remove unused function `eport_proc_trans_error`
  - add `insert_alarm_history` in the beginning of functions in `events_error.cpp` to signify an issue
  - update `stream_event_get_prox_card_data` to read cards plainly and add this setting `check_for_non_standard_card_format`

## 7.3 (6/21/2019)

- `main.hpp` version 7.2
  - removed configuration option `portalogic_card_format_used`
    - replaced it with a local variable and a check for `?` in `build_str`
- `pal_start.sh` version 1.21
  - check if `webpy` is running before starting kiosk app
  - log script version
- re-test screens with Storm Display

## 7.2 (6/17/2019)

- `main.hpp` vers 7.1
  - remove `product_type_used` (always assumed to be true)
  - add variables `nozzle_type_string_1` and `nozzle_type_string_2` for custom nozzle names
  - write `nozzle_type_num`  to PLC in function `ab_plc_start_flow` (F8:165)
  - add general variable `water_stop_used`
- `rest7.py` vers 1.02
  - add commands `change_log_file_perm` and `insert_unique_test_alarm`
  - add `get_alarm_history`

## 7.1 (5/31/2019)

- separate changelog version from `internal_version` in `main.hpp`
- `portalogic_tables.sql` vers 1.01
  - update table `StationWiFi` column `Description` to match variable names
- `rest7.py` vers 1.01
  - update requests `get_station_wifi` and `update_station_wifi` to use `mysql.connector`

## 7.0 (5/22/2019)

- added `plc_hmi_used` (work on PAL6347 - Christchurch, NZ)
- change `CONTR_READ_SYSTEM_READY` into `CONTR_READ_STATUS`
- remove `error_recovery` (event 905)

## 6.9 (5/8/2019)

- make changes for Rob's screens v3 with `<-SEL->` button instead of `PAY`
- accommodate coins, manual/auto fill, nozzle type
- remove unused screens

## 6.8 (4/25/2019)

- change `Press High Current` to `Booster Pump Fault` (plc_fault_codes #21)
- add `restricted_sub_type` for beast panel (Enviro-Care)
- remove `controller_fault_code = 11;` for inactivity logoff; it uses row 3 of table `Statuses` instead
- add `product_type_sub_type` to event sequence: `From JavaScript: start flow`

## 6.7 (4/24/2019)

- use `multi_station_plc_used` within `ab_plc_error` to avoid `station_ID` of 2 issues with `F11` data file
- in `error_recovery`  set `controller_fault_code` to 0 for `s_rec_plc_error` (was not being reset correctly)

## 6.6 (4/16/2019)

- add new screens 58 - 65 (options and help screens)
- updated sequence for the new screens
- implemented the use of `<-->` button instead of `PAUSE` button

## 6.5 (4/9/2019)

- add `simulate_flow`, `modbus_config.x410_used`, and `valve_close_vol_lost` functionality for the WebRelay
- protect display operations better with mutex

## 6.4 (4/5/2019)

- consolidate MySQL errors into one function

## 6.3 (3/29/2019)

- remove "VPN Connection IP Address" from `rest7.py`
- changed `access_num_logged_in` to `access_num_swiped` for direction "To JavaScript" (duplicate description was causing problems)
- `GetBalance` returns `col11` (truck status)

## 6.2 (3/13/2019)

- add `simulate_flow` functionality
- add `modbus_config.x410_used` functionality
- fix issue with screen overflow due to the cursor position

## 6.1 (3/5/2019)

- handle 5 fill points

## 6.0 (3/1/2019)

- handle errors correctly with javascript app

## 5.9 (2/22/2019)

- add ePort functionality to new screens
- fix issues with occasional overlapping text on Matrix Orbital display

## 5.8 (2/8/2019)

- add `select_language_screen` (#101)
- update sampler code (after New Zealand)
- add `sample_volume_level` as `col10` to stored procedure `GetBalance`

## 5.7 (1/28/2019)

- update sequence to Rob's new design with the `$ PAY` button instead of `PAUSE` for water stations
- added event sequences `station fault` (#34) and `station recovered` (#35)
- multiple small improvements
- add logging to `vpn_start.sh`

## 5.6 (1/23/2019)

- update `libplctag` to version `2.0.10`
- account for case when there is no truck number assigned to an access number

## 5.5 (1/18/2019)

- add ability to receive `manifest_number` from app

## 5.4 (11/29/2018)

- **OS Update:** Update OS to Ubuntu 18.04 LTS from 16.04 LTS

## 5.3 (11/15/2018)

- add PLC fault #21 `Press High Current`
- replaced `contr_drain_valve_used`, `contr_no_flow_logoff_used`, and `contr_flow_meter_used` with `plc_used`

## 5.2 (11/5/2018)

- write `access_number_id` to PLC instead of `access_number`
- `account_number_receipt` is now `access_number_receipt`
- `spsPrintOrder` takes `access_number` and not `account_number`
- MySQL stored procedure `GetBalance` returns `AccessCodeID` as `col9`
- added commands to station apache server
- added `keep_alive` to printer code
- remove pushing `tg2460_print_error` from `get_printer_status`
- `webrelay_close_trans` with `accounts_used` now calls `InsertWaterWithAccessCode`

## 5.1 (10/29/2018)

- added missing `break` from "From JavaScript: user logged in"
- added `prox_card_used` and `eport_used` to screen 41 (swipe prox screen)
- update `populate_event_codes` for port 2
- allow access to admin screen from screen 41 (swipe prox screen)

## 5.0 (9/21/2018)

- added credit card for storm display
- added `interruption_point` wherever it was caught
- added checks for `s_webrelay_modbus_error` before calling a WebRelay `_libmodbus` function
- created this file

## 4.9 (9/12/2018)

- `matrix_display_change_screen_after_delay` checks if the current screen is station fault before changing screens
- added `InsertWaterWithAccessCode`

## 4.8 (9/11/2018)

- added `custom_scada_used` logic to Modbus PLC

## 4.7 (9/5/2018)

- updated printer library from 1.04 to 1.05, added function get_printer_status_loop

## 4.6 (9/4/2018)

- added `custom_scada_used`

## 4.5 (8/29/2018)

- pressing stop on the swipe credit card screen now works
- added `t.detach()` to `serial_comm`

## 4.4 (8/16/2018)

- added card swipe login functionality with the matrix orbital display, added `product_type` to `InsertWaterWithTruck`

## 4.3 (7/19/2018)

- added `controller_fault_code = 0` to `error_recovery`

## 4.1 (6/21/2018)

- added flow conductivity to the receipt
