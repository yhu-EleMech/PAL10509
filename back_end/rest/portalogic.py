#!/usr/bin/python

# This file is subject to the terms and conditions defined in
# file 'LICENSE.txt', which is part of this source code.

# Run app:
# DEV: uvicorn portalogic:app --reload --host 0.0.0.0 --port 8080
# PROD: gunicorn -w 4 -b 0.0.0.0:8080 -k uvicorn.workers.UvicornWorker portalogic:app


import log
import os
import os.path
import io
import threading
import time
import simplejson as json
import mysql.connector
import uuid
import yaml
from benedict import benedict
import subprocess
from datetime import datetime
import configparser

from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from fastapi.encoders import jsonable_encoder
from fastapi.responses import FileResponse
from pydantic import BaseModel
import models  # models.py

# Configuration

# region

VERSION = "2.5.1"
DATABASE = "PortALogic5"
NETPLAN = "/etc/netplan/01-network-manager-all.yaml"
CONFIG = "/home/elemech/Documents/pal/config.yaml"
NTP_CONFIG = "/etc/ntp.conf"
FAVICON_PATH = "/home/elemech/Documents/pal/rest/favicon.ico"

logger = log.setup_custom_logger("root")

# endregion

# Initialization

# region

app = FastAPI()
app.add_middleware(
    CORSMiddleware,
    allow_credentials=True,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)
logger.info(f"portalogic REST started; version = {VERSION}")

# endregion

# portalogic_station client app

# region

# GET requests


@app.get("/get_startup_info")
def get_startup_info():
    try:
        debug = False
        ret_obj = {}

        # connect to database
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query LookUpInt
        cursor.execute("SELECT * FROM LookUpInt")
        for row in cursor:
            ret_obj[row["Description"]] = round(row["Val"], 2)

        # query LocalPLC
        cursor.execute(
            "select StationID, StationType, MaxPickups, DefaultState, TelerikCloudJobNumber, StationOpenClosed from LocalPLC"
        )
        for row in cursor:
            for key, value in row.items():
                ret_obj[key] = value

        # query LookUpInt
        cursor.execute("SELECT Val FROM Parameters where ID = 127")
        for row in cursor:
            ret_obj["tankFlushTime"] = row["Val"]

        # query StationConfig
        cursor.execute("SELECT * FROM StationConfig")
        for row in cursor:
            ret_obj[row["Description"]] = bool(row["Val"])

        # query PrintLines
        cursor.execute("SELECT * FROM PrintLines")
        for row in cursor:
            ret_obj["printer_line" + str(row["ID"])] = row["Val"]

        # add extra fields
        if int(ret_obj["unit"]) == 1:
            ret_obj["unitName"] = "Gallons"
            ret_obj["unitNamePerMin"] = "GPM"
        elif int(ret_obj["unit"]) == 2:
            ret_obj["unitName"] = "Liters"
            ret_obj["unitNamePerMin"] = "LPM"
        elif int(ret_obj["unit"]) == 3:
            ret_obj["unitName"] = "Barrels"
            ret_obj["unitNamePerMin"] = "BBLPM"
        elif int(ret_obj["unit"]) == 4:
            ret_obj["unitName"] = "Imperial Gallons"
            ret_obj["unitNamePerMin"] = "IGALPM"
        elif int(ret_obj["unit"]) == 5:
            ret_obj["unitName"] = "Cubic Meters"
            ret_obj["unitNamePerMin"] = "M^3PM"
        else:
            logger.error("unit unhanlded >> unit = " + ret_obj["unit"])

        # get timezone
        timezoneCity = ""
        timezone_line = subprocess.getoutput("timedatectl | grep 'Time zone:'")
        # Time zone: America/Los_Angeles (PST, -0800)
        timezone_lines = timezone_line.split()
        if len(timezone_lines) > 2:
            timezoneCity = timezone_lines[2]
        ret_obj["timezoneCity"] = timezoneCity

        # get host name
        hostname = subprocess.getoutput("hostname")
        ret_obj["hostname"] = hostname

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_product_types")
async def get_product_types():
    try:
        debug = False
        ret_arr = []

        # query data
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)
        cursor.execute(
            "SELECT * FROM ProductType WHERE DeleteInd = 0 ORDER BY Description"
        )
        for row in cursor:
            ret_arr.append(row)

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_arr = {json.dumps(ret_arr)}")
        return ret_arr
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_wgn")
async def get_wgn():
    try:
        # test: http://10.0.0.2:8080/get_wgn

        debug = False
        ret_arr = []

        # connect to mysql
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query data
        strSQL = "select * from WasteGenerator where DeleteInd = 0 order by wgname asc"
        cursor.execute(strSQL)
        for row in cursor:
            ret_arr.append(
                {
                    "wgnumber": row["wgnumber"],
                    "wgname": row["wgname"],
                    "ProductType": row["ProductType"],
                    "Address": row["Address"],
                    "City": row["City"],
                    "State": row["State"],
                    "Zip": row["Zip"],
                    "PhoneNumber": row["PhoneNumber"],
                    "ActiveInd": row["ActiveInd"],
                    "SourceType": row["SourceType"],
                    "SubType": row["SubType"],
                    "userdef1": row["userdef1"],
                    "userdef2": row["userdef2"],
                    "Notes": row["Notes"],
                }
            )

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_arr = {json.dumps(ret_arr)}")
        return ret_arr
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/check_alive")
async def check_alive():
    try:
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_last_order")
async def get_last_order():
    try:
        debug = False
        ret_obj = {}

        # query data
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)
        cursor.execute("select * from Orders order by pkOrders desc limit 1")
        for row in cursor:
            ret_obj = row

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


# POST requests


