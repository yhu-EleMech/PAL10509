/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#ifndef MYSQL_DB_HPP
#define MYSQL_DB_HPP

#include <string>
#include <vector>

#include <boost/shared_ptr.hpp>
#include <boost/thread/mutex.hpp>
#include "logging.hpp"

#include <mysql_connection.h>
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>
#include <cppconn/prepared_statement.h>

// dpkg -s libmysqlcppconn-dev | grep "Version"
// use for eBox's
// #define VER_1_1_3_USED

class mysql_db
{
public:
	struct mysql_conn
	{
		std::string host;
		std::string user_name;
		std::string password;
		std::string database;
	};

	mysql_db(mysql_conn _mysql_conn);
	~mysql_db(void);

	// read
	std::vector<std::string> string_from_mysql(std::string query, std::string column_name);
	std::vector<float> int_from_mysql(std::string query, std::string column_name);
	std::vector<float> float_from_mysql(std::string query, std::string column_name);
	std::vector<float> floats_from_mysql(std::string query, std::vector<std::string> column_names);

	// write
	void int_to_mysql(std::string query, int starting_ID, std::vector<float> data_to_write);
	void float_to_mysql(std::string query, std::vector<float> data_to_write, std::vector<float> data_ids);
	void execute_mysql_query(std::string query);

	// Stored Procedures

	/// General
	void InsertAlarmHistory(int level, std::string description, std::string solution);

	/// Water Station
	std::vector<float> GetBalanceAccessCode(std::string access_number);
	void InsertPayment(int account_number, int eport_trans_num, float amount, std::string cc_last_4);
	void InsertWaterWithAccessCode(std::string access_number, int VolumeEntered, int VolumeDispensed, int alarm_code, int spare5, int product_type, int transaction_time, bool cash_payment, float cash_balance, std::string spare12, std::string spare13, std::string spare14, int fill_point_num);

	/// Dump Station
	std::vector<float> GetTruckNumber(std::string prox_card_data);
	void InsertWasteWithManifest(int truck_number, int dispensed_volume, int alarm_code, int transaction_time, float spare_9, float flow_ph, int product_type);
	void InsertWasteWithTruck(int truck_number, int desired_volume, int flow_acc, int sample_occured, float avg_ph, float spare_1, float spare_2, float spare_3, int waste_type, float spare_4, int alarm_code, int transaction_time, float spare_9, std::string manifest_number, float spare_5);

	/// Receipts
	std::vector<std::vector<std::string>> access_number_receipt(std::string access_number, int fill_point_num);
	std::vector<std::vector<std::string>> truck_receipt(int truck_number);

	// Other
	void insertScaleRecord(int access_code_id, int product_type, int weight);
	void insertScaleDumpRecord(int truck_number, int product_type, int alarm, int accumulation, int tim, float spare_9);
	void insertBlackListRecord(int access_code_id);

private:
	boost::mutex mutex;
	bool reconnect_state = true;

	sql::Driver *driver;
	boost::shared_ptr<sql::Connection> conn;
	boost::shared_ptr<sql::Statement> stmt;
	boost::shared_ptr<sql::ResultSet> res;
	boost::shared_ptr<sql::PreparedStatement> pstmt;
};

#endif
