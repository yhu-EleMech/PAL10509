/* Version: 1.18.4 */

use PortALogic5;

/* Orders */
delimiter $$
    DROP PROCEDURE IF EXISTS spsPrintOrder $$
    CREATE DEFINER=`root`@`localhost` PROCEDURE `spsPrintOrder`(
        1_AccessCode varchar(50),
        2_FillPointNum int
    )
    BEGIN
        declare mLine1 varchar(50);
        declare mLine2 varchar(50);
        declare mLine3 varchar(50);
        declare mLine4 varchar(50);
        declare mLine5 varchar(50);
        
        declare mReceiptV varchar(50);
        
        declare mVolumeEntered varchar(50);
        declare mVolume varchar(50);
        declare mTransaction varchar(50);
        declare mNewBalance varchar(50);
        declare mEportTelemeter varchar(50);
            
        declare munit varchar(50);
        declare munit_vol varchar(50);
        declare mProductTypeID varchar(50);
        declare mDescription varchar(100);

        declare mAlarmID int(10);
        declare mAlarmDesc varchar(50);

		declare mAccessID int;
		declare mAccessNumber varchar(50);
		declare mTicketNumber int;
        declare mStationID int;
		
        /********** Queries **********/
        
        /* PrintLines Table Queries */
        select Val from PrintLines where ID = 1 into mLine1;
        select Val from PrintLines where ID = 2 into mLine2;
        select Val from PrintLines where ID = 3 into mLine3;
        select Val from PrintLines where ID = 4 into mLine4;
        select Val from PrintLines where ID = 5 into mLine5;
        
        /* general */
        select StationID from LocalPLC into mStationID;
        select ePortTelemeter from LocalPLC limit 1 into mEportTelemeter;

        /* get ticket */
		if (1_AccessCode = '999999') then
			select 999999 into mTicketNumber;
		else
			select TicketNumber from AccessCode a inner join Ticket b on a.fkCustomer = b.fkCustomer where Codes = 1_AccessCode limit 1 into mTicketNumber;
		end if;
		
		if (1_AccessCode = '999999') then
			select 999999 into mAccessNumber;
		else 
			select FLOOR(Spare10) from Orders where TicketNumber = mTicketNumber AND StationID = mStationID AND FillPointNum = 2_FillPointNum ORDER BY pkOrders desc limit 1 into mAccessID; 
			select AccessNumber from AccessCode where AccessCodeID =  mAccessID limit 1 into mAccessNumber;
		end if;
		
        select ROUND(VolumeRequested) from Orders WHERE TicketNumber = mTicketNumber AND StationID = mStationID AND FillPointNum = 2_FillPointNum ORDER BY pkOrders desc limit 1 into mVolumeEntered;
        select ROUND(Volume) from Orders WHERE TicketNumber = mTicketNumber AND StationID = mStationID AND FillPointNum = 2_FillPointNum ORDER BY pkOrders desc limit 1 into mVolume;
        select CONVERT(Amount, DECIMAL(12,2)) from Orders WHERE TicketNumber = mTicketNumber AND StationID = mStationID AND FillPointNum = 2_FillPointNum ORDER BY pkOrders desc limit 1 into mTransaction;
        select ProductTypeID from Orders where TicketNumber = mTicketNumber AND StationID = mStationID AND FillPointNum = 2_FillPointNum ORDER BY pkOrders desc limit 1 into mProductTypeID;
        select Description from ProductType where ProductTypeID = mProductTypeID into mDescription;

        /* Alarm */
        select fkAlarm from Orders where TicketNumber = mTicketNumber AND StationID = mStationID AND FillPointNum = 2_FillPointNum ORDER BY pkOrders desc limit 1 into mAlarmID;
        select FaultDescAbbrev from StationFaultLookup where ID = mAlarmID into mAlarmDesc;
        
        /* Volume Unit */
        select ReceiptNumber from Orders WHERE TicketNumber = mTicketNumber AND StationID = mStationID AND FillPointNum = 2_FillPointNum ORDER BY pkOrders desc limit 1 into mReceiptV;
        select case when Val = 1 then 'GALLONS' when Val = 2 then 'LITERS' when Val =  3 then 'BARRELS' when Val = 4 then 'IGALLONS' when Val = 5 then 'CUBIC METER' end from LookUpInt where ID = 2 into munit;
        select case when Val = 1 then 'Volume (GAL)' when Val = 2 then 'Volume (L)' when Val =  3 then 'Volume (BBL)' when Val = 4 then 'Volume (IGAL)' when Val = 5 then 'Volume (M^3)' end from LookUpInt where ID = 2 into munit_vol;
        
        /********** Return **********/
        select mLine1 as col1, '' as col2 
        union select 'Station No.' as col1, mStationID as col2
        union select 'Receipt No.' as col1, mReceiptV as col2 
        union select 'Volume Entered' as col1, mVolumeEntered as col2
        union select 'Dispensed' as col1, mVolume as col2
        union select 'Units' as col1, munit as col2
        union select 'Volume Balance' as col1, '' as col2
        union select 'Product Type' as col1, mDescription as col2 
        
        /* Credit Card Receipt*/
        union select 'Trans No.' as col1, '' as col2
        union select 'Serial No.' as col1, mEportTelemeter as col2
        union select 'Access No.' as col1, mAccessNumber as col2
        union select 'Credit Card' as col1, '' as col2
        union select 'Orig. Balance' as col1, '' as col2
        union select 'Amount Charged' as col1, '' as col2
        union select 'New Balance' as col1, '' as col2
        union select 'Alarm' as col1, mAlarmDesc as col2

        /* Contact Information */
        union select mLine2 as col1, '' as col2 
        union select mLine3 as col1, '' as col2 
        union select mLine4 as col1, '' as col2 
        union select mLine5 as col1, '' as col2;
        
    END $$
	
	/* Truck Number Receipt */
    delimiter $$
    DROP PROCEDURE IF EXISTS GetPrintOrder $$
    CREATE DEFINER=`root`@`localhost` PROCEDURE `GetPrintOrder`(1_TruckNumber int)
    BEGIN
        declare mLine1 varchar(50);
        declare mLine2 varchar(50);
        declare mLine3 varchar(50);
        declare mLine4 varchar(50);
        declare mLine5 varchar(50);
        
        declare mReceiptV varchar(50);
        declare mStationV varchar(50);
        declare mHauler varchar(50);
        declare mVolumeEntered varchar(50);
        declare mVolume varchar(50);
        declare OrderID varchar(20);
        declare mOrderManifestNumber varchar(50);
        declare mManifestNumber varchar(50);
        declare mNumPickups varchar(50);
        declare mManifestVolume varchar(50);
        declare mSpare1 varchar(50);
        declare mSpare2 varchar(50);
        declare mSpare3 varchar(50);
        declare mSpare9 int;
        declare mTicketNumber int;
        declare mCustomerID int;
        declare mElapsedTime int;
        declare muserdef1 varchar(50);
            
        declare mSpare4 varchar(50);
        declare mSpare6 varchar(50);

        declare mAmount decimal(12,2);
        declare mpH decimal(12,2);
        
        declare munit varchar(50);
        declare munit_vol varchar(50);
        declare mProductTypeID varchar(50);
        declare mDescription varchar(100);
        declare mSpare9Descr varchar(50);

        declare mAlarmID int(10);
        declare mAlarmDesc varchar(50);

        /********** Queries **********/
        
        /* PrintLines Table Queries */
        select Val from PrintLines where ID = 1 into mLine1;
        select Val from PrintLines where ID = 2 into mLine2;
        select Val from PrintLines where ID = 3 into mLine3;
        select Val from PrintLines where ID = 4 into mLine4;
        select Val from PrintLines where ID = 5 into mLine5;
        
        /* Orders Table Queries */
        select CONVERT(ReceiptNumber, CHAR(7)) from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mReceiptV;
        select initials from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mHauler;
        select round(VolumeRequested,0) from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mVolumeEntered;
        select round(Volume, 0) from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mVolume;        
        select ElapsedTime from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mElapsedTime;
        select ManifestNumber from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mOrderManifestNumber;
        select Spare1 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mSpare1;
        select Spare2 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mSpare2;
        select Amount from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mSpare3;  
        select Spare4 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mSpare4;
        select Spare6 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mSpare6;
        select Spare9 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mSpare9;
        select ROUND(Amount, 2) from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mAmount;
        select pH from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mpH;
        select pkOrders from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into OrderID;
        select count(*) from Pickup where fkOrders = OrderID into mNumPickups;
        select TicketNumber from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mTicketNumber;

		/* Text look up */
        select ProductTypeID from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mProductTypeID;
        select Description from ProductType where ProductTypeID = mProductTypeID into mDescription;
		IF (mSpare9 = 1) THEN
			select 'Single' into mSpare9Descr;
		ELSE
			select 'Mixed' into mSpare9Descr;
		END IF;

        select fkAlarm from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by pkOrders desc limit 1 into mAlarmID;   
        select FaultDescAbbrev from StationFaultLookup where ID = mAlarmID limit 1 into mAlarmDesc;
        
        /* Manifest Table Queries */
        select ManifestNumber from Manifest where fkOrders = OrderID limit 1 into mManifestNumber;
        select round(TotalVolume) from Manifest where fkOrders = OrderID limit 1 into mManifestVolume;
        
        /* Other */
        select StationID from LocalPLC limit 1 into mStationV;
        select case when Val = 1 then 'GALLONS' when Val = 2 then 'LITERS' when Val =  3 then 'BARRELS' when Val = 4 then 'IGALLONS' when Val = 5 then 'CUBIC METER' end from LookUpInt where ID = 2 limit 1 into munit;
        select case when Val = 1 then 'Volume (GAL)' when Val = 2 then 'Volume (L)' when Val =  3 then 'Volume (BBL)' when Val = 4 then 'Volume (IGAL)' when Val = 5 then 'Volume (M^3)' end from LookUpInt where ID = 2 limit 1 into munit_vol;
        select fkCustomer from Ticket where TicketNumber = mTicketNumber limit 1 into mCustomerID;
        select case when userdef1 is null then '' else userdef1 end from Customer where pkCustomer = mCustomerID limit 1 into muserdef1;
        
        /* Return */
        select mLine1 as col1, '' as col2 
        union select 'Station No.' as col1, mStationV as col2 
        union select 'Receipt No.' as col1, mReceiptV as col2 
        union select 'Truck No.' as col1, 1_TruckNumber as col2 
        union select 'Volume Entered' as col1, mVolumeEntered as col2 
        union select 'Dispensed' as col1, mVolume as col2
        union select 'Units' as col1, munit as col2 
        union select 'Volume Balance' as col1, '' as col2 
        union select 'Product Type' as col1, mDescription as col2 
        union select 'Manifest' as col1, mOrderManifestNumber as col2 
        union select 'Product Type' as col1, mDescription as col2 
        union select 'pH' as col1, mpH as col2 
        union select 'uS/cm' as col1, mSpare1 as col2
        union select 'Load Type' as col1, mSpare9Descr as col2
        union select 'Elapsed Time' as col1, mElapsedTime as col2 
        union select 'Alarm' as col1, mAlarmDesc as col2
        union select mLine2 as col1, '' as col2 
        union select mLine3 as col1, '' as col2 
        union select mLine4 as col1, '' as col2 
        union select mLine5 as col1, '' as col2  
        
		/* Unused		
        union select 'Pickup Vol.' as col1, mVolumeEntered as col2
        union select 'Pickup Vol.' as col1, mManifestVolume as col2
        union select 'No. Pickups' as col1, mNumPickups as col2 
        union select munit_vol as col1, mVolume as col2 
        union select 'NCS #' as col1, muserdef1 as col2 
        union select 'Manifest No.' as col1, mManifestNumber as col2
        union select 'Charge' as col1, mAmount as col2
        union select 'Hauler' as col1, '' as col2 
        union select 's/cm' as col1, '' as col2
        union select 'mm/s' as col1, '' as col2
        union select 'Amount' as col1, '' as col2
        union select 'Spare 4' as col1, '' as col2
        union select 'Today Volume' as col1, mSpare6 as col2
        */	
        
        /* \/ \/ \/ Standard Truck Receipt \/ \/ \/
        select mLine1 as col1, '' as col2 
        union select 'Station No.' as col1, mStationV as col2 
        union select 'Receipt No.' as col1, mReceiptV as col2 
        union select 'Truck No.' as col1, 1_TruckNumber as col2 
        union select 'Volume Entered' as col1, mVolumeEntered as col2 
        union select 'Dispensed' as col1, mVolume as col2 
        union select 'Units' as col1, munit as col2 
        union select 'Vol Balance' as col1, '' as col2 	
        union select mLine2 as col1, '' as col2 
        union select mLine3 as col1, '' as col2 
        union select mLine4 as col1, '' as col2 
        union select mLine5 as col1, '' as col2  
        */
       
        ;
    END $$
	
	/* Truck Number Non-Standard Receipt */
    delimiter $$
    DROP PROCEDURE IF EXISTS CustomGetPrintOrder $$
    CREATE DEFINER=`root`@`localhost` PROCEDURE `CustomGetPrintOrder`(1_TruckNumber int)
    BEGIN
        declare mLine1 varchar(50);
        declare mLine2 varchar(50);
        declare mLine3 varchar(50);
        declare mLine4 varchar(50);
        declare mLine5 varchar(50);
        declare mLine6 varchar(50);
        
        declare mReceiptL varchar(50);
            declare mReceiptV varchar(50);
        declare mStationV varchar(50);
        declare mHauler varchar(50);
        declare mVolumeEntered varchar(50);
        declare mVolume varchar(50);
        declare OrderID varchar(20);
        declare mManifestNumber varchar(50);
        declare mNumPickups varchar(50);
        declare mManifestVolume varchar(50);
        declare mSpare1 varchar(50);
        declare mSpare2 varchar(50);
        declare mSpare3 varchar(50);
        declare mTicketNumber int;
        declare mCustomerID int;
        declare mElapsedTime int;
        declare muserdef1 varchar(50);
            
        declare mSpare4 varchar(50);
        declare mSpare6 varchar(50);

        declare mAmount decimal(12,2);
        declare mpH decimal(12,2);
        
        declare munit varchar(50);
        declare munit_vol varchar(50);
        declare mProductTypeID varchar(50);

        declare mAlarmID int(10);
        declare mAlarmDesc varchar(50);

        declare ticket1 varchar(50);
        declare ticket2 varchar(50);
        declare ticket3 varchar(50);
        declare ticket4 varchar(50);
        declare ticket5 varchar(50);
        declare ticket6 varchar(50);
        declare ticket7 varchar(50);
        declare ticket8 varchar(50);
        declare ticket9 varchar(50);
        declare ticket10 varchar(50);
        DECLARE countTickets int;
        

        select '' into ticket1;
        select '' into ticket2;
        select '' into ticket3;
        select '' into ticket4;
        select '' into ticket5;
        select '' into ticket6;
        select '' into ticket7;
        select '' into ticket8;
        select '' into ticket9;
        select '' into ticket10;

        /********** Queries **********/
        
        /* PrintLines Table Queries */
        select Val from PrintLines where ID = 1 into mLine1;
        select Val from PrintLines where ID = 14 into mLine2;
        select Val from PrintLines where ID = 15 into mLine3;
        select Val from PrintLines where ID = 16 into mLine4;
        select Val from PrintLines where ID = 17 into mLine5;
        
        /* Orders Table Queries */
        select CONVERT(ReceiptNumber, CHAR(7)) from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mReceiptV;
        select DATE_FORMAT(OrderDate, '%m/%d/%Y %H:%i') from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mLine6;
        select initials from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mHauler;
        select round(VolumeRequested,0) from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mVolumeEntered;
        select round(Volume, 0) from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mVolume;
        select ProductTypeID from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mProductTypeID;
        select ElapsedTime from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mElapsedTime;
        select Spare1 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mSpare1;
        select Spare2 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mSpare2;
        select Amount from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mSpare3;  
        select Spare4 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mSpare4;
        select Spare6 from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mSpare6;
        select ROUND(Amount, 2) from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mAmount;
        select pH from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mpH;
        select pkOrders from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into OrderID;
        select count(*) from Pickup where fkOrders = OrderID into mNumPickups;
        select TicketNumber from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mTicketNumber;
        
        select fkAlarm from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) order by OrderDate desc limit 1 into mAlarmID;   
        select FaultDescAbbrev from StationFaultLookup where ID = mAlarmID into mAlarmDesc;
        
        /* Manifest Table Queries */
        select ManifestNumber from Manifest where fkOrders = OrderID into mManifestNumber;
        select round(TotalVolume) from Manifest where fkOrders = OrderID into mManifestVolume;
        
        /* Pickup */
        select count(*) from Pickup where fkOrders = OrderID into countTickets;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 into ticket1;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 1 into ticket2;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 2 into ticket3;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 3 into ticket4;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 4 into ticket5;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 5 into ticket6;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 6 into ticket7;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 7 into ticket8;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 8 into ticket9;
        select ManifestNumber from Pickup where fkOrders = OrderID LIMIT 1 OFFSET 9 into ticket10;

        /* Other */
        select StationID from LocalPLC limit 1 into mStationV;
        select case when Val = 1 then 'GALLONS' when Val = 2 then 'LITERS' when Val =  3 then 'BARRELS' when Val = 4 then 'IGALLONS' when Val = 5 then 'CUBIC METER' end from LookUpInt where ID = 2 into munit;
        select case when Val = 1 then 'Volume (GAL)' when Val = 2 then 'Volume (L)' when Val =  3 then 'Volume (BBL)' when Val = 4 then 'Volume (IGAL)' when Val = 5 then 'Volume (M^3)' end from LookUpInt where ID = 2 into munit_vol;
        select fkCustomer from Ticket where TicketNumber = mTicketNumber into mCustomerID;
        select case when userdef1 is null then '' else userdef1 end from Customer where pkCustomer = mCustomerID into muserdef1;
        
        /* Return */
        select mLine1 as col1, '' as col2 
        union select 'Station No.' as col1, mStationV as col2 
        union select 'Receipt No.' as col1, mReceiptV as col2 
        union select 'Truck No.' as col1, 1_TruckNumber as col2 
        union select 'Dispensed' as col1, mVolume as col2
        union select 'Units' as col1, munit as col2 
        union select 'Vol Balance' as col1, '' as col2 
        union select 'Product Type' as col1, mProductTypeID as col2 
        union select 'pH' as col1, mpH as col2 
        union select 'Elapsed Time' as col1, mElapsedTime as col2 
        union select 'Alarm' as col1, mAlarmDesc as col2
        union select '1' as col1, ticket1 as col2
        union select '2' as col1, ticket2 as col2
        union select '3' as col1, ticket3 as col2
        union select '4' as col1, ticket4 as col2
        union select '5' as col1, ticket5 as col2
        union select '6' as col1, ticket6 as col2
        union select '7' as col1, ticket7 as col2
        union select '8' as col1, ticket8 as col2
        union select '9' as col1, ticket9 as col2
        union select '10' as col1, ticket10 as col2
        union select mLine2 as col1, '' as col2 
        union select mLine3 as col1, '' as col2 
        union select mLine4 as col1, '' as col2 
        union select mLine5 as col1, '' as col2  
        
        
        /* Unused		
        union select 'Pickup Vol.' as col1, mVolumeEntered as col2
        union select 'Pickup Vol.' as col1, mManifestVolume as col2
        union select 'No. Pickups' as col1, mNumPickups as col2 
        union select munit_vol as col1, mVolume as col2 
        union select 'NCS #' as col1, muserdef1 as col2 
        union select 'Manifest No.' as col1, mManifestNumber as col2
        union select 'Charge' as col1, mAmount as col2
        union select 'Hauler' as col1, '' as col2 
        union select 's/cm' as col1, '' as col2
        union select 'mm/s' as col1, '' as col2
        union select 'Amount' as col1, '' as col2
        union select 'Spare 4' as col1, '' as col2
        union select 'Today Volume' as col1, mSpare6 as col2
        */	
        
        /* \/ \/ \/ Standard Truck Receipt \/ \/ \/
        union select 'Station No.' as col1, mStationV as col2 
        union select 'Receipt No.' as col1, mReceiptV as col2 
        union select 'Truck No.' as col1, 1_TruckNumber as col2 
        union select 'Volume Entered.' as col1, mVolumeEntered as col2 
        union select 'Dispensed' as col1, mVolume as col2 
        union select 'Units' as col1, munit as col2 
        union select 'Vol Balance' as col1, '' as col2 	
        union select mLine2 as col1, '' as col2 
        union select mLine3 as col1, '' as col2 
        union select mLine4 as col1, '' as col2 
        union select mLine5 as col1, '' as col2  
        */
        
        ;
    END $$

    /* spares will be used as needed sending data from station to PortALogic, these will per job   
    spare1 - conductivity
    spare2 - average acoustic
    spare3 - waste gen class
    spare4 - waste type class (bottle id for Christchurch)
    */
    delimiter $$ 
    DROP PROCEDURE IF EXISTS InsertWasteWithTruck $$ 
    CREATE DEFINER=`root`@`localhost` PROCEDURE `InsertWasteWithTruck`(
        1_TruckNumber int,
        2_VolumeRequested decimal(65,4),
        3_Volume decimal(65,4),
        4_Sampled tinyint,
        5_pH decimal(8,2),
        6_spare1 decimal(12,2),
        7_spare2 decimal(12,2),
        8_spare3 decimal(12,2),
        9_ProductType decimal(12,2),
        10_spare4 decimal(12,2),
        11_fkAlarm int,
        12_ElapsedTime decimal(12,2),
        13_Spare9 decimal(12,2),
		14_ManifestNumber varchar(255),
        15_spare5 decimal(12,2)
    )
    BEGIN
        DECLARE mTicketNumber INT;
        DECLARE mReceiptNumber INT;
        DECLARE mRate decimal(65,4);
        DECLARE mRateNoDiscount decimal(65,4);
		DECLARE mAmount decimal(12,4);
        DECLARE mCapacity int;
        DECLARE mByCapacityInd tinyint;
        DECLARE mDisCount float;
        DECLARE mAccessCodeID int;
		DECLARE mTruckCapacity int;	
        DECLARE mBillPer1000 bit;
        DECLARE mBillPer100 bit;

        -- get truck
        SELECT b.TicketNumber from Truck a inner join Ticket b on a.fkCustomer = b.fkCustomer where a.TruckNumber  = 1_TruckNumber and b.activeInd = 1 and a.DeleteInd = 0 order by b.ActivateDate asc limit 1 into mTicketNumber;
        select AccessCodeID from Truck where TruckNumber = 1_TruckNumber and DeleteInd = 0 into mAccessCodeID;
        SELECT BillByCapacityInd from Truck where TruckNumber = 1_TruckNumber into mByCapacityInd;
        select Capacity from Truck where TruckNumber = 1_TruckNumber into mCapacity;
        select 0 into mTruckCapacity;

        -- discount rate
        select case when DiscountRate is null then 0.0 else DiscountRate end from Ticket a inner join Customer b on a.fkCustomer = b.pkCustomer where a.TicketNumber = mTicketNumber into mDisCount;
        SELECT CostPerUnit from ProductType where ProductTypeID = 9_ProductType limit 1 into mRateNoDiscount;
        select mRateNoDiscount - (case when mDisCount is null then 0 else mDisCount end * mRateNoDiscount) into mRate;

        -- general
        SELECT BillPer1000 from ProductType where ProductTypeID = 9_ProductType limit 1 into mBillPer1000;
        SELECT BillPer100 from ProductType where ProductTypeID = 9_ProductType limit 1 into mBillPer100;

        SELECT Number from ReceiptNumber limit 1 into mReceiptNumber;

        -- handle bill by 1,000 and 100
        if (mBillPer1000 > 0) then
            -- handle bill by capacity
            if (mByCapacityInd = 1) then
                select mCapacity into mTruckCapacity;
                select (ceil(mCapacity / 1000)) * mRate into mAmount;
            else
                select (ceil(3_Volume / 1000)) * mRate into mAmount;
            end if;
        elseif (mBillPer100 > 0) then
            -- handle bill by capacity
            if (mByCapacityInd = 1) then
                select mCapacity into mTruckCapacity;
                select ((ceil(mCapacity / 100)) / 10) * mRate into mAmount;
            else
                select (ceil(3_Volume / 100) / 10) * mRate into mAmount;
            end if;
        else
            -- handle bill by capacity
            if (mByCapacityInd = 1) then
                select (mRate * mCapacity) / 1000 into mAmount;
                select mCapacity into mTruckCapacity;
            else
                select (mRate * 3_Volume) / 1000 into mAmount;
            end if;
        end if;

        if(mTicketNumber > 0) then
            insert into Orders
            (
                StationID,
                TicketNumber,
                OrderDate,
                UtcDate,
                TruckNumber,
                ProductTypeID,
                ReceiptNumber,
                VolumeRequested,
                Volume,
                Amount,
                CostPerUnit, incloud,fkAlarm,Sampled,pH,ElapsedTime,Spare1,Spare2,Spare3,Spare4,Spare5,Spare6,Spare7,Spare8,Spare9,Spare10,WasteSources,initials,ManifestNumber,
                Spare21,Spare22,Spare23,Spare24,Spare25,Spare26,Spare27,Spare28,Spare29,Spare30,FillPointNum
            )
            values
            (
                (select StationID from LocalPLC),
                mTicketNumber,
                Now(),
                UTC_TIMESTAMP(),
                1_TruckNumber,
                9_ProductType,
                mReceiptNumber + 1,
                mTruckCapacity,
                3_Volume,
                mAmount,
                mRate,
                0,11_fkAlarm,4_Sampled,5_pH,12_ElapsedTime,6_spare1,7_spare2,8_spare3,10_spare4,15_spare5,
                0,
                0,
                0,
                13_Spare9,
                mAccessCodeID,
                '','',14_ManifestNumber,
                case when mDisCount is null then 0 else mDisCount end,0,0,0,0,0,0,0,0,0,0
            );

            -- increment receipt number for next order
            UPDATE ReceiptNumber set Number = Number + 1;
        end if;
    END $$
	
    delimiter $$
    DROP PROCEDURE IF EXISTS InsertWaterWithAccessCode $$
    CREATE DEFINER=`root`@`localhost` PROCEDURE `InsertWaterWithAccessCode`(
        1_Codes varchar(100),
        2_VolumeRequested decimal(65,4),
        3_Volume decimal(65,4),
        4_fkAlarm int,
        5_spare5 decimal(12,2),
        6_ProductType int,
        7_ElapsedTime decimal(12,2),
        8_CashPayment bit,
        9_CashBalance decimal(12,2),
   		10_Spare12 varchar(255),
   		11_Spare13 varchar(255),
   		12_Spare14 varchar(255),
        13_FillPointNum int
 )
    BEGIN
        DECLARE mStationID INT;
        DECLARE mTicketNumber INT;
        DECLARE mReceiptNumber INT;
        DECLARE mRate decimal(65,4);
        DECLARE mRateNoDiscount decimal(65,4);
		DECLARE mAmount decimal(12,4);
        DECLARE mCapacity int;
        DECLARE mBillPer1000 bit;
        DECLARE mBillPer100 bit;
        DECLARE mDisCount float;
        DECLARE mAccessCodeID int;
        DECLARE mTruckNumber int;
        DECLARE mCount int;

        /* general */
        select StationID from LocalPLC into mStationID;
        SELECT Number from ReceiptNumber limit 1 into mReceiptNumber;

		if (1_Codes = '999999') then
			select 999999 into mAccessCodeID;
			select 999999 into mTicketNumber;
		else 
			select AccessCodeID from AccessCode where Codes = 1_Codes and ActiveInd = 1 into mAccessCodeID;
			SELECT b.TicketNumber from AccessCode a inner join Ticket b on a.fkCustomer = b.fkCustomer where a.Codes  = 1_Codes and b.ActiveInd = 1 into mTicketNumber;
		end if;
		
        /* product type */
        SELECT CostPerUnit from ProductType where ProductTypeID = 6_ProductType limit 1 into mRateNoDiscount;
        SELECT BillPer1000 from ProductType where ProductTypeID = 6_ProductType limit 1 into mBillPer1000;
        SELECT BillPer100 from ProductType where ProductTypeID = 6_ProductType limit 1 into mBillPer100;

        select case when DiscountRate is null then 0.0 else DiscountRate end from Ticket a inner join Customer b on a.fkCustomer = b.pkCustomer where a.TicketNumber = mTicketNumber into mDisCount;
        select mRateNoDiscount - (case when mDisCount is null then 0 else mDisCount end * mRateNoDiscount) into mRate;

        -- handle cash payment
        if (8_CashPayment) THEN
            select 9_CashBalance into mAmount;
            select 1 into 5_spare5;
        elseif (1_Codes = '999999') then
            -- credit card is charged full price of volume requested
            select 2_VolumeRequested into 3_Volume;

            -- handle bill by 1,000 and 100
            if (mBillPer1000 > 0) then
                select (ceil(3_Volume / 1000)) * mRate into mAmount;
            elseif (mBillPer100 > 0) then
                select ((ceil(3_Volume / 100)) / 10) * mRate into mAmount;
            else
                select (mRate * 3_Volume) / 1000 into mAmount;
            end if;        
        else
            -- handle bill by 1,000 and 100
            if (mBillPer1000 > 0) then
                select (ceil(3_Volume / 1000)) * mRate into mAmount;
            elseif (mBillPer100 > 0) then
                select ((ceil(3_Volume / 100)) / 10) * mRate into mAmount;
            else
                select (mRate * 3_Volume) / 1000 into mAmount;
            end if;
        end if;

        /* Get Truck Number (if it exists) */
        select count(*) from Truck where DeleteInd = 0 and AccessCodeID = mAccessCodeID into mCount;
        if (mCount) then
            select TruckNumber from Truck where AccessCodeID = mAccessCodeID into mTruckNumber;
        else
            select 0 into mTruckNumber;
        end if;

        if(mTicketNumber > 0) then
            insert into Orders(
                StationID,
                TicketNumber,
                OrderDate,
                UtcDate,
                TruckNumber,
                ProductTypeID,
                ReceiptNumber,
                VolumeRequested,
                Volume,
                Amount,
                CostPerUnit,
                incloud,fkAlarm,Sampled,pH,ElapsedTime,Spare1,Spare2,Spare3,Spare4,
                Spare5,Spare6,Spare7,Spare8,Spare9,Spare10,
                WasteSources,initials,ManifestNumber,
                Spare12,Spare13,Spare14,
                Spare21,Spare22,Spare23,Spare24,Spare25,Spare26,Spare27,Spare28,Spare29,Spare30,
                FillPointNum
            )
            values
            (
                mStationID,
                mTicketNumber,
                Now(),
                UTC_TIMESTAMP(),
                mTruckNumber,
                6_ProductType,
                mReceiptNumber + 1,
                2_VolumeRequested,
                3_Volume,
                mAmount,
                mRate,
                0,4_fkAlarm,0,0,7_ElapsedTime,0,0,0,0,
                5_spare5,0,0,0,0,mAccessCodeID,
                '','','',
                10_Spare12,11_Spare13,12_Spare14,
                case when mDisCount is null then 0 else mDisCount end,0,0,0,0,0,0,0,0,0,
                13_FillPointNum
            );

            -- increment receipt number for next order
            UPDATE ReceiptNumber set Number = Number + 1;
        end if;
    END $$
	
    /* if the Load came from multiple pickup sites with different rates, the highest rate will the the type 
    Spare9 - Product Type for record only for Springfield 
    */
    delimiter $$
    DROP PROCEDURE IF EXISTS InsertWasteWithManifest $$
    CREATE DEFINER=`root`@`localhost` PROCEDURE `InsertWasteWithManifest`(
        1_TruckNumber int,
        3_Volume decimal(65,4),
        4_fkAlarm int,
        5_ElapsedTime int,
        6_Spare9 decimal(12,2),
        7_pH decimal(8, 2),
        8_ProductTypeID int 
    )
    BEGIN
        DECLARE mTicketNumber INT;
        DECLARE mOrderDate datetime;
        DECLARE mUtcDate datetime;
        DECLARE mReceiptNumber INT;
        DECLARE mRate decimal(65,4);
        DECLARE mRateNoDiscount decimal(65,4);
        DECLARE 2_VolumeRequested decimal(65,4);
        DECLARE mwastesources varchar(8000);
        DECLARE minitials varchar(10);
        DECLARE mmanifest varchar(255);
        DECLARE mProductTypeID int;
        DECLARE mTodayVolume decimal(65,4);
		DECLARE mAmount decimal(12,4);
        DECLARE mCapacity int;
        DECLARE mByCapacityInd tinyint;
        DECLARE mDisCount float;
        DECLARE mBillPer1000 bit;
        DECLARE mBillPer100 bit;
		DECLARE mTruckCapacity int;	

        -- get truck
        SELECT BillByCapacityInd from Truck where TruckNumber = 1_TruckNumber into mByCapacityInd;
        SELECT b.TicketNumber from Truck a inner join Ticket b on a.fkCustomer = b.fkCustomer where a.TruckNumber  = 1_TruckNumber and b.activeInd = 1 and a.DeleteInd = 0 order by b.ActivateDate asc limit 1 into mTicketNumber;

        -- get manifest
        SELECT TotalVolume from Manifest where Processed = 0 and TruckNumber = 1_TruckNumber limit 1 into 2_VolumeRequested;
        SELECT ManifestNumber from Manifest where Processed = 0 and TruckNumber = 1_TruckNumber limit 1 into mmanifest;
        select ProductTypeID from Manifest where TruckNumber = 1_TruckNumber and Processed = 0 order by CreateDate desc limit 1 into mProductTypeID;
        select CostPerUnit from Manifest where TruckNumber = 1_TruckNumber and Processed = 0 order by CreateDate desc limit 1 into mRateNoDiscount;

        -- discount
        select case when DiscountRate is null then 0.0 else DiscountRate end from Ticket a inner join Customer b on a.fkCustomer = b.pkCustomer where a.TicketNumber = mTicketNumber into mDisCount;
        select mRateNoDiscount - (case when mDisCount is null then 0 else mDisCount end * mRateNoDiscount) into mRate;

        -- general
        SELECT Now() into mOrderDate;
        SELECT UTC_TIMESTAMP() into mUtcDate;
        SELECT '1' into mwastesources;
        SELECT '' into minitials;
        SELECT BillPer1000 from ProductType where ProductTypeID = 9_ProductType limit 1 into mBillPer1000;
        SELECT BillPer100 from ProductType where ProductTypeID = 9_ProductType limit 1 into mBillPer100;
        SELECT case when SUM(Volume) is null then 0 else SUM(Volume) end from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) and OrderDate >= DATE(Now()) and StationID = (select StationID from LocalPLC) into mTodayVolume;
        SELECT Number from ReceiptNumber limit 1 into mReceiptNumber;

        -- handle bill by 1,000 and 100
        if (mBillPer1000 > 0) then
            -- handle bill by capacity
            if (mByCapacityInd = 1) then
                select mCapacity into mTruckCapacity;
                select (ceil(mCapacity / 1000)) * mRate into mAmount;
            else
                select (ceil(3_Volume / 1000)) * mRate into mAmount;
            end if;
        elseif (mBillPer100 > 0) then
            -- handle bill by capacity
            if (mByCapacityInd = 1) then
                select mCapacity into mTruckCapacity;
                select ((ceil(mCapacity / 100)) / 10) * mRate into mAmount;
            else
                select (ceil(3_Volume / 100) / 10) * mRate into mAmount;
            end if;
        else
            -- handle bill by capacity
            if (mByCapacityInd = 1) then
                select (mRate * mCapacity) / 1000 into mAmount;
                select mCapacity into mTruckCapacity;
            else
                select (mRate * 3_Volume) / 1000 into mAmount;
            end if;
        end if;

        -- insert order
        if(mTicketNumber > 0) then
            insert into Orders
            (
                StationID,
                TicketNumber,
                OrderDate,
                UtcDate,
                TruckNumber,
                ProductTypeID,
                ReceiptNumber,
                VolumeRequested,
                Volume,
                Amount,
                CostPerUnit,
                incloud,fkAlarm,Sampled,pH,ElapsedTime,
                Spare1,Spare2,Spare3,Spare4,Spare5,Spare6,Spare7,Spare8,Spare9,Spare10,
                WasteSources,initials,ManifestNumber,
                Spare21,Spare22,Spare23,Spare24,Spare25,Spare26,Spare27,Spare28,Spare29,Spare30,FillPointNum
            )
            values
            (
                (select StationID from LocalPLC),
                mTicketNumber,
                mOrderDate,
                mUtcDate,
                1_TruckNumber,
                8_ProductTypeID,
                mReceiptNumber + 1,
                2_VolumeRequested,
                3_Volume,
                mAmount,
                mRate,
                0,4_fkAlarm,0,7_pH,5_ElapsedTime,
                0,0,0,0,0,mTodayVolume + Volume,0,0,6_Spare9,0,
                mwastesources,minitials,mmanifest,
                case when mDisCount is null then 0 else mDisCount end,0,0,0,0,0,0,0,0,0,0
            );

            -- increment receipt number for next order
            UPDATE ReceiptNumber set Number = Number + 1;
        end if;

        -- update pickup
        update Pickup set fkOrders = @@identity, OrderDate = mOrderDate, UtcOrderDate = mUtcDate where TruckNumber = 1_TruckNumber and Processed = 0;
        update Pickup set Processed = 1 where TruckNumber = 1_TruckNumber and Processed = 0;
        
        -- update manifest
        update Manifest set fkOrders = @@identity, OrderDate = mOrderDate where TruckNumber = 1_TruckNumber and Processed = 0;
        update Manifest set Processed = 1 where TruckNumber = 1_TruckNumber and Processed = 0;

        Update Manifest set Processed = 1 where Processed = 0 and TruckNumber = 1_TruckNumber;
    END $$

