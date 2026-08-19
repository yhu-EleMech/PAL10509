#include "../include/restclient.hpp"

// CRUD = Create, Read, Update, Delete == post, get, put, del

restclient::restclient(void) // class constructor
{
	INFO << "started";

	try
	{
		RestClient::init();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended";
}

restclient::~restclient(void) // class destructor
{
	INFO << "started";

	try
	{
		RestClient::disable();
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
	}

	INFO << "ended";
}

void restclient::get_data(std::string url) // get
{
	INFO << "started";

	bool debug = false;

	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	try
	{
		// call URL
		RestClient::Response res = RestClient::get(url);

		// get response
		int code = res.code;
		std::string body = res.body;
		RestClient::HeaderFields headers = res.headers;
		if (debug)
		{
			INFO << "code = " << code;
			INFO << "body = " << body;
			for (auto it = headers.cbegin(); it != headers.cend(); ++it)
			{
				INFO << "headers[" << it->first << "] = " << it->second;
			}
		}

		// check response
		if (code != 200) // OK
		{
			ERROR << "response code is not OK; code = " << code << "; body = " << body;
			for (auto it = headers.cbegin(); it != headers.cend(); ++it)
			{
				INFO << "headers[" << it->first << "] = " << it->second;
			}
			throw -2;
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
