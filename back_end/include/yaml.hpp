/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef __NETPLAN_HPP_
#define __NETPLAN_HPP_

// standard
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <iostream>

// boost
#include <boost/thread/mutex.hpp>
#include <boost/tokenizer.hpp>
#include <boost/asio/ip/address.hpp>

// library
#include "yaml-cpp/yaml.h"

#include "logging.hpp" // Boost logging

class yaml
{
public:
    yaml(bool debug, std::string config_file, std::string netplan_file);
    ~yaml();

    // General
    struct General_config
    {
        std::string job_number = "";
        bool accounts_used = false;
        bool trucks_used = false;
        bool manifest_pickup_used = false; // InsertWasteWithManifest
        bool node_app_used = false;        // touchscreen with angular application
        bool black_list_used = false;      // after an order alarm, insert access number into BlackList table
    } general_config;

    // Screens
    struct Screen_config
    {
        bool screen_used = true;
        bool auto_manual_fill_screen_used = false;        // screen 59 (auto/manual fill)
        bool nozzle_type_screen_used = false;             // screen 60 (nozzle type)
        std::string nozzle_type_string_1 = "BOTTOM FILL"; // default: BOTTOM FILL (relay 2)
        std::string nozzle_type_string_2 = "TOP LOADER";  // default: TOP LOADER (relay 4)
        std::string nozzle_type_string_3 = "40 C";
        std::string nozzle_type_string_4 = "CITY";
        int initial_nozzle_type_num = 1;   // i.e. if users want top loader as the first option
        int initial_payment_type_num = 1;  // 1: account, 2: credit card, 3: coins
        bool card_swipe_login = false;     // initial screen of 41 or 102
        bool language_screen_used = false; // initial screen of 101
        bool coins_used = false;           // screen 50 (add coins)
        bool bill_acceptor_used = false;   // screen 53 (add cash)
        bool key_fob_used = false;         // affects screen text only
        bool prox_card_used = false;       // affects screen text only
    } screen_config;

    // Dispensing
    struct Dispensing_config
    {
        bool flow_acc_equals_truck_capacity = false;   // station has no flow meter
        bool flow_acc_equals_requested_volume = false; // station has no flow meter
        bool requested_volume_equals_truck_capacity = false;
        bool simulate_flow = false;
        bool flush_valve_used = false; // normally open valve; closes for flush_run_time (Portalogic parameter #127 in seconds) after a transaction ends
    } dispensing_config;

    // Printer
    struct Printer_config
    {
        bool used = false;
        bool debug = false;
        bool adv_debug = false;
        bool testing = false;
        std::string vid = "0dd4";
        std::string pid = "01a7";
        bool auto_print_receipt = false;
        bool conceal_access_number = false;
        int access_number_num_show = 3;
        bool hide_flow = false;
        bool hide_ph = false; // if flow_ph_used is high
        bool show_manifest = false;
        int num_receipts = 1;
        int conn_lost_timeout = 60; // seconds
    } printer_config;

    // Webrelay
    struct Webrelay_config
    {
        bool used = false;
        bool debug = false;
        bool adv_debug = false;
        std::string host = "10.0.0.3";
        int port = 502;
        int timeout = 5; // seconds
        bool x410_used = false;
        bool ups_used = false;               // input 3 on webrelay (AC OK)
        bool input_4_alarm_used = false;     // input 4 on webrelay to insert an alarm when high
        std::string input_4_alarm_name = ""; // name of alarm for input 4 (low temperature, door open, etc.)
        bool mcp_used = false;               // input 4 (high means MCP is OK)
    } webrelay_config;

    // Allen-Bradley PLC
    struct Plc_config
    {
        bool used = false;
        bool debug = false;
        int ab_prot = 3; // 3 = PROT_AB_MLGX, 4 = PROT_AB_LGX
        // parameters
        bool sampling_used = false;
        bool flow_ph_used = false;
        bool flow_cond_used = false; // flow conductivity
        bool high_level_used = false;
        bool custom_scada_used = false;        // not the standard SCADA
        bool multi_station_plc_used = false;   // multiple stations connect to the same PLC
        bool multi_station_plc_second = false; // this is the 2nd station for the PLC
        bool fill_points_used = false;         // automatically end transaction
        bool hmi_used = false;                 // PLC controlled OIU
        bool order_spare9_used = false;        // single/mixed load
        int scada_wait_timeout = 10;           // seconds
    } plc_config;

