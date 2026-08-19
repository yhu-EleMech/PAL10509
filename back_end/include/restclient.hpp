#ifndef __RESTCLIENT_HPP_
#define __RESTCLIENT_HPP_

#include <boost/thread/mutex.hpp>
#include "logging.hpp"

#include <vector>
#include <string>
#include <sstream>

#include <restclient-cpp/restclient.h>

class restclient
{
public:
	restclient();					// class constructor
	~restclient();					// class destructor
	void get_data(std::string url); // get
private:
	boost::mutex mutex;
};

#endif
