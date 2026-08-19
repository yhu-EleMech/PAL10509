#!/usr/bin/python

import mysql.connector

import datetime

OPEN = 0
CLOSED = 1


def CloseStation(con):
    # close the station
    cur = con.cursor()
    print("station closed")
    cur.execute("update LocalPLC set StationOpenClosed = " + str(CLOSED))
    cur.execute("update Task set Val = 22 where pkTask = 1")
    cur.close()


def OpenStation(con):
    # open the station
    cur = con.cursor()
    print("station open")
    cur.execute("update LocalPLC set StationOpenClosed = " + str(OPEN))
    cur.execute("update Task set Val = 22 where pkTask = 1")
    cur.close()


class Cstationschedule:
    def UpdateS(self):
        con = mysql.connector.connect(
            host="localhost",
            port=3306,
            user="port1234",
            passwd="db0587",
            db="PortALogic5",
        )
        con.autocommit = True
        cur = con.cursor()
        myday = datetime.datetime.today()
        wk = myday.weekday()
        # from database day 0 is sunday, but in python day 0 is monday that's why we add 1
        daynumber = wk + 1
        if daynumber == 7:
            daynumber = 0
        cur.execute(
            "select StationStart, StationEnd, AlldayInd, OpenInd from StationSchedule where daynumber = "
            + str(daynumber)
        )
        result = cur.fetchone()
        cur.close()

        cur2 = con.cursor()
        cur2.execute("select StationOpenClosed from LocalPLC")
        result2 = cur2.fetchone()

        if result[2] == 1:
            # close the station
            if result2[0] == CLOSED:
                OpenStation(con)
        else:
            if result[3] == 0:
                if result2[0] == OPEN:
                    CloseStation(con)
            else:
                mytim = datetime.datetime.now().strftime("%H:%M")
                if mytim >= result[0] and mytim <= result[1]:
                    if result2[0] == CLOSED:
                        OpenStation(con)
                else:
                    if result2[0] == OPEN:
                        CloseStation(con)
        con.close()


mvar = Cstationschedule()
mvar.UpdateS()