DROP PROCEDURE IF EXISTS UpdateOrInsertAccessCode $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `UpdateOrInsertAccessCode`(
    1_AccessCodeID int,
    2_fkCustomer int,
    3_AccessType tinyint,
    4_AccessNumber varchar(100),
    5_Codes varchar(100),
    6_ActiveInd tinyint,
    7_PIN int
)
BEGIN
    declare mcount int;
    select count(*) from AccessCode where AccessCodeID = 1_AccessCodeID into mcount;
    if (mcount = 0) then
        insert into AccessCode(AccessCodeID,fkCustomer,AccessType,AccessNumber,Codes,ActiveInd,PIN) values(1_AccessCodeID, 2_fkCustomer, 3_AccessType, 4_AccessNumber, 5_Codes, 6_ActiveInd, 7_PIN);
    else
        update AccessCode set AccessType = 3_AccessType, fkCustomer = 2_fkCustomer, AccessNumber = 4_AccessNumber, Codes = 5_Codes, ActiveInd = 6_ActiveInd, PIN = 7_PIN where AccessCodeID = 1_AccessCodeID;
    end if;
END $$

delimiter $$
DROP PROCEDURE IF EXISTS InsertAlarmHistory $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `InsertAlarmHistory`(
    1_Level int, 
    2_Description varchar(1000), 
    3_Solution varchar(1000)
)
BEGIN
    -- remove old entries
    declare mcount int;
    select count(*) from AlarmHistory where CreateDate >= DATE(Now()) and Level = 1_Level and Description = 2_Description into mcount;
    delete from AlarmHistory where CreateDate < DATE_SUB(NOW(), INTERVAL 30 DAY);
    
    -- insert new alarm
    if ((mcount = 0) || (1_Level = 4)) then
        insert into AlarmHistory(CreateDate, `Level`, `Description`, Solution, incloud) values(Now(), 1_Level, 2_Description, 3_Solution, 0);
    end if;
