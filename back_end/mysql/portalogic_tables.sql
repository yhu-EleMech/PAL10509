SET @version := "1.1.3";

/* Note: update TablesVersion in LocalPLC */
drop schema if exists PortALogic5;
create schema if not exists PortALogic5;
use PortALogic5;

DROP TABLE IF EXISTS StationConfig;
CREATE TABLE
StationConfig(
`ID` int NOT NULL,
`Description` nvarchar(255),
`Val` TINYINT(1),
PRIMARY KEY `ID` (`ID`)
);
/* General */
insert into StationConfig(ID, Description, Val) values(1, "fiveInchScreenUsed", true);
insert into StationConfig(ID, Description, Val) values(2, "tenInchScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(3, "trucksUsed", true);
insert into StationConfig(ID, Description, Val) values(4, "designerTesting", false);
insert into StationConfig(ID, Description, Val) values(5, "allowedProductTypesUsed", false);
insert into StationConfig(ID, Description, Val) values(6, "restrictedSubTypeUsed", false);
insert into StationConfig(ID, Description, Val) values(7, "printerUsed", true);
insert into StationConfig(ID, Description, Val) values(8, "autoPrintReceipt", false);
insert into StationConfig(ID, Description, Val) values(9, "fillPointsUsed", false);
insert into StationConfig(ID, Description, Val) values(10, "floLogicUsed", false);
insert into StationConfig(ID, Description, Val) values(11, "rfidCardsUsed", false);
insert into StationConfig(ID, Description, Val) values(12, "showSpanishTextUsed", false);
insert into StationConfig(ID, Description, Val) values(13, "keypadUsed", true);
/* Dispensing */
insert into StationConfig(ID, Description, Val) values(20, "autoFlowStart", true);
insert into StationConfig(ID, Description, Val) values(21, "flowRateUsed", false);
insert into StationConfig(ID, Description, Val) values(22, "flowPHused", false);
insert into StationConfig(ID, Description, Val) values(23, "flowConductivityUsed", false);
insert into StationConfig(ID, Description, Val) values(24, "flowMeterUsed", true);
insert into StationConfig(ID, Description, Val) values(25, "autoFlowEnd", false);
/* Pickup */
insert into StationConfig(ID, Description, Val) values(30, "pickupAddressUsed", false);
insert into StationConfig(ID, Description, Val) values(31, "pickupCityUsed", false);
insert into StationConfig(ID, Description, Val) values(32, "pickupVolumeUsed", false);
/* Screens */
insert into StationConfig(ID, Description, Val) values(40, "homeScreenStartUsed", true);
insert into StationConfig(ID, Description, Val) values(41, "homeScreenProxCardUsed", false);
insert into StationConfig(ID, Description, Val) values(42, "enterPINscreenUsed", true);
insert into StationConfig(ID, Description, Val) values(43, "selectProductTypeScreenUsed", true);
insert into StationConfig(ID, Description, Val) values(44, "enterManifestScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(45, "enterSpare9ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(46, "enterPickupScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(47, "confirmScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(48, "enterVolumeScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(49, "selectLanguageScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(50, "enterSpare12ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(51, "enterSpare13ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(52, "enterSpare14ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(53, "confirmDispensingScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(54, "selectSingleWasteGenScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(55, "confirmSingleWasteGenScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(56, "enterWgPickupScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(57, "wgPickupVolumeUsed", false);
insert into StationConfig(ID, Description, Val) values(58, "allowedCustomersWgUsed", false);
insert into StationConfig(ID, Description, Val) values(59, "homeScreenStartPrintUsed", false);
insert into StationConfig(ID, Description, Val) values(60, "enterSpare1ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(61, "enterSpare2ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(62, "enterSpare3ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(63, "enterSpare4ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(64, "enterSpare5ScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(65, "tankFlushScreenUsed", false);
insert into StationConfig(ID, Description, Val) values(66, "checkBlackListUsed", false);
insert into StationConfig(ID, Description, Val) values(67, "paymentScreenUsed", false);

DROP TABLE IF EXISTS LookUpInt;
CREATE TABLE
LookUpInt(
   ID int not null,
   Val int not null,
   Description nvarchar(255),
   PRIMARY KEY (`ID`)
);
insert LookUpInt(ID, Val, Description) values(1, 1000, "siteID");
insert into LookUpInt(ID, Val, Description) values(2, 1, "unit");
insert into LookUpInt(ID, Val, Description) values(3, 10, "screenInactivityLogOffTime");
insert into LookUpInt(ID, Val, Description) values(4, 0, "initialSetup");
insert into LookUpInt(ID, Val, Description) values(5, 57234, "adminCode");
insert into LookUpInt(ID, Val, Description) values(6, 255, "displayBrightness");
insert into LookUpInt(ID, Val, Description) values(7, 128, "displayContrast");
insert into LookUpInt(ID, Val, Description) values(8, 0, "restrictedSubType");
insert into LookUpInt(ID, Val, Description) values(9, 10, "maxLoginAttempts");
insert into LookUpInt(ID, Val, Description) values(10, 0, "BlockAccountLogin"); /* Used for ECUA, to not allow login at the scale/dump stations for "ECUA Trucks" */
insert into LookUpInt(ID, Val, Description) values(11, 2275, "clearSamplerBottlesCode");

DROP TABLE IF EXISTS LocalPLC;
CREATE TABLE
LocalPLC(
  `Version` varchar(50) NOT NULL,
  `ReaderIPAddress` varchar(255) NOT NULL,
  `PortNumber` int DEFAULT NULL,
  `Name` varchar(50) NOT NULL,
  `StationID` int DEFAULT NULL,
  `MaxPickups` int not null,
  `StationOpenClosed` int NOT NULL,
  `CloudMySQLIP` varchar(1000) not null,
  `DefaultState` varchar(100) not null,
  `BillType` int not null,
  `Cloudtype` tinyint not null,
  `StationType` tinyint not null,
  `DefaultProductType` int not null,
  `CloudSchema` varchar(255) not null,
  `ControllerIpAddress` varchar(255) not null,
  `InUse` tinyint(4) not null,
  `KinveyEnvironment` tinyint not null,
  `TelerikCloudJobNumber` varchar(255) not null,
  `PumpNumber` int not null ,
  `StationFault` int not null,
  `SamplerSample` int not null,
  `MaxFillTime` int not null,
  `TruckNumber` int not null,
  `RequestedVolume` int not null,
  `PortALogicFault` int not null,
  `CloudUserName` varchar(255) not null,
  `CloudPassword` varchar(255) not null,
  `BalanceThreshold` int not null,
  `HeartBeat` tinyint not null,
  `FVolumeLimitEnabled` tinyint not null,
  `FVolumeLimitQuantity` decimal(12, 2) not null,
  `FVolumeLimitPeriod` tinyint not null,
  `FCustomerVolumeLimitPeriod` tinyint not null,
  `FCustomerVolumeLimitEnabled` tinyint not null,
  `FCustomerVolumeLimitQuantity` decimal(12,2) not null,
  `VolumeLimitEnabled` tinyint not null,
  `VolumeLimitQuantity` decimal(12, 2) not null,
  `VolumeLimitPeriod` tinyint not null,
  `CustomerVolumeLimitPeriod` tinyint not null,
  `CustomerVolumeLimitEnabled` tinyint not null,
  `CustomerVolumeLimitQuantity` decimal(12,2) not null,
  `ePortTelemeter` varchar(255) not null,
  PRIMARY KEY `Version` (`Version`)
);
insert into LocalPLC values(@version, '10.0.0.10', 0, '', 1, 10, 0, '10.2.0.1:XXXX',"IL",0,-1,1,1,'blank','10.0.0.3',0,1,'blank',0,0,0,10,0,0,0,'','',0,0,0,0,0,0,0,0,0,0,0,0,0,0, "CHANGEME");

DROP TABLE IF EXISTS AccessCode;
CREATE TABLE
AccessCode(
   `AccessCodeID` int NOT NULL,
   `fkCustomer` int not null,
   `AccessType` tinyint not null,
   `AccessNumber` varchar(100) not null,
   `Codes` varchar(100) not null,
   `ActiveInd` tinyint not null,
   `PIN` int not null,
   `LastUsed` datetime null,
   PRIMARY KEY (`AccessCodeID`)
);

DROP TABLE IF EXISTS HouseAccessCode;
CREATE TABLE
HouseAccessCode(
   `HouseAccessCodeID` int UNSIGNED NOT NULL AUTO_INCREMENT,
   `TicketNumber` int not null,
   `AccessNumber` varchar(100) not null,
   `ActiveInd` tinyint not null,
   `PIN` int not null,
   PRIMARY KEY (`HouseAccessCodeID`)
);

DROP TABLE IF EXISTS Task;
CREATE TABLE
Task(
  `pkTask` int NOT NULL,
  `Val` int DEFAULT NULL,
  PRIMARY KEY `pkTask` (`pkTask`)
);
insert into Task values(1, 0);

DROP TABLE IF EXISTS Parameters;
CREATE TABLE
Parameters(
    ID int NOT NULL,
    Val decimal(12,4) NOT NULL,
    Name nvarchar(255),
    Unit nvarchar(50),
    PRIMARY KEY `Parameters` (`ID`)
);
INSERT INTO `Parameters` VALUES (0,0.0000,'','bit'),(1,0.0000,'','bit'),(2,0.0000,'','bit'),(3,0.0000,'','bit'),(4,0.0000,'','bit'),(5,0.0000,'','bit'),(6,0.0000,'','bit'),(7,0.0000,'','bit'),(8,0.0000,'','bit'),(9,0.0000,'','bit'),(10,0.0000,'','bit'),(11,0.0000,'','bit'),(12,0.0000,'','bit'),(13,0.0000,'','bit'),(14,0.0000,'','bit'),(15,0.0000,'','bit'),(16,0.0000,'','bit'),(17,0.0000,'','bit'),(18,0.0000,'','bit'),(19,0.0000,'','bit'),(20,0.0000,'','bit'),(21,0.0000,'','bit'),(22,0.0000,'','bit'),(23,0.0000,'','bit'),(24,0.0000,'','bit'),(25,0.0000,'','bit'),(26,0.0000,'','bit'),(27,0.0000,'','bit'),(28,0.0000,'','bit'),(29,0.0000,'','bit'),(30,0.0000,'','bit'),(31,0.0000,'','bit'),(32,0.0000,'','bit'),(33,0.0000,'','bit'),(34,0.0000,'','bit'),(35,0.0000,'','bit'),(36,0.0000,'','bit'),(37,0.0000,'','bit'),(38,0.0000,'','bit'),(39,0.0000,'','bit'),(40,0.0000,'',''),(41,0.0000,'',''),(42,0.0000,'',''),(43,0.0000,'',''),(44,0.0000,'',''),(45,0.0000,'',''),(46,0.0000,'',''),(47,0.0000,'',''),(48,0.0000,'',''),(49,0.0000,'',''),(50,0.0000,'',''),(51,0.0000,'',''),(52,0.0000,'',''),(53,0.0000,'',''),(54,0.0000,'',''),(55,0.0000,'',''),(56,0.0000,'',''),(57,0.0000,'',''),(58,0.0000,'',''),(59,0.0000,'',''),(60,0.0000,'',''),(61,0.0000,'',''),(62,0.0000,'',''),(63,0.0000,'',''),(64,0.0000,'',''),(65,0.0000,'',''),(66,0.0000,'',''),(67,0.0000,'',''),(68,0.0000,'',''),(69,0.0000,'',''),(70,0.0000,'',''),(71,0.0000,'',''),(72,0.0000,'',''),(73,0.0000,'',''),(74,0.0000,'',''),(75,0.0000,'',''),(76,0.0000,'',''),(77,0.0000,'',''),(78,0.0000,'',''),(79,0.0000,'',''),(80,0.0000,'',''),(81,0.0000,'',''),(82,0.0000,'',''),(83,0.0000,'',''),(84,0.0000,'',''),(85,0.0000,'',''),(86,0.0000,'',''),(87,0.0000,'',''),(88,0.0000,'',''),(89,0.0000,'',''),(90,0.0000,'',''),(91,0.0000,'',''),(92,0.0000,'',''),(93,0.0000,'',''),(94,0.0000,'',''),(95,0.0000,'',''),(96,0.0000,'',''),(97,0.0000,'',''),(98,0.0000,'',''),(99,0.0000,'',''),
(100,1.0000,'Volume Pulse','N/A'),
(101,1.0000,'Enable Drain Valve','bit'),
(102,1.0000,'Enable No Flow Logoff','bit'),
(103,10.0000,'No Flow Logoff Time Limit','min'),
(104,10,'Drain Valve Open Delay','sec'),
(105,30,'Drain Valve Open Duration (PLC)','sec'),
(106,0.0000,'Minimum Analog Volume','N/A'),
(107,1000.0000,'Maximum Analog Volume','N/A'),
(108,1.0000,'Flow Meter Type (1: Pulse, 2: Analog)','N/A'),
(109,60.0,'Transaction Time Limit','min'),
(110,1,'Minimum pH Analog','N/A'),
(111,14,'Maximum pH Analog','N/A'),
(112,2,'Minimum Allowed pH Analog','N/A'),
(113,11,'Maximum Allowed pH Analog','N/A'),
(114,15,'pH Fault Delay','sec'),
(115,10,'Equipment Fail to Run Fault Delay','sec'),
(116,30,'Equipment Off Delay','sec'),
(117,15,'Vehicle Not Detected Logoff Delay','sec'),
(118,0,'Minimum Conductivity Analog Input','N/A'),
(119,100000,'Maximum Conductivity Analog Input','N/A'),
(120,1000,'Maximum Allowed Conductivity Analog','N/A'),
(121,15,'Conductivity Fault Delay','sec'),
(122,180,'High Level Fault Delay','sec'),
(123,0.0000,'Close Water Valve Early Time','sec'),
(124,5,'Inspection Period','sec'),
(125,0.0000,'',''),
(126,0.0000,'',''),
(127,30,'Flush Run Time','sec'),
(128,0.0000,'',''),
(129,30,'Valve Fail to Open','sec'),
(130,30,'Valve Fail to Close','sec'),
/* Unused */
(131,0.0000,'',''),(132,0.0000,'',''),(133,0.0000,'',''),(134,0.0000,'',''),(135,0.0000,'',''),(136,0.0000,'',''),(137,0.0000,'',''),(138,0.0000,'',''),(139,0.0000,'',''),(140,0.0000,'',''),(141,0.0000,'',''),(142,0.0000,'',''),(143,0.0000,'',''),(144,0.0000,'',''),(145,0.0000,'',''),(146,0.0000,'',''),(147,0.0000,'',''),(148,0.0000,'',''),(149,0.0000,'',''),(150,0.0000,'',''),(151,0.0000,'',''),(152,0.0000,'',''),(153,0.0000,'',''),(154,0.0000,'',''),(155,0.0000,'',''),(156,0.0000,'',''),(157,0.0000,'',''),(158,0.0000,'',''),(159,0.0000,'',''),(160,0.0000,'',''),(161,0.0000,'',''),(162,0.0000,'',''),(163,0.0000,'',''),(164,0.0000,'',''),(165,0.0000,'',''),(166,0.0000,'',''),(167,0.0000,'',''),(168,0.0000,'',''),(169,0.0000,'',''),(170,0.0000,'',''),(171,0.0000,'',''),(172,0.0000,'',''),(173,0.0000,'',''),(174,0.0000,'',''),(175,0.0000,'',''),(176,0.0000,'',''),(177,0.0000,'',''),(178,0.0000,'',''),(179,0.0000,'',''),(180,0.0000,'',''),(181,0.0000,'',''),(182,0.0000,'',''),(183,0.0000,'',''),(184,0.0000,'',''),(185,0.0000,'',''),(186,0.0000,'',''),(187,0.0000,'',''),(188,0.0000,'',''),(189,0.0000,'',''),(190,0.0000,'',''),(191,0.0000,'',''),(192,0.0000,'',''),(193,0.0000,'',''),(194,0.0000,'',''),(195,0.0000,'',''),(196,0.0000,'',''),(197,0.0000,'',''),(198,0.0000,'',''),(199,0.0000,'','');

DROP TABLE IF EXISTS StationWiFi;
CREATE TABLE
StationWiFi(
   ID int not null,
   Description nvarchar(255),
   Val nvarchar(255),
   PRIMARY KEY (`ID`)
);
insert into StationWiFi(ID, Description, Val) values(1, "enable_wifi", "0");
insert into StationWiFi(ID, Description, Val) values(2, "network_name", "WaterStation_WiFi_1");
insert into StationWiFi(ID, Description, Val) values(3, "network_password", "waterstation");
insert into StationWiFi(ID, Description, Val) values(4, "enable_bridge", "1");
insert into StationWiFi(ID, Description, Val) values(5, "network_ap_gateway", "192.168.12.1");

DROP TABLE IF EXISTS AlarmHistory;
CREATE TABLE
AlarmHistory(
   `pkAlarmHistory` int UNSIGNED NOT NULL AUTO_INCREMENT,
   `CreateDate` datetime not null,
   `Level` int not null,
   `Description` nvarchar(1000),
   `Solution` nvarchar(1000),
   `incloud` int not null,
   UNIQUE KEY `pkAlarmHistory` (`pkAlarmHistory`)
);

DROP TABLE IF EXISTS WasteGenerator_Customer;
CREATE TABLE
WasteGenerator_Customer(
`WasteGenerator_CustomerID` int unsigned not null,
`wgnumber` int not null,
`fkCustomer` int not null,
`DeleteInd` tinyint not null,
PRIMARY KEY `WasteGenerator_Customer` (`WasteGenerator_CustomerID`)
);
DROP TABLE IF EXISTS Customer_ProductType;
CREATE TABLE
Customer_ProductType(
`Customer_ProductTypeID` int unsigned not null,
`fkCustomer` int not null,
`ProductTypeID` int not null,
`DeleteInd` tinyint not null,
PRIMARY KEY `Customer_ProductType` (`Customer_ProductTypeID`)
);

/*  This table usually don't have PIN but for certain customers only, there's a stored proc associated with this  */
DROP TABLE IF EXISTS Customer;
CREATE TABLE
Customer(
`pkCustomer` int unsigned not null,
`Name` varchar(255) not null,
`Address` varchar(255) not null,
`City` varchar(255) not null,
`State` varchar(50) not null,
`Zip` varchar(50) not null,
`PhoneNumber` varchar(30) not null,
`PIN` int null,
`FacilityCode` bigint not null,
`userdef1` varchar(100) null,
`userdef2` varchar(100) null,
`DeleteInd` tinyint null,
`DiscountRate` decimal(8,7) null,
PRIMARY KEY `pkCustomer` (`pkCustomer`)
);

DROP TABLE IF EXISTS TicketRates;
CREATE TABLE
TicketRates(
   ID int not null,
   Val Decimal(12, 4) not null,
   Rate decimal(12,4) not null default 0,
   incloud tinyint null,
   PRIMARY KEY `ID` (`ID`)
);
insert into TicketRates(ID, Val, Rate)
select 1, 0, 0.05 union all
select 2, 0, 0.05 union all
select 3, 0, 0.05 union all
select 4, 0, 0.05 union all
select 5, 0, 0.05 union all
select 6, 0, 0.05 union all
select 7, 0, 0.05 union all
select 8, 0, 0.05 union all
select 9, 0, 0.05 union all
select 10, 0, 0.05 ;

DROP TABLE IF EXISTS WasteGenerator;
CREATE TABLE
WasteGenerator(
`wgnumber` int unsigned not null,
`wgname` varchar(255) not null,
`Address` varchar(255) not null,
`City` varchar(255) not null,
`State` varchar(50) not null,
`Zip` varchar(50) not null,
`PhoneNumber` varchar(30) not null,
`ActiveInd` tinyint not null,
`SourceType` int not null,
`SubType` int not null,
`ProductType` int not null,
`userdef1` varchar(50) null,
`userdef2` varchar(50) null,
`Notes` varchar(4000) null,
`DeleteInd` tinyint not null,
`incloud` tinyint not null,
PRIMARY KEY `wgnumber` (`wgnumber`)

);

DROP TABLE IF EXISTS Pickup;
CREATE TABLE
Pickup(
  `pkPickup` int UNSIGNED NOT NULL AUTO_INCREMENT,
  `StationID` int not null,
  `TruckNumber` int not null,
  `fkOrders` int not null,
  `OrderDate` datetime null,
  `PickupDate` datetime not null,
  `Volume` decimal(12,4) NOT NULL,
  `initials` varchar(50) not null,
  `ManifestNumber` varchar(255) not null,
  `ManifestUniqueID` varchar(255)  null,
  `ManifestTelerikID` varchar(255) null,
  `wgnumber` int not null,
  `ProductTypeID` int not null,
  `Address` varchar(255) null,
  `City` varchar(100) null,
  `State` varchar(100) null,
  `Zip` varchar(100) null,
  `Processed` tinyint not null,
  `incloud` tinyint not null,
  `UtcOrderDate` datetime null,
  `UtcPickupDate` datetime not null,
  `WasteGeneratorName` varchar(100) null,
  `VolumeRatio` decimal(8,7) null, 
  PRIMARY KEY `pkPickup` (`pkPickup`)
);

DROP TABLE IF EXISTS Manifest;
CREATE TABLE
Manifest(
  `pkManifest` int UNSIGNED NOT NULL AUTO_INCREMENT,
  `ManifestUniqueID` varchar(255) null,
  `TelerikID` varchar(255) null,
  `StationID` int not null,
  `TruckNumber` int not null,
  `fkOrders` int not null,
  `OrderDate` datetime null,
  `CreateDate` datetime not null,
  `TotalVolume` decimal(12,4) NOT NULL,
  `ManifestNumber` varchar(255) not null,
  `Processed` tinyint not null,
  `incloud` tinyint not null,
  `UtcOrderDate` datetime null,
  `UtcCreateDate` datetime not null,
  `ProductTypeID` int null,
  `CostPerUnit` decimal(12,4) null,
  PRIMARY KEY `pkManifest` (`pkManifest`)
);

DROP TABLE IF EXISTS Orders;
CREATE TABLE
Orders(
  `pkOrders` int UNSIGNED NOT NULL AUTO_INCREMENT,
  `StationID` int not null,
  `TicketNumber` int not null,
  `OrderDate` datetime not null,
  `TruckNumber`  int not null,
  `ProductTypeID` int not null,
  `fkAlarm` int not null,
  `ReceiptNumber` int not null,
  `VolumeRequested` decimal(12,4) NOT NULL,
  `Volume` decimal(12,4) NOT NULL,
  `CostPerUnit` decimal(12,4) NOT NULL,
  `Amount` decimal(12,4) NOT NULL,
  `Sampled` tinyint not null,
  `pH` decimal(8,2) not null,
  `ElapsedTime` int not null,
  `Spare1` decimal(12,2) not null ,
  `Spare2` decimal(12,2) not null ,
  `Spare3` decimal(12,2) not null ,
  `Spare4` decimal(12,2) not null ,
  `Spare5` decimal(12,2) not null ,
  `Spare6` decimal(12,2) not null ,
  `Spare7` decimal(12,2) not null ,
  `Spare8` decimal(12,2) not null ,
  `Spare9` decimal(12,2) not null ,
  `Spare10` decimal(12,2) not null ,
  `WasteSources` varchar(255) null,
  `initials` varchar(50) null,
  `ManifestNumber` varchar(255) null,
  `incloud` tinyint not null,
  `UtcDate` datetime null,
  `Spare11` varchar(255) null,
  `Spare12` varchar(255) null,
  `Spare13` varchar(255) null,
  `Spare14` varchar(255) null,
  `Spare15` varchar(255) null,
  `Spare16` varchar(255) null,
  `Spare17` varchar(255) null,
  `Spare18` varchar(255) null,
  `Spare19` varchar(255) null,
  `Spare20` varchar(255) null,
  `Spare21` decimal (12,4) not null,
  `Spare22` decimal (12,4) not null,
  `Spare23` decimal (12,4) not null,
  `Spare24` decimal (12,4) not null,
  `Spare25` decimal (12,4) not null,
  `Spare26` decimal (12,4) not null,
  `Spare27` decimal (12,4) not null,
  `Spare28` decimal (12,4) not null,
  `Spare29` decimal (12,4) not null,
  `Spare30` decimal (12,4) not null,
  `FillPointNum` tinyint not null,
  PRIMARY KEY `pkOrders` (`pkOrders`)
);

DROP TABLE IF EXISTS Payments;
CREATE TABLE
Payments(
`pkPayments` int UNSIGNED NOT NULL AUTO_INCREMENT,
`StationID` smallint not null,
`TicketNumber` int not null,
`eportnumber`  int not null,
`PaymentDate` datetime NOT NULL,
`EffectiveDate` datetime not null,
`Amount` decimal(12, 4) not null,
`Volume` decimal(12, 4) not null,
`incloud` tinyint null,
`cc_last_4` varchar(10) null,
 PRIMARY KEY `pkPayments` (`pkPayments`)
);

DROP TABLE IF EXISTS Truck;
CREATE TABLE
Truck(
  `pkTruck` int not null,
  `fkCustomer` int not null,
  `TruckNumber` int not null,
  `PIN` int not null,
  `Capacity` int not null,
  `ActiveInd` tinyint not null,
  `SampleNextLoad` tinyint not null,
  `DefaultProductType` int not null,
  `BillByCapacityInd` tinyint not null,
  `TareWeight` int not null,
  `AccessCodeID` int not null,
  `DeleteInd` tinyint not null,
  `Spare1` varchar(255)  null,
  PRIMARY KEY `pkTruck`(`pkTruck`)
);

/* this table is actually account table */
DROP TABLE IF EXISTS Ticket;
CREATE TABLE
Ticket(
   TicketNumber int not null,
   passcode int not null,
   `StationID` smallint not null,
   cardtype int not null,
   `ActivateDate` datetime not null,
   fkCustomer int not null,
   ProductTypeID int not null,
   DebitAccountInd tinyint not null,
   BalanceDeactivateInd tinyint not null,
   CapacityBalance decimal(12,4) not null,
   activeInd tinyint not null,
   LowBalance tinyint not null,
   `incloud` tinyint not null,
   PRIMARY KEY `TicketNumber` (`TicketNumber`)
);
insert into Ticket values(999999,1111,1,2,'2013-06-24',0,0,0,0,0,1,0,0);

/* Prepopulate table with InsertCardNumbers_Ticket.sql */
DROP TABLE IF EXISTS CardNumbers;
CREATE TABLE
CardNumbers(
TicketNumber int not null,
passcode int not null,
cardtype int not null,
InitialValue decimal(12,4) NOT NULL,
CreateDate datetime not null,
incloud tinyint null,
PRIMARY KEY `TicketNumber` (`TicketNumber`)
);

DROP TABLE IF EXISTS StationFaultLookup;
CREATE TABLE
StationFaultLookup(
 `ID` int not null,
 `FaultDesc` nvarchar(256),
 `FaultDescAbbrev` nvarchar(256),
 `FaultSolution` nvarchar(256),
  PRIMARY KEY `ID` (`ID`)
);
insert into StationFaultLookup values(0, "", "", "");
insert into StationFaultLookup values(1, "PLC Communication Lost", "PLC Comm Lost", "Check PLC status and ethernet connection in station.");
insert into StationFaultLookup values(2, "Station Permissive Lost", "Permissive Lost", "Check Main Control Panel status.");
insert into StationFaultLookup values(3, "Power Loss / E-Stop", "Power Loss / E-Stop", "Check station control power and/or Emergency Stop push buttons.");
insert into StationFaultLookup values(4, "No Flow Logoff", "No Flow Logoff", "Ensure driver stops transaction before leaving the station.");
insert into StationFaultLookup values(5, "Valve Fault", "Valve Fault", "Check valve condition and piping.");
insert into StationFaultLookup values(6, "Currently in Bypass Mode", "Bypass Mode", "Not an error.");
insert into StationFaultLookup values(7, "High Level Alarm", "High Level", "Lower level of tank.");
insert into StationFaultLookup values(8, "Transaction Timeout", "Transaction Timeout", "Ensure driver dumps material faster next time or increase the timeout in Stations.");
insert into StationFaultLookup values(9, "Low pH Alarm", "Low pH", "Check driver waste source.");
insert into StationFaultLookup values(10, "High pH Alarm", "High pH", "Check driver waste source.");
insert into StationFaultLookup values(11, "Inactivity Logoff", "Inactivity Logoff", "User was automatically logged off after a period of inactivity.");
insert into StationFaultLookup values(12, "Equipment Fail to Run", "Equip Fail to Run", "Check downstream equipment status.");
insert into StationFaultLookup values(13, "Vehicle Left during Transaction", "Vehicle Left", "Check if truck left or the vehicle detection sensor status.");
insert into StationFaultLookup values(14, "Industrial PC Communication Failure", "Station Comm Failure", "Check Station alarms for the cause of the problem.");
insert into StationFaultLookup values(15, "High Conductivity", "High Conductivity", "Check driver waste source.");
insert into StationFaultLookup values(16, "Drum Fault", "Drum Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(17, "Auger Fault", "Auger Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(18, "Equipment Not in Auto", "Equip Not in Auto", "Ensure that the selector switches on the main control panel are in AUTO.");
insert into StationFaultLookup values(19, "Press Fault", "Press Fault", "Check main control panel alarm history for exact cause.");
insert into StationFaultLookup values(20, "Screen Fault", "Screen Fault", "Check main control panel alarm history for exact cause.");
insert into StationFaultLookup values(21, "Booster Pump Fault", "Booster Pump Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(22, "Sampler Full", "Sampler Full", "Remove samples, enter administrator code at station, and reset samplers.");
insert into StationFaultLookup values(23, "Unexpected Flow", "Unexpected Flow", "Flow was detected while not during a transaction.  Check for leaks/unauthorized use.");
insert into StationFaultLookup values(24, "Low Conductivity", "Low Conductivity", "Check driver waste source.");
insert into StationFaultLookup values(25, "Low Acoustic", "Low Acoustic", "Check driver waste source.");
insert into StationFaultLookup values(26, "Septage High Level", "Septage High Lv", "Lower level of tank.");
insert into StationFaultLookup values(27, "Leachate High Level", "Leachate High Lv", "Lower level of tank.");
insert into StationFaultLookup values(28, "HSOW High Level", "HSOW High Lv", "Lower level of tank.");
insert into StationFaultLookup values(29, "Grinder Fault", "Grinder Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(30, "Flow Meter Fault", "Flow Meter Fault", "Inspect flow meter.");
insert into StationFaultLookup values(31, "System not ready", "System not ready", "");
insert into StationFaultLookup values(32, "Station 1 in use.  Please wait.", "", "");
insert into StationFaultLookup values(33, "Station 2 in use.  Please wait.", "", "");
insert into StationFaultLookup values(34, "Station 3 in use.  Please wait.", "", "");
insert into StationFaultLookup values(35, "System Cleanup in progress.", "", "");
insert into StationFaultLookup values(36, "High Acoustic", "High Acoustic", "Check driver waste source.");
insert into StationFaultLookup values(37, "Excessive Fill Volume", "Excess Fill Volume", "Investigate truck driver haul.");
insert into StationFaultLookup values(38, "Grit Collector Fault", "Grit Col Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(39, "Grit Discharge Fault", "Grit Dis Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(40, "Conveyor Fault", "Conveyor Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(41, "Grease Skimmer Fault", "Grease Skim Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(42, "Grease Screw Fault", "Grease Screw Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(43, "Grease Pump Fault", "Grease Pump Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(44, "Tank Screw Fault", "Tank Screw Fault", "Motor overloaded.  Inspect equipment.");
insert into StationFaultLookup values(45, "pH Reader Fault", "pH Reader Fault", "Inspect equipment.");
insert into StationFaultLookup values(46, "", "", "");
insert into StationFaultLookup values(47, "", "", "");
insert into StationFaultLookup values(48, "", "", "");
insert into StationFaultLookup values(49, "", "", "");
insert into StationFaultLookup values(50, "", "", "");
insert into StationFaultLookup values(51, "MySQL local database error", "MYSQL DB ERROR", "Check log files for details.");
insert into StationFaultLookup values(52, "", "", "Check log files for details.");
insert into StationFaultLookup values(53, "Modbus PLC error", "MODBUS PLC ERROR", "Check log files for details.");
insert into StationFaultLookup values(54, "Allen-Bradley PLC error", "AB PLC ERROR", "Check log files for details.");
insert into StationFaultLookup values(55, "ePort error", "EPORT ERROR", "Check log files for details.");
insert into StationFaultLookup values(56, "Matrix display error", "OIU ERROR", "Check log files for details.");
insert into StationFaultLookup values(57, "Sampler error", "SAMPLER ERROR", "Check log files for details.");
insert into StationFaultLookup values(58, "", "", "Check log files for details.");
insert into StationFaultLookup values(59, "Webrelay error", "WEBRELAY ERROR", "Check log files for details.");
insert into StationFaultLookup values(60, "", "", "");
insert into StationFaultLookup values(61, "Keypad error", "KEYPAD ERROR", "Check log files for details.");
insert into StationFaultLookup values(62, "Proximity card reader error", "CARD READER ERROR", "Check log files for details.");
insert into StationFaultLookup values(63, "Ethernet card reader error", "CARD READER ERROR", "Check log files for details.");
insert into StationFaultLookup values(64, "Restclient error", "RESTCLIENT ERROR", "Check log files for details.");
insert into StationFaultLookup values(65, "Websocket error", "WEBSOCKET ERROR", "Check log files for details.");
insert into StationFaultLookup values(66, "Barcode reader error", "BARCODE READER ERROR", "Check log files for details.");
insert into StationFaultLookup values(67, "UPS AC Power Lost", "UPS AC POWER LOST", "Restore AC power to panel.");
insert into StationFaultLookup values(68, "", "", "");
insert into StationFaultLookup values(69, "", "", "");
insert into StationFaultLookup values(70, "", "", "");

/* lookup table from cloud originally from the office  */
DROP TABLE IF EXISTS ProductType;
CREATE TABLE
ProductType(
 `ProductTypeID` int not null,
 `Description` nvarchar(255),
 `CostPerUnit`decimal(12,4) NOT NULL,
 `WType` int not null,
 `SubType` int not null,
 `BillPer1000` bit not null,
 `BillPer100` bit not null,
 `DeleteInd` tinyint not null,
  PRIMARY KEY `ProductTypeID` (`ProductTypeID`)
);

DROP TABLE IF EXISTS ReceiptNumber;
CREATE TABLE
ReceiptNumber(
	Number int UNSIGNED NOT NULL DEFAULT 0,
	PRIMARY KEY (`Number`)
);
insert into ReceiptNumber(Number) values(0);

DROP TABLE IF EXISTS StationSchedule;
CREATE TABLE
StationSchedule(
	`daynumber` int not null,
	`StationStart` char(5) not null,
	`StationEnd` char(5) not null,
	`OpenInd` tinyint not null,
	`AlldayInd` tinyint not null,
	PRIMARY KEY `daynumber` (`daynumber`)
 );
INSERT INTO StationSchedule(daynumber, StationStart, StationEnd, OpenInd, AlldayInd) values(0,'00:00', '23:30',1, 1);
INSERT INTO StationSchedule(daynumber, StationStart, StationEnd, OpenInd, AlldayInd) values(1,'00:00', '23:30',1, 1);
INSERT INTO StationSchedule(daynumber, StationStart, StationEnd, OpenInd, AlldayInd) values(2,'00:00', '23:30',1, 1);
INSERT INTO StationSchedule(daynumber, StationStart, StationEnd, OpenInd, AlldayInd) values(3,'00:00', '23:30',1, 1);
INSERT INTO StationSchedule(daynumber, StationStart, StationEnd, OpenInd, AlldayInd) values(4,'00:00', '23:30',1, 1);
INSERT INTO StationSchedule(daynumber, StationStart, StationEnd, OpenInd, AlldayInd) values(5,'00:00', '23:30',1, 1);
INSERT INTO StationSchedule(daynumber, StationStart, StationEnd, OpenInd, AlldayInd) values(6,'00:00', '23:30',1, 1);

DROP TABLE IF EXISTS PrintLines;
CREATE TABLE
PrintLines(
   ID int not null,
   Val nvarchar(255) not null,
   PRIMARY KEY (`ID`)
);
insert PrintLines(ID, Val) values(1, "Water Station Receipt");
insert PrintLines(ID, Val) values(2, "Contact Information:");
insert PrintLines(ID, Val) values(3, "Your Site WTP");
insert PrintLines(ID, Val) values(4, "(987) 654-3210");
insert PrintLines(ID, Val) values(5, "Customer Service");

-- Scale Tables (ECUA and Altoona)
DROP TABLE IF EXISTS ScaleRecords;
CREATE TABLE
ScaleRecords(
   `pkScaleRecords` int UNSIGNED NOT NULL AUTO_INCREMENT,
   `CreateDate` datetime NOT NULL,
   `AccessCodeID` int NOT NULL,
   `ProductTypeID` int NOT null,
   `Weight` int NOT NULL,
   `Closed` BIT NOT NULL,
   `incloud` BIT NOT NULL,
   UNIQUE KEY `pkScaleRecords` (`pkScaleRecords`)
);

DROP TABLE IF EXISTS ScaleDumpRecords;
CREATE TABLE
ScaleDumpRecords(
  `pkScaleDumpRecords` int UNSIGNED NOT NULL AUTO_INCREMENT,
  `CreateDate` datetime NOT NULL,
  `TruckNumber`  int not null,
  `ProductTypeID` int not null,
  `fkAlarm` int not null,
  `Volume` decimal(12,4) NOT NULL,
  `ElapsedTime` int not null,
  `Spare9` int not null,
  `Closed` BIT NOT NULL,
   UNIQUE KEY `pkScaleDumpRecords` (`pkScaleDumpRecords`)
);

DROP TABLE IF EXISTS ScaleOpenRecords;
CREATE TABLE
ScaleOpenRecords(
`pkScaleOpenRecords` int UNSIGNED NOT NULL AUTO_INCREMENT,
`CreateDate` datetime NOT NULL,
`fkScaleRecords` int NOT null,
`AccessCodeID` int NOT NULL,
UNIQUE KEY `pkScaleOpenRecords` (`pkScaleOpenRecords`)
);

DROP TABLE IF EXISTS BlackList;
CREATE TABLE
BlackList(
`pkBlackList` int UNSIGNED NOT NULL AUTO_INCREMENT,
`CreateDate` datetime NOT NULL,
`AccessCodeID` int NOT NULL,
UNIQUE KEY `pkBlackList` (`pkBlackList`)
);