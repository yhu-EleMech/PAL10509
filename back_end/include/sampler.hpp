/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef __SAMPLER_HPP
#define __SAMPLER_HPP

// boost
#include <boost/crc.hpp>	 // for boost::crc_basic, boost::crc_optimal
#include <boost/cstdint.hpp> // for boost::uintXX_t
#include <boost/thread/mutex.hpp>
#include <boost/atomic.hpp>

#include <string>
#include <vector>
#include <locale>
#include <iomanip>
#include <bitset>
#include <sstream>
#include <ctime>

#include "serial_comm.hpp"

// Model 6712FR Refrigerated Sampler by Teledyne ISCO

class sampler : protected serial_comm
{
public:
	// Functions
	sampler(std::string device_name, unsigned int baud_rate, char delimiter, int conn_lost_timeout, bool testing, bool debug, int total_num_bottle, int sample_vol);
	~sampler();
	void check_status(void);
	void initialize_sampler(void);
	void energize_sampler(void);
	void take_sample(int bottle_num);
	void get_sampler_status(void);
	void get_sample_data(void);
	// Variables
	std::string model_number, id_number, current_time, sample_time, description;
	std::string bottle_sample_1_time, bottle_sample_2_time, bottle_sample_3_time;
	boost::atomic<int> current_status, last_sampled_bottle, sample_volume, sample_status, status_checksum, sampler_enable_state;
	boost::atomic<int> bottle_sample_1, bottle_sample_2, bottle_sample_3;
	/// Statuses
	boost::atomic<bool> s_model_info{false}, s_menu_exit{false}, s_status_recv{false}, s_sample_in_progress{false}, s_error{false}, s_conn_lost{false};
	boost::atomic<bool> ss_sample_in_progress{false}, ss_sample_error{false};

private:
	// Variables
	boost::mutex mutex;
	boost::thread check_status_thread;
	bool debug;
	char delimiter;
	int conn_lost_timeout;
	int total_num_bottles; // default: 24
	int sample_vol;		   // default: 500 (mL)

	/// control characters in hex
	std::string cc_ack = "06"; // acknowledge
	std::string cc_cr = "0D";  // carriage return (enter key)
	std::string cc_nak = "15"; // negative acknowledge

	/// serial data codes
	enum serial_data_codes
	{
		sdc_STS, // status code
		sdc_STI, // most recent sample time
		sdc_BTL, // bottle that received the most recent sample
		sdc_SVO, // most recent sample's volume
		sdc_SOR, // sample status code
		sdc_BX,	 // bottle number (X) and time
		sdc_CR,	 // current day's rain
		sdc_CS,	 // checksum
		sdc_DE,	 // description
		sdc_FL,	 // flow
		sdc_ID,	 // sampler unique ID
		sdc_LE,	 // level
		sdc_MO,	 // model number
		sdc_PE,
		sdc_PH,
		sdc_PR,
		sdc_RA,
		sdc_RTE,
		sdc_SS,
		sdc_TE,
		sdc_TI, // sampler's current time
		sdc_VE,
		sdc_VO,
		sdc_VSI,
		sdc_VSP,
		sdc_COX,
		sdc_DOX,
		sdc_PHX,
		sdc_SAX,
		sdc_SPX,
		sdc_TDX,
		sdc_TEX,
		sdc_ORX,
		sdc_LEX,
		sdc_MMX,
		sdc_MAX,
		sdc_NIX,
		sdc_TBX,
		sdc_CLX,
		sdc_CPX,
		sdc_FLX,
		sdc_VOX,
		sdc_XDX,
		sdc_UNKNOWN,
	};

	// Functions
	serial_data_codes hash_serial_data_code(std::string identifier);
	std::string convert_date(std::string num_date);
	std::string string_to_hex(std::string str);
	std::string int_to_hex_str(int val);
	std::string hex_str_to_binary(std::string hex_str);
	std::string hex_str_to_ascii_str(std::string hex_str);
	std::vector<std::string> csv_str_to_vect(std::string str);
	std::string status_num_to_str(int status_num);
	std::string sample_status_to_str(int sample_status);
};

#endif // __SAMPLER_HPP