END $$

delimiter $$
DROP PROCEDURE IF EXISTS UpdateOrInsertWasteGenerator_Customer $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `UpdateOrInsertWasteGenerator_Customer`(
    1_WasteGenerator_CustomerID int,
    2_wgnumber int,
    3_fkCustomer int,
    4_DeleteInd tinyint
)
BEGIN
    declare mcount int;
    select count(*) from WasteGenerator_Customer where WasteGenerator_CustomerID = 1_WasteGenerator_CustomerID into mcount;
    if (mcount = 0) then
        insert into WasteGenerator_Customer values(1_WasteGenerator_CustomerID, 2_wgnumber, 3_fkCustomer, 4_DeleteInd);
    else
        update WasteGenerator_Customer set DeleteInd = 4_DeleteInd where WasteGenerator_CustomerID = 1_WasteGenerator_CustomerID;
    end if;
END $$

delimiter $$
DROP PROCEDURE IF EXISTS UpdateOrInsertCustomer_ProductType $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `UpdateOrInsertCustomer_ProductType`(
    1_Customer_ProductTypeID int,
    2_fkCustomer int,
    3_ProductTypeID int,
    4_DeleteInd tinyint
)
BEGIN
    declare mcount int;
    select count(*) from Customer_ProductType where Customer_ProductTypeID = 1_Customer_ProductTypeID into mcount;
    if (mcount = 0) then
        insert into Customer_ProductType values(1_Customer_ProductTypeID, 2_fkCustomer, 3_ProductTypeID, 4_DeleteInd);
    else
        update Customer_ProductType set DeleteInd = 4_DeleteInd where Customer_ProductTypeID = 1_Customer_ProductTypeID;
    end if;
