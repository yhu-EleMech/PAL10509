/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef PLCTAG_HPP
#define PLCTAG_HPP

#include <boost/thread/mutex.hpp>

#include <string>
#include <vector>
#include <libplctag.h>
#include "logging.hpp"

class plctag
{
public:
	plctag(int plc_prot, std::string ip_address, bool debug, int station_ID, bool custom_scada_used, bool multi_station_plc_used, bool multi_station_plc_second);
	~plctag();

	// Read
	std::vector<float> read_tag(int tag_num, int timeout, int element_size, int element_count);
	std::vector<std::string> read_tag_str(int tag_num, int timeout, int element_size, int element_count);

	// Write
	void write_tag(int tag_num, int timeout, int element_size, std::vector<float> fvec);
	void write_tag_str(int tag_num, int timeout, int element_size, std::vector<std::string> fvec);

	// Variables
	enum PLC_PROT // <https://github.com/libplctag/libplctag/wiki/Tag-String-Attributes#required-ab-specific-attributes>
	{
		PROT_AB_PLC = 1,	 // PLC, PLC5, SLC, SLC500
		PROT_AB_MLGX800 = 2, // MicroLogix 800 series
		PROT_AB_MLGX = 3,	 // MicroLogix 1000-1400
		PROT_AB_LGX = 4,	 // CompactLogix, ControlLogix, FlexLogix
	};
	enum ELE_SIZE // element size
	{
		ELE_BOOL = 1,
		ELE_INT = 2,
		ELE_DINT_ = 4,
		ELE_FLOAT = 4,
		ELE_STRING = 88,
	};

private:
	// Connection
	void create_tag(int tag_num, int plc_prot, int timeout, std::string ip_address, std::string element_name, int element_size, int element_count);

	// Variables
	bool debug;
	boost::mutex mutex;
	std::string plc_protocol = "ab_eip";
	int share_session = 1; // 1: shares TCP connection with other tags at same IP address; 0: off
	int str_data_size = 82;
	std::vector<int32_t> tag;
};

#endif
