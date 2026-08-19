/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/mysql_db.hpp"

mysql_db::mysql_db(mysql_conn _mysql_conn) // class constructor
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	try
	{
		driver = get_driver_instance(); // protected

		conn.reset(driver->connect(_mysql_conn.host, _mysql_conn.user_name, _mysql_conn.password)); // connect to mysql
		conn->setClientOption("OPT_RECONNECT", &reconnect_state);
		conn->setSchema(_mysql_conn.database);

		INFO << "successfully connected to " << _mysql_conn.host << "." << _mysql_conn.database;
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

mysql_db::~mysql_db(void) // class destructor
{
	INFO << "started";

	try
	{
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

// Read

std::vector<std::string> mysql_db::string_from_mysql(std::string query, std::string column_name)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	bool debug = false;

	if (debug)
	{
		DEBUG << "started";
	}

	std::vector<std::string> svec;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		res.reset(stmt->executeQuery(query));

		while (res->next())
		{
			svec.push_back(res->getString(column_name));
		}

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	/*if (svec.size() < 1)
	{
		ERROR << "return vector size is 0 (Empty set)";
		throw -3;
	}*/

	if (debug)
	{
		DEBUG << "ended";
	}

	return svec;
}

std::vector<float> mysql_db::int_from_mysql(std::string query, std::string column_name)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	bool debug = false;

	if (debug)
	{
		DEBUG << "started";
	}

	std::vector<float> fvec;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		res.reset(stmt->executeQuery(query));

		while (res->next())
		{
			fvec.push_back(res->getInt(column_name));
		}

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	if (fvec.size() < 1)
	{
		ERROR << "return vector size is 0 (Empty set)";
		throw -6;
	}

	if (debug)
	{
		DEBUG << "ended";
	}

	return fvec;
}

std::vector<float> mysql_db::float_from_mysql(std::string query, std::string column_name)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	bool debug = false;

	if (debug)
	{
		DEBUG << "started";
	}

	std::vector<float> fvec;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		res.reset(stmt->executeQuery(query));

		while (res->next())
		{
			fvec.push_back(res->getDouble(column_name));
		}

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	if (fvec.size() < 1)
	{
		ERROR << "return vector size is 0 (Empty set)";
		throw -6;
	}

	if (debug)
	{
		DEBUG << "ended";
	}

	return fvec;
}

std::vector<float> mysql_db::floats_from_mysql(std::string query, std::vector<std::string> column_names)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	bool debug = false;

	if (debug)
	{
		DEBUG << "started";
	}

	std::vector<float> fvec;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		res.reset(stmt->executeQuery(query));

		while (res->next())
		{
			for (size_t i = 0; i < column_names.size(); i++)
			{
				fvec.push_back(res->getDouble(column_names.at(i)));
			}
		}

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	if (fvec.size() < 1)
	{
		ERROR << "return vector size is 0 (Empty set)";
		throw -6;
	}

	if (debug)
	{
		DEBUG << "ended";
	}

	return fvec;
}

// Write

void mysql_db::int_to_mysql(std::string query, int starting_ID, std::vector<float> data_to_write)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	bool debug = false;

	if (debug)
	{
		DEBUG << "started";
	}

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		pstmt.reset(conn->prepareStatement(query));
		for (int i = 0; i < (int)data_to_write.size(); i++)
		{
			pstmt->setInt(1, (int)data_to_write.at(i));
			pstmt->setInt(2, starting_ID + i);
			pstmt->executeUpdate();
		}

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	if (debug)
	{
		DEBUG << "ended";
	}

	return;
}

void mysql_db::float_to_mysql(std::string query, std::vector<float> data_to_write, std::vector<float> data_ids)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	bool debug = false;

	if (debug)
	{
		DEBUG << "started";
	}

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		pstmt.reset(conn->prepareStatement(query));
		for (int i = 0; i < (int)data_to_write.size(); i++)
		{
			pstmt->setDouble(1, data_to_write.at(i));
			pstmt->setInt(2, data_ids.at(i));
			pstmt->executeUpdate();
		}
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	if (debug)
	{
		DEBUG << "ended";
	}

	return;
}

void mysql_db::execute_mysql_query(std::string query)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	bool debug = false;

	if (debug)
	{
		DEBUG << "started";
	}

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	if (debug)
	{
		DEBUG << "ended";
	}

	return;
}

// Stored Procedures

/// General