END $$

delimiter $$
DROP PROCEDURE IF EXISTS InsertPayment $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `InsertPayment`(
    1_TicketNumber int,
    2_eportnumber int,
    3_Amount decimal(65,4),
    4_cc_last_4 varchar(10)
)
BEGIN
    declare mStationID int;
    declare mRate decimal(65,4);

    select StationID from LocalPLC limit 1 into mStationID;
    select Rate from TicketRates a inner join Ticket b on a.ID = b.cardtype and b.TicketNumber = 1_TicketNumber into mRate;
    
    insert into Payments(StationID,TicketNumber,eportnumber,PaymentDate,EffectiveDate,Amount,Volume,incloud, cc_last_4)
    values(mStationID,1_TicketNumber,2_eportnumber,Now(),Now(),3_Amount,3_Amount/mRate,0, 4_cc_last_4);
END $$

delimiter $$
DROP PROCEDURE IF EXISTS UpdateOrInsertCustomer $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `UpdateOrInsertCustomer`(
    1_pkCustomer int,
    2_Name varchar(255),
    3_Address varchar(255),
    4_City varchar(255),
    5_State varchar(255),
    6_Zip varchar(50),
    7_Phone varchar(50),
    8_PIN int,
    9_DeleteInd tinyint,
    10_FacilityCode bigint,
    11_userdef1 varchar(100),
    12_userdef2 varchar(100)
)
BEGIN
    declare mcount int;
    select count(*) from Customer where pkCustomer = 1_pkCustomer into mcount;
    if (mcount = 0) then
        insert into Customer(pkCustomer,Name,Address,City,`State`,Zip,PhoneNumber,PIN,FacilityCode,userdef1,userdef2,DeleteInd,DiscountRate)
		values(1_pkCustomer, 2_Name, 3_Address, 4_City, 5_State, 6_Zip, 7_Phone,8_PIN, 10_FacilityCode,11_userdef1,12_userdef2, 9_DeleteInd,0);
    else
        update Customer set Name = 2_Name, Address = 3_Address, City = 4_City, State = 5_State, Zip = 6_Zip, PhoneNumber = 7_Phone, PIN = 8_PIN, DeleteInd = 9_DeleteInd ,userdef1 = 11_userdef1,userdef2 = 12_userdef2  where pkCustomer = 1_pkCustomer;
    end if;