@app.post("/validate_account")
async def validate_account(data: models.AccessNumber):
    try:
        # test: http://10.0.0.2:8080/validate_account/%7B%22access_number%22:1%7D

        debug = False
        data = jsonable_encoder(data)
        ret_obj = {}

        if debug:
            logger.info("access_number = " + data["access_number"])

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # get data
        cursor.callproc("GetBalanceAccessCode", [data["access_number"]])
        sql_ret = [r.fetchall() for r in cursor.stored_results()]
        if debug:
            logger.info("sql_ret = " + json.dumps(sql_ret))
        result = sql_ret[0][0]

        # build return
        ret_obj["account_status"] = result["cardcount"]
        ret_obj["account_type"] = result["cardtype"]
        ret_obj["account_balance"] = result["Balance"]
        ret_obj["account_number"] = result["TicketNumber"]
        ret_obj["access_pin"] = result["PIN"]
        ret_obj["truck_capacity"] = result["col5"]
        ret_obj["truck_capacity_balance"] = result["col6"]
        ret_obj["truck_number"] = result["col7"]
        ret_obj["product_type"] = result["col8"]
        ret_obj["access_code_id"] = result["col9"]
        ret_obj["sample_volume_level"] = result["col10"]
        ret_obj["truck_active"] = bool(result["col11"])
        ret_obj["station_vol_limit_enabled"] = bool(result["col12"])
        ret_obj["station_vol_limit"] = result["col13"]
        ret_obj["customer_vol_limit_enabled"] = bool(result["col14"])
        ret_obj["customer_vol_limit"] = result["col15"]

        # get truck spare
        cursor.execute(
            "select Spare1 from Truck where TruckNumber = "
            + str(ret_obj["truck_number"])
            + " and DeleteInd = 0"
        )
        for row in cursor:
            for key, value in row.items():
                ret_obj["truck_spare1"] = value

        # close connection
        cursor.close()
        cnx.close()

        # return
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/getProductTypes_byAccessCode")
async def getProductTypes_byAccessCode(data: models.AccessNumber):
    try:
        # test: http://10.10.0.158:8080/getProductTypes_byAccessCode/{"access_number":"32"}
        debug = False
        data = jsonable_encoder(data)
        ret_arr = []

        # connect to mysql
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # build query
        query = "select b.ProductTypeID, b.Description, b.CostPerUnit, b.WType, b.SubType from Customer_ProductType a "
        query += " inner join ProductType b on a.ProductTypeID = b.ProductTypeID "
        query += " inner join AccessCode c on c.fkCustomer = a.fkCustomer "
        query += " where c.Codes = '" + str(data["access_number"]) + "'"
        query += " and a.DeleteInd = 0 ORDER BY b.Description"

        # execute query and get data
        cursor.execute(query)
        for row in cursor:
            ret_arr.append(row)

        # close connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_arr = {json.dumps(ret_arr)}")
        return ret_arr
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/get_wgn_by_allowed_customers")
async def get_wgn_by_allowed_customers(data: models.TruckNumber):
    try:
        debug = False
        data = jsonable_encoder(data)
        ret_arr = []

        # get data
        # test: http://10.0.0.2:8080/get_wgn_by_allowed_customers/{"truck_number":7}

        if debug:
            logger.info("truck_number = " + str(data["truck_number"]))

        # connect to mysql
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query data
        strSQL = "select b.wgnumber, b.wgname, b.ProductType, b.Address, b.City, b.State, b.Zip, b.PhoneNumber, b.ActiveInd, b.SourceType,b.SubType,b.userdef1,b.userdef2,b.Notes  "
        strSQL += "from WasteGenerator_Customer a "
        strSQL += "inner join WasteGenerator b on b.wgnumber = a.wgnumber "
        strSQL += f"inner join Truck c on c.fkCustomer = a.fkCustomer where TruckNumber = {str(data['truck_number'])} "
        strSQL += "and a.DeleteInd = 0 and b.DeleteInd = 0 order by wgname asc"
        cursor.execute(strSQL)
        for row in cursor:
            ret_arr.append(
                {
                    "wgnumber": row["wgnumber"],
                    "wgname": row["wgname"],
                    "ProductType": row["ProductType"],
                    "Address": row["Address"],
                    "City": row["City"],
                    "State": row["State"],
                    "Zip": row["Zip"],
                    "PhoneNumber": row["PhoneNumber"],
                    "ActiveInd": row["ActiveInd"],
                    "SourceType": row["SourceType"],
                    "SubType": row["SubType"],
                    "userdef1": row["userdef1"],
                    "userdef2": row["userdef2"],
                    "Notes": row["Notes"],
                }
            )

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_arr = {json.dumps(ret_arr)}")
        return ret_arr
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/update_fog")
async def update_fog(data: models.UpdateFog):
    try:
        debug = True
        data = jsonable_encoder(data)

        if debug:
            logger.info(
                f"truck_number = {str(data['truck_number'])}; total_vol = {str(data['total_vol'])}; manifest_product_type_id = {str(data['manifest_product_type_id'])}; manifest_cost_per_unit = {str(data['manifest_cost_per_unit'])}; pickups = {json.dumps(data['pickups'])}"
            )

        # connect to mysql
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # clear backlog of unprocessed pickups for this truck
        strSQL = f"update Pickup set Processed = 1, incloud = 1 where Processed = 0 and TruckNumber = {str(data['truck_number'])}"
        cursor.execute(strSQL)

        # clear backlog of unprocessed manifests for this truck
        strSQL = f"update Manifest set Processed = 1, incloud = 1 where Processed = 0 and TruckNumber = {str(data['truck_number'])}"
        cursor.execute(strSQL)

        # get station ID
        station_ID = 0
        cursor.execute("select StationID from LocalPLC")
        for row in cursor:
            station_ID = row["StationID"]

        # create manifest unique ID
        manifest_unique_id = "S" + str(station_ID) + "-" + str(datetime.utcnow())

        # insert into manifest table
        strSQL = "insert into Manifest(ManifestUniqueID, TelerikID, StationID, TruckNumber, fkOrders, CreateDate, UtcCreateDate, TotalVolume, ManifestNumber, Processed, incloud, ProductTypeID, CostPerUnit) "
        strSQL += f"values('{manifest_unique_id}', '', {str(station_ID)}, {str(data['truck_number'])}, 0, Now(), utc_timestamp(), {str(data['total_vol'])}, '{data['pickups'][0]['ManifestNumber']}', 0, 0, {str(data['manifest_product_type_id'])}, {str(data['manifest_cost_per_unit'])})"
        if debug:
            logger.info("insert into manifest table query = " + strSQL)
        cursor.execute(strSQL)

        # insert pickups
        for pickup in data["pickups"]:
            # get volume ratio
            VolumeRatio = pickup["Volume"] / data["total_vol"]

            # build query
            strSQL = "insert into Pickup(StationID,TruckNumber,fkOrders,PickupDate,Volume,initials,ManifestNumber,ManifestUniqueID,ManifestTelerikID,wgnumber,ProductTypeID,Address,City,State,Zip,Processed,incloud,UtcPickupDate,WasteGeneratorName,VolumeRatio) "
            strSQL += "values(" + str(station_ID) + ","
            strSQL += str(pickup["TruckNumber"]) + ",0,Now(),"
            strSQL += str(pickup["Volume"]) + ",'"
            strSQL += pickup["initials"] + "','"
            strSQL += pickup["ManifestNumber"] + "','"
            strSQL += manifest_unique_id + "','',"
            strSQL += str(pickup["WasteGeneratorID"]) + ","
            strSQL += str(pickup["ProductType"]) + ",'"
            strSQL += pickup["Address"] + "','"
            strSQL += pickup["City"] + "','"
            strSQL += pickup["State"] + "','"
            strSQL += pickup["Zip"] + "',"
            strSQL += "0,0,utc_timestamp(),'"
            strSQL += pickup["WasteGeneratorName"] + "',"
            strSQL += str(VolumeRatio) + ")"
            if debug:
                logger.info("insert pickup query = " + strSQL)

            # execute query
            cursor.execute(strSQL)

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # return
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/checkOpenScaleRecords")
async def checkOpenScaleRecords(data: models.AccessCodeID):
    try:
        debug = False
        data = jsonable_encoder(data)
        ret_obj = {}

        if debug:
            logger.info(f"access_code_id = {str(data['access_code_id'])}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query LocalPLC
        cursor.execute(
            f"SELECT count(*) as count FROM ScaleRecords WHERE AccessCodeID = {str(data['access_code_id'])} AND Closed = 0"
        )
        for row in cursor:
            for key, value in row.items():
                ret_obj[key] = value

        # close connection
        cursor.close()
        cnx.close()

        # return
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/checkScaleOpenRecords")
async def checkScaleOpenRecords(data: models.AccessCodeID):
    try:
        debug = False
        data = jsonable_encoder(data)
        ret_obj = {}

        if debug:
            logger.info(f"access_code_id = {str(data['access_code_id'])}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query LocalPLC
        cursor.execute(
            f"SELECT count(*) as count FROM ScaleOpenRecords WHERE AccessCodeID = {str(data['access_code_id'])}"
        )
        for row in cursor:
            for key, value in row.items():
                ret_obj[key] = value

        # close connection
        cursor.close()
        cnx.close()

        # return
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/getProductType")
async def checkOpenScaleRecords(data: models.ProductTypeID):
    try:
        debug = False
        data = jsonable_encoder(data)
        ret_obj = {}

        if debug:
            logger.info(f"product_type_id = {str(data['product_type_id'])}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query LocalPLC
        cursor.execute(
            f"SELECT * FROM ProductType where ProductTypeID = {str(data['product_type_id'])}"
        )
        for row in cursor:
            ret_obj = row

        # close database connection
        cursor.close()
        cnx.close()

        # return
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/check_black_list")
async def check_black_list(data: models.AccessCodeID):
    try:
        debug = False
        data = jsonable_encoder(data)
        ret_obj = {}

        if debug:
            logger.info(f"access_code_id = {str(data['access_code_id'])}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query LocalPLC
        cursor.execute(
            f"SELECT count(*) as count FROM BlackList WHERE AccessCodeID = {str(data['access_code_id'])}"
        )
        for row in cursor:
            for key, value in row.items():
                ret_obj[key] = value

        # close connection
        cursor.close()
        cnx.close()

        # return
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


# endregion

# linux-kiosk-admin

# region

# GET requests

# region


@app.get("/get_interfaces1")
async def get_interfaces1():
    try:
        debug = True
        ret_obj = {}

        # get network data
        with open(NETPLAN, "r") as stream:
            try:
                netplan_config = yaml.safe_load(stream)
                if debug:
                    logger.debug("netplan_config = " + json.dumps(netplan_config))
                stream.close()
            except yaml.YAMLError as e:
                logger.error(f"error = {str(e)}")
                raise HTTPException(status_code=500, detail=str(e))
        network = netplan_config.get("network")
        if debug:
            logger.debug("network = " + json.dumps(network))

        # Bridge 0
        br0_addresses = ""
        br0_gateway = ""
        br0_nameservers = ""

        bridges = network.get("bridges", "")
        if bridges:
            if debug:
                logger.debug("bridges = " + json.dumps(bridges))
            br0 = bridges.get("br0", "")
            if br0:
                br0_addresses = br0.get("addresses", "")
                routes = br0.get("routes", "")
                nameservers = br0.get("nameservers", "")
                if routes:
                    br0_gateway = routes[0].get("via", "")
                if nameservers:
                    br0_nameservers = nameservers.get("addresses", "")

        # Ethernet Ports
        eth0_mac = ""
        eth0_addresses = ""
        eth0_gateway = ""
        eth0_nameservers = ""
        eth1_mac = ""
        eth1_addresses = ""
        eth1_gateway = ""
        eth1_nameservers = ""

        ethernets = network.get("ethernets", "")
        if ethernets:
            if debug:
                logger.debug("ethernets = " + json.dumps(ethernets))
            eth0 = ethernets.get("eth0", "")  # LAN1
            eth1 = ethernets.get("eth1", "")
            if eth0:
                eth0_addresses = eth0.get("addresses", "")
                routes = eth0.get("routes", "")
                nameservers = eth0.get("nameservers", "")
                match = eth0.get("match", "")
                if routes:
                    eth0_gateway = routes[0].get("via", "")
                if nameservers:
                    eth0_nameservers = nameservers.get("addresses", "")
                if match:
                    eth0_mac = match.get("macaddress", "")
            if eth1:
                eth1_addresses = eth1.get("addresses", "")
                routes = eth1.get("routes", "")
                nameservers = eth1.get("nameservers", "")
                match = eth1.get("match", "")
                if routes:
                    eth1_gateway = routes[0].get("via", "")
                if nameservers:
                    eth1_nameservers = nameservers.get("addresses", "")
                if match:
                    eth1_mac = match.get("macaddress", "")

        # Wi-Fi
        wifi_addresses = ""
        wifi_gateway = ""
        wifi_nameservers = ""
        wifi_ssid = ""
        wifi_ssid_password = ""

        wifis = network.get("wifis", "")
        if wifis:
            if debug:
                logger.debug("wifis = " + json.dumps(wifis))
            wifi = wifis.get("wlp1s0", "")
            if wifi:
                wifi_addresses = wifi.get("addresses", "")
                routes = wifi.get("routes", "")
                nameservers = wifi.get("nameservers", "")
                if routes:
                    wifi_gateway = routes[0].get("via", "")
                if nameservers:
                    wifi_nameservers = nameservers.get("addresses", "")
                wifi_access_points = wifi.get("access-points", "")
                for key in wifi_access_points.keys():
                    wifi_ssid = key
                wifi_ssid_password = wifi_access_points[wifi_ssid].get("password", "")

        # add to response
        ret_obj["br0_addresses"] = br0_addresses
        ret_obj["br0_gateway"] = br0_gateway
        ret_obj["br0_nameservers"] = br0_nameservers

        ret_obj["eth0_mac"] = eth0_mac
        ret_obj["eth0_addresses"] = eth0_addresses
        ret_obj["eth0_gateway"] = eth0_gateway
        ret_obj["eth0_nameservers"] = eth0_nameservers

        ret_obj["eth1_mac"] = eth1_mac
        ret_obj["eth1_addresses"] = eth1_addresses
        ret_obj["eth1_gateway"] = eth1_gateway
        ret_obj["eth1_nameservers"] = eth1_nameservers

        ret_obj["wifi_addresses"] = wifi_addresses
        ret_obj["wifi_gateway"] = wifi_gateway
        ret_obj["wifi_nameservers"] = wifi_nameservers
        ret_obj["wifi_ssid"] = wifi_ssid
        ret_obj["wifi_ssid_password"] = wifi_ssid_password

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # get Controller IP Address
        cursor.execute("select ControllerIpAddress, ReaderIPAddress from LocalPLC")
        for row in cursor:
            ret_obj["contr_ip_addr"] = row["ControllerIpAddress"]
            ret_obj["reader_ip_addr"] = row["ReaderIPAddress"]

        # get NTP server
        # change: sed -i.bak 's/^server .*$/server 192.168.2.2 iburst/' ntp.conf
        ntp_server = ""
        server_line = ""
        with open(NTP_CONFIG, "r") as file_to_read:
            for line in file_to_read:
                if line.startswith("server"):
                    server_line = line
                    break
        # i.e. server 192.168.2.2 iburst
        if server_line:
            lines = server_line.split()
            if len(lines) > 2:
                ntp_server = lines[1]
        ret_obj["ntp_server"] = ntp_server

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        # converts json object to string
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_config")
async def get_config():
    try:
        debug = False

        # get network data
        with open(CONFIG, "r") as stream:
            try:
                config = yaml.safe_load(stream)
                if debug:
                    logger.debug("config = " + json.dumps(config))
                stream.close()
            except yaml.YAMLError as e:
                logger.error(f"error = {str(e)}")
                raise HTTPException(status_code=500, detail=str(e))

        # create return (redundant, but will catch missing parameters)
        retConfig = {
            "general": {
                "job_number": config["general"]["job_number"],
                "accounts_used": config["general"]["accounts_used"],
                "trucks_used": config["general"]["trucks_used"],
                "manifest_pickup_used": config["general"]["manifest_pickup_used"],
                "node_app_used": config["general"]["node_app_used"],
                "black_list_used": config["general"]["black_list_used"],
                "black_list_removal_delay": config["general"][
                    "black_list_removal_delay"
                ],
                "black_list_removal_delay_used": config["general"][
                    "black_list_removal_delay_used"
                ],
            },
            "screen": {
                "auto_manual_fill_screen_used": config["screen"][
                    "auto_manual_fill_screen_used"
                ],
                "nozzle_type_screen_used": config["screen"]["nozzle_type_screen_used"],
                "nozzle_type_string_1": config["screen"]["nozzle_type_string_1"],
                "nozzle_type_string_2": config["screen"]["nozzle_type_string_2"],
                "nozzle_type_string_3": config["screen"]["nozzle_type_string_3"],
                "nozzle_type_string_4": config["screen"]["nozzle_type_string_4"],
                "initial_nozzle_type_num": config["screen"]["initial_nozzle_type_num"],
                "initial_payment_type_num": config["screen"][
                    "initial_payment_type_num"
                ],
                "card_swipe_login": config["screen"]["card_swipe_login"],
                "coins_used": config["screen"]["coins_used"],
                "bill_acceptor_used": config["screen"]["bill_acceptor_used"],
                "key_fob_used": config["screen"]["key_fob_used"],
                "prox_card_used": config["screen"]["prox_card_used"],
            },
            "dispensing": {
                "flow_acc_equals_truck_capacity": config["dispensing"][
                    "flow_acc_equals_truck_capacity"
                ],
                "flow_acc_equals_requested_volume": config["dispensing"][
                    "flow_acc_equals_requested_volume"
                ],
                "requested_volume_equals_truck_capacity": config["dispensing"][
                    "requested_volume_equals_truck_capacity"
                ],
                "simulate_flow": config["dispensing"]["simulate_flow"],
                "flush_valve_used": config["dispensing"]["flush_valve_used"],
            },
            "printer": {
                "used": config["printer"]["used"],
                "debug": config["printer"]["debug"],
                "adv_debug": config["printer"]["adv_debug"],
                "auto_print_receipt": config["printer"]["auto_print_receipt"],
                "conceal_access_number": config["printer"]["conceal_access_number"],
                "access_number_num_show": config["printer"]["access_number_num_show"],
                "hide_flow": config["printer"]["hide_flow"],
                "hide_ph": config["printer"]["hide_ph"],
                "show_manifest": config["printer"]["show_manifest"],
                "num_receipts": config["printer"]["num_receipts"],
                "conn_lost_timeout": config["printer"]["conn_lost_timeout"],
            },
            "webrelay": {
                "used": config["webrelay"]["used"],
                "debug": config["webrelay"]["debug"],
                "adv_debug": config["webrelay"]["adv_debug"],
                "port": config["webrelay"]["port"],
                "timeout": config["webrelay"]["timeout"],
                "x410_used": config["webrelay"]["x410_used"],
                "ups_used": config["webrelay"]["ups_used"],
                "input_4_alarm_used": config["webrelay"]["input_4_alarm_used"],
                "input_4_alarm_name": config["webrelay"]["input_4_alarm_name"],
                "mcp_used": config["webrelay"]["mcp_used"],
            },
            "plc": {
                "used": config["plc"]["used"],
                "debug": config["plc"]["debug"],
                "ab_prot": config["plc"]["ab_prot"],
                "sampling_used": config["plc"]["sampling_used"],
                "flow_ph_used": config["plc"]["flow_ph_used"],
                "flow_cond_used": config["plc"]["flow_cond_used"],
                "high_level_used": config["plc"]["high_level_used"],
                "custom_scada_used": config["plc"]["custom_scada_used"],
                "multi_station_plc_used": config["plc"]["multi_station_plc_used"],
                "multi_station_plc_second": config["plc"]["multi_station_plc_second"],
                "fill_points_used": config["plc"]["fill_points_used"],
                "order_spare9_used": config["plc"]["order_spare9_used"],
                "scada_wait_timeout": config["plc"]["scada_wait_timeout"],
            },
            "modbus_plc": {
                "used": config["modbus_plc"]["used"],
                "debug": config["modbus_plc"]["debug"],
                "adv_debug": config["modbus_plc"]["adv_debug"],
                "port": config["modbus_plc"]["port"],
                "timeout": config["modbus_plc"]["timeout"],
            },
            "keypad": {
                "used": config["keypad"]["used"],
                "debug": config["keypad"]["debug"],
                "type": config["keypad"]["type"],
            },
            "prox_card": {
                "used": config["prox_card"]["used"],
                "debug": config["prox_card"]["debug"],
                "non_standard_card_format": config["prox_card"][
                    "non_standard_card_format"
                ],
                "non_swipe_card": config["prox_card"]["non_swipe_card"],
                "type": config["prox_card"]["type"],
            },
            "barcode_reader": {
                "used": config["barcode_reader"]["used"],
                "debug": config["barcode_reader"]["debug"],
            },
            "eport": {
                "used": config["eport"]["used"],
                "debug": config["eport"]["debug"],
                "card_swipe_timeout": config["eport"]["card_swipe_timeout"],
                "conn_lost_timeout": config["eport"]["conn_lost_timeout"],
                "enter_PIN_used": config["eport"]["enter_PIN_used"],
            },
            "mo_lvk204_25": {
                "used": config["mo_lvk204_25"]["used"],
                "debug": config["mo_lvk204_25"]["debug"],
                "conn_lost_timeout": config["mo_lvk204_25"]["conn_lost_timeout"],
            },
            "sampler": {
                "used": config["sampler"]["used"],
                "debug": config["sampler"]["debug"],
                "conn_lost_timeout": config["sampler"]["conn_lost_timeout"],
                "total_num_bottles": config["sampler"]["total_num_bottles"],
                "sample_vol": config["sampler"]["sample_vol"],
            },
            "eth_socket": {
                "used": config["eth_socket"]["used"],
                "debug": config["eth_socket"]["debug"],
                "port": config["eth_socket"]["port"],
                "timeout": config["eth_socket"]["timeout"],
                "use_keep_alive": config["eth_socket"]["use_keep_alive"],
                "keep_alive_interval": config["eth_socket"]["keep_alive_interval"],
            },
        }

        return retConfig
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_alarm_history")
async def get_alarm_history():
    try:
        debug = False
        ret_arr = []

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query data
        cursor.execute("select * from AlarmHistory order by CreateDate desc")
        for row in cursor:
            ret_arr.append(
                {
                    "pkAlarmHistory": row["pkAlarmHistory"],
                    "CreateDate": str(row["CreateDate"]),
                    "Level": row["Level"],
                    "Description": row["Description"],
                    "Solution": row["Solution"],
                }
            )

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_arr = {json.dumps(ret_arr)}")
        return ret_arr
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_vpn_server_bridge")
async def get_vpn_server_bridge():
    try:
        debug = False

        ret_obj = {}
        openvpn_server_file = "/etc/openvpn/server.conf"

        # get data from OpenVPN server file
        # example line: server-bridge 10.0.0.2 255.255.255.0 10.0.0.50 10.0.0.99
        server_file = open(openvpn_server_file, "r")

        # read lines in file
        lines = server_file.readlines()

        # close file
        server_file.close()

        # find server-bridge line
        line_arr = []
        for line in lines:
            if line.startswith("server-bridge"):
                line_arr = line.split()
                break

        # get data from line
        server_ip = line_arr[1]
        server_subnet = line_arr[2]
        server_dhcp_range_start = line_arr[3]
        server_dhcp_range_end = line_arr[4]

        # get network data
        with open(NETPLAN, "r") as stream:
            try:
                netplan_config = yaml.safe_load(stream)
                if debug:
                    logger.debug("netplan_config = " + json.dumps(netplan_config))
                stream.close()
            except yaml.YAMLError as e:
                logger.error(f"error = {str(e)}")
                raise HTTPException(status_code=500, detail=str(e))

        # bridge 0
        bridges = netplan_config.get("network").get("bridges")
        br0_addresses = ""
        bridge_index = 0
        if bridges is not None:
            br0 = netplan_config.get("network").get("bridges").get("br0")
            br0_addresses = br0["addresses"]

            # find bridge index of server IP
            for idx, addr in enumerate(br0_addresses):
                if addr.find(server_ip) != -1:
                    bridge_index = idx
                    break

        # put data into return object
        ret_obj["server_ip"] = server_ip
        ret_obj["server_subnet"] = server_subnet
        ret_obj["server_dhcp_range_start"] = server_dhcp_range_start
        ret_obj["server_dhcp_range_end"] = server_dhcp_range_end
        ret_obj["br0_addresses"] = br0_addresses
        ret_obj["bridge_index"] = bridge_index

        # return data
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_station_wifi")
async def get_station_wifi():
    try:
        debug = False
        ret_obj = {}

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # get Controller IP Address
        cursor.execute("select Description, Val from StationWiFi")
        for row in cursor:
            ret_obj[row["Description"]] = row["Val"]

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_date_time")
async def get_date_time():
    try:
        debug = False
        ret_obj = {}

        # datetime object containing current date and time
        now = datetime.now()

        # Sun Sep 8 07:06:05 2013
        dt_string = now.strftime("%c")

        ret_obj["data"] = dt_string

        # return data
        if debug:
            logger.info(f"ret_obj = {json.dumps(ret_obj)}")
        return ret_obj
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/get_black_list")
async def get_black_list():
    try:
        debug = False
        ret_arr = []

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # query data
        cursor.execute(
            """
            select a.pkBlackList, a.CreateDate, b.AccessNumber, b.Codes, c.Name, d.TruckNumber
            from BlackList a
            inner join AccessCode b on a.AccessCodeID = b.AccessCodeID
            inner join Customer c on b.fkCustomer = c.pkCustomer
            inner join Truck d on a.AccessCodeID = d.AccessCodeID
            where c.DeleteInd = 0 and d.DeleteInd = 0
            order by a.CreateDate desc
        """
        )
        for row in cursor:
            ret_arr.append(
                {
                    "pkBlackList": row["pkBlackList"],
                    "CreateDate": str(row["CreateDate"]),
                    "AccessNumber": row["AccessNumber"],
                    "Codes": row["Codes"],
                    "Name": row["Name"],
                    "TruckNumber": row["TruckNumber"],
                }
            )

        # close database connection
        cursor.close()
        cnx.close()

        # return data
        if debug:
            logger.info(f"ret_arr = {json.dumps(ret_arr)}")
        return ret_arr
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


# GET requests - commands


@app.get("/restart_portalogic_code")
async def restart_portalogic_code():
    try:
        EXECUTABLE = "echo EleMech0587 | sudo -S pkill portalogic"
        os.system(EXECUTABLE)
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/restart_porter_code")
async def restart_porter_code():
    try:
        EXECUTABLE = "echo EleMech0587 | sudo -S pkill porter"
        os.system(EXECUTABLE)
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/clear_all_log_files")
async def clear_all_log_files():
    try:
        EXECUTABLE = "echo EleMech0587 | sudo -S rm -f /var/www/html/logs/*.log /var/www/html/logs/app/*.log /var/www/html/logs/general/*.csv /var/www/html/logs/startup/*.log /var/www/html/logs/vpn/*.log"
        os.system(EXECUTABLE)
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/change_log_file_perm")
async def change_log_file_perm():
    try:
        EXECUTABLE = "echo EleMech0587 | sudo -S chmod -R 777 /var/www/html/logs"
        os.system(EXECUTABLE)
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/reboot_station")
async def reboot_station():
    try:
        thr = threading.Thread(target=delayed_reboot)
        thr.start()
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/shutdown_station")
async def shutdown_station():
    try:
        thr = threading.Thread(target=delayed_shutdown)
        thr.start()
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/flush_mysql_hosts")
async def flush_mysql_hosts():
    try:
        EXECUTABLE = "echo EleMech0587 | sudo -S mysqladmin flush-hosts"
        os.system(EXECUTABLE)
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/download_config_yaml")
async def download_config_yaml():
    try:
        EXECUTABLE = "cp /home/elemech/Documents/pal/config.yaml /var/www/html/files"
        os.system(EXECUTABLE)
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/download_station_config_insert")
async def download_station_config_insert():
    try:
        EXECUTABLE = "mysqldump PortALogic5 StationConfig > /var/www/html/files/StationConfigInsert.sql"
        os.system(EXECUTABLE)
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/download_pal_log_files")
async def download_pal_log_files():
    try:
        debug = True

        # run shell script and get response
        EXECUTABLE = "/home/elemech/Documents/pal/shell/support.sh"
        response = subprocess.run(EXECUTABLE, stdout=subprocess.PIPE)

        # get file name from response
        stdoutArr = response.stdout.decode("utf-8").split("\n")
        if debug:
            logger.info(f"stdoutArr = {json.dumps(stdoutArr)}")
        # e.x.: [ ....., station_1_backup_22-08-05_16:29:56.zip", ""]
        # return is 2nd to last array element

        return {"file": stdoutArr[-2]}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/link_bridge")
async def link_bridge():
    try:
        EXECUTABLE = "echo EleMech0587 | sudo -S brctl addif br0 tap0"
        os.system(EXECUTABLE)
        EXECUTABLE = "echo EleMech0587 | sudo -S ifconfig tap0 0.0.0.0 promisc up"
        os.system(EXECUTABLE)
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


# endregion

# POST requests

# region


@app.post("/submitBridge")
async def submitBridge(data: models.SubmitBridge):
    try:
        debug = True
        data = jsonable_encoder(data)

        if debug:
            logger.debug(f"submitBridge >> data = {json.dumps(data)}")

        # create netplan objects (https://netplan.io/)
        netplan_bridge = {
            "br0": {
                "interfaces": ["eth0", "eth1"],
                "routes": [{"to": "default", "via": data["gateway"]}],
                "addresses": data["addresses"],
                "nameservers": {"addresses": data["nameservers"]},
            }
        }
        netplan_ethernet = {
            "eth0": {
                "dhcp4": False,
                "match": {"macaddress": data["mac1"]},
                "set-name": "eth0",
            },
            "eth1": {
                "dhcp4": False,
                "match": {"macaddress": data["mac2"]},
                "set-name": "eth1",
            },
        }
        if debug:
            logger.debug("netplan_bridge = " + json.dumps(netplan_bridge))

        # get netplan file
        netplan_config = benedict.from_yaml(NETPLAN)

        # update netplan file
        netplan_config["network.bridges"] = netplan_bridge
        netplan_config["network.ethernets"] = netplan_ethernet

        # remove unused values <https://github.com/fabiocaccamo/python-benedict#keylist>
        if not data["gateway"]:
            del netplan_config["network.bridges.br0.routes"]
            del netplan_config["network.bridges.br0.nameservers"]

        # write netplan changes
        netplan_config.to_yaml(filepath=NETPLAN)

        # apply changes
        thr = threading.Thread(target=delayed_netplan_change)
        thr.start()

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/submitEth1")
async def submitEth1(data: models.SubmitEth):
    try:
        debug = True
        data = jsonable_encoder(data)

        if debug:
            logger.debug(f"data = {json.dumps(data)}")

        # create netplan objects (https://netplan.io/)
        netplan_eth1 = {
            "dhcp4": False,
            "dhcp6": False,
            "match": {"macaddress": data["mac"]},
            "set-name": "eth0",
            "routes": [{"to": "default", "via": data["gateway"]}],
            "addresses": data["addresses"],
            "nameservers": {"addresses": data["nameservers"]},
        }
        if debug:
            logger.debug("netplan_eth1 = " + json.dumps(netplan_eth1))

        # get netplan file
        netplan_config = benedict.from_yaml(NETPLAN)

        # update netplan file
        netplan_config["network.ethernets.eth0"] = netplan_eth1

        # remove unused values <https://github.com/fabiocaccamo/python-benedict#keylist>
        if data["deleteEth"]:
            if "network.ethernets.eth0" in netplan_config:
                del netplan_config["network.ethernets.eth0"]
        else:
            if "network.bridges" in netplan_config:
                del netplan_config["network.bridges"]
            if not data["gateway"]:
                del netplan_config["network.ethernets.eth0.routes"]

        # write netplan changes
        netplan_config.to_yaml(filepath=NETPLAN)

        # apply changes
        thr = threading.Thread(target=delayed_netplan_change)
        thr.start()

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/submitEth2")
async def submitEth2(data: models.SubmitEth):
    try:
        debug = True
        data = jsonable_encoder(data)

        if debug:
            logger.debug(f"data = {json.dumps(data)}")

        # create netplan objects (https://netplan.io/)
        netplan_eth2 = {
            "dhcp4": False,
            "dhcp6": False,
            "match": {"macaddress": data["mac"]},
            "set-name": "eth1",
            "routes": [{"to": "default", "via": data["gateway"]}],
            "addresses": data["addresses"],
            "nameservers": {"addresses": data["nameservers"]},
        }
        if debug:
            logger.debug("netplan_eth2 = " + json.dumps(netplan_eth2))

        # get netplan file
        netplan_config = benedict.from_yaml(NETPLAN)

        # update netplan file
        netplan_config["network.ethernets.eth1"] = netplan_eth2

        # remove unused values <https://github.com/fabiocaccamo/python-benedict#keylist>
        if data["deleteEth"]:
            if "network.ethernets.eth1" in netplan_config:
                del netplan_config["network.ethernets.eth1"]
        else:
            if "network.bridges" in netplan_config:
                del netplan_config["network.bridges"]
            if not data["gateway"]:
                del netplan_config["network.ethernets.eth1.routes"]

        # write netplan changes
        netplan_config.to_yaml(filepath=NETPLAN)

        # apply changes
        thr = threading.Thread(target=delayed_netplan_change)
        thr.start()

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/submitWiFi")
async def submitWiFi(data: models.SubmitWiFi):
    try:
        debug = True
        data = jsonable_encoder(data)

        if debug:
            logger.debug(f"data = {json.dumps(data)}")

        # create netplan objects (https://netplan.io/)
        netplan_wifi = {
            "dhcp4": False,
            "dhcp6": False,
            "addresses": data["addresses"],
            "routes": [{"to": "default", "via": data["gateway"]}],
            "nameservers": {"addresses": data["nameservers"]},
            "access-points": {data["ssid"]: {"password": data["ssidPassword"]}},
        }
        netplan_ap_no_password = {data["ssid"]: {}}

        if debug:
            logger.debug("netplan_wifi = " + json.dumps(netplan_wifi))

        # get netplan file
        netplan_config = benedict.from_yaml(NETPLAN)

        # update netplan file
        netplan_config["network.wifis.wlp1s0"] = netplan_wifi
        if not data["ssidPassword"]:
            netplan_config[
                "network.wifis.wlp1s0.access-points"
            ] = netplan_ap_no_password

        # remove unused values <https://github.com/fabiocaccamo/python-benedict#keylist>
        if data["deleteWiFi"]:
            if "network.wifis" in netplan_config:
                del netplan_config["network.wifis"]
        else:
            if not data["gateway"]:
                del netplan_config["network.wifis.wlp1s0.routes"]

        # write netplan changes
        netplan_config.to_yaml(filepath=NETPLAN)

        # apply changes
        thr = threading.Thread(target=delayed_netplan_change)
        thr.start()

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/submitGeneral")
async def submitGeneral(data: models.SubmitGeneral):
    try:
        debug = True
        data = jsonable_encoder(data)

        if debug:
            logger.debug(f"data = {json.dumps(data)}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # update Controller and Reader IP Address
        cursor.execute(
            f"update LocalPLC set ControllerIpAddress = '{data['controllerIPaddress']}', ReaderIPAddress = '{data['readerIPaddress']}'"
        )

        # update C++
        cursor.execute("update Task set Val = 27 where pkTask = 1")

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # update NTP server in config file
        EXECUTABLE = f"sed -i.bak 's/^server .*$/server {data['ntpServer']} iburst/' {NTP_CONFIG}"
        os.system(EXECUTABLE)

        # restart NTP service
        EXECUTABLE = "service ntp restart"
        os.system(EXECUTABLE)

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/submit_config")
async def submit_config(data: models.SubmitConfig):
    try:
        debug = True
        data = jsonable_encoder(data)

        if debug:
            logger.debug(f"data = {json.dumps(data)}")

        # update netplan config file
        with io.open(CONFIG, "w", encoding="utf8") as outfile:
            yaml.safe_dump(data, outfile)

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/submit_station")
async def submit_station(data: models.SubmitStation):
    try:
        debug = True
        data = jsonable_encoder(data)

        # get data

        if debug:
            logger.debug(f"data = {json.dumps(data)}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # update Station ID and Type
        cursor.execute(
            f"update LocalPLC set StationID = {str(data['stationID'])}, StationType = {str(data['stationType'])}"
        )

        # update Unit
        cursor.execute(
            f"update LookUpInt set Val = {str(data['stationUnit'])} where ID = 2"
        )

        # update PrintLines
        cursor.execute(
            f"update PrintLines set Val = '{data['printer_line1']}' where ID = 1"
        )
        cursor.execute(
            f"update PrintLines set Val = '{data['printer_line2']}' where ID = 2"
        )
        cursor.execute(
            f"update PrintLines set Val = '{data['printer_line3']}' where ID = 3"
        )
        cursor.execute(
            f"update PrintLines set Val = '{data['printer_line4']}' where ID = 4"
        )
        cursor.execute(
            f"update PrintLines set Val = '{data['printer_line5']}' where ID = 5"
        )

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # update OS timezone
        EXECUTABLE = f"timedatectl set-timezone {data['timezoneCity']}"
        os.system(EXECUTABLE)

        # update hostname
        EXECUTABLE = (
            f"echo EleMech0587 | sudo -S hostnamectl set-hostname {data['hostname']}"
        )
        os.system(EXECUTABLE)

        # update hostname in /etc/hosts
        with open("/etc/hosts", "w") as file:
            file.write("127.0.0.1\tlocalhost\n")
            file.write(f"127.0.1.1\t{data['hostname']}\n")

        # restart portalogic code
        EXECUTABLE = "echo EleMech0587 | sudo -S pkill portalogic"
        os.system(EXECUTABLE)

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/update_vpn_server_bridge")
async def update_vpn_server_bridge(data: models.UpdateVpnServerBridge):
    try:
        openvpn_server_file = "/etc/openvpn/server.conf"
        data = jsonable_encoder(data)

        # get lines in OpenVPN configuration file, make backup for safety
        # example: server-bridge 10.0.0.2 255.255.255.0 10.0.0.99 10.0.0.99
        os.rename(openvpn_server_file, openvpn_server_file + ".bak")
        read_file = open(openvpn_server_file + ".bak", "r")
        lines = read_file.readlines()
        read_file.close()

        # rewrite entire configuration file with new server-bridge line
        write_file = open(openvpn_server_file, "w")
        for line in lines:
            if line.startswith("server-bridge"):
                str_found = True
                line = data["update_line"] + "\n"
            write_file.write(line)
        if not str_found:
            raise Exception(
                f"The string 'server-bridge' was not found in file {openvpn_server_file}"
            )
        write_file.close()

        # apply changes
        thr = threading.Thread(target=delayed_vpn_server_change)
        thr.start()

        # return
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/update_station_wifi")
async def update_station_wifi(data: models.UpdateStationWifi):
    try:
        debug = False
        data = jsonable_encoder(data)

        if debug:
            logger.debug(f"data = {json.dumps(data)}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # update Controller IP Address
        query = f"insert into StationWiFi (ID, Val) values (1,'{data['enabled']}'), (2,'{data['network_name']}'), (3,'{data['network_password']}'), (4,'{data['enable_bridge']}'), (5,'{data['network_ap_gateway']}') on duplicate key update ID=values(ID), Val=values(Val);"
        cursor.execute(query)

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # apply changes
        thr = threading.Thread(target=delayed_reboot)
        thr.start()
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/save_startup_info")
async def save_startup_info(data: models.SaveStartupInfo):
    try:
        debug = False

        data = jsonable_encoder(data)

        if debug:
            logger.debug(f"save_startup_info >> data = {json.dumps(data)}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # update table
        for key in data:
            sql = f"UPDATE StationConfig SET Val = {data[key]} WHERE Description = '{key}'"
            cursor.execute(sql)

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # return
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/send_event")
async def send_event(data: models.SeqEvent):
    try:
        data = jsonable_encoder(data)

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # update Controller IP Address
        query = f"update Task set Val = {str(data['seq_event'])} where pkTask = 9"
        cursor.execute(query)

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        # return
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/setdate")
async def setdate(data: models.SetDate):
    try:
        data = jsonable_encoder(data)

        # set new date/time
        EXECUTABLE = f"echo EleMech0587 | sudo -S date --set '{data['ServerTime']}'"
        os.system(EXECUTABLE)

        # permanently save new date/time
        EXECUTABLE2 = "echo EleMech0587 | sudo -S hwclock -w"
        os.system(EXECUTABLE2)

        # return success
        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/insert_unique_test_alarm")
async def insert_unique_test_alarm(data: models.InsertTestAlarm):
    try:
        debug = False
        data = jsonable_encoder(data)

        if debug:
            logger.info(f"alarm_type = {str(data['alarm_type'])}")

        description = f"Test Alarm {str(uuid.uuid4())}"

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # update Controller IP Address
        query = (
            f"CALL InsertAlarmHistory({str(data['alarm_type'])}, '{description}', '');"
        )
        cursor.execute(query)

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/delete_black_list_record")
async def delete_black_list_record(data: models.BlackListKey):
    try:
        debug = False
        data = jsonable_encoder(data)

        if debug:
            logger.info(f"pkBlackList = {str(data['pkBlackList'])}")

        # connect to MySQL
        cnx = mysql.connector.connect(
            host="localhost", port=3306, user="port1234", passwd="db0587", db=DATABASE
        )
        cursor = cnx.cursor(dictionary=True)

        # update Controller IP Address
        query = f"delete from BlackList where pkBlackList = {str(data['pkBlackList'])};"
        cursor.execute(query)

        # commit
        cnx.commit()

        # close database connection
        cursor.close()
        cnx.close()

        return {"response": "OK"}
    except Exception as e:
        logger.error(f"error = {str(e)}")
        raise HTTPException(status_code=500, detail=str(e))


# endregion

# endregion

# Threads

# region


def delayed_reboot():
    try:
        time.sleep(3)
        EXECUTABLE = "echo EleMech0587 | sudo -S reboot"
        os.system(EXECUTABLE)
    except Exception as e:
        logger.error(f"error = {str(e)}")


def delayed_shutdown():
    try:
        time.sleep(3)
        EXECUTABLE = "echo EleMech0587 | sudo -S shutdown now"
        os.system(EXECUTABLE)
    except Exception as e:
        logger.error(f"error = {str(e)}")


def delayed_netplan_change():
    try:
        time.sleep(1)
        os.system("sync")  # commit buffer cache to disk
        # generate config for the renderers
        os.system("echo EleMech0587 | sudo -S netplan generate")
        time.sleep(1)
        # apply config for the renderers
        os.system("echo EleMech0587 | sudo -S netplan apply")
    except Exception as e:
        logger.error(f"error = {str(e)}")


def delayed_vpn_server_change():
    try:
        os.system("sync")  # Synchronize cached writes to persistent storage

        time.sleep(1)

        os.system("echo EleMech0587 | sudo -S service openvpn@server restart")

        time.sleep(3)

        os.system("echo EleMech0587 | sudo -S brctl addif br0 tap0")

        time.sleep(1)

        os.system("echo EleMech0587 | sudo -S ifconfig tap0 0.0.0.0 promisc up")
    except Exception as e:
        logger.error(f"error = {str(e)}")


# endregion

# Other

# region


@app.get("/favicon.ico")
async def favicon():
    return FileResponse(FAVICON_PATH)


# endregion

# Notes
# logger.info("")		// Detailed information, typically of interest only when diagnosing problems.
# logger.debug("")		// Confirmation that things are working as expected.
# logger.warning("")	// An indication that something unexpected happened, or indicative of some problem in the near future
# logger.error("")		// Due to a more serious problem, the software has not been able to perform some function.
# logger.critical("")	// A serious error, indicating that the program itself may be unable to continue running.