void mysql_db::InsertAlarmHistory(int level, std::string description, std::string solution)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	bool debug = false;

	if (debug)
	{
		INFO << "started";
	}

	std::vector<float> fvec;
	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL InsertAlarmHistory(" +
				std::to_string(level) + "," +
				"\"" + description + "\"" + "," +
				"\"" + solution + "\"" +
				")";
		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	if (debug)
	{
		INFO << "ended";
	}

	return;
}

/// Water Station

std::vector<float> mysql_db::GetBalanceAccessCode(std::string access_number)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::vector<float> fvec;
	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL GetBalanceAccessCode(\"" + access_number + "\")";
		stmt->execute(query);
		do
		{
			res.reset(stmt->getResultSet());
			while (res->next())
			{
				fvec.push_back(res->getDouble("cardcount"));
				fvec.push_back(res->getDouble("cardtype"));
				fvec.push_back(res->getDouble("Balance"));
				fvec.push_back(res->getDouble("TicketNumber"));
				fvec.push_back(res->getDouble("PIN"));
				fvec.push_back(res->getDouble("col5"));	 // truck_capacity
				fvec.push_back(res->getDouble("col6"));	 // truck_capacity_balance (account_balance)
				fvec.push_back(res->getDouble("col7"));	 // truck_number
				fvec.push_back(res->getDouble("col8"));	 // Default ProductType
				fvec.push_back(res->getDouble("col9"));	 // access_code_id
				fvec.push_back(res->getDouble("col10")); // sample_volume_level
				fvec.push_back(res->getDouble("col11")); // truck status (active: 1, inactive: 0)
				fvec.push_back(res->getDouble("col12")); // Station Volume limit Enabled
				fvec.push_back(res->getDouble("col13")); // Station Volume Limit
				fvec.push_back(res->getDouble("col14")); // Customer Volume Limit Enabled
				fvec.push_back(res->getDouble("col15")); // Customer Volume Limit
				fvec.push_back(res->getDouble("col16")); // Truck Tare Weight
			}
		} while (stmt->getMoreResults());

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return fvec;
}

void mysql_db::InsertPayment(int account_number, int eport_trans_num, float amount, std::string cc_last_4)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL InsertPayment(" + std::to_string(account_number) + "," + std::to_string(eport_trans_num) + "," + std::to_string(amount) + ",'" + cc_last_4 + "')";
		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mysql_db::InsertWaterWithAccessCode(std::string access_number, int VolumeEntered, int VolumeDispensed, int alarm_code, int spare5, int product_type, int transaction_time, bool cash_payment, float cash_balance, std::string spare12, std::string spare13, std::string spare14, int fill_point_num)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL InsertWaterWithAccessCode(" +
				access_number + "," +
				std::to_string(VolumeEntered) + "," +
				std::to_string(VolumeDispensed) + "," +
				std::to_string(alarm_code) + "," +
				std::to_string(spare5) + "," +
				std::to_string(product_type) + "," +
				std::to_string(transaction_time) + "," +
				std::to_string(cash_payment) + "," +
				std::to_string(cash_balance) + "," +
				"'" + spare12 + "'," +
				"'" + spare13 + "'," +
				"'" + spare14 + "'," +
				std::to_string(fill_point_num) +
				")";

		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

/// Dump Station

std::vector<float> mysql_db::GetTruckNumber(std::string prox_card_data) // prox card data to truck number and information
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::vector<float> fvec;
	std::string query;
	bool debug = false;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL GetTruckNumber('" + prox_card_data + "')";
		if (debug)
			INFO << "query = " << query;
		stmt->execute(query);
		do
		{
			res.reset(stmt->getResultSet());
			while (res->next())
			{
				fvec.push_back(res->getDouble("col1")); // truck number
				fvec.push_back(res->getDouble("col2")); // status >>
														// 0: not OK
														// 1: OK, not debit
														// 2: inactive
														// 3: OK, debit (check truck capacity & capacity balance)
				fvec.push_back(res->getDouble("col3")); // truck capacity balance
				fvec.push_back(res->getDouble("col4")); // truck capacity
				fvec.push_back(res->getDouble("col5")); // sample next load >> 0: no; 1: yes
				fvec.push_back(res->getDouble("col6")); // volume to sample at
				fvec.push_back(res->getDouble("col7")); // truck PIN
				fvec.push_back(res->getDouble("col8")); // default product type
			}
		} while (stmt->getMoreResults());

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return fvec;
}

