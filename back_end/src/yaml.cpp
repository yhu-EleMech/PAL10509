/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/yaml.hpp"

yaml::yaml(bool debug, std::string config_file, std::string netplan_file)
{
	INFO << "started";

	try
	{
		this->debug = debug;
		this->config_file = config_file;
		this->netplan_file = netplan_file;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended";

	return;
}

yaml::~yaml(void)
{
	INFO << "started";

	try
	{
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended";

	return;
}

yaml::Netplan_info yaml::get_network(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	Netplan_info ret;
	std::vector<std::string> svec;
	int cidr = 0;

	/* Default Netplan on Hamsing:
network:
  ethernets:
	eth0:
	  addresses:
	  - 192.168.2.2/24
	  dhcp4: false
	  dhcp6: false
	  match:
		macaddress: 00:e0:97:1b:56:02
	  nameservers:
		addresses: []
	  set-name: eth0
	eth1:
	  addresses:
	  - 10.0.0.2/24
	  dhcp4: false
	  dhcp6: false
	  match:
		macaddress: 00:e0:97:1b:56:03
	  nameservers:
		addresses:
		- 8.8.8.8
		- 8.8.4.4
	  routes:
	  - to: default
		via: 10.0.0.1
	  set-name: eth1
  renderer: NetworkManager
  version: 2
	*/

	try
	{
		// load config
		YAML::Node config = YAML::LoadFile(netplan_file);

		// check if address exists
		if (config["network"]["ethernets"] && config["network"]["ethernets"]["eth0"])
		{
			// check if address exists
			if (config["network"]["ethernets"]["eth0"]["addresses"] && config["network"]["ethernets"]["eth0"]["addresses"][0])
			{
				// get address
				std::string address = config["network"]["ethernets"]["eth0"]["addresses"][0].as<std::string>(); // 192.168.2.2/24
				if (debug)
				{
					INFO << "address = " << address;
				}

				// split address
				svec = delimiter_str_to_svec(address, "/");

				// set IP
				ret.network_ip = pad_ip_with_zeroes(svec.at(0));

				// get CIDR
				cidr = stoi(svec.at(1));

				// set subnet
				ret.network_subnet = pad_ip_with_zeroes(subnet_mask_cidr.at(cidr));
				if (debug)
				{
					INFO << "subnet = " << ret.network_subnet;
				}
			}
			else
			{
				ret.network_ip = "000.000.000.000";
				ret.network_subnet = "000.000.000.000";
			}

			// check if gateway exists
			if (config["network"]["ethernets"]["eth0"]["routes"] && config["network"]["ethernets"]["eth0"]["routes"][0] && config["network"]["ethernets"]["eth0"]["routes"][0]["via"])
			{
				// get gateway
				std::string gateway = config["network"]["ethernets"]["eth0"]["routes"][0]["via"].as<std::string>(); // 192.168.2.1
				if (debug)
				{
					INFO << "gateway = " << gateway;
				}

				// set gateway
				ret.network_gateway = pad_ip_with_zeroes(gateway);
			}
			else
			{
				ret.network_gateway = "000.000.000.000";
			}

			// check if nameserver exists
			if (config["network"]["ethernets"]["eth0"]["nameservers"] && config["network"]["ethernets"]["eth0"]["nameservers"]["addresses"] && config["network"]["ethernets"]["eth0"]["nameservers"]["addresses"][0])
			{
				std::string dns = config["network"]["ethernets"]["eth0"]["nameservers"]["addresses"][0].as<std::string>(); // 8.8.8.8
				if (dns.empty())
				{
					dns = "000.000.000.000";
				}
				if (debug)
				{
					INFO << "dns = " << dns;
				}

				// set gateway
				ret.network_dns = pad_ip_with_zeroes(dns);
			}
			else
			{
				ret.network_dns = "000.000.000.000";
			}
		}
		else
		{
			WARNING << "eth0 addresses not found";

			ret.network_ip = "000.000.000.000";
			ret.network_subnet = "000.000.000.000";
			ret.network_gateway = "000.000.000.000";
			ret.network_dns = "000.000.000.000";
		}
	}
	catch (YAML::ParserException &e)
	{
		ERROR << "YAML::ParserException >> e.what() = " << e.what();

		ret.network_ip = "000.000.000.000";
		ret.network_subnet = "000.000.000.000";
		ret.network_gateway = "000.000.000.000";
		ret.network_dns = "000.000.000.000";
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	// log network
	INFO << "IP = " << ret.network_ip << "; SUBNET = " << ret.network_subnet << "; GATEWAY = " << ret.network_gateway << "; DNS1 = " << ret.network_dns;

	INFO << "ended";

	return ret;
}

void yaml::get_config(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	try
	{
		// load config
		YAML::Node config = YAML::LoadFile(config_file);

		// set general
		general_config.job_number = config["general"]["job_number"].as<std::string>();
		general_config.accounts_used = config["general"]["accounts_used"].as<bool>();
		general_config.trucks_used = config["general"]["trucks_used"].as<bool>();
		general_config.manifest_pickup_used = config["general"]["manifest_pickup_used"].as<bool>();
		general_config.node_app_used = config["general"]["node_app_used"].as<bool>();
		general_config.black_list_used = config["general"]["black_list_used"].as<bool>();

		// set screen
		screen_config.auto_manual_fill_screen_used = config["screen"]["auto_manual_fill_screen_used"].as<bool>();
		screen_config.nozzle_type_screen_used = config["screen"]["nozzle_type_screen_used"].as<bool>();
		screen_config.nozzle_type_string_1 = config["screen"]["nozzle_type_string_1"].as<std::string>();
		screen_config.nozzle_type_string_2 = config["screen"]["nozzle_type_string_2"].as<std::string>();
		screen_config.nozzle_type_string_3 = config["screen"]["nozzle_type_string_3"].as<std::string>();
		screen_config.nozzle_type_string_4 = config["screen"]["nozzle_type_string_4"].as<std::string>();
		screen_config.initial_nozzle_type_num = config["screen"]["initial_nozzle_type_num"].as<int>();
		screen_config.initial_payment_type_num = config["screen"]["initial_payment_type_num"].as<int>();
		screen_config.card_swipe_login = config["screen"]["card_swipe_login"].as<bool>();
		screen_config.coins_used = config["screen"]["coins_used"].as<bool>();
		screen_config.bill_acceptor_used = config["screen"]["bill_acceptor_used"].as<bool>();
		screen_config.key_fob_used = config["screen"]["key_fob_used"].as<bool>();
		screen_config.prox_card_used = config["screen"]["prox_card_used"].as<bool>();

		// set dispensing
		dispensing_config.flow_acc_equals_truck_capacity = config["dispensing"]["flow_acc_equals_truck_capacity"].as<bool>();
		dispensing_config.flow_acc_equals_requested_volume = config["dispensing"]["flow_acc_equals_requested_volume"].as<bool>();
		dispensing_config.requested_volume_equals_truck_capacity = config["dispensing"]["requested_volume_equals_truck_capacity"].as<bool>();
		dispensing_config.simulate_flow = config["dispensing"]["simulate_flow"].as<bool>();
		dispensing_config.flush_valve_used = config["dispensing"]["flush_valve_used"].as<bool>();

		// set printer
		printer_config.used = config["printer"]["used"].as<bool>();
		printer_config.debug = config["printer"]["debug"].as<bool>();
		printer_config.adv_debug = config["printer"]["adv_debug"].as<bool>();
		printer_config.auto_print_receipt = config["printer"]["auto_print_receipt"].as<bool>();
		printer_config.conceal_access_number = config["printer"]["conceal_access_number"].as<bool>();
		printer_config.access_number_num_show = config["printer"]["access_number_num_show"].as<int>();
		printer_config.hide_flow = config["printer"]["hide_flow"].as<bool>();
		printer_config.hide_ph = config["printer"]["hide_ph"].as<bool>();
		printer_config.show_manifest = config["printer"]["show_manifest"].as<bool>();
		printer_config.num_receipts = config["printer"]["num_receipts"].as<int>();
		printer_config.conn_lost_timeout = config["printer"]["conn_lost_timeout"].as<int>();

		// set webrelay
		webrelay_config.used = config["webrelay"]["used"].as<bool>();
		webrelay_config.debug = config["webrelay"]["debug"].as<bool>();
		webrelay_config.adv_debug = config["webrelay"]["adv_debug"].as<bool>();
		webrelay_config.port = config["webrelay"]["port"].as<int>();
		webrelay_config.timeout = config["webrelay"]["timeout"].as<int>();
		webrelay_config.x410_used = config["webrelay"]["x410_used"].as<bool>();
		webrelay_config.ups_used = config["webrelay"]["ups_used"].as<bool>();
		webrelay_config.input_4_alarm_used = config["webrelay"]["input_4_alarm_used"].as<bool>();
		webrelay_config.input_4_alarm_name = config["webrelay"]["input_4_alarm_name"].as<std::string>();
		webrelay_config.mcp_used = config["webrelay"]["mcp_used"].as<bool>();

		// set PLC
		plc_config.used = config["plc"]["used"].as<bool>();
		plc_config.debug = config["plc"]["debug"].as<bool>();
		plc_config.ab_prot = config["plc"]["ab_prot"].as<int>();
		plc_config.sampling_used = config["plc"]["sampling_used"].as<bool>();
		plc_config.flow_ph_used = config["plc"]["flow_ph_used"].as<bool>();
		plc_config.flow_cond_used = config["plc"]["flow_cond_used"].as<bool>();
		plc_config.high_level_used = config["plc"]["high_level_used"].as<bool>();
		plc_config.custom_scada_used = config["plc"]["custom_scada_used"].as<bool>();
		plc_config.multi_station_plc_used = config["plc"]["multi_station_plc_used"].as<bool>();
		plc_config.multi_station_plc_second = config["plc"]["multi_station_plc_second"].as<bool>();
		plc_config.fill_points_used = config["plc"]["fill_points_used"].as<bool>();
		plc_config.order_spare9_used = config["plc"]["order_spare9_used"].as<bool>();
		plc_config.scada_wait_timeout = config["plc"]["scada_wait_timeout"].as<int>();

		// set modbus_plc
		modbus_plc_config.used = config["modbus_plc"]["used"].as<bool>();
		modbus_plc_config.debug = config["modbus_plc"]["debug"].as<bool>();
		modbus_plc_config.adv_debug = config["modbus_plc"]["adv_debug"].as<bool>();
		modbus_plc_config.port = config["modbus_plc"]["port"].as<int>();
		modbus_plc_config.timeout = config["modbus_plc"]["timeout"].as<int>();

		// set keypad
		keypad_config.used = config["keypad"]["used"].as<bool>();
		keypad_config.debug = config["keypad"]["debug"].as<bool>();
		int keypad_type = config["keypad"]["type"].as<int>();
		switch (keypad_type)
		{
		case 1: // QinHeng Electronics >> 1a86:e7e1
		{
			keypad_config.vid = "1a86";
			keypad_config.pid = "e7e1";
			break;
		}
		case 2: // Chesen Electronics >> 0a81:0205
		{
			keypad_config.vid = "0a81";
			keypad_config.pid = "0205";
			break;
		}
		default:
		{
			ERROR << "keypad_type unhandled >> keypad_type = " << keypad_type;
			break;
		}
		}

		// set prox_card
		prox_card_config.used = config["prox_card"]["used"].as<bool>();
		prox_card_config.debug = config["prox_card"]["debug"].as<bool>();
		prox_card_config.non_standard_card_format = config["prox_card"]["non_standard_card_format"].as<bool>();
		prox_card_config.non_swipe_card = config["prox_card"]["non_swipe_card"].as<bool>();
		int prox_card_type = config["prox_card"]["type"].as<int>();
		switch (prox_card_type)
		{
		case 1: // IDTech WCR3237-533U (up/down card swiper) >> 0acd:2420
		{
			prox_card_config.vid = "0acd";
			prox_card_config.pid = "2420";
			break;
		}
		case 2: // RFIDeas Wiegand to USB convertor >> 0c27:3bfa (including USB convertor board)
		{
			prox_card_config.vid = "0c27";
			prox_card_config.pid = "3bfa";
			break;
		}
		case 3: // IDTech SPTS-275-33-1NNON-000 (in/out card swiper) >> 0acd:2520
		{
			prox_card_config.vid = "0acd";
			prox_card_config.pid = "2520";
			break;
		}
		default:
		{
			ERROR << "prox_card_type unhandled >> prox_card_type = " << prox_card_type;
			break;
		}
		}

		// set barcode_reader
		barcode_reader_config.used = config["barcode_reader"]["used"].as<bool>();
		barcode_reader_config.debug = config["barcode_reader"]["debug"].as<bool>();

		// set eport
		eport_config.used = config["eport"]["used"].as<bool>();
		eport_config.debug = config["eport"]["debug"].as<bool>();
		eport_config.card_swipe_timeout = config["eport"]["card_swipe_timeout"].as<int>();
		eport_config.conn_lost_timeout = config["eport"]["conn_lost_timeout"].as<int>();
		eport_config.enter_PIN_used = config["eport"]["enter_PIN_used"].as<bool>();

		// set mo_lvk204_25
		mo_lvk204_25_config.used = config["mo_lvk204_25"]["used"].as<bool>();
		mo_lvk204_25_config.debug = config["mo_lvk204_25"]["debug"].as<bool>();
		mo_lvk204_25_config.conn_lost_timeout = config["mo_lvk204_25"]["conn_lost_timeout"].as<int>();

		// set sampler
		sampler_config.used = config["sampler"]["used"].as<bool>();
		sampler_config.debug = config["sampler"]["debug"].as<bool>();
		sampler_config.conn_lost_timeout = config["sampler"]["conn_lost_timeout"].as<int>();
		sampler_config.total_num_bottles = config["sampler"]["total_num_bottles"].as<int>();
		sampler_config.sample_vol = config["sampler"]["sample_vol"].as<int>();

		// set eth_socket
		eth_socket_config.used = config["eth_socket"]["used"].as<bool>();
		eth_socket_config.debug = config["eth_socket"]["debug"].as<bool>();
		eth_socket_config.port = config["eth_socket"]["port"].as<int>();
		eth_socket_config.timeout = config["eth_socket"]["timeout"].as<int>();
		eth_socket_config.keep_alive_interval = config["eth_socket"]["keep_alive_interval"].as<int>();
		eth_socket_config.use_keep_alive = config["eth_socket"]["use_keep_alive"].as<bool>();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	INFO << "ended";

	return;
}

void yaml::set_network(Netplan_info netplan_info)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::string ip_address, subnet;
	int cidr = 0;

	try
	{
		/*
		network:
			ethernets:
				eth0:
					addresses:
					- 192.168.2.2/24
					dhcp4: false
					dhcp6: false
					match:
						macaddress: 00:e0:97:1b:56:02
					nameservers:
						addresses:
						- 8.8.8.8
					routes:
						- to: default
						via: 192.168.2.1
					set-name: eth0
				eth1:
					addresses:
					- 10.0.0.2/24
					dhcp4: false
					dhcp6: false
					match:
						macaddress: 00:e0:97:1b:56:03
					nameservers:
						addresses: []
					set-name: eth1
			renderer: NetworkManager
			version: 2
		*/

		// log network
		if (debug)
		{
			INFO << "IP = " << netplan_info.network_ip << "; SUBNET = " << netplan_info.network_subnet << "; GATEWAY = " << netplan_info.network_gateway << "; DNS1 = " << netplan_info.network_dns;
		}

		// get CIDR of subnet
		if (netplan_info.network_subnet.length())
		{
			subnet = remove_ip_leading_zeroes(netplan_info.network_subnet);

			// search subnet vector for a match of the new subnet
			std::vector<std::string>::iterator iter = std::find(subnet_mask_cidr.begin(), subnet_mask_cidr.end(), subnet);

			if (iter != subnet_mask_cidr.end()) // found
			{
				cidr = std::distance(subnet_mask_cidr.begin(), iter); // returns index of found subnet
			}
			else // not found
			{
				WARNING << "new subnet was not found in list of possible CIDRs >> subnet = " << subnet << " >> use a default of 24";
				cidr = 24; // default of 255.255.255.0
			}
		}
		else
		{
			cidr = 24; // default of 255.255.255.0
		}

		// create IP address
		ip_address = remove_ip_leading_zeroes(netplan_info.network_ip) + "/" + std::to_string(cidr);

		// load netplan config
		YAML::Node config = YAML::LoadFile(netplan_file);

		// update address
		config["network"]["ethernets"]["eth0"]["addresses"][0] = ip_address;

		// update gateway
		config["network"]["ethernets"]["eth0"]["routes"][0]["to"] = "default";
		config["network"]["ethernets"]["eth0"]["routes"][0]["via"] = remove_ip_leading_zeroes(netplan_info.network_gateway);

		// update DNS
		config["network"]["ethernets"]["eth0"]["nameservers"]["addresses"][0] = remove_ip_leading_zeroes(netplan_info.network_dns);

		// delete other gateway if it exists
		if (config["network"]["ethernets"]["eth1"] && config["network"]["ethernets"]["eth1"]["routes"])
		{
			config["network"]["ethernets"]["eth1"].remove("routes");
		}

		// write to file
		std::ofstream fout(netplan_file);
		fout << config;
	}
	catch (YAML::ParserException &e)
	{
		ERROR << "YAML::ParserException >> e.what() = " << e.what();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -3;
	}

	INFO << "ended";

	return;
}

void yaml::apply_network(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::stringstream ss;
	std::string command, response;
	FILE *in;
	char buff[512];
	int exit_code = 0;

	try
	{
		command = "netplan apply";

		// open process as read only
		if (!(in = popen(command.c_str(), "r")))
		{
			ERROR << "popen error = " << std::strerror(errno);
			throw -2;
		}

		// put response into stream
		while (fgets(buff, sizeof(buff), in) != NULL)
		{
			ss << buff;
		}

		// run command; returns its exit status
		exit_code = pclose(in);

		// get command response
		response = ss.str();
		INFO << "command = " << command << "; response = " << response << "; exit_code = " << exit_code;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		throw -2;
	}

	INFO << "ended";

	return;
}

// Utilities

// Source: http://stackoverflow.com/a/1894992
std::vector<std::string> yaml::delimiter_str_to_svec(std::string delimiter_str, std::string delimiter)
{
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

	return svec;
}

// source: https://stackoverflow.com/a/69489218/4056146
std::string yaml::pad_ip_with_zeroes(std::string ip_address)
{
	std::string ret;

	try
	{
		boost::asio::ip::address_v4::bytes_type ip = boost::asio::ip::address_v4::from_string(ip_address).to_bytes();
		std::string result(16, '\0'); // result, filled with zeroes

		//
		std::snprintf((char *)result.data(), result.size(), "%03d.%03d.%03d.%03d", ip[0], ip[1], ip[2], ip[3]);

		result.resize(15);

		ret = result;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret;
}

std::string yaml::remove_ip_leading_zeroes(std::string ip_address)
{
	std::string ret;
	std::vector<std::string> ip_octets;

	try
	{
		// get octets of IP address
		ip_octets = delimiter_str_to_svec(ip_address, ".");

		// convert string to int, then back to string for each octet
		for (size_t i = 0; i < ip_octets.size(); i++)
		{
			// convert octet to number
			int octet = stoi(ip_octets.at(i));

			// add to return
			ret += std::to_string(octet) + ".";
		}

		// remove last period
		ret.pop_back();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret;
}

// source: http://stackoverflow.com/a/478960
std::string yaml::command_response(const char *cmd)
{
	char buffer[256];
	std::string result = "";

	try
	{
		std::shared_ptr<FILE> pipe(popen(cmd, "r"), pclose);
		if (!pipe)
		{
			ERROR << "popen() failed";
			throw -2;
		}

		while (!feof(pipe.get()))
		{
			if (fgets(buffer, 256, pipe.get()) != NULL)
			{
				result += buffer;
			}
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return result;
}