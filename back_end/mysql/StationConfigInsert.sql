-- MariaDB dump 10.19  Distrib 10.11.6-MariaDB, for debian-linux-gnu (aarch64)
--
-- Host: localhost    Database: PortALogic5
-- ------------------------------------------------------
-- Server version	10.11.6-MariaDB-0+deb12u1

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!40101 SET NAMES utf8mb4 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Table structure for table `StationConfig`
--

DROP TABLE IF EXISTS `StationConfig`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!40101 SET character_set_client = utf8 */;
CREATE TABLE `StationConfig` (
  `ID` int(11) NOT NULL,
  `Description` varchar(255) CHARACTER SET utf8mb3 COLLATE utf8mb3_general_ci DEFAULT NULL,
  `Val` tinyint(1) DEFAULT NULL,
  PRIMARY KEY (`ID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `StationConfig`
--

LOCK TABLES `StationConfig` WRITE;
/*!40000 ALTER TABLE `StationConfig` DISABLE KEYS */;
INSERT INTO `StationConfig` VALUES
(1,'fiveInchScreenUsed',1),
(2,'tenInchScreenUsed',0),
(3,'trucksUsed',0),
(4,'designerTesting',0),
(5,'allowedProductTypesUsed',0),
(6,'restrictedSubTypeUsed',0),
(7,'printerUsed',0),
(8,'autoPrintReceipt',0),
(9,'fillPointsUsed',0),
(10,'floLogicUsed',0),
(11,'rfidCardsUsed',0),
(12,'showSpanishTextUsed',0),
(13,'keypadUsed',0),
(20,'autoFlowStart',0),
(21,'flowRateUsed',0),
(22,'flowPHused',0),
(23,'flowConductivityUsed',0),
(24,'flowMeterUsed',1),
(25,'autoFlowEnd',0),
(30,'pickupAddressUsed',0),
(31,'pickupCityUsed',0),
(32,'pickupVolumeUsed',0),
(40,'homeScreenStartUsed',1),
(41,'homeScreenProxCardUsed',0),
(42,'enterPINscreenUsed',1),
(43,'selectProductTypeScreenUsed',1),
(44,'enterManifestScreenUsed',0),
(45,'enterSpare9ScreenUsed',0),
(46,'enterPickupScreenUsed',0),
(47,'confirmScreenUsed',0),
(48,'enterVolumeScreenUsed',0),
(49,'selectLanguageScreenUsed',0),
(50,'enterSpare12ScreenUsed',0),
(51,'enterSpare13ScreenUsed',0),
(52,'enterSpare14ScreenUsed',0),
(53,'confirmDispensingScreenUsed',0),
(54,'selectSingleWasteGenScreenUsed',0),
(55,'confirmSingleWasteGenScreenUsed',0),
(56,'enterWgPickupScreenUsed',0),
(57,'wgPickupVolumeUsed',0),
(58,'allowedCustomersWgUsed',0),
(59,'homeScreenStartPrintUsed',0),
(60,'enterSpare1ScreenUsed',0),
(61,'enterSpare2ScreenUsed',0),
(62,'enterSpare3ScreenUsed',0),
(63,'enterSpare4ScreenUsed',0),
(64,'enterSpare5ScreenUsed',0),
(65,'tankFlushScreenUsed',0),
(66,'checkBlackListUsed',0),
(67,'paymentScreenUsed',0),
(68,'creditCardUsed',0),
(69,'oneTimePaymentUsed',0);
/*!40000 ALTER TABLE `StationConfig` ENABLE KEYS */;
UNLOCK TABLES;
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-08-20  8:19:20