void mysql_db::InsertWasteWithManifest(int truck_number, int dispensed_volume, int alarm_code, int transaction_time, float spare_9, float ph, int product_type)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::vector<float> fvec;
	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL InsertWasteWithManifest(" +
				std::to_string(truck_number) + "," +
				std::to_string(dispensed_volume) + "," +
				std::to_string(alarm_code) + "," +
				std::to_string(transaction_time) + "," +
				std::to_string(spare_9) + "," +
				std::to_string(ph) + "," +
				std::to_string(product_type) +
				")";
		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mysql_db::InsertWasteWithTruck(int truck_number, int desired_volume, int flow_acc, int sample_occured, float ph, float spare_1, float spare_2, float spare_3, int waste_type, float spare_4, int alarm_code, int transaction_time, float spare_9, std::string manifest_number, float spare_5)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::vector<float> fvec;
	std::string query;
	bool debug = true;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL InsertWasteWithTruck(" +
				std::to_string(truck_number) + "," +
				std::to_string(desired_volume) + "," +
				std::to_string(flow_acc) + "," +
				std::to_string(sample_occured) + "," +
				std::to_string(ph) + "," +
				std::to_string(spare_1) + "," +
				std::to_string(spare_2) + "," +
				std::to_string(spare_3) + "," +
				std::to_string(waste_type) + "," +
				std::to_string(spare_4) + "," +
				std::to_string(alarm_code) + "," +
				std::to_string(transaction_time) + "," +
				std::to_string(spare_9) + "," +
				"'" + manifest_number + "'," +
				std::to_string(spare_5) +
				")";
		if (debug)
			INFO << "query = " << query;
		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

/// Receipts

std::vector<std::vector<std::string>> mysql_db::access_number_receipt(std::string access_number, int fill_point_num)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::vector<std::vector<std::string>> fvec;
	std::vector<std::string> vret_row;
	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL spsPrintOrder('" +
				access_number + "','" +
				std::to_string(fill_point_num) + "')";
		stmt->execute(query);
		do
		{
			res.reset(stmt->getResultSet());
			while (res->next())
			{
				vret_row.clear();
				vret_row.push_back(res->getString("col1"));
				vret_row.push_back(res->getString("col2"));
				fvec.push_back(vret_row);
			}
		} while (stmt->getMoreResults());

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return fvec;
}

std::vector<std::vector<std::string>> mysql_db::truck_receipt(int truck_number)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::vector<std::vector<std::string>> fvec;
	std::vector<std::string> vret_row;
	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL GetPrintOrder(" + std::to_string(truck_number) + ")";
		stmt->execute(query);
		do
		{
			res.reset(stmt->getResultSet());
			while (res->next())
			{
				vret_row.clear();
				vret_row.push_back(res->getString("col1"));
				vret_row.push_back(res->getString("col2"));
				fvec.push_back(vret_row);
			}
		} while (stmt->getMoreResults());

		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return fvec;
}

// Other

void mysql_db::insertScaleRecord(int access_code_id, int product_type, int weight)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL spiScaleRecords(" +
				std::to_string(access_code_id) + "," +
				std::to_string(product_type) + "," +
				std::to_string(weight) +
				")";
		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mysql_db::insertScaleDumpRecord(int truck_number, int product_type, int alarm, int accumulation, int time, float spare_9)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "CALL spiScaleDumpRecords(" +
				std::to_string(truck_number) + "," +
				std::to_string(product_type) + "," +
				std::to_string(alarm) + "," +
				std::to_string(accumulation) + "," +
				std::to_string(time) + "," +
				std::to_string(spare_9) +
				")";
		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}

void mysql_db::insertBlackListRecord(int access_code_id)
{
	boost::mutex::scoped_lock lock(mutex); // prevent multiple thread access

	INFO << "started";

	std::string query;

	try
	{
		driver->threadInit(); // prevents multiple open connections

#ifndef VER_1_1_3_USED
		if (conn.get() == NULL)
		{
			WARNING << "connection is not open/alive";
			conn->reconnect();
		}

		if (!conn->isValid())
		{
			WARNING << "connection is not valid";
			conn->reconnect();
		}
#endif

		stmt.reset(conn->createStatement());
		query = "insert into BlackList (CreateDate, AccessCodeID) values (now(), " + std::to_string(access_code_id) + ")";
		stmt->execute(query);
		driver->threadEnd();
	}
	catch (sql::SQLException &e)
	{
		ERROR << "e.what() = " << e.what() << "; query = " << query << "; MySQL Error Code = " << e.getErrorCode() << "; SQLState = " << e.getSQLState();
		throw -1;
	}
	catch (const std::exception &e)
	{
		ERROR << "e.what() = " << e.what();
		throw -2;
	}

	INFO << "ended";

	return;
}