END $$

/*col1 - TicketNumber
col2 - (1 active, 2 inactive , 3 valid debit account)
col3 - Capacity balance
col4 - 
col5 - Sample next load (not used)
col6 - Sample point (not used)
col7 - PIN
col8 - Default waste 
col9 - AccessCode active inactive(0 for inactive - 1 for active)
*/
delimiter $$
DROP PROCEDURE IF EXISTS GetAccountNumber $$ 
CREATE DEFINER=`root`@`localhost` PROCEDURE `GetAccountNumber`(1_ProxCardNumber varchar(100))
BEGIN
    declare mTicketNumber int;
    declare mPIN int;
    declare mActiveCode int;
    declare mActtiveAccount int;
    declare mCapacityBalance int;
    declare mCustomerID int;
    declare mCount int;
    declare mDebitAccountInd int;
    declare mBalanceDeactivateInd int;
    declare mProductTypeID int;
    select count(*) from AccessCode where Codes = 1_ProxCardNumber into mCount;
    if (mCount > 0) then
        
        select PIN from AccessCode where Codes = 1_ProxCardNumber into mPIN;
        select fkCustomer from AccessCode where Codes = 1_ProxCardNumber into mCustomerID;
        select ActiveInd from AccessCode where Codes = 1_ProxCardNumber into mActiveCode;
        select TicketNumber from Ticket where fkCustomer = mCustomerID into mTicketNumber;
        select ActiveInd from Ticket where fkCustomer = mCustomerID into mActtiveAccount;
        select CapacityBalance from Ticket where fkCustomer = mCustomerID into mCapacityBalance;
        select DebitAccountInd from Ticket where fkCustomer = mCustomerID into mDebitAccountInd;
        select BalanceDeactivateInd from Ticket where fkCustomer = mCustomerID into mBalanceDeactivateInd;
        select ProductTypeID from Ticket where fkcustomer = mCustomerID into mProductTypeID;
        
        if (mActtiveAccount = 1) then
            select mTicketNumber as col1, 
            case when mDebitAccountInd = 1 and mBalanceDeactivateInd = 1 then 3 else 1 end as col2,
            0 as col3, 0 as col4, 0 as col5, 0 as col6, mPIN as col7, mProductTypeID as col8, mActiveCode as col9;
        else 
            select mTicketNumber as col1, 2 col2, 0 as col3, 0 as col4, 0 as col5, 0 as col6, 0 as col7, 0 as col8, 0 as col9;
        end if;
    else
        select 0 as col1, 0 as col2, 0 as col3, 0 as col4, 0 as col5, 0 as col6, 0 as col7, 0 as col8, 0 as col9;	    
    end if;
END $$
/*
This procedure will eventually call ValidateTruck modified to get PIN and ProxCardNumber from AccessCode table 
no AccessCode used for version before 6.1.3.4 
*/
DELIMITER $$
DROP PROCEDURE IF EXISTS GetTruckNumber $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `GetTruckNumber`(1_ProxCardNumber varchar(100))
BEGIN
    declare mTruckNumber int;
    declare mPIN int;
    declare mAccessCodeID int; 
    declare mCount int;
    declare mCountT int;
    declare mAccessActive tinyint;
    select count(*) from AccessCode where Codes = 1_ProxCardNumber into mCount;
    if (mCount > 0) then
        select AccessCodeID from AccessCode where Codes = 1_ProxCardNumber  into mAccessCodeID;
        select ActiveInd from AccessCode where Codes = 1_ProxCardNumber into mAccessActive;
        select TruckNumber from Truck where AccessCodeID = mAccessCodeID and DeleteInd = 0 into mTruckNumber;
        select count(*) from Truck where TruckNumber = mTruckNumber and DeleteInd = 0 into mCountT;
        if (mCountT > 0) then
            
            select PIN from AccessCode where Codes = 1_ProxCardNumber into mPIN;
            if (mAccessActive = 0) then
                select mTruckNumber as col1, 2 as col2, 0 as col3, 0 as col4, 0 as col5, 0 as col6, 0 as col7, 0 as col8;
            else
                call ValidateTruck(mTruckNumber, mPIN);
            end if;
            
        else
            select 0 as col1, 0 as col2, 0 as col3, 0 as col4, 0 as col5, 0 as col6, 0 as col7, 0 as col8;
        end if;
    else
        select 0 as col1, 0 as col2, 0 as col3, 0 as col4, 0 as col5, 0 as col6, 0 as col7, 0 as col8;	    
    end if;
END $$

DELIMITER $$
DROP FUNCTION IF EXISTS FIRST_DAY_OF_WEEK;
CREATE FUNCTION FIRST_DAY_OF_WEEK(day DATE)
RETURNS DATE DETERMINISTIC
BEGIN
  RETURN SUBDATE(day, WEEKDAY(day));
END$$

DELIMITER $$
DROP FUNCTION IF EXISTS GET_STATION_BALANCE;
CREATE FUNCTION GET_STATION_BALANCE()
RETURNS decimal(12, 2) DETERMINISTIC
BEGIN
	declare mVolumeLimitEnabled tinyint;
	declare mVolumeLimitPeriod tinyint;
	

	declare mStartDate Date;
	declare mVolumeLimitQuantity decimal(12,2);
	declare mVolumeLimitBalance decimal(12, 2);
	
	select VolumeLimitEnabled from LocalPLC into mVolumeLimitEnabled;
	select VolumeLimitPeriod from LocalPLC into mVolumeLimitPeriod;
	select VolumeLimitQuantity from LocalPLC into mVolumeLimitQuantity;
	
	if (mVolumeLimitPeriod <= 1) then
		select CAST(DATE_FORMAT(NOW() ,'%Y-%m-%d') as DATE) into mStartDate;
	end if;
	
	if (mVolumeLimitPeriod = 2) then 
		select DATE_ADD(FIRST_DAY_OF_WEEK(NOW()), INTERVAL -1 DAY) INTO mStartDate;
	end if;
	
	if(mVolumeLimitPeriod = 3) then 
		select CAST(DATE_FORMAT(NOW() ,'%Y-%m-01') as DATE) into mStartDate;
	end if;
	
	/* logic for station Volume Balance */
	if (mVolumeLimitEnabled = 1) then 
		select mVolumeLimitQuantity - (select case when sum(Volume) is null then 0 else sum(Volume) end from Orders where OrderDate >= mStartDate and StationID = (select StationID from LocalPLC)) into mVolumeLimitBalance;
	else
		select 0 into mVolumeLimitBalance;
	end if;
	
  RETURN mVolumeLimitBalance;
END$$

DELIMITER $$
DROP FUNCTION IF EXISTS GET_STATION_CUST_BALANCE;
CREATE FUNCTION GET_STATION_CUST_BALANCE(1_AccessCode varchar(100)) 
RETURNS decimal(12, 2) DETERMINISTIC
BEGIN
	declare mCount int;
	declare mVolumeLimitEnabled tinyint;
	declare mVolumeLimitPeriod tinyint;
	
	declare mCustomerVolumeLimitEnabled tinyint;
	declare mCustomerVolumeLimitQuantity decimal(12,2);
	declare mCustomerVolumeLimitBalance decimal(12, 2);

	declare mStartDate Date;
	
	
	select CustomerVolumeLimitPeriod from LocalPLC into mVolumeLimitPeriod;
	select CustomerVolumeLimitEnabled from LocalPLC into mCustomerVolumeLimitEnabled;
	select CustomerVolumeLimitQuantity from LocalPLC into mCustomerVolumeLimitQuantity;

	if (mVolumeLimitPeriod <= 1) then
		select CAST(DATE_FORMAT(NOW() ,'%Y-%m-%d') as DATE) into mStartDate;
	end if;
	
	if (mVolumeLimitPeriod = 2) then 
		select DATE_ADD(FIRST_DAY_OF_WEEK(NOW()), INTERVAL -1 DAY) INTO mStartDate;
	end if;
	
	if(mVolumeLimitPeriod = 3) then 
		select CAST(DATE_FORMAT(NOW() ,'%Y-%m-01') as DATE) into mStartDate;
	end if;
	
	/* logic for Customer Limit Balance */
	if (mCustomerVolumeLimitEnabled = 1) then
		select count(*) from AccessCode where Codes = 1_AccessCode into mCount;
		if (mCount > 0) then
			select mCustomerVolumeLimitQuantity - (select case when sum(a.Volume) is null then 0 else sum(a.Volume) end from Orders a inner join Ticket b on a.TicketNumber = b.TicketNumber 
			inner join AccessCode c on c.fkCustomer = b.fkCustomer where c.Codes = 1_AccessCode and OrderDate >= mStartDate and a.StationID = (select StationID from LocalPLC)) into mCustomerVolumeLimitBalance;
		else
			select mCustomerVolumeLimitQuantity - (select case when sum(a.Volume) is null then 0 else sum(a.Volume) end 
			from Orders a inner join HouseAccessCode b on a.TicketNumber = b.TicketNumber 
				where b.AccessNumber = 1_AccessCode and OrderDate >= mStartDate and a.StationID = (select StationID from LocalPLC)) into mCustomerVolumeLimitBalance;
		end if;
	else
		select 0 into mCustomerVolumeLimitBalance;
	end if;
	
  RETURN mCustomerVolumeLimitBalance;