    // Modbus PLC
    struct Modbus_plc_config
    {
        bool used = false;
        bool debug = false;
        bool adv_debug = false;
        std::string host = "10.0.0.3";
        int port = 502;
        int timeout = 5; // seconds
    } modbus_plc_config;

    // Stream Devices:
    /// QinHeng Electronics (stand alone Chesen keypad) >> 1a86:e7e1
    /// Chesen Electronics Corp. PS/2 Keyboard+Mouse Adapter >> 0a81:0205
    struct Keypad_config
    {
        bool used = false;
        bool debug = false;
        std::string vid = "0a81"; // lsusb >> vid:pid
        std::string pid = "0205";
        char delimiter = '\x0A'; // line feed
    } keypad_config;             // _stream_events_vect.at(0)

    /// IDTech WCR3237-533U (up/down card swiper) >> 0acd:2420
    /// RFIDeas Wiegand to USB convertor >> 0c27:3bfa (including USB convertor board)
    /// IDTech SPTS-275-33-1NNON-000 (in/out card swiper) >> 0acd:2520
    struct Prox_card_config
    {
        bool used = false;
        bool debug = false;
        bool non_standard_card_format = false; // %001^6756? instead of %1?
        bool non_swipe_card = false;           // key fobs without % or ?
        std::string vid = "0acd";              // lsusb >> vid:pid
        std::string pid = "2420";
        char delimiter = '\x0A'; // line feed
    } prox_card_config;          // _stream_events_vect.at(1)

    /// Barcode reader
    struct Barcode_reader_config
    {
        bool used = false;
        bool debug = false;
        std::string vid = "0a81"; // lsusb >> vid:pid
        std::string pid = "0205";
        char delimiter = '\x0A'; // line feed
    } barcode_reader_config;     // _stream_events_vect.at(2)

    // ePort G-10 (Baud Rate: 9600) >> 067b:2303 (Name = Prolific_Technology_Inc) --> SABRENT
    // struct Eport_config
    // {
    //     bool used = false;
    //     bool debug = false;
    //     bool testing = false; // different shell script location
    //     std::string device_name = "Prolific_Technology_Inc";
    //     std::string vid = "067b"; // lsusb >> vid:pid
    //     std::string pid = "2303";
    //     int baud_rate = 9600;
    //     char delimiter = '\x0D';      // carriage return
    //     int card_swipe_timeout = 120; // seconds
    //     int conn_lost_timeout = 60;   // seconds
    //     bool enter_PIN_used = false;
    // } eport_config;
    
    // ePort VP5300 (Baud Rate: 0000) >> 0acd:4450  (Name = ID Technology_Inc)
      struct Eport_config
    {
        bool used = true;
        bool debug = false;
        bool testing = false; // different shell script location
        std::string device_name = "ID Technology Inc";
        std::string vid = "0acd"; // lsusb >> vid:pid
        std::string pid = "4450";
        int baud_rate = 9600;   //  NA  Not required.
        char delimiter = '\x0D';      // carriage return
        int card_swipe_timeout = 120; // seconds
        int conn_lost_timeout = 60;   // seconds
        bool enter_PIN_used = false;
    } eport_config;

    // Matrix Orbital LVK204-25 (Baud Rate: 19200) >> 1b3d:0157 (Name = MO_LK204-25)
    struct Mo_lvk204_25_config
    {
        bool used = false;
        bool debug = false;
        bool adv_debug = false;
        bool testing = false; // different shell script location
        std::string device_name = "MO_LK204";
        std::string vid = "1b3d"; // lsusb >> vid:pid
        std::string pid = "0157";
        int baud_rate = 19200;
        char delimiter = '\x0D';     // carriage return
        int conn_lost_timeout = 120; // seconds
    } mo_lvk204_25_config;

