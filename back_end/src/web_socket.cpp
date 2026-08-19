/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/web_socket.hpp"

web_socket::web_socket(int port, bool debug) // class constructor
{
	INFO << "started";

	try
	{
		// set data
		this->debug = debug;

		// set library logging level
		if (debug)
		{
			m_server.set_access_channels(websocketpp::log::alevel::all);
			m_server.clear_access_channels(websocketpp::log::alevel::frame_payload);
		}
		else
		{
			m_server.clear_access_channels(websocketpp::log::alevel::all);
		}

		// initialize asio transport
		m_server.init_asio();
		m_server.set_reuse_addr(true);

		// register handler callbacks
		m_server.set_open_handler(
			websocketpp::lib::bind(
				&web_socket::on_open, this,
				::websocketpp::lib::placeholders::_1));
		m_server.set_close_handler(
			websocketpp::lib::bind(
				&web_socket::on_close, this,
				::websocketpp::lib::placeholders::_1));
		m_server.set_message_handler(
			websocketpp::lib::bind(
				&web_socket::on_message, this,
				::websocketpp::lib::placeholders::_1, ::websocketpp::lib::placeholders::_2));
		m_server.set_http_handler(
			websocketpp::lib::bind(
				&web_socket::on_httpinit, this, &m_server,
				::websocketpp::lib::placeholders::_1));

		INFO << "listen on port " << port;
		m_server.listen(port);

		INFO << "start the server accept loop";
		m_server.start_accept();

		INFO << "start the ASIO io_service run loop";
		run_thread = boost::thread([this]
								   {
									   try
									   {
										   m_server.run();
									   }
									   catch (const std::exception &e)
									   {
										   ERROR << "run_thread >> error = " << e.what();
										   callback_error = true;
									   }
									   INFO << "run_thread stopping"; });
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";
}

web_socket::~web_socket(void) // class destructor
{
	INFO << "started";

	try
	{
		websocketpp::lib::error_code ec;

		m_server.stop_listening();

		// close all connections
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.close(*it, websocketpp::close::status::service_restart, "class destructor", ec);
			if (ec)
			{
				ERROR << "close error; error = " << ec.message();
			}
		}

		// stop running thread
		if (run_thread.joinable())
		{
			INFO << "end run_thread";
			run_thread.join();
		}
	}
	catch (int error)
	{
		ERROR << "error = " << error;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended";
}

bool web_socket::on_httpinit(server *s, websocketpp::connection_hdl hdl)
{
	server::connection_ptr con = s->get_con_from_hdl(hdl.lock());
	con->append_header("Access-Control-Allow-Origin", "*");
	return true;
}

// Functions

void web_socket::send_event(std::string event)
{
	boost::mutex::scoped_lock lock(mutex);

	INFO << "started; event = " << event;

	try
	{
		websocketpp::lib::error_code ec;

		// build message
		std::string build_msg = "{ \"event\": \"";
		build_msg += event;
		build_msg += "\" }";
		if (debug)
		{
			INFO << "build_msg = " << build_msg;
		}

		// send message to all clients
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.send(*it, build_msg, websocketpp::frame::opcode::TEXT, ec);
			if (ec)
			{
				ERROR << "send error; error = " << ec.message();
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

	return;
}

void web_socket::send_event_data(std::string event, std::string data_name, std::string data_value)
{
	boost::mutex::scoped_lock lock(mutex);

	INFO << "started";

	try
	{
		websocketpp::lib::error_code ec;

		// build message
		std::string build_msg = "{ \"event\": \"" + event + "\", \"data\": { \"";
		build_msg += data_name + "\": \"" + data_value;
		build_msg += "\" } }";
		if (debug)
		{
			INFO << "build_msg = " << build_msg;
		}

		// send message to all clients
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.send(*it, build_msg, websocketpp::frame::opcode::TEXT, ec);
			if (ec)
			{
				ERROR << "send error; error = " << ec.message();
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

	return;
}

void web_socket::send_flow_updated(int fill_point_num, double flow_acc, double flow_rate, double flow_ph, double flow_conductivity, bool high_level, bool sample_in_progress)
{
	boost::mutex::scoped_lock lock(mutex);

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		websocketpp::lib::error_code ec;

		// build message
		std::string build_msg = "{ \"event\": \"flow_updated\", \"data\": { ";
		build_msg += +"\"fillPointNum\": " + std::to_string(fill_point_num) + ",";
		build_msg += +"\"flowAcc\": " + std::to_string(flow_acc) + ",";
		build_msg += +"\"flowRate\": " + std::to_string(flow_rate) + ",";
		build_msg += +"\"flowPH\": " + std::to_string(flow_ph) + ",";
		build_msg += +"\"flowConductivity\": " + std::to_string(flow_conductivity) + ",";
		build_msg += +"\"highLevel\": " + bool_as_text(high_level) + ",";
		build_msg += +"\"sampleInProgress\": " + bool_as_text(sample_in_progress);
		build_msg += " } }";
		if (debug)
		{
			INFO << "build_msg = " << build_msg;
		}

		// send message to all clients
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.send(*it, build_msg, websocketpp::frame::opcode::TEXT, ec);
			if (ec)
			{
				ERROR << "send error; error = " << ec.message();
				throw -2;
			}
		}
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
	{
		INFO << "ended";
	}

	return;
}

void web_socket::send_station_fault(std::string fault_message)
{
	boost::mutex::scoped_lock lock(mutex);

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		websocketpp::lib::error_code ec;

		// set message
		std::string build_msg = "{ \"event\": \"station_fault\", \"data\": \"";
		build_msg += fault_message;
		build_msg += "\" }";
		if (debug)
		{
			INFO << "build_msg = " << build_msg;
		}

		// send message to all clients
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.send(*it, build_msg, websocketpp::frame::opcode::TEXT, ec);
			if (ec)
			{
				ERROR << "send error; error = " << ec.message();
				throw -2;
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
	{
		INFO << "ended";
	}

	return;
}

void web_socket::send_station_fault_cleared(std::string fault_message)
{
	boost::mutex::scoped_lock lock(mutex);

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		websocketpp::lib::error_code ec;

		// set message
		std::string build_msg = "{ \"event\": \"station_fault_cleared\", \"data\": \"";
		build_msg += fault_message;
		build_msg += "\" }";
		if (debug)
		{
			INFO << "build_msg = " << build_msg;
		}

		// send message to all clients
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.send(*it, build_msg, websocketpp::frame::opcode::TEXT, ec);
			if (ec)
			{
				ERROR << "send error; error = " << ec.message();
				throw -2;
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
	{
		INFO << "ended";
	}

	return;
}

void web_socket::send_cc_trans_auth_ok()
{
	boost::mutex::scoped_lock lock(mutex);
	if (debug)
	{
		INFO << "started";
	}
	try
	{
		websocketpp::lib::error_code ec;
		// set message
		std::string build_msg = "{ \"event\": \"cc_trans_auth_ok\", \"data\": \"";
		build_msg += "\" }";
		if (debug)
		{
			INFO << "build_msg = " << build_msg;
		}
		// send message to all clients
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.send(*it, build_msg, websocketpp::frame::opcode::TEXT, ec);
			if (ec)
			{
				ERROR << "send error; error = " << ec.message();
				throw -2;
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	if (debug)
	{
		INFO << "ended";
	}
	return;
}

void web_socket::send_cc_trans_auth_decline()
{
	boost::mutex::scoped_lock lock(mutex);

	if (debug)
	{
		INFO << "started";
	}

	try
	{
		websocketpp::lib::error_code ec;

		// set message
		std::string build_msg = "{ \"event\": \"cc_trans_auth_decline\", \"data\": \"";
		build_msg += "\" }";
		if (debug)
		{
			INFO << "build_msg = " << build_msg;
		}

		// send message to all clients
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.send(*it, build_msg, websocketpp::frame::opcode::TEXT, ec);
			if (ec)
			{
				ERROR << "send error; error = " << ec.message();
				throw -2;
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	if (debug)
	{
		INFO << "ended";
	}

	return;
}

void web_socket::send_cc_trans_authorizing()
{
	boost::mutex::scoped_lock lock(mutex);
	if (debug)
	{
		INFO << "started";
	}
	try
	{
		websocketpp::lib::error_code ec;
		// set message
		std::string build_msg = "{ \"event\": \"cc_trans_authorizing\", \"data\": \"";
		build_msg += "\" }";
		if (debug)
		{
			INFO << "build_msg = " << build_msg;
		}
		// send message to all clients
		con_list::iterator it;
		for (it = m_connections.begin(); it != m_connections.end(); ++it)
		{
			m_server.send(*it, build_msg, websocketpp::frame::opcode::TEXT, ec);
			if (ec)
			{
				ERROR << "send error; error = " << ec.message();
				throw -2;
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	if (debug)
	{
		INFO << "ended";
	}
	return;
}

// Callbacks

void web_socket::on_open(websocketpp::connection_hdl hdl)
{
	boost::mutex::scoped_lock lock(mutex);

	INFO << "started";

	try
	{
		INFO << "client connected"
			 << "; handler = " << hdl.lock().get();
		m_connections.insert(hdl);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		callback_error = true;
	}

	INFO << "ended";

	return;
}

void web_socket::on_close(websocketpp::connection_hdl hdl)
{
	boost::mutex::scoped_lock lock(mutex);

	INFO << "started";

	try
	{
		INFO << "client disconnected"
			 << "; handler = " << hdl.lock().get();
		m_connections.erase(hdl);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		callback_error = true;
	}

	INFO << "ended";

	return;
}

void web_socket::on_message(websocketpp::connection_hdl hdl, server::message_ptr msg)
{
	boost::mutex::scoped_lock lock(mutex);

	INFO << "started";

	boost::property_tree::ptree pt;
	std::stringstream ss;
	std::string event;
	int new_screen = 0;

	try
	{
		std::string payload = msg->get_payload();

		if (debug)
		{
			INFO << "handler = " << hdl.lock().get() << "; payload: " << payload;
		}

		// get event
		ss << payload; // load payload
		boost::property_tree::read_json(ss, pt);
		event = pt.get<std::string>("event");
		INFO << "event = " << event;

		// handle event
		if (event == "new_screen")
		{
			// get data
			new_screen = pt.get<int>("data.screen");
			INFO << "new screen >> new_screen = " << new_screen;

			// push event sequence
			current_screen.push(new_screen);
		}
		else if (event == "trans_1_started")
		{
			// get data
			trans1_started_data.product_type = pt.get<int>("data.product_type");
			trans1_started_data.product_type_sub_type = pt.get<int>("data.product_type_sub_type");
			trans1_started_data.requested_volume = pt.get<int>("data.requested_volume");
			trans1_started_data.manifest_number = pt.get<std::string>("data.manifest_number");
			trans1_started_data.spare1 = pt.get<float>("data.spare1");
			trans1_started_data.spare2 = pt.get<float>("data.spare2");
			trans1_started_data.spare3 = pt.get<float>("data.spare3");
			trans1_started_data.spare4 = pt.get<float>("data.spare4");
			trans1_started_data.spare5 = pt.get<float>("data.spare5");
			trans1_started_data.spare9 = pt.get<float>("data.spare9");
			trans1_started_data.spare12 = pt.get<std::string>("data.spare12");
			trans1_started_data.spare13 = pt.get<std::string>("data.spare13");
			trans1_started_data.spare14 = pt.get<std::string>("data.spare14");
			INFO << "product_type = " << trans1_started_data.product_type << "; product_type_sub_type = " << trans1_started_data.product_type_sub_type
				 << "; requested_volume = " << trans1_started_data.requested_volume << "; manifest_number = " << trans1_started_data.manifest_number
				 << "; spare1 = " << trans1_started_data.spare1 << "; spare2 = " << trans1_started_data.spare2 << "; spare3 = " << trans1_started_data.spare3 << "; spare4 = " << trans1_started_data.spare4 << "; spare5 = " << trans1_started_data.spare5 << "; spare9 = " << trans1_started_data.spare9 << "; spare12 = " << trans1_started_data.spare12 << "; spare13 = " << trans1_started_data.spare13 << "; spare14 = " << trans1_started_data.spare14;

			// push event sequence
			seq_events.push(2); // Node App: trans 1 start flow
		}
		else if (event == "trans_2_started")
		{
			// get data
			trans2_started_data.product_type = pt.get<int>("data.product_type");
			trans2_started_data.product_type_sub_type = pt.get<int>("data.product_type_sub_type");
			trans2_started_data.requested_volume = pt.get<int>("data.requested_volume");
			trans2_started_data.manifest_number = pt.get<std::string>("data.manifest_number");
			trans2_started_data.spare9 = pt.get<int>("data.spare9");
			trans2_started_data.spare12 = pt.get<std::string>("data.spare12");
			trans2_started_data.spare13 = pt.get<std::string>("data.spare13");
			trans2_started_data.spare14 = pt.get<std::string>("data.spare14");
			INFO << "product_type = " << trans2_started_data.product_type << "; product_type_sub_type = " << trans2_started_data.product_type_sub_type
				 << "; requested_volume = " << trans2_started_data.requested_volume << "; manifest_number = " << trans2_started_data.manifest_number
				 << "; spare9 = " << trans2_started_data.spare9 << "; spare12 = " << trans2_started_data.spare12 << "; spare13 = " << trans2_started_data.spare13 << "; spare14 = " << trans2_started_data.spare14;

			// push event sequence
			seq_events.push(3); // Node App: trans 2 start flow
		}
		else if (event == "user_1_logged_in")
		{
			// get data
			user1.access_number = pt.get<std::string>("data.access_number");
			user1.truck_number = pt.get<int>("data.truck_number");
			INFO << "access_number = " << user1.access_number << "; truck_number = " << user1.truck_number;

			// push event sequence
			seq_events.push(8); // Node App: user 1 logged in
		}
		else if (event == "user_2_logged_in")
		{
			// get data
			user2.access_number = pt.get<std::string>("data.access_number");
			user2.truck_number = pt.get<int>("data.truck_number");
			INFO << "access_number = " << user2.access_number << "; truck_number = " << user2.truck_number;

			// push event sequence
			seq_events.push(41); // Node App: user 2 logged in
		}
		else if (event == "user_1_logged_out")
		{
			// push event sequence
			seq_events.push(9); // Node App: user 1 logged out
		}
		else if (event == "user_2_logged_out")
		{
			// push event sequence
			seq_events.push(42); // Node App: user 2 logged out
		}
		else if (event == "start_btn_pressed")
		{
			// push event sequence
			seq_events.push(27); //  F1 Pressed (START)
		}
		else if (event == "stop_btn_pressed")
		{
			// push event sequence
			seq_events.push(28); // F2 Pressed (STOP)
		}
		else if (event == "pause_btn_pressed")
		{
			// push event sequence
			seq_events.push(29); // F3 Pressed (<-SEL-> or (old: PAUSE) [water], CLEAR [waste])
		}
		else if (event == "print_receipt")
		{
			// push event sequence
			seq_events.push(6); // Node App: print receipt
		}
		else if (event == "get_scale_weight")
		{
			// push event sequence
			seq_events.push(39); // Node App: print receipt
		}
		else if (event == "product_type_received")
		{
			// get data
			trans1_started_data.product_type = pt.get<int>("data.product_type");
			trans1_started_data.product_type_sub_type = pt.get<int>("data.product_type_sub_type");
			INFO << "product_type = " << trans1_started_data.product_type << "; product_type_sub_type = " << trans1_started_data.product_type_sub_type;

			// push event sequence
			seq_events.push(40); // product type received
		}
		else if (event == "print_order_receipt")
		{
			// get data
			order_receipt.StationpkOrders = pt.get<int>("data.StationpkOrders");
			order_receipt.StationID = pt.get<int>("data.StationID");
			order_receipt.TicketNumber = pt.get<int>("data.TicketNumber");
			order_receipt.OrderDate = pt.get<std::string>("data.OrderDate");
			order_receipt.TruckNumber = pt.get<int>("data.TruckNumber");
			order_receipt.ProductTypeID = pt.get<int>("data.ProductTypeID");
			order_receipt.fkAlarm = pt.get<int>("data.fkAlarm");
			order_receipt.ReceiptNumber = pt.get<int>("data.ReceiptNumber");
			order_receipt.VolumeRequested = pt.get<int>("data.VolumeRequested");
			order_receipt.Volume = pt.get<int>("data.Volume");
			order_receipt.CostPerUnit = pt.get<float>("data.CostPerUnit");
			order_receipt.Amount = pt.get<float>("data.Amount");
			order_receipt.Sampled = pt.get<bool>("data.Sampled");
			order_receipt.pH = pt.get<float>("data.pH");
			order_receipt.ElapsedTime = pt.get<int>("data.ElapsedTime");
			order_receipt.Spare1 = pt.get<float>("data.Spare1");
			order_receipt.Spare2 = pt.get<float>("data.Spare2");
			order_receipt.Spare3 = pt.get<float>("data.Spare3");
			order_receipt.Spare4 = pt.get<float>("data.Spare4");
			order_receipt.Spare5 = pt.get<float>("data.Spare5");
			order_receipt.Spare6 = pt.get<float>("data.Spare6");
			order_receipt.Spare7 = pt.get<float>("data.Spare7");
			order_receipt.Spare8 = pt.get<float>("data.Spare8");
			order_receipt.Spare9 = pt.get<float>("data.Spare9");
			order_receipt.Spare10 = pt.get<float>("data.Spare10");
			order_receipt.WasteSources = pt.get<std::string>("data.WasteSources");
			order_receipt.initials = pt.get<std::string>("data.initials");
			order_receipt.ManifestNumber = pt.get<std::string>("data.ManifestNumber");
			order_receipt.Spare21 = pt.get<int>("data.Spare21");
			order_receipt.Spare22 = pt.get<int>("data.Spare22");
			order_receipt.Spare23 = pt.get<int>("data.Spare23");
			order_receipt.Spare24 = pt.get<int>("data.Spare24");
			order_receipt.Spare25 = pt.get<int>("data.Spare25");
			order_receipt.Spare26 = pt.get<int>("data.Spare26");
			order_receipt.Spare27 = pt.get<int>("data.Spare27");
			order_receipt.Spare28 = pt.get<int>("data.Spare28");
			order_receipt.Spare29 = pt.get<int>("data.Spare29");
			order_receipt.Spare30 = pt.get<int>("data.Spare30");

			// push event
			events.push(41); // print order receipt
		}
		else if (event == "print_last_truck_receipt")
		{
			events.push(42); // print_last_truck_receipt
		}
		else if (event == "flush_tank_yes")
		{
			// NOTE: this is hard coded for the job
			flush_tank = true;
			events.push(125); // modbus_plc_update_station_status
		}
		else if (event == "flush_tank_no")
		{
			// NOTE: this is hard coded for the job
			flush_tank = false;
			events.push(125); // modbus_plc_update_station_status
		}
		else if (event == "reset_sampler")
		{
			// NOTE: this is hard coded for the job
			events.push(122); // modbus_plc_reset_sampler
		}
		else if (event == "enable_bypass_mode")
		{
			seq_events.push(44); //  enable bypass mode
		}
		else if (event == "disable_bypass_mode")
		{
			seq_events.push(45); //  disable bypass mode
		}
		else if (event == "credit_card_trans")
		{
			seq_events.push(17); // start credit card transaction
		}
		else if (event == "trans_1_set") {
						// get data
			trans1_started_data.product_type = pt.get<int>("data.product_type");
			trans1_started_data.product_type_sub_type = pt.get<int>("data.product_type_sub_type");
			trans1_started_data.requested_volume = pt.get<int>("data.requested_volume");
			trans1_started_data.manifest_number = pt.get<std::string>("data.manifest_number");
			trans1_started_data.spare1 = pt.get<float>("data.spare1");
			trans1_started_data.spare2 = pt.get<float>("data.spare2");
			trans1_started_data.spare3 = pt.get<float>("data.spare3");
			trans1_started_data.spare4 = pt.get<float>("data.spare4");
			trans1_started_data.spare5 = pt.get<float>("data.spare5");
			trans1_started_data.spare9 = pt.get<float>("data.spare9");
			trans1_started_data.spare12 = pt.get<std::string>("data.spare12");
			trans1_started_data.spare13 = pt.get<std::string>("data.spare13");
			trans1_started_data.spare14 = pt.get<std::string>("data.spare14");
			INFO << "product_type = " << trans1_started_data.product_type << "; product_type_sub_type = " << trans1_started_data.product_type_sub_type
				 << "; requested_volume = " << trans1_started_data.requested_volume << "; manifest_number = " << trans1_started_data.manifest_number
				 << "; spare1 = " << trans1_started_data.spare1 << "; spare2 = " << trans1_started_data.spare2 << "; spare3 = " << trans1_started_data.spare3 << "; spare4 = " << trans1_started_data.spare4 << "; spare5 = " << trans1_started_data.spare5 << "; spare9 = " << trans1_started_data.spare9 << "; spare12 = " << trans1_started_data.spare12 << "; spare13 = " << trans1_started_data.spare13 << "; spare14 = " << trans1_started_data.spare14;
		}
		else
		{
			ERROR << "event unhandled; event = " << event;
		}
	}
	catch (const boost::property_tree::ptree_error &e)
	{
		ERROR << "JSON read error >> e.what() = " << e.what();
		callback_error = true;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		callback_error = true;
	}

	INFO << "ended";

	return;
}

// Utilities

std::string web_socket::bool_as_text(bool b) // https://stackoverflow.com/a/29831/4056146
{
	try
	{
		std::stringstream converter;
		converter << std::boolalpha << b; // flag boolalpha calls converter.setf(std::ios_base::boolalpha)
		return converter.str();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
}