END$$
DELIMITER $$
DROP FUNCTION IF EXISTS GET_FACILITY_BALANCE;
CREATE FUNCTION GET_FACILITY_BALANCE()
RETURNS decimal(12, 2) DETERMINISTIC
BEGIN
	declare mVolumeLimitEnabled tinyint;
	declare mVolumeLimitPeriod tinyint;
	

	declare mStartDate Date;
	declare mVolumeLimitQuantity decimal(12,2);
	declare mVolumeLimitBalance decimal(12, 2);
	
	select FVolumeLimitEnabled from LocalPLC into mVolumeLimitEnabled;
	select FVolumeLimitPeriod from LocalPLC into mVolumeLimitPeriod;
	select FVolumeLimitQuantity from LocalPLC into mVolumeLimitQuantity;
	
	if (mVolumeLimitPeriod <= 1) then
		select CAST(DATE_FORMAT(NOW() ,'%Y-%m-%d') as DATE) into mStartDate;
	end if;
	
	if (mVolumeLimitPeriod = 2) then 
		select DATE_ADD(FIRST_DAY_OF_WEEK(NOW()), INTERVAL -1 DAY) INTO mStartDate;
	end if;
	
	if(mVolumeLimitPeriod = 3) then 
		select CAST(DATE_FORMAT(NOW() ,'%Y-%m-01') as DATE) into mStartDate;
	end if;
	
	/* logic for station Volume Balance */
	if (mVolumeLimitEnabled = 1) then 
		select mVolumeLimitQuantity - (select case when sum(Volume) is null then 0 else sum(Volume) end from Orders where OrderDate >= mStartDate) into mVolumeLimitBalance;
	else
		select 0 into mVolumeLimitBalance;
	end if;
	
  RETURN mVolumeLimitBalance;
END$$

DELIMITER $$
DROP FUNCTION IF EXISTS GET_FACILITY_CUST_BALANCE;
CREATE FUNCTION GET_FACILITY_CUST_BALANCE(1_AccessCode varchar(100)) 
RETURNS decimal(12, 2) DETERMINISTIC
BEGIN
	declare mCount int;
	declare mVolumeLimitEnabled tinyint;
	declare mVolumeLimitPeriod tinyint;
	
	declare mCustomerVolumeLimitEnabled tinyint;
	declare mCustomerVolumeLimitQuantity decimal(12,2);
	declare mCustomerVolumeLimitBalance decimal(12, 2);

	declare mStartDate Date;
	
	
	select FCustomerVolumeLimitPeriod from LocalPLC into mVolumeLimitPeriod;
	select FCustomerVolumeLimitEnabled from LocalPLC into mCustomerVolumeLimitEnabled;
	select FCustomerVolumeLimitQuantity from LocalPLC into mCustomerVolumeLimitQuantity;

	if (mVolumeLimitPeriod <= 1) then
		select CAST(DATE_FORMAT(NOW() ,'%Y-%m-%d') as DATE) into mStartDate;
	end if;
	
	if (mVolumeLimitPeriod = 2) then 
		select DATE_ADD(FIRST_DAY_OF_WEEK(NOW()), INTERVAL -1 DAY) INTO mStartDate;
	end if;
	
	if(mVolumeLimitPeriod = 3) then 
		select CAST(DATE_FORMAT(NOW() ,'%Y-%m-01') as DATE) into mStartDate;
	end if;
	
	/* logic for Customer Limit Balance */
	if (mCustomerVolumeLimitEnabled = 1) then
		select count(*) from AccessCode where Codes = 1_AccessCode into mCount;
		if (mCount > 0) then
			select mCustomerVolumeLimitQuantity - (select case when sum(a.Volume) is null then 0 else sum(a.Volume) end from Orders a inner join Ticket b on a.TicketNumber = b.TicketNumber 
			inner join AccessCode c on c.fkCustomer = b.fkCustomer where c.Codes = 1_AccessCode and OrderDate >= mStartDate ) into mCustomerVolumeLimitBalance;
		else
			select mCustomerVolumeLimitQuantity - (select case when sum(a.Volume) is null then 0 else sum(a.Volume) end 
			from Orders a inner join HouseAccessCode b on a.TicketNumber = b.TicketNumber 
				where b.AccessNumber = 1_AccessCode and OrderDate >= mStartDate) into mCustomerVolumeLimitBalance;
		end if;
	else
		select 0 into mCustomerVolumeLimitBalance;
	end if;
	
  RETURN mCustomerVolumeLimitBalance;
END$$


