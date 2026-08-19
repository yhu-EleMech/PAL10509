/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef __WEBSOCKET_HPP
#define __WEBSOCKET_HPP

#include <string>
#include <vector>
#include <sstream>
#include <set>
#include <functional>

#include <boost/thread.hpp>
#include <boost/lockfree/queue.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/atomic.hpp>

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include "logging.hpp" // Boost logging

// Example code: https://github.com/zaphoyd/websocketpp/blob/master/examples/broadcast_server/broadcast_server.cpp

class web_socket
{
public:
	typedef websocketpp::server<websocketpp::config::asio> server;

	// Functions
	web_socket(int port, bool debug);
	~web_socket();
	void send_event(std::string event);
	void send_event_data(std::string event, std::string data_name, std::string data_value);
	void send_flow_updated(int fill_point_num, double flow_acc, double flow_rate, double flow_ph, double flow_conductivity, bool high_level, bool sample_in_progress);
	void send_station_fault(std::string fault_message);
	void send_station_fault_cleared(std::string fault_message);
	void send_cc_trans_auth_ok();
	void send_cc_trans_auth_decline();
	void send_cc_trans_authorizing();

	/// callbacks
	void on_open(websocketpp::connection_hdl hdl);
	void on_close(websocketpp::connection_hdl hdl);
	void on_message(websocketpp::connection_hdl hdl, server::message_ptr msg);

	/// Utilities
	std::string bool_as_text(bool b);

	// Variables
	boost::lockfree::queue<int> events{1000}, seq_events{1000}, current_screen{1000};
	boost::atomic<bool> callback_error{false}, flush_tank{false};

	struct User
	{
		std::string access_number = "";
		int truck_number = 0;
	};
	User user1;
	User user2;

	struct Trans_Started_Data
	{
		int product_type = 0;
		int product_type_sub_type = 0;
		int requested_volume = 0;
		std::string manifest_number = "";
		float spare1 = 0;
		float spare2 = 0;
		float spare3 = 0;
		float spare4 = 0;
		float spare5 = 0;
		float spare9 = 0;
		std::string spare12 = "";
		std::string spare13 = "";
		std::string spare14 = "";
	};
	Trans_Started_Data trans1_started_data;
	Trans_Started_Data trans2_started_data;
	struct Order_receipt
	{
		int StationpkOrders = 0;
		int StationID = 0;
		int TicketNumber = 0;
		std::string OrderDate = "";
		int TruckNumber = 0;
		int ProductTypeID = 0;
		int fkAlarm = 0;
		int ReceiptNumber = 0;
		int VolumeRequested = 0;
		int Volume = 0;
		float CostPerUnit = 0;
		float Amount = 0;
		bool Sampled = false;
		float pH = 0;
		int ElapsedTime = 0;
		float Spare1 = 0;
		float Spare2 = 0;
		float Spare3 = 0;
		float Spare4 = 0;
		float Spare5 = 0;
		float Spare6 = 0;
		float Spare7 = 0;
		float Spare8 = 0;
		float Spare9 = 0;
		float Spare10 = 0;
		std::string WasteSources = "";
		std::string initials = "";
		std::string ManifestNumber = "";
		int Spare21 = 0;
		int Spare22 = 0;
		int Spare23 = 0;
		int Spare24 = 0;
		int Spare25 = 0;
		int Spare26 = 0;
		int Spare27 = 0;
		int Spare28 = 0;
		int Spare29 = 0;
		int Spare30 = 0;
	};
	Order_receipt order_receipt;

private:
	// Functions
	bool on_httpinit(server *s, websocketpp::connection_hdl hdl);

	// Variables
	typedef std::set<websocketpp::connection_hdl, std::owner_less<websocketpp::connection_hdl>> con_list;
	con_list m_connections;

	bool debug;
	boost::thread run_thread;
	boost::mutex mutex;
	websocketpp::server<websocketpp::config::asio> m_server;
};

#endif // __WEBSOCKET_HPP
