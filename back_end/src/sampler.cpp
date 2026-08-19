/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/sampler.hpp"

sampler::sampler(std::string device_name, unsigned int baud_rate, char delimiter, int conn_lost_timeout, bool testing, bool debug, int total_num_bottles, int sample_vol)
	: serial_comm(device_name, baud_rate, delimiter, testing, debug)
{
	INFO << "started";

	try
	{
		// set variables
		this->debug = debug;
		this->delimiter = delimiter;
		this->conn_lost_timeout = conn_lost_timeout;
		this->total_num_bottles = total_num_bottles;
		this->sample_vol = sample_vol;

		last_sampled_bottle = 0;
		current_status = 0;

		// continuously read from display
		async_read_until();

		// start check status thread
		check_status_thread = boost::thread(boost::bind(&sampler::check_status, this));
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

	INFO << "ended";
}

sampler::~sampler(void) // class destructor
{
	INFO << "started";

	try
	{
		// end check status thread
		if (check_status_thread.joinable())
		{
			INFO << "end check_status_thread";
			check_status_thread.interrupt();
			check_status_thread.join();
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

/// Read

void sampler::check_status(void)
{
	INFO << "started";

	std::string serial_read_data, status_str, current_status_str, sample_status_str;
	std::vector<std::string> svec;
	std::size_t pos = 0;
	float timer = 0;
	int bottle_sample_num = 0, count = 0;
	bool debug = false, adv_debug = false;

	try
	{
		// start reading
		async_read_until();

		// check for status
		while (true)
		{
			// wait for new data
			while (true)
			{
				if (serial_read_data_queue.pop(serial_read_data))
				{
					if (debug)
					{
						INFO << "serial_read_data = " << serial_read_data;
					}
					break; // returns true if the queue is not empty
				}
				else if (timer >= conn_lost_timeout)
				{
					ERROR << "serial port timeout (" << conn_lost_timeout << " sec), device may be unpowered";
					s_conn_lost = true;
					return;
				}
				boost::this_thread::sleep(boost::posix_time::milliseconds(100));
				timer += 0.1;
			}

			// handle response
			if ((pos = serial_read_data.find("***")) != std::string::npos)
			{ // model info
				// *** Model 6712  HW Rev:     C0  SW Rev: 3.01.0075  ID 1459592113
				s_model_info = true;
				INFO << "model information received >> serial_read_data = " << serial_read_data;
			}
			else if ((pos = serial_read_data.find("Input timeout")) != std::string::npos)
			{ // menu exit
				// Input timeout, exiting test menu.
				s_menu_exit = true;
				INFO << "menu exit due to inactivity >> serial_read_data = " << serial_read_data;
				if (s_sample_in_progress)
				{
					ss_sample_error = true;
					sample_status = 9; // SAMPLER SHUT OFF
				}
			}
			else
			{
				// find number of commas in the status
				pos = serial_read_data.find(",");
				count = 0;
				while (pos != std::string::npos)
				{
					count++;
					pos = serial_read_data.find(",", pos + 1);
				}

				if (count > 5)
				{
					// 0 ,1   ,2 ,3         ,4 ,5          ,6  ,7,8  ,9          ,10 ,11,12,13 ,14,15,16, 17
					// MO,6712,ID,1459592113,TI,42509.43163,STS,1,STI,42509.42815,BTL,1,SVO,200,SOR,0,CS,4471
					s_status_recv = true;

					// convert str to vector
					svec = csv_str_to_vect(serial_read_data);

					// handle statuses
					status_str = "";
					bottle_sample_num = 1;
					for (size_t i = 0, j = 1; i < svec.size(); i += 2, j += 2)
					{
						if (adv_debug)
						{
							INFO << "svec.at(" << i << ") = " << svec.at(i) << "; svec.at(" << j << ") = " << svec.at(j);
						}
						switch (hash_serial_data_code(svec.at(i)))
						{
						case sdc_STS:
						{ // status code
							current_status = stoi(svec.at(j));
							current_status_str = status_num_to_str(current_status);
							status_str += "; current_status_str = " + current_status_str;
							break;
						}
						case sdc_STI:
						{ // most recent sample time

							sample_time = svec.at(j);
							status_str += "; sample_time = " + convert_date(sample_time);
							break;
						}
						case sdc_BTL:
						{ // bottle that received the most recent sample
							last_sampled_bottle = stoi(svec.at(j));
							status_str += "; last_sampled_bottle = " + svec.at(j);
							break;
						}
						case sdc_SVO:
						{ // most recent sample's volume
							status_str += "; most recent sample's volume = " + svec.at(j);
							break;
						}
						case sdc_SOR:
						{ // sample status code
							sample_status = stoi(svec.at(j));
							sample_status_str = sample_status_to_str(sample_status);
							status_str += "; sample_status_str = " + sample_status_str;
							break;
						}
						case sdc_BX:
						{ // bottle number (X) and time
							if (debug)
							{
								INFO << "BX found";
							}
							switch (bottle_sample_num)
							{
							case 1:
							{
								bottle_sample_1 = stoi(svec.at(i).substr(1, std::string::npos));
								bottle_sample_1_time = convert_date(svec.at(j));
								bottle_sample_num++;
								break;
							}
							case 2:
							{
								bottle_sample_2 = stoi(svec.at(i).substr(1));
								bottle_sample_2_time = convert_date(svec.at(j));
								bottle_sample_num++;
								break;
							}
							case 3:
							{
								bottle_sample_3 = stoi(svec.at(i).substr(1));
								bottle_sample_3_time = convert_date(svec.at(j));
								bottle_sample_num++;
								break;
							}
							default:
							{
								WARNING << "bottle_sample_num unhandled >> bottle_sample_num = " << bottle_sample_num;
								break;
							}
							}
							status_str += "; sample bottle " + svec.at(i).substr(1) + " taken at " + convert_date(svec.at(j));
							break;
						}
						case sdc_CR:
						{ // current day's rain
							WARNING << "case unhandled";
							break;
						}
						case sdc_CS:
						{ // checksum
							status_checksum = stoi(svec.at(j));
							status_str += "; status_checksum = " + svec.at(j);
							break;
						}
						case sdc_DE:
						{ // description
							description = svec.at(j);
							status_str += "; description = " + description;
							break;
						}
						case sdc_FL:
						{ // flow
							WARNING << "case unhandled";
							break;
						}
						case sdc_ID:
						{ // sampler unique ID
							id_number = svec.at(j);
							status_str += "; id_number = " + svec.at(j);
							break;
						}
						case sdc_LE:
						{ // level
							WARNING << "case unhandled";
							break;
						}
						case sdc_MO:
						{ // model number
							model_number = svec.at(j);
							status_str += "; model_number = " + svec.at(j);
							break;
						}
						case sdc_PE:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_PH:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_PR:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_RA:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_RTE:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_SS:
						{
							sampler_enable_state = stoi(svec.at(j));
							status_str += "; sampler_enable_state = " + svec.at(j);
							break;
						}
						case sdc_TE:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_TI:
						{ // sampler's current time
							current_time = svec.at(j);
							status_str += "; current_time = " + convert_date(svec.at(j));
							break;
						}
						case sdc_VE:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_VO:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_VSI:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_VSP:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_COX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_DOX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_PHX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_SAX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_SPX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_TDX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_TEX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_ORX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_LEX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_MMX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_MAX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_NIX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_TBX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_CLX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_CPX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_FLX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_VOX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_XDX:
						{
							WARNING << "case unhandled";
							break;
						}
						case sdc_UNKNOWN:
						{
							break;
						}
						default:
						{
							ERROR << "case unhandled >> svec.at(" << i << ") = " << svec.at(i) << "; serial_read_data = " << serial_read_data;
							current_status = -1;
						}
						}
					}

					INFO << "status_str = " << status_str;
				}
				else
				{
					if (debug)
					{
						INFO << "serial_read_data not handled >> serial_read_data = " << serial_read_data;
					}
				}
			}

			boost::this_thread::sleep(boost::posix_time::milliseconds(250));
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		s_error = true;
		return;
	}
	catch (int error)
	{
		ERROR << "error = " << error;
		s_error = true;
		return;
	}

	INFO << "ended";

	return;
}

/// Write

void sampler::initialize_sampler(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	std::string data_bin, data_hex;
	bool debug = false;

	try
	{
		// reset variable
		s_model_info = false;

		// convert to hex
		data_hex = string_to_hex("???");
		if (debug)
		{
			INFO << "data_hex = " << data_hex;
		}

		// onvert hex data to binary
		data_bin = hex_str_to_binary(data_hex);

		// write binary to serial device
		write_data(data_bin);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}

void sampler::energize_sampler(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	std::string data_bin, data_hex;
	bool debug = false;

	try
	{
		// reset variable
		s_status_recv = false;

		// convert to hex
		data_hex = string_to_hex("STS,2"); // turn sampler on and return status
		data_hex += cc_cr;

		if (debug)
		{
			INFO << "data_hex = " << data_hex;
		}

		// convert hex data to binary
		data_bin = hex_str_to_binary(data_hex);

		// write binary to serial device
		write_data(data_bin);
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}

void sampler::take_sample(int bottle_num)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	std::string data, data_bin, data_hex;
	bool debug = false;

	try
	{
		// reset variables
		ss_sample_in_progress = false;
		ss_sample_error = false;

		// build data string
		data = "BTL," + std::to_string(bottle_num) + ",SVO," + std::to_string(sample_vol);
		if (debug)
		{
			INFO << "data = " << data;
		}

		// convert to hex
		data_hex = string_to_hex(data);
		data_hex += cc_cr;
		if (debug)
		{
			INFO << "data_hex = " << data_hex;
		}

		// convert hex data to binary
		data_bin = hex_str_to_binary(data_hex);

		// write binary to serial device
		write_data(data_bin);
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

void sampler::get_sampler_status(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	std::string data_bin, data_hex;
	bool debug = false;

	INFO << "started";

	try
	{
		// reset variable
		s_status_recv = false;

		// convert to hex
		data_hex = string_to_hex("STS,1");
		data_hex += cc_cr;

		if (debug)
		{
			INFO << "data_hex = " << data_hex;
		}

		// convert hex data to binary
		data_bin = hex_str_to_binary(data_hex);

		// write binary to serial device
		write_data(data_bin);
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

void sampler::get_sample_data(void)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

	INFO << "started";

	std::string data_bin, data_hex;
	bool debug = false;

	try
	{
		// convert to hex
		data_hex = string_to_hex("DATA");
		data_hex += cc_cr;
		if (debug)
		{
			INFO << "data_hex = " << data_hex;
		}

		// convert hex data to binary
		data_bin = hex_str_to_binary(data_hex);

		// write binary to serial device
		write_data(data_bin);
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

/// Other

std::string sampler::string_to_hex(std::string str)
{
	std::stringstream ss;
	std::string ret_str;
	bool debug = false;

	try
	{
		ss << std::hex << std::setfill('0');

		for (size_t i = 0; str.length() > i; ++i)
		{
			ss << std::setw(2) << static_cast<unsigned int>(static_cast<unsigned char>(str[i]));
		}
		ret_str = ss.str();

		std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::toupper);

		if (debug)
		{
			INFO << "ret_str = " << ret_str;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

std::string sampler::int_to_hex_str(int val)
{
	std::stringstream ss;
	std::string ret_str;
	bool debug = false;

	try
	{
		// width of 4 (FFFF) will work up to 65,535
		ss << std::setfill('0') << std::setw(4) << std::hex << val;
		ret_str = ss.str();
		std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::toupper);
		if (debug)
			INFO << "ret_str = " << ret_str;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

std::string sampler::hex_str_to_binary(std::string hex_str)
{
	std::string binary_str, extract_str;

	try
	{
		assert(hex_str.length() % 2 == 0); // throw exception if string length is not even
		binary_str.reserve(hex_str.length() / 2);
		for (std::string::const_iterator pos = hex_str.begin(); pos < hex_str.end(); pos += 2)
		{
			extract_str.assign(pos, pos + 2);
			binary_str.push_back(std::stoi(extract_str, nullptr, 16));
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return binary_str;
}

std::string sampler::hex_str_to_ascii_str(std::string hex_str)
{
	std::string ret_str;
	bool debug = false;

	try
	{
		for (size_t i = 0; i < hex_str.size(); i += 2)
		{
			std::istringstream iss(hex_str.substr(i, 2));
			int temp;
			iss >> std::hex >> temp;
			ret_str += static_cast<char>(temp);
			if (debug)
				INFO << "ret_str = " << ret_str;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	return ret_str;
}

std::vector<std::string> sampler::csv_str_to_vect(std::string str)
{
	std::stringstream ss;
	std::vector<std::string> svec;
	bool debug = false;

	try
	{
		ss << str;
		while (ss.good())
		{
			std::string substr;
			getline(ss, substr, ',');
			svec.push_back(substr);
		}
		if (debug)
		{
			for (size_t i = 0; i < svec.size(); i++)
			{
				INFO << "svec.at(" << i << ") = " << svec.at(i) << "[END]";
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

std::string sampler::status_num_to_str(int status_num)
{
	bool debug = false;

	if (debug)
		INFO << "started";

	std::string ret_str;

	try
	{
		switch (status_num)
		{
		case 1: // WAITING TO SAMPLE
		{
			s_error = false;
			s_sample_in_progress = false;
			ret_str = "WAITING TO SAMPLE";
			break;
		}
		case 4: // POWER FAILED
		{
			s_error = true;
			ret_str = "POWER FAILED";
			break;
		}
		case 5: // PUMP JAMMED
		{
			s_error = true;
			ret_str = "PUMP JAMMED";
			break;
		}
		case 6: // DISTRIBUTOR JAMMED
		{
			s_error = true;
			ret_str = "DISTRIBUTOR JAMMED";
			break;
		}
		case 9: // SAMPLER OFF
		{
			s_error = true;
			ret_str = "SAMPLER OFF";
			break;
		}
		case 12: // SAMPLE IN PROGRESS
		{
			s_error = false;
			s_sample_in_progress = true;
			ret_str = "SAMPLE IN PROGRESS";
			break;
		}
		case 20: // INVALID COMMAND
		{
			s_error = true;
			ret_str = "INVALID COMMAND";
			break;
		}
		case 21: // CHECKSUM MISMATCH
		{
			s_error = true;
			ret_str = "CHECKSUM MISMATCH";
			break;
		}
		case 22: // INVALID BOTTLE
		{
			s_error = true;
			ret_str = "INVALID BOTTLE";
			break;
		}
		case 23: // VOLUME OUT OF RANGE
		{
			s_error = true;
			ret_str = "VOLUME OUT OF RANGE";
			break;
		}
		default:
		{
			ERROR << "status_num unhandled = " << status_num;
			throw -2;
		}
		}

		if (debug)
		{
			INFO << "ret_str = " << ret_str;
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

	return ret_str;
}

std::string sampler::sample_status_to_str(int sample_status)
{
	bool debug = false;

	if (debug)
	{
		INFO << "started";
	}

	std::string ret_str;

	try
	{
		switch (sample_status)
		{
		case 0: // SAMPLE OK
		{
			ss_sample_in_progress = false;
			ss_sample_error = false;
			ret_str = "SAMPLE OK";
			break;
		}
		case 1: // NO LIQUID FOUND
		{
			ss_sample_error = true;
			ret_str = "NO LIQUID FOUND";
			break;
		}
		case 2: // LIQUID LOST
		{
			ss_sample_error = true;
			ret_str = "LIQUID LOST (not enough liquid)";
			break;
		}
		case 3: // USER STOPPED
		{
			ss_sample_error = true;
			ret_str = "USER STOPPED (using the Stop Key)";
			break;
		}
		case 4: // POWER FAILED
		{
			ss_sample_error = true;
			ret_str = "POWER FAILED";
			break;
		}
		case 5: // PUMP JAMMED
		{
			ss_sample_error = true;
			ret_str = "PUMP JAMMED";
			break;
		}
		case 6: // DISTRIBUTOR JAMMED
		{
			ss_sample_error = true;
			ret_str = "DISTRIBUTOR JAMMED";
			break;
		}
		case 8: // PUMP LATCH OPEN
		{
			ss_sample_error = true;
			ret_str = "PUMP LATCH OPEN";
			break;
		}
		case 9: // SAMPLER SHUT OFF
		{
			ss_sample_error = true;
			ret_str = "SAMPLER SHUT OFF (while sampling)";
			break;
		}
		case 11: // NO DISTRIBUTOR
		{
			ss_sample_error = true;
			ret_str = "NO DISTRIBUTOR";
			break;
		}
		case 12: // SAMPLE IN PROGRESS
		{
			ss_sample_in_progress = true;
			ss_sample_error = false;
			ret_str = "SAMPLE IN PROGRESS";
			break;
		}
		default:
		{
			ERROR << "sample_status unhandled = " << sample_status;
			throw -2;
		}
		}

		if (debug)
		{
			INFO << "ret_str = " << ret_str;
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

	return ret_str;
}

sampler::serial_data_codes sampler::hash_serial_data_code(std::string identifier)
{
	try
	{
		if (!identifier.size())
		{
			WARNING << "identifier is empty";
			return sdc_UNKNOWN;
		}
		else if (identifier == "STS")
		{
			return sdc_STS;
		}
		else if (identifier == "STI")
		{
			return sdc_STI;
		}
		else if (identifier == "BTL")
		{
			return sdc_BTL;
		}
		else if (identifier == "SVO")
		{
			return sdc_SVO;
		}
		else if (identifier == "SOR")
		{
			return sdc_SOR;
		}
		else if (identifier == "CR")
		{
			return sdc_CR;
		}
		else if (identifier == "CS")
		{
			return sdc_CS;
		}
		else if (identifier == "DE")
		{
			return sdc_DE;
		}
		else if (identifier == "FL")
		{
			return sdc_FL;
		}
		else if (identifier == "ID")
		{
			return sdc_ID;
		}
		else if (identifier == "LE")
		{
			return sdc_LE;
		}
		else if (identifier == "MO")
		{
			return sdc_MO;
		}
		else if (identifier == "PE")
		{
			return sdc_PE;
		}
		else if (identifier == "PH")
		{
			return sdc_PH;
		}
		else if (identifier == "PR")
		{
			return sdc_PR;
		}
		else if (identifier == "RA")
		{
			return sdc_RA;
		}
		else if (identifier == "RTE")
		{
			return sdc_RTE;
		}
		else if (identifier == "SS")
		{
			return sdc_SS;
		}
		else if (identifier == "TE")
		{
			return sdc_TE;
		}
		else if (identifier == "TI")
		{
			return sdc_TI;
		}
		else if (identifier == "VE")
		{
			return sdc_VE;
		}
		else if (identifier == "VO")
		{
			return sdc_VO;
		}
		else if (identifier == "VSI")
		{
			return sdc_VSI;
		}
		else if (identifier == "VSP")
		{
			return sdc_VSP;
		}
		else if (identifier.substr(0, 2) == "CO")
		{
			return sdc_COX;
		}
		else if (identifier.substr(0, 2) == "DO")
		{
			return sdc_DOX;
		}
		else if (identifier.substr(0, 2) == "PH")
		{
			return sdc_PHX;
		}
		else if (identifier.substr(0, 2) == "SA")
		{
			return sdc_SAX;
		}
		else if (identifier.substr(0, 2) == "SP")
		{
			return sdc_SPX;
		}
		else if (identifier.substr(0, 2) == "TD")
		{
			return sdc_TDX;
		}
		else if (identifier.substr(0, 2) == "TE")
		{
			return sdc_TEX;
		}
		else if (identifier.substr(0, 2) == "OR")
		{
			return sdc_ORX;
		}
		else if (identifier.substr(0, 2) == "LE")
		{
			return sdc_LEX;
		}
		else if (identifier.substr(0, 2) == "MM")
		{
			return sdc_MMX;
		}
		else if (identifier.substr(0, 2) == "MA")
		{
			return sdc_MAX;
		}
		else if (identifier.substr(0, 2) == "NI")
		{
			return sdc_NIX;
		}
		else if (identifier.substr(0, 2) == "TB")
		{
			return sdc_TBX;
		}
		else if (identifier.substr(0, 2) == "CL")
		{
			return sdc_CLX;
		}
		else if (identifier.substr(0, 2) == "CP")
		{
			return sdc_CPX;
		}
		else if (identifier.substr(0, 2) == "FL")
		{
			return sdc_FLX;
		}
		else if (identifier.substr(0, 2) == "VO")
		{
			return sdc_VOX;
		}
		else if (identifier.size() >= 2)
		{
			if (identifier.at(1) == 'D')
			{
				return sdc_XDX;
			}
			else if (identifier.at(0) == 'B')
			{
				return sdc_BX;
			}
			else
			{
				WARNING << "identifier unhandled >> identifier = " << identifier;
				return sdc_UNKNOWN;
			}
		}
		else
		{
			WARNING << "identifier unhandled >> identifier = " << identifier;
			return sdc_UNKNOWN;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}
}

std::string sampler::convert_date(std::string num_date)
{
	std::string str_date = "";
	int days_since_1900 = 0;
	float days_since_1900_fraction = 0;
	int epoch_diff_days = 25567; // days from 1/1/1900 - 1/1/1970
	int epoch_days = 0;
	int secs_in_a_day = 86400;
	long long int epoch_secs = 0;
	size_t pos = 0;
	bool debug = false;

	try
	{
		// 43507.57742 (date.time) --> number of days since 00:00:00 Jan 1st, 1900; time shown as a fraction of a day
		pos = num_date.find(".");
		days_since_1900 = stoi(num_date.substr(0, pos));
		days_since_1900_fraction = stof("0" + num_date.substr(pos, std::string::npos));
		if (debug)
		{
			INFO << "num_date = " << num_date << "; days_since_1900 = " << days_since_1900 << "; days_since_1900_fraction = " << days_since_1900_fraction;
		}
		epoch_days = days_since_1900 - epoch_diff_days;
		epoch_secs = epoch_days * secs_in_a_day;
		if (debug)
		{
			INFO << "epoch_secs before addition = " << epoch_secs;
		}
		epoch_secs += (int)secs_in_a_day * days_since_1900_fraction;
		if (debug)
		{
			INFO << "epoch_days = " << epoch_days << "; epoch_secs = " << epoch_secs;
		}
		std::time_t t = epoch_secs;
		str_date = ctime(&t);
		if (debug)
		{
			INFO << "str_date = " << str_date;
		}
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		return "error";
	}

	return str_date;
}

/*
unsigned short calculate_crc16(char *data_ptr, unsigned short data_length)
{
	unsigned short index;
	unsigned short new_crc = 0xFFFF;
	//Loop through the entire buffer array of data
	for (index = 0; index < data_length; index++)
	{
		new_crc = (new_crc << 8) ^ crc_table[(new_crc >> 8) ^ (*data_ptr++)];
	}
	return(new_crc);
}*/

/* Notes
***************************************************************************************************************
crc >> http://www.boost.org/doc/libs/1_60_0/libs/crc/crc.html
	use 16
***************************************************************************************************************
void sampler:: (void)
{
	boost::mutex::scoped_lock lock (mutex);	// prevent multiple threads

	INFO << "started";

	try
	{

	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -1;
	}

	INFO << "ended";

	return;
}
***************************************************************************************************************
echo -en ‘\x34\x0d’ > /dev/ttyS0
***************************************************************************************************************
		switch (command)
		{
			case :	//
			{

				break;
			}
			default:
			{
				ERROR << "command unhandled = " << command;
				break;
			}
		}
***************************************************************************************************************

*/