/* 
col1 1 active, 2- inactive, 3- active debit with auto deactivation, 4- Accessnumber inactive(account might be active)  
col2 - cardtype 
col3 - balance 
col4 - TicketNumber
col5 - TruckCapacity if avalable
col6 - CapacityBalance 
col7 - TruckNumber  (if 0 then there's no truck assigned to this AccessCode)
col8 - Default ProductType 
col9 - AccessCodeID (to send to the plc)  (10th column because the first column is cardcount, col1 is active/inactive)
col10 - Sample point for a truck (0 for no sample a number for when to sample)
col11 - TruckActive
col12 - Station Volume limit Enabled
col13 - Station Volume Limit (quantity)
col14 - Customer Volume Limit Enabled
col15 - Customer Volume Limit (quantity) 
*/
DELIMITER $$
DROP PROCEDURE IF EXISTS GetBalanceAccessCode $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `GetBalanceAccessCode`(1_AccessCode varchar(100))
BEGIN
	declare mCount int;
	declare mCountActive int;
	declare mAccessActive tinyint;
	declare mPay decimal(65,4);
	declare mO  decimal(65,4);
	declare mDebit tinyint;
	declare mAutodeativate tinyint;
	declare mCapBalance int;
	declare mtype int;
	declare mTicketNumber int;
	declare mPIN int;
	declare mCapacity int;
    declare mCapacityBalance int;
	declare mTruckNumber int;
    declare mTruckTareWeight int;
	declare mProductTypeID int;
	declare mAccessCodeID int; 
	declare mSamplerSample int;
	declare mSampleNextLoad int; 
	declare mTruckActive tinyint;
	declare mVolumeLimitEnabled tinyint;
	declare mFVolumeLimitEnabled tinyint;
	declare mCustomerVolumeLimitEnabled tinyint;
	declare mFCustomerVolumeLimitEnabled tinyint;
	declare mVolumeLimitBalance decimal(12, 2);
	declare mCustomerVolumeLimitBalance decimal(12, 2);
	

	select AccessCodeID from AccessCode where Codes = 1_AccessCode limit 1 into mAccessCodeID;
    select VolumeLimitEnabled from LocalPLC into mVolumeLimitEnabled;
	select FVolumeLimitEnabled from LocalPLC into mFVolumeLimitEnabled;
	
	
	/* Volume Limit */
	if(mVolumeLimitEnabled = 1 or mFVolumeLimitEnabled = 1) then 
		if (mFVolumeLimitEnabled = 1) then
			select GET_FACILITY_BALANCE() INTO mVolumeLimitBalance;
		else 
			select GET_STATION_BALANCE() INTO mVolumeLimitBalance;
		end if;
	else
		select 0 into mVolumeLimitBalance;
	end if;
	
	/* Customer Limit Balance */
	select CustomerVolumeLimitEnabled from LocalPLC into mCustomerVolumeLimitEnabled;
	select FCustomerVolumeLimitEnabled from LocalPLC into mFCustomerVolumeLimitEnabled;
	if(mCustomerVolumeLimitEnabled = 1 or mFCustomerVolumeLimitEnabled = 1) then
		if(mFCustomerVolumeLimitEnabled = 1) then
			select GET_FACILITY_CUST_BALANCE(1_AccessCode) INTO mCustomerVolumeLimitBalance;
		else
			select GET_STATION_CUST_BALANCE(1_AccessCode) INTO mCustomerVolumeLimitBalance;
		end if;
	else 
		select 0 into mCustomerVolumeLimitBalance;
	end if;
	
	select count(*) from AccessCode where Codes = 1_AccessCode into mCount;
	select TicketNumber from AccessCode a inner join Ticket b on a.fkCustomer = b.fkCustomer where Codes = 1_AccessCode into mTicketNumber;
	select PIN from AccessCode a inner join Ticket b on a.fkCustomer = b.fkCustomer where Codes = 1_AccessCode into mPIN;
	select case when DebitAccountInd is null then 0 else DebitAccountInd end from Ticket where TicketNumber = mTicketNumber into mDebit;
	select case when CapacityBalance is null then 0 else CapacityBalance end from Ticket where TicketNumber = mTicketNumber into mCapBalance;
	select cardtype from Ticket where TicketNumber = mTicketNumber into mtype;
	select case when BalanceDeactivateInd is null then 0 else BalanceDeactivateInd end from Ticket where TicketNumber = mTicketNumber into mAutodeativate;
	select ProductTypeID from Ticket where TicketNumber = mTicketNumber into mProductTypeID;
	select count(*) from Ticket where activeInd = 1 and TicketNumber = mTicketNumber into mCountActive;
	select ActiveInd from AccessCode where Codes = 1_AccessCode into mAccessActive;
	select case when sum(Volume) is null then 0 else sum(Volume) end from Payments where TicketNumber = mTicketNumber into mPay;
	select case when sum(Volume) is null then 0 else sum(Volume) end from Orders where TicketNumber = mTicketNumber into mO;
	
    if(mCount > 0) then
        update AccessCode set LastUsed = Now() where Codes = 1_AccessCode;
        if ((select count(*) from Truck a inner join AccessCode b on a.AccessCodeID = b.AccessCodeID where b.Codes = 1_AccessCode) = 1) then
            select Capacity from Truck a inner join AccessCode b on a.AccessCodeID = b.AccessCodeID where b.Codes = 1_AccessCode into mCapacity;
            select TruckNumber from Truck a inner join AccessCode b on a.AccessCodeID = b.AccessCodeID where b.Codes = 1_AccessCode into mTruckNumber;
            select TareWeight from Truck a inner join AccessCode b on a.AccessCodeID = b.AccessCodeID where b.Codes = 1_AccessCode into mTruckTareWeight;
            select CapacityBalance from Ticket where TicketNumber = mTicketNumber into mCapacityBalance;
			select ActiveInd from Truck where TruckNumber = mTruckNumber into mTruckActive;
			select SampleNextLoad from Truck where TruckNumber = mTruckNumber and DeleteInd = 0 into mSampleNextLoad;
			if (mSampleNextLoad > 0) then
				select SamplerSample from LocalPLC into mSamplerSample;
			else 
				select 0 into mSamplerSample;
			end if;
        else
            select 0 into mCapacity;
            select 0 into mCapacityBalance;
            select 0 into mTruckNumber;
			select 0 into mSampleNextLoad;
			select 0 into mSamplerSample;
			select 0 into mTruckActive;
			select 0 into mTruckTareWeight;
        end if;

        -- Return
        if (mAccessActive > 0) then
            select case when mCountActive = 1 then 
            case when (mDebit = 1 and mAutodeativate = 1) then 3 else 1 end else 2 end as cardcount, 
            mtype as cardtype, case when (mDebit = 1 and mAutodeativate = 1) then mCapBalance else  mPay - mO end as Balance, mTicketNumber as TicketNumber,
            mPIN as PIN, mCapacity as col5, mCapacityBalance as col6, mTruckNumber as col7, mProductTypeID as col8, mAccessCodeID as col9, mSamplerSample as col10, mTruckActive as col11,
            case when mFVolumeLimitEnabled then mFVolumeLimitEnabled else mVolumeLimitEnabled end as col12, mVolumeLimitBalance as col13,
            case when mFCustomerVolumeLimitEnabled = 1 then mFCustomerVolumeLimitEnabled else mCustomerVolumeLimitEnabled end as col14, mCustomerVolumeLimitBalance as col15, mTruckTareWeight as col16;  
        else 
            select 4 as cardcount, mtype as cardtype, case when (mDebit = 1 and mAutodeativate = 1) then mCapBalance else  mPay - mO end as Balance, mTicketNumber as TicketNumber, 
            mPIN as PIN, mCapacity as col5, mCapacityBalance as col6, mTruckNumber as col7, mProductTypeID as col8, mAccessCodeID as col9, mSamplerSample as col10, mTruckActive as col11,
            case when mFVolumeLimitEnabled then mFVolumeLimitEnabled else mVolumeLimitEnabled end as col12, mVolumeLimitBalance as col13,
            case when mFCustomerVolumeLimitEnabled = 1 then mFCustomerVolumeLimitEnabled else mCustomerVolumeLimitEnabled end as col14, mCustomerVolumeLimitBalance as col15, mTruckTareWeight as col16;
        end if;
    else 
        select count(*) from HouseAccessCode where AccessNumber = 1_AccessCode into mCount;
        if (mCount > 0) then
            select TicketNumber from HouseAccessCode where AccessNumber = 1_AccessCode into mTicketNumber;
            select PIN from HouseAccessCode where AccessNumber = 1_AccessCode into mPIN;
            
            select 1 as cardcount, 1 as cardtype, 0 as Balance, mTicketNumber as TicketNumber, mPIN as PIN, 0 as col5, 0 as col6, 0 as col7, 0 as col8, 0 as col9, 0 as col10, 0 as col11,
			case when mFVolumeLimitEnabled = 1 then mFVolumeLimitEnabled else mVolumeLimitEnabled end as col12, mVolumeLimitBalance as col13,
			case when mFCustomerVolumeLimitEnabled = 1 then mFCustomerVolumeLimitEnabled else mCustomerVolumeLimitEnabled end as col14, mCustomerVolumeLimitBalance as col15, mTruckTareWeight as col16;
        else 
            select 0 as cardcount, 0 as cardtype, 0 as Balance, 0 as TicketNumber, 0 as PIN, 0 as col5, 0 as col6, 0 as col7, 0 as col8, 0 as col9, 0 as col10, 0 as col11, 0 as col12, 0 as col13, 0 as col14, 0 as col15, 0 as col16;
        end if;
    end if;
END $$

/* 
for job WES6472 if the truck has discharged 12000 for the day then the truck is inactive, For the rest it won't apply
return TruckNumber,  1 valid truck, 2 truck inactive, 
3 valid truck(Debit Account and Account autodeactiveInd is 1) followed by Capacity Balance and Truck Capacity   
col 7 PIN, col8 MaxFill
col1 - TruckNumber
col2 - (1 active valid truck, 2 inactive truck, 3 valid debit account)
col3 - Capacity balance
col4 - Truck Capacity
col5 - Sample next load
col6 - Sample point
col7 - PIN
col8 - Default waste 

*/
delimiter $$
DROP PROCEDURE IF EXISTS ValidateTruck $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `ValidateTruck`(1_TruckNumber int, 2_PIN int)
BEGIN 
    declare mcol1 int;
    declare mcol3 int;
    declare mcol4 int;
    declare mcount int;
    declare mTruckActive int;
    declare mTodayVolume decimal(65,4);
    declare mTicketNumber int;
    declare mAccountActive int;
    declare mBalanceDeactivateInd tinyint;
    declare mdebit int;
    declare mSamplerSample int;
    declare mSampleNextLoad int; 
    declare mDefaultWasteType int;
    SELECT count(*) from Truck a inner join AccessCode b on a.AccessCodeID = b.AccessCodeID where TruckNumber = 1_TruckNumber and b.PIN = 2_PIN into mcount;
    SELECT case when SUM(Volume) is null then 0 else SUM(Volume) end from Orders where TruckNumber = 1_TruckNumber and StationID = (select StationID from LocalPLC) and OrderDate >= DATE(Now()) into mTodayVolume;
    select DefaultProductType from Truck where TruckNumber = 1_TruckNumber and DeleteInd = 0 limit 1 into mDefaultWasteType;


    if(mcount = 0) then
    select 1_TruckNumber as col1, 0 as col2, 0 as col3, 0 as col4, 0 as col5, 0 as col6, 0 as col7, 0 as col8;
    else
    select TicketNumber from Ticket a inner join Truck b on a.fkCustomer = b.fkCustomer 
        and b.TruckNumber = 1_TruckNumber and b.DeleteInd = 0 order by a.ActivateDate asc limit 1 into mTicketNumber;
    select activeInd from Ticket where TicketNumber = mTicketNumber limit 1 into mAccountActive;
    select ActiveInd from Truck where TruckNumber = 1_TruckNumber and DeleteInd = 0 limit 1 into mTruckActive;
    select SamplerSample from LocalPLC into mSamplerSample;
    select Capacity from Truck where TruckNumber = 1_TruckNumber and DeleteInd = 0 limit 1 into mcol4;
    select case when DebitAccountInd is null then 0 else DebitAccountInd end from Ticket a inner join Truck b on 
        a.fkCustomer = b.fkCustomer and TruckNumber = 1_TruckNumber and b.DeleteInd = 0 into mDebit;
    select case when BalanceDeactivateInd is null then 0 else BalanceDeactivateInd end 
        from Ticket where TicketNumber = mTicketNumber limit 1 into  mBalanceDeactivateInd;
    select CapacityBalance from Ticket where TicketNumber = mTicketNumber limit 1 into mcol3;
    select SampleNextLoad from Truck where TruckNumber = 1_TruckNumber and DeleteInd = 0 into mSampleNextLoad;
        if(mAccountActive = 0 or mTruckActive = 0) then
            select 1_TruckNumber as col1, 2 as col2, 0 as col3, 0 as col4, 0 as col5, 0 as col6, 0 as col7, 0 as col8;
        end if;

        if(mAccountActive = 1 and mTruckActive = 1 and mDebit = 0) then
            select 1_TruckNumber as col1, 1 as col2, 0 as col3, mcol4 as col4, mSampleNextLoad as col5, 
            case when mSampleNextLoad = 0 then 0 else mSamplerSample end as col6, 2_PIN as col7, mDefaultWasteType as col8;
        end if;

        if(mAccountActive = 1 and mTruckActive = 1 and mDebit = 1 and mBalanceDeactivateInd = 1) then
            select 1_TruckNumber as col1, 3 as col2, mcol3 as col3, mcol4 as col4, mSampleNextLoad as col5, 
            case when mSampleNextLoad = 0 then 0 else mSamplerSample end as col6, 2_PIN as col7, mDefaultWasteType as col8;
        end if;
        if(mAccountActive = 1 and mTruckActive = 1 and mDebit = 1 and mBalanceDeactivateInd = 0) then
            select 1_TruckNumber as col1, 1 as col2, mcol3 as col3, mcol4 as col4, mSampleNextLoad as col5, 
            case when mSampleNextLoad = 0 then 0 else mSamplerSample end as col6, 2_PIN as col7, mDefaultWasteType as col8;
        end if;
    end if;
END $$

delimiter $$
DROP PROCEDURE IF EXISTS UpdateVolume$$
CREATE DEFINER=`root`@`localhost` PROCEDURE `UpdateVolume`(1_Volume int)
BEGIN
    UPDATE LocalPLC set PlcVolume = 1_Volume;
END$$

