#!/usr/bin/python

import mysql.connector
import log
import yaml
import simplejson as json
from datetime import datetime, timedelta, timezone

########################## Configuration ##########################

DATABASE = "PortALogic5"
USERNAME = "port1234"
PASSWORD = "db0587"
CONFIG = "/home/elemech/Documents/pal/config.yaml"

########################## Code ##########################

logger = log.setup_custom_logger("root")

try:
    debug = False
    advDebug = False

    if debug:
        logger.debug("started")

    # get portalogic config
    with open(CONFIG, "r") as stream:
        config = yaml.safe_load(stream)
        if advDebug:
            logger.debug("config = " + json.dumps(config))
        stream.close()

    if config["general"]["black_list_used"]:
        if config["general"]["black_list_removal_delay_used"]:
            # connect to MySQL
            cnx = mysql.connector.connect(
                host="localhost", port=3306, user=USERNAME, passwd=PASSWORD, db=DATABASE
            )
            cursor = cnx.cursor(dictionary=True)

            # get query date
            today = datetime.today()  # local timezone
            queryDate = today - timedelta(
                minutes=config["general"]["black_list_removal_delay"]
            )
            queryDateStr = queryDate.strftime(
                "%Y-%m-%d %H:%M:%S"
            )  # format for MySQL query

            # create query
            query = f"delete from BlackList where CreateDate <= '{queryDateStr}'"
            if debug:
                logger.debug("query = " + query)

            # execute query
            cursor.execute(query)

            # commit
            cnx.commit()

            # close database connection
            cursor.close()
            cnx.close()
    if debug:
        logger.debug("ended")
except yaml.YAMLError as e:
    logger.error(f"YAMLError = {str(e)}")
except Exception as e:
    logger.error(e)