    // Teledyne ISCO 5800/6712FR Sampler - USB Cable w/o serial convertor (Baud Rate: 19200) >> 0451:3410 (Name = Texas_Instruments_TUSB3410_Boot_Device_TUSB3410)
    struct Sampler_config
    {
        bool used = false;
        bool debug = false;
        bool testing = false;       // different shell script location
        int conn_lost_timeout = 60; // seconds
        int total_num_bottles = 24;
        int sample_vol = 500;
        std::string device_name = "Texas_Instruments_TUSB3410";
        std::string vid = "0451"; // lsusb >> vid:pid
        std::string pid = "3410";
        int baud_rate = 19200;
        char delimiter = '\x0A'; // line feed
    } sampler_config;

    // Ethernet Socket
    // Tagmaster >> port = 10000; delimiter = x0A
    struct Eth_socket_config
    {
        bool used = false;
        bool debug = false;
        std::string host = "10.0.0.10"; // IP Address comes from LocalPLC --> ReaderIPAddress
        int port = 10000;               // tagmaster
        char delimiter = '\x0A';        // new line
        int timeout = 30000;            // milliseconds
        int keep_alive_interval = 30;   // seconds
        bool use_keep_alive = true;     // reader has keepalive feature
    } eth_socket_config;

    // MySQL
    struct Mysql_config
    {
        bool used = true;
        std::string host = "localhost"; // localhost is a socket based connection; "tcp://127.0.0.1:3306" is a TCP/IP connection which can cause errors
        std::string user_name = "port1234";
        std::string password = "db0587";
        std::string database = "PortALogic5";
    } mysql_config;

    // Websocket
    struct Websocket_config
    {
        bool used = true;
        bool debug = false;
        int port = 8090;
    } websocket_config;

    // Restclient
    struct Restclient_config
    {
        bool used = false;
        bool webrelay_single_used = false; // model with one relay
    } restclient_config;

    // Netplan Info
    struct Netplan_info
    {
        std::string network_ip;
        std::string network_subnet;
        std::string network_gateway;
        std::string network_dns;
    };

    // functions
    Netplan_info get_network(void);
    void get_config(void);
    void set_network(Netplan_info netplan_info);
    void apply_network(void);

private:
    boost::mutex mutex;
    bool debug;
    std::string config_file, netplan_file;

    std::vector<std::string> subnet_mask_cidr{
        "0.0.0.0",         // 0
        "128.0.0.0",       // 1
        "192.0.0.0",       // 2
        "224.0.0.0",       // 3
        "240.0.0.0",       // 4
        "248.0.0.0",       // 5
        "252.0.0.0",       // 6
        "254.0.0.0",       // 7
        "255.0.0.0",       // 8
        "255.128.0.0",     // 9
        "255.192.0.0",     // 10
        "255.224.0.0",     // 11
        "255.240.0.0",     // 12
        "255.248.0.0",     // 13
        "255.252.0.0",     // 14
        "255.254.0.0",     // 15
        "255.255.0.0",     // 16
        "255.255.128.0",   // 17
        "255.255.192.0",   // 18
        "255.255.224.0",   // 19
        "255.255.240.0",   // 20
        "255.255.248.0",   // 21
        "255.255.252.0",   // 22
        "255.255.254.0",   // 23
        "255.255.255.0",   // 24
        "255.255.255.128", // 25
        "255.255.255.192", // 26
        "255.255.255.224", // 27
        "255.255.255.240", // 28
        "255.255.255.248", // 29
        "255.255.255.252", // 30
        "255.255.255.254", // 31
        "255.255.255.255", // 32
    };

    // functions
    std::vector<std::string> delimiter_str_to_svec(std::string delimiter_str, std::string delimiter);
    std::string pad_ip_with_zeroes(std::string ip_address);
    std::string remove_ip_leading_zeroes(std::string ip_address);
    std::string command_response(const char *cmd);
};

#endif
