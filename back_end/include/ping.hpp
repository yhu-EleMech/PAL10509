/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef __PING_HPP_
#define __PING_HPP_

#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <fstream>
#include <cerrno>
#include <cstring>
#include <memory>

#include "logging.hpp" // Boost logging

class ping
{
public:
	ping(bool debug);
	~ping();

	bool test_connection(std::string ip_address, int max_attempts, bool check_eth_port = false, int eth_port_number = 0);
	std::string command_response(const char *cmd);

private:
	bool ping_ip_address(std::string ip_address, int max_attempts);
	bool debug;
};

#endif
