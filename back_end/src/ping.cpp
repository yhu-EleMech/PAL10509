/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/ping.hpp"

ping::ping(bool debug)
{
	INFO << "started";

	try
	{
		// set variables
		this->debug = debug;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended";

	return;
}

ping::~ping(void)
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

bool ping::test_connection(std::string ip_address, int max_attempts, bool check_eth_port, int eth_port_number)
{
	if (debug)
	{
		INFO << "started";
	}

	int eth_conn_status_int;
	std::string details;

	try
	{
		if (check_eth_port)
		{
			std::ifstream eth_conn_status("/sys/class/net/eth" + std::to_string(eth_port_number) + "/carrier");

			eth_conn_status >> eth_conn_status_int; // 0: not connected; 1: connected
			if (eth_conn_status_int != 1)
			{
				ERROR << "eth" << std::to_string(eth_port_number) << " unplugged";
				return false;
			}
		}

		if (!ping_ip_address(ip_address, max_attempts))
		{
			ERROR << "cannot ping " << ip_address;
			return false;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
	if (debug)
	{
		INFO << "ping " << ip_address << " OK";
		INFO << "ended";
	}

	return true;
}

// source: http://stackoverflow.com/a/478960
std::string ping::command_response(const char *cmd)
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

bool ping::ping_ip_address(std::string ip_address, int max_attempts)
{
	if (debug)
	{
		INFO << "started";
	}

	std::stringstream ss;
	std::string command, response;
	FILE *in;
	char buff[512];
	int exit_code = 0;
	bool alive = false;

	try
	{
		command = "ping -c " + std::to_string(max_attempts) + " " + ip_address + " 2>&1";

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
		if (!exit_code)
		{
			alive = true;
		}

		// get command response
		response = ss.str();
		if (debug)
		{
			INFO << "command = " << command << "; response = " << response;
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

	return alive;
}