delimiter $$
DROP PROCEDURE IF EXISTS UpdateOrInsertWasteGenerator $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `UpdateOrInsertWasteGenerator`(
    1_wgnumber int,
    2_wgname varchar(255),
    3_Address varchar(255),
    4_City varchar(255),
    5_State varchar(50),
    6_Zip varchar(50),
    7_PhoneNumber varchar(30),
    8_ActiveInd tinyint,
    9_SourceType int,
    10_SubType int,
    11_ProductType int,
    12_userdef1 varchar(50),
    13_userdef2 varchar(50),
    14_Notes varchar(4000),
    15_DeleteInd tinyint 
)
BEGIN
    DECLARE mCount INT;
    SELECT case when count(*) is null then 0 else count(*) end from WasteGenerator where wgnumber = 1_wgnumber into mCount;
    if(mCount = 0) then
    insert into WasteGenerator(
        wgnumber,
        wgname,
        Address,
        City,
        State,
        Zip,
        PhoneNumber,
        ActiveInd,
        SourceType,
        SubType,
        ProductType,
        userdef1,
        userdef2,
        Notes,
        DeleteInd,
        incloud
        )
        values(
        1_wgnumber,
        2_wgname,
        3_Address,
        4_City,
        5_State,
        6_Zip,
        7_PhoneNumber,
        8_ActiveInd,
        9_SourceType,
        10_SubType,
        11_ProductType,
        12_userdef1,
        13_userdef2,
        14_Notes,
        15_DeleteInd,
        1
        );

    end if;


    if(mCount > 0) then
        update WasteGenerator set wgname = 2_wgname, `Address` = 3_Address, City = 4_City, State = 5_State, Zip = 6_Zip, PhoneNumber = 7_PhoneNumber,
        ActiveInd = 8_ActiveInd, SourceType = 9_SourceType, SubType = 10_SubType, ProductType = 11_ProductType, userdef1 = 12_userdef1, userdef2 = 13_userdef2, Notes = 14_Notes,
        DeleteInd = 15_DeleteInd
        where wgnumber = 1_wgnumber;

    end if;
END $$

delimiter $$
DROP PROCEDURE IF EXISTS InsertOrUpdateProduct $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `InsertOrUpdateProduct`(
    1_ProductTypeID int,
    2_Description varchar(255),
    3_CostPerUnit decimal(65,4),
    4_DeleteInd tinyint,
    5_WType int,
    6_SubType int,
    7_BillPer1000 bit,
    8_BillPer100 bit
)
BEGIN
    DECLARE mCount INT;
    SELECT case when count(*) is null then 0 else count(*) end from ProductType where ProductTypeID = 1_ProductTypeID into mCount;

    -- create new 
    if(mCount = 0) then
        insert into ProductType(
            ProductTypeID,
            Description,
            CostPerUnit,
            DeleteInd,
	        WType,
	        SubType,
            BillPer1000,
            BillPer100
        )
        values(
            1_ProductTypeID,
            2_Description,
            3_CostPerUnit,
            4_DeleteInd,
	        5_WType,
	        6_SubType,
	        7_BillPer1000,
	        8_BillPer100
        );
    end if;

    -- update existing
    if(mCount > 0) then
        update ProductType set Description = 2_Description, 
            CostPerUnit = 3_CostPerUnit, 
            DeleteInd = 4_DeleteInd, 
            WType = 5_WType, 
            SubType = 6_SubType, 
            BillPer1000 = 7_BillPer1000,
            BillPer100 = 8_BillPer100
        where ProductTypeID = 1_ProductTypeID; 
    end if;
END $$

delimiter $$
DROP PROCEDURE IF EXISTS UpdateOrInsertTicket $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `UpdateOrInsertTicket`(
    1_TicketNumber int,
    2_passcode int,
    3_StationID int,
    4_cardtype int,
    5_ActivateDate DateTime,
    6_fkCustomer int,
    7_ProductTypeID int,
    8_activeInd tinyint,
    9_CapacityBalance decimal(65,4),
    10_DebitAccountInd tinyint,
    11_BalanceDeactivateInd tinyint
)
BEGIN
    DECLARE mCount INT;
    SELECT case when count(*) is null then 0 else count(*) end from Ticket where TicketNumber = 1_TicketNumber into mCount;
    if(mCount = 0) then
        
        insert into Ticket(
        TicketNumber,
        passcode,
        StationID,
        cardtype,
        ActivateDate,
        fkCustomer,
        ProductTypeID,
        activeInd,
        CapacityBalance,
        DebitAccountInd,
        BalanceDeactivateInd,
        LowBalance,
        incloud)
        values(
        1_TicketNumber,
        2_passcode,
        3_StationID,
        4_cardtype,
        5_ActivateDate,
        6_fkCustomer,
        7_ProductTypeID,
        8_activeInd,
        9_CapacityBalance,
        10_DebitAccountInd,
        11_BalanceDeactivateInd,
        0,
        1);
    end if;

    if(mCount > 0) then 
        update Ticket set ProductTypeID = 7_ProductTypeID, activeInd = 8_activeInd, CapacityBalance = 9_CapacityBalance, DebitAccountInd = 10_DebitAccountInd, BalanceDeactivateInd = 11_BalanceDeactivateInd, fkCustomer = 6_fkCustomer where TicketNumber = 1_TicketNumber;

    end if;
END $$

/*
for version before 6.1.3.4, no AccessCodeID

*/
delimiter $$
DROP PROCEDURE IF EXISTS UpdateOrInsertTruck $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `UpdateOrInsertTruck`(
    1_pkTruck int,
    2_fkCustomer int,
    3_TruckNumber int,
    4_PIN int,
    5_Capacity int,
    6_ActiveInd tinyint,
    7_DeleteInd tinyint,
    9_DefaultProductType int,
    10_BillByCapacityInd tinyint,
    11_TareWeight int,
    12_AccessCodeID int,
    13_Spare1 varchar(255)
)
BEGIN
    DECLARE mCount INT;
    SELECT case when count(*) is null then 0 else count(*) end from Truck where pkTruck = 1_pkTruck into mCount;
    if(mCount = 0) then
        
        insert into Truck(
        pkTruck,
        fkCustomer,
        TruckNumber,
        PIN,
        Capacity,
        ActiveInd,
        DeleteInd, 
        SampleNextLoad, 
        DefaultProductType,
        BillByCapacityInd,
        TareWeight,
        AccessCodeID,
        Spare1)
        values(
        1_pkTruck,
        2_fkCustomer,
        3_TruckNumber,
        4_PIN,
        5_Capacity,
        6_ActiveInd,
        7_DeleteInd,
        0,
        9_DefaultProductType,
        10_BillByCapacityInd,
        11_TareWeight,
        12_AccessCodeID,
        13_Spare1
        );
    end if;

    if(7_DeleteInd = 1) then
        delete from Truck where pkTruck = 1_pkTruck;
    end if;

    if(mCount > 0) then 
        update Truck set PIN = 4_PIN, Capacity = 5_Capacity, ActiveInd = 6_ActiveInd, fkCustomer = 2_fkCustomer, TruckNumber = 3_TruckNumber, DeleteInd = 7_DeleteInd, DefaultProductType = 9_DefaultProductType, BillByCapacityInd = 10_BillByCapacityInd, TareWeight = 11_TareWeight, AccessCodeID = 12_AccessCodeID, Spare1 = 13_Spare1 where pkTruck = 1_pkTruck;

    end if;
END $$

delimiter $$
DROP PROCEDURE IF EXISTS spiPayments $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `spiPayments`(
    1_StationID int,
    2_TicketNumber int,
    3_eportnumber int,
    4_PaymentDate datetime,
    5_EffectiveDate datetime,
    6_Amount decimal(65,4),
    7_Volume decimal(65,4),
    8_incloud tinyint
)
BEGIN
    DECLARE mCount INT;
    SELECT case when count(*) is null then 0 else count(*) end from Payments where StationID = 1_StationID and PaymentDate = 4_PaymentDate and TicketNumber = 2_TicketNumber and eportnumber = 3_eportnumber into mCount;
    if(mCount = 0) then
        
        insert into Payments(
        StationID,
        TicketNumber,
        eportnumber,
        PaymentDate,
        EffectiveDate,
        Amount,
        Volume,
        incloud)
        values(
        1_StationID,
        2_TicketNumber,
        3_eportnumber,
        4_PaymentDate,
        5_EffectiveDate,
        6_Amount,
        7_Volume,
        8_incloud);
    end if;
    if(mCount > 0) then
        update Payments set Amount = 6_Amount where TicketNumber = 2_TicketNumber and PaymentDate = 4_PaymentDate;
    end if;
END $$

-- ECUA

delimiter $$
DROP PROCEDURE IF EXISTS spiScaleRecords $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `spiScaleRecords`(
    1_AccessCodeID int,
    2_ProductTypeID int,
    3_Weight int
)
BEGIN       
    -- remove old entries already received by Portalogic
    delete from ScaleRecords where CreateDate < DATE_SUB(NOW(), INTERVAL 30 DAY) and incloud = 1;
    
    -- insert new record
    INSERT INTO ScaleRecords (`CreateDate`, `AccessCodeID`, `ProductTypeID`, `Weight`, `Closed`, `incloud`)

    VALUES(Now(), 1_AccessCodeID, 2_ProductTypeID, 3_Weight, 0, 0);
END $$

delimiter $$
DROP PROCEDURE IF EXISTS spiScaleDumpRecords $$
CREATE DEFINER=`root`@`localhost` PROCEDURE `spiScaleDumpRecords`(
    1_TruckNumber int,
    2_ProductTypeID int,
    3_fkAlarm int,
    4_Volume decimal(65,4),
    5_ElapsedTime int,
    6_spare_9 int
)
BEGIN       
    -- remove old closed entries
    delete from ScaleDumpRecords where CreateDate < DATE_SUB(NOW(), INTERVAL 30 DAY) and Closed = 1;
    
    -- insert new record
    INSERT INTO ScaleDumpRecords (`CreateDate`, `TruckNumber`, `ProductTypeID`, `fkAlarm`, `Volume`, `ElapsedTime`, `Spare9`, `Closed`)
    VALUES(Now(), 1_TruckNumber, 2_ProductTypeID, 3_fkAlarm, 4_Volume, 5_ElapsedTime, 6_spare_9, 0);
END $$

/* spiScaleOpenRecords */
delimiter $$ 
DROP PROCEDURE IF EXISTS spiScaleOpenRecords $$ 
CREATE DEFINER = `root` @`localhost` PROCEDURE `spiScaleOpenRecords`(
    1_fkScaleRecords int,
    2_AccessCodeID int
)
BEGIN
    -- remove entries older than 1 day
    delete from ScaleOpenRecords where CreateDate < DATE_SUB(NOW(), INTERVAL 1 DAY);

    -- insert new record
    INSERT INTO ScaleOpenRecords (`CreateDate`, `fkScaleRecords`, `AccessCodeID`)
    VALUES(Now(), 1_fkScaleRecords, 2_AccessCodeID);
END $$