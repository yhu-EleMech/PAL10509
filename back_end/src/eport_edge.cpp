/*
 * This file is subject to the terms and conditions defined in
 * file 'LICENSE.txt', which is part of this source code bundle.
 */

#include "../include/eport_edge.hpp"

eport_edge::eport_edge(std::string device_name, unsigned int baud_rate,
                       char delimiter, int conn_lost_timeout, bool testing,
                       bool debug) {
  INFO << "started";

  try {
    // set variables
    this->debug = debug;
    this->delimiter = delimiter;
    this->conn_lost_timeout = conn_lost_timeout;

    check_status_thread =
        boost::thread(boost::bind(&eport_edge::check_status, this));

  } catch (int error) {
    ERROR << "error = " << error;
    throw -2;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what();
    throw -1;
  }

  INFO << "ended";
}

eport_edge::~eport_edge(void) // class destructor
{
  INFO << "started";

  try {
    if (check_status_thread.joinable()) {
      INFO << "end check_status_thread";
      check_status_thread.interrupt();
      check_status_thread.join();
    }
    //  write_basic_command(C_RESET);
  } catch (int error) {
    ERROR << "error = " << error;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what();
  }

  INFO << "ended";
}

/// Read

void eport_edge::check_status(void) {
  INFO << "started";

  std::string serial_read_data, serial_read_data_hex;
  std::string bad_command_hex, bad_command_message_hex, bad_command_str,
      bad_command_message_str;
  std::string transaction_id_hex, transaction_id_str;
  std::string auth_amount_hex, auth_amount_str, masked_card_num_data_hex,
      masked_card_num_data_str;
  std::string auth_decl_code_hex, auth_decl_code_str, auth_decl_msg_hex,
      auth_decl_msg_str;
  std::string session_timeout_hex, session_timeout_str;
  std::stringstream ss;
  //   std::size_t pos, rs_pos_1, rs_pos_2, cr_pos;
  //   float timer = 0;

  try {

    if (hid_init() != 0) {
      ERROR << "Failed to initialize HIDAPI library" << std::endl;
      throw -4;
    }

    // Open the HID device
    hid_device *handle = hid_open(
        0x0acd, 0x4450, nullptr); // Replace with your device's VID and PID
    if (!handle) {
      ERROR
          << "Failed to open HID device. Other job may be using the device!!! "
          << std::endl;

      hid_exit();
      throw -3;
    }
    std::string asciiStringOut1;
    unsigned char data_write[64] = {0};
    std::string testMessage = "*PAE|GCS|CMD|1||23478|*!PAE!*";

    int recordID = 1;
    memset(data_write, 0, 64);
    data_write[0] = recordID;
    memcpy(data_write + 1, testMessage.c_str(),
           std::min(testMessage.size(), sizeof(data_write) - 1));
    int bytes_written = hid_write(handle, data_write, sizeof(data_write));
    if (bytes_written < 0) {
      ERROR << "Error writing record #1 to HID device." << std::endl;
    }

    unsigned char data_read[64];

    do {
      memset(data_read, 0, 64);
      int bytes_read = hid_read(handle, data_read, sizeof(data_read));
      if (bytes_read == 0) {
        INFO << "Last Record read." << std::endl;
        break;
      }
      if (bytes_read < 0) {
        ERROR << "Error reading from HID device." << std::endl;
        break;
      } else {

        for (int i = 1; i < int(bytes_read); i++) {
          char charValue = static_cast<char>(data_read[i]);
          asciiStringOut1 += charValue;
        }
        size_t pos1 = asciiStringOut1.find("*PAE");
        size_t pos2 = asciiStringOut1.find("*!PAE!*");
        size_t pos3 = asciiStringOut1.find(
            "\"Started\":1,\"Registered\":1,\"Connected\":1");

        if ((pos1 != std::string::npos) && (pos2 != std::string::npos)) {
          INFO << "Data read: ";
          INFO << asciiStringOut1 << std::endl;
          if (pos3 != std::string::npos) {
            INFO << "VP5300 Card Reader Device is connected." << std::endl;
            s_ePort_ok = true;
            asciiStringOut1.clear();
            break;
          } else {
            ERROR << "VP5300 Card Reader Device is not connected." << std::endl;
            throw -5;
          }
        }
      }

    } while (data_read[0] < 5);

    // Close the device and exit HIDAPI

    INFO << "Closed HID device and exit HIDAPI. VP5300 Card Reader is ready for use " << std::endl
         << std::endl
         << std::endl;

    hid_close(handle);
    hid_exit();
    boost::this_thread::sleep(boost::posix_time::milliseconds(250));

  } catch (boost::thread_interrupted) {
    INFO << "interrupted";
    return;
  } catch (int error) {
    ERROR << "error = " << error;
    conn_lost = true;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what();
    conn_lost = true;
  }

  INFO << "ended";

  return;
}

/// Write

void eport_edge::write_basic_command(int command) {

  // Not use in the new card reader  VP5300.  Reserve to keep in the same
  // structure.
  boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

  // INFO << "Write_basic_command:   " << command << std::endl;

  return;
}

void eport_edge::pre_authorize_amount(int pre_auth_amount,
                                      hid_device *handle) // 21
{
  boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

  INFO << "started";
  std::string amount = std::to_string(pre_auth_amount);
  // s_ePort_authorizing = false;
  try {
    std::string message = prepareMessage(amount);
    int checksum = CalcCRC(message, message.size());
    message += std::to_string(checksum);
    message += "|*!PAE!*";

    int SendResult = write_message(message, handle);
    INFO << "Send Message: " << SendResult << std::endl;
  } catch (int error) {
    ERROR << "error = " << error;
    throw -2;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what();
    throw -1;
  }

  INFO << "ended";

  return;
}
// Not use in VP5300 Card Reader

void eport_edge::check_authorize_status(hid_device *handle) {
  int statusResult = read_status_message(handle);
  INFO << "Check Authorization Result: " << statusResult << std::endl;
}
void eport_edge::read_result(hid_device *handle) {
  int readResult = read_approved_message(handle);
  INFO << "Check Approved Result: " << readResult << std::endl;
}

void eport_edge::send_transaction_result(int line_items, int item_quantity,
                                         int item_price, int item_id,
                                         std::string item_description) // 22
{
  boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

  INFO << "started";

  INFO << "Send transaction result";

  INFO << "ended";

  return;
}

// Notes: ePort must be enabled first and payload must be true
// Not used in VP5300 card reader
void eport_edge::display_message(bool msg_origin_payload, bool beep_sound,
                                 std::string msg_line_1,
                                 std::string msg_line_2) // 26
{
  boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

  INFO << "started";

  INFO << "Display_message";

  INFO << "ended";

  return;
}
void eport_edge::printLog(std::string recordName, const unsigned char *data_out,
                          bool displayHexValue) {
  std::string asciiStringIn;
  INFO << recordName << "";

  for (int i = 1; i < 64; i++) {
    char charValue = static_cast<char>(data_out[i]);
    asciiStringIn += charValue;
  }
  INFO << asciiStringIn << std::endl;

  if (displayHexValue) {
    for (int i = 0; i < 64; ++i) {
      INFO << std::hex << int(data_out[i]) << " ";
    }
  }
  INFO << std::endl;
};

int eport_edge::write_message(std::string message, hid_device *handle) {

  std::string asciiStringOut;
  std::string asciiStringIn;
  bool displayHex = false;
  unsigned char data_write[64] = {0};
  // int total_bytes_written = 0;
  int messageIndex = 1;
  int recordID = 1;
  int noofBlock = trunc(message.size() / 63);
  // unsigned int microsecond = 1000000;
  // usleep(1 * microsecond); // sleeps for 2 seconds

  if (hid_init() != 0) {
    ERROR << "Failed to initialize HIDAPI library" << std::endl;
    return 1;
  }

  // Open the HID device
  //   hid_device *handle = hid_open(
  //       0x0acd, 0x4450, nullptr); // Replace with your device's VID and PID
  if (!handle) {
    ERROR << "Failed to open HID device. Other job may be using the device!!!"
          << std::endl;
    hid_exit();
    return 1;
  }

  //   ****  Record  # 1  ********************************************//
  if (message.size() < 64) {
    recordID = 1;
    memset(data_write, 0, 64);
    data_write[0] = recordID;
    memcpy(data_write + 1, message.c_str(),
           std::min(message.size(), sizeof(data_write) - 1));

    int bytes_written = hid_write(handle, data_write, sizeof(data_write));
    if (bytes_written < 0) {
      ERROR << "Error writing record #1 to HID device." << std::endl;
    } else {

      printLog("Write Record #1: ", data_write, displayHex);
    }
  }

  //   ****  Record  # 2  ********************************************//
  if (message.size() > 63) {
    recordID = 2;
    memset(data_write, 0, 64);
    data_write[0] = recordID;
    memcpy(data_write + 1, message.c_str(), std::min(int(message.size()), 63));

    int bytes_written = hid_write(handle, data_write, sizeof(data_write));
    if (bytes_written < 0) {
      ERROR << "Error writing record #2 to HID device." << std::endl;
    } else {
      printLog("Write Record #2: ", data_write, displayHex);
    }
  }

  //   ****  Record  # 3  ********************************************//
  if (message.size() > 126) {
    for (int k = 1; k < noofBlock; k++) {
      recordID = 3;

      // INFO << "Message Size:  " << message.size() << " bytes "
      //           << std::endl;
      //    INFO << "k: " << k << std::endl;
      memset(data_write, 0, 64);
      data_write[0] = recordID;
      memcpy(data_write + 1, message.c_str() + messageIndex * 63, 63);

      int bytes_written = hid_write(handle, data_write, sizeof(data_write));
      if (bytes_written < 0) {
        ERROR << "Error writing record #3 to HID device." << std::endl;
      } else {

        messageIndex++;
        printLog("Write Record #3: ", data_write, displayHex);
      }
    }
  }
  // INFO << "messageIndex: " << messageIndex << std::endl;
  //   ****  Record  # 4  ********************************************//
  if ((recordID == 3 && ((int)message.size() > (messageIndex * 63))) or
      (recordID == 2 && ((message.size() < 127) && (message.size() > 63)))) {

    recordID = 4;
    memset(data_write, 0, 64);
    data_write[0] = recordID;
    //  INFO << "record ID: " << recordID << std::endl;
    memcpy(data_write + 1, message.c_str() + (messageIndex * 63),
           (message.size() - (messageIndex * 63)));

    int bytes_written = hid_write(handle, data_write, sizeof(data_write));
    if (bytes_written < 0) {
      ERROR << "Error writing record #4 to HID device." << std::endl;
    } else {

      printLog("Write Record #4: ", data_write, displayHex);
    }
  }
  return 0;
};

int eport_edge::read_status_message(hid_device *handle) {
  std::string asciiStringOut;
  std::string asciiStringIn;
  bool displayHex = false;

  // Read data from the device  and 64 bytes each time.
  //************************************************************************************/
  unsigned char data_read[64];
  // usleep(2 * microsecond); // sleeps for 2 seconds
  do {

    memset(data_read, 0, 64);
    int bytes_read = hid_read(handle, data_read, sizeof(data_read));
    if (bytes_read == 0) {
      INFO << "Last Record read." << std::endl;
      break;
    }
    if (bytes_read < 0) {
      ERROR << "Error reading from HID device." << std::endl;
      break;
    } else {

      if (displayHex) {
        INFO << "Data read: ";
        for (int i = 0; i < (int)bytes_read; ++i) {
          INFO << std::hex << (int)data_read[i] << " ";
        }
        INFO << std::endl;
      }
      for (int i = 1; i < (int)bytes_read; i++) {
        char charValue = static_cast<char>(data_read[i]);
        asciiStringOut += charValue;
      }
      size_t pos1 = asciiStringOut.find("*PAE");
      size_t pos2 = asciiStringOut.find("*!PAE!*");
      size_t pos3 = asciiStringOut.find("AUTHORIZING...");
      size_t pos4 = asciiStringOut.find("PLEASE WAIT...");

      //  Error code find in response - refer to IDTech Paymnet App Eng User
      //  Guide pg.89
      size_t epos1 = asciiStringOut.find("01F8", 18); // busy
      size_t epos2 = asciiStringOut.find("00E6", 18); // invalid amount
      size_t epos3 = asciiStringOut.find("00FF", 18); // Timeout no response
      size_t epos4 = asciiStringOut.find("0103", 18); // No network connection
      size_t epos5 = asciiStringOut.find("01F9", 18); // Transaction Failed
      size_t epos6 = asciiStringOut.find("01FA", 18); // Timeout
      size_t epos7 = asciiStringOut.find("DECLINED"); // Declined

      if ((pos1 != std::string::npos) && (pos2 != std::string::npos)) {
        INFO << "Data read: ";
        INFO << asciiStringOut << std::endl;
        asciiStringOut.clear();
        // Authorizing
        if ((pos3 != std::string::npos)) {
          s_ePort_authorizing = true;
          s_ePort_expecting_swipe = false;
          INFO << "Find Authorizing ...... " << std::endl;
          break; // After Authorizee, it should jump to next read approve
                 // function to get the
        }
        // Wait
        if ((pos4 != std::string::npos)) {
          s_ePort_authorizing = false;
          s_ePort_expecting_swipe = false;
          INFO << "Find Waiting ...... " << std::endl;
        }
      }
      // If error code was found in the 64 bytes block.
      if ((epos1 != std::string::npos) || (epos2 != std::string::npos) ||
          (epos3 != std::string::npos) || (epos4 != std::string::npos) ||
          (epos5 != std::string::npos) || (epos6 != std::string::npos) ||
          (epos7 != std::string::npos)) {
        s_ePort_auth_decl = true;
        s_ePort_auth_ok = false;
        s_ePort_trans_id = false;
        INFO << "Declined transaction." << std::endl;
        break;
      }
    }
  }

  while (data_read[0] < 5);

  return 0;
};

int eport_edge::read_approved_message(hid_device *handle) {
  std::string asciiStringOut;
  std::string asciiStringIn;
  bool displayHex = false;

  // Read data from the device  and 64 bytes each time.
  //************************************************************************************/
  unsigned char data_read[64];
  // usleep(2 * microsecond); // sleeps for 2 seconds
  do {
    // s_ePort_authorizing = true;
    memset(data_read, 0, 64);
    int bytes_read = hid_read(handle, data_read, sizeof(data_read));
    // INFO << "bytes_read:  " << bytes_read;
    if (bytes_read == 0) {
      INFO << "Last Record read." << std::endl;
      break;
    }
    if (bytes_read < 0) {
      ERROR << "Error reading from HID device." << std::endl;
      break;
    } else {

      if (displayHex) {
        INFO << "Data read: ";
        for (int i = 0; i < (int)bytes_read; ++i) {
          INFO << std::hex << (int)data_read[i] << " ";
        }
        INFO << std::endl;
      }
      for (int i = 1; i < (int)bytes_read; i++) {
        char charValue = static_cast<char>(data_read[i]);
        asciiStringOut += charValue;
      }
      size_t pos1 = asciiStringOut.find("*PAE");
      size_t pos2 = asciiStringOut.find("*!PAE!*");
      size_t pos3 = asciiStringOut.find("processorMsg");
      size_t pos4 = asciiStringOut.find("Approved");
      size_t pos5 = asciiStringOut.find("transactionID");
      size_t pos6 = asciiStringOut.find("amountAuthorized\":\"0\"");
      size_t pos7 = asciiStringOut.find("AUTHORIZING...");
      size_t pos8 = asciiStringOut.find("Declined");
      //  size_t pos9 = asciiStringOut.find("LCD_Msg\":\"APPROVED") ; //
      //  LCD_Code  APPROVED

      //  Error code find in response - refer to IDTech Paymnet App Eng User
      //  Guide pg.89
      size_t epos1 = asciiStringOut.find("01F8", 18); // busy
      size_t epos2 = asciiStringOut.find("00E6", 18); // invalid amount
      size_t epos3 = asciiStringOut.find("00FF", 18); // Timeout no response
      size_t epos4 = asciiStringOut.find("0103", 18); // No network connection
      size_t epos5 = asciiStringOut.find("01F9", 18); // Transaction Failed
      size_t epos6 = asciiStringOut.find("01FA", 18); // Timeout
      size_t epos7 = asciiStringOut.find("DECLINED"); // Declined
      size_t epos8 =
          asciiStringOut.find("INVALID CARD INFO");   // Invalid Card info
      size_t epos9 = asciiStringOut.find("00FC0100"); // 0 amount request
      size_t epos10 =
          asciiStringOut.find("Decryption Error"); // Decryption Error
      size_t epos11 = asciiStringOut.find("FAIL"); // Decryption Error
      size_t epos12 =
          asciiStringOut.find("RESP|00FC010A||3361"); // Fail last message
      size_t epos13 = asciiStringOut.find(
          "Offline Approved"); // Offline Approved - last message
      // Check the reply response after display Authorizing.
      if ((pos1 != std::string::npos) && (pos2 != std::string::npos)) {
        INFO << "Data read: ";
        INFO << asciiStringOut << std::endl;
        asciiStringOut.clear();
        s_ePort_expecting_swipe = false;
        // if (pos9 != std::string::npos){
        //    s_ePort_auth_ok = true;
        //    s_ePort_trans_id = true;
        //    break;
        // }

        if ((pos3 != std::string::npos) && (pos4 != std::string::npos) &&
            (pos5 != std::string::npos) &&
            (pos6 == std::string::npos)) { // amount Authorized  not zero
          s_ePort_auth_ok = true;
          s_ePort_trans_id = true;

          INFO << "No more records to read - Approved transaction with "
                  "Transaction ID."
               << std::endl;
          break;
        }
        if ((pos3 != std::string::npos) && (pos5 != std::string::npos) &&
            (pos8 != std::string::npos) && (pos7 == std::string::npos)) {
          s_ePort_auth_ok = false;
          s_ePort_trans_id = false;
          s_ePort_auth_decl = true;

          INFO << "No more records to read - Declined transaction with "
                  "Transaction ID."
               << std::endl;
          break;
        }
        if ((pos7 != std::string::npos)) {
          s_ePort_authorizing = true;
          s_ePort_expecting_swipe = false;
          s_ePort_auth_ok = false;
          s_ePort_trans_id = false;

          INFO << "Authorizing in progress   " << std::endl;
          break;
        }

        if ((epos8 != std::string::npos) || (epos10 != std::string::npos) ||
            (pos6 != std::string::npos)) { // Invalid card or Decryption error
                                           // or amountAuthorized is 0
          s_ePort_auth_decl = true;
          s_ePort_auth_ok = false;
          s_ePort_trans_id = false;

          INFO << "No more records to read - Declined transaction with "
                  "Transaction ID."
               << std::endl;
          break;
        }
      }

      // If error code was found in the 64 bytes block.
      if ((epos1 != std::string::npos) || (epos2 != std::string::npos) ||
          (epos3 != std::string::npos) || (epos4 != std::string::npos) ||
          (epos5 != std::string::npos) || (epos6 != std::string::npos) ||
          (epos7 != std::string::npos)) {
        s_ePort_auth_decl = true;
        s_ePort_auth_ok = false;
        s_ePort_trans_id = false;
        INFO << "Declined transaction." << std::endl;
      }
      if (epos9 !=
          std::string::npos) { // 0 amount request need to exit and restart
        s_ePort_auth_decl = true;
        s_ePort_auth_ok = false;
        s_ePort_trans_id = false;
        INFO << "Declined transaction with 0 amount." << std::endl;
        break;
      }
      if (epos11 != std::string::npos) { // Network error FAIL
        s_ePort_fail_network = true;
        s_ePort_auth_decl = true;
        s_ePort_auth_ok = false;
        s_ePort_trans_id = false;
        INFO << "Network fail and Declined transaction." << std::endl;
      }
      if (epos12 != std::string::npos &&
          s_ePort_fail_network) { // Network error FAIL ended message
        s_ePort_fail_network = true;
        s_ePort_auth_decl = true;
        s_ePort_auth_ok = false;
        s_ePort_trans_id = false;
        INFO << "Network fail and Declined transaction  - Disconnect"
             << std::endl;
        break;
      }
      if (epos13 != std::string::npos) { // Offline transaction approved but
                                         // consider invalid
        s_ePort_auth_decl = true;
        s_ePort_auth_ok = false;
        s_ePort_trans_id = false;
        INFO << "Offline transaction approved - Declined" << std::endl;
        break;
      }
    }
  }

  while (data_read[0] < 5);

  return 0;
};

std::string eport_edge::prepareMessage(std::string amount) {
  std::string message = "*PAE|DPT|CMD|1|{\"paymentuser\":\"PortAlogic\","
                        "\"paymenttype\":1,\"paymentamount\":";
  message += amount;
  message += ",\"posCardType\":\"Credit\"}|";
  // message += "12345";     ---  CRC number
  // message += "|*!PAE!*";  ---  Trailer

  return message;
};

/// CheckSum function extracted from IDT Tech manual.
int eport_edge::CalcCRC(std::string message, unsigned int len) {
  const int CRCTable[] = {
      0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7, 0x8108,
      0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF, 0x1231, 0x0210,
      0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6, 0x9339, 0x8318, 0xB37B,
      0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE, 0x2462, 0x3443, 0x0420, 0x1401,
      0x64E6, 0x74C7, 0x44A4, 0x5485, 0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE,
      0xF5CF, 0xC5AC, 0xD58D, 0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6,
      0x5695, 0x46B4, 0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D,
      0xC7BC, 0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
      0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B, 0x5AF5,
      0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12, 0xDBFD, 0xCBDC,
      0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A, 0x6CA6, 0x7C87, 0x4CE4,
      0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41, 0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD,
      0xAD2A, 0xBD0B, 0x8D68, 0x9D49, 0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13,
      0x2E32, 0x1E51, 0x0E70, 0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A,
      0x9F59, 0x8F78, 0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E,
      0xE16F, 0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
      0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E, 0x02B1,
      0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256, 0xB5EA, 0xA5CB,
      0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D, 0x34E2, 0x24C3, 0x14A0,
      0x0481, 0x7466, 0x6447, 0x5424, 0x4405, 0xA7DB, 0xB7FA, 0x8799, 0x97B8,
      0xE75F, 0xF77E, 0xC71D, 0xD73C, 0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657,
      0x7676, 0x4615, 0x5634, 0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9,
      0xB98A, 0xA9AB, 0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882,
      0x28A3, 0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
      0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92, 0xFD2E,
      0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9, 0x7C26, 0x6C07,
      0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1, 0xEF1F, 0xFF3E, 0xCF5D,
      0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8, 0x6E17, 0x7E36, 0x4E55, 0x5E74,
      0x2E93, 0x3EB2, 0x0ED1, 0x1EF0};

  const char *buffer = message.c_str();

  int crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc =
        CRCTable[(((crc >> 8)) ^ (buffer[i] & 0xFF))] ^ (((crc << 8) & 0xFFFF));
  }
  return crc;
}

std::string eport_edge::string_to_hex(std::string str) {
  std::stringstream ss;
  std::string ret_str;

  try {
    ss << std::hex << std::setfill('0');
    for (size_t i = 0; str.length() > i; ++i) {
      ss << std::setw(2)
         << static_cast<unsigned int>(static_cast<unsigned char>(str[i]));
    }
    ret_str = ss.str();
    std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::toupper);
    if (debug)
      INFO << "ret_str = " << ret_str;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what();
    throw -1;
  }

  return ret_str;
}

std::string eport_edge::int_to_hex_str(int val) {
  std::stringstream ss;
  std::string ret_str;

  try {
    // width of 4 (FFFF) will work up to 65,535
    ss << std::setfill('0') << std::setw(4) << std::hex << val;
    ret_str = ss.str();
    std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(), ::toupper);
    if (debug)
      INFO << "ret_str = " << ret_str;
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what();
    throw -1;
  }

  return ret_str;
}

std::string eport_edge::hex_str_to_binary(std::string hex_str) {
  std::string binary_str, extract_str;

  try {
    assert(hex_str.length() % 2 ==
           0); // throw exception if string length is not even
    binary_str.reserve(hex_str.length() / 2);
    for (std::string::const_iterator pos = hex_str.begin(); pos < hex_str.end();
         pos += 2) {
      extract_str.assign(pos, pos + 2);
      binary_str.push_back(std::stoi(extract_str, nullptr, 16));
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what();
    throw -1;
  }

  return binary_str;
}
/// Others
std::string eport_edge::hex_str_to_ascii_str(std::string hex_str) {
  std::string ret_str;

  try {
    for (size_t i = 0; i < hex_str.size(); i += 2) {
      std::istringstream iss(hex_str.substr(i, 2));
      int temp;
      iss >> std::hex >> temp;
      ret_str += static_cast<char>(temp);
      if (debug)
        INFO << "ret_str = " << ret_str;
    }
  } catch (const std::exception &e) {
    ERROR << "e.what() = " << e.what();
    throw -1;
  }

  return ret_str;
}
/*
unsigned short calculate_crc16(char *data_ptr, unsigned short data_length)
{
        unsigned short index;
        unsigned short new_crc = 0xFFFF;
        //Loop through the entire buffer array of data
        for (index = 0; index < data_length; index++)
        {
                new_crc = (new_crc << 8) ^ crc_table[(new_crc >> 8) ^
(*data_ptr++)];
        }
        return(new_crc);
}*/

/* Notes
***************************************************************************************************************
crc >> http://www.boost.org/doc/libs/1_60_0/libs/crc/crc.html
        use 16
***************************************************************************************************************
void eport_edge:: (void)
{
        boost::mutex::scoped_lock lock (mutex);	// prevent multiple threads

        INFO << "started";

        try
        {

        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        INFO << "ended";

        return;
}
***************************************************************************************************************
echo -en ‘\x34\x0d’ > /dev/ttyS0
***************************************************************************************************************
                switch (command)
                {
                        case :	//
                        {

                                break;
                        }
                        default:
                        {
                                ERROR << command << " unhandled";
                                break;
                        }
                }
***************************************************************************************************************

*/

/*  Original code for old card reader  keep it for reference only.

#include "../include/eport_edge.hpp"

eport_edge::eport_edge(std::string device_name, unsigned int baud_rate, char
delimiter, int conn_lost_timeout, bool testing, bool debug) :
serial_comm(device_name, baud_rate, delimiter, testing, debug)
{
        INFO << "started";

        try
        {
                // set variables
                this->debug = debug;
                this->delimiter = delimiter;
                this->conn_lost_timeout = conn_lost_timeout;

                // continuously read from ePort
                async_read_until();

                // start check status thread
                check_status_thread =
boost::thread(boost::bind(&eport_edge::check_status, this));

                // reset ePort
                write_basic_command(C_RESET);
        }
        catch (int error)
        {
                ERROR << "error = " << error;
                throw -2;
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        INFO << "ended";
}

eport_edge::~eport_edge(void) // class destructor
{
        INFO << "started";

        try
        {
                if (check_status_thread.joinable())
                {
                        INFO << "end check_status_thread";
                        check_status_thread.interrupt();
                        check_status_thread.join();
                }
                write_basic_command(C_RESET);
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

/// Read

void eport_edge::check_status(void)
{
        INFO << "started";

        std::string serial_read_data, serial_read_data_hex;
        std::string bad_command_hex, bad_command_message_hex, bad_command_str,
bad_command_message_str; std::string transaction_id_hex, transaction_id_str;
        std::string auth_amount_hex, auth_amount_str, masked_card_num_data_hex,
masked_card_num_data_str; std::string auth_decl_code_hex, auth_decl_code_str,
auth_decl_msg_hex, auth_decl_msg_str; std::string session_timeout_hex,
session_timeout_str; std::stringstream ss; std::size_t pos, rs_pos_1, rs_pos_2,
cr_pos; float timer = 0;

        try
        {
                while (true)
                {
                        // wait for new data
                        while (true)
                        {
                                if
(serial_read_data_queue.pop(serial_read_data))
                                {
                                        break; // returns true if the queue is
not empty
                                }
                                else if (timer >= conn_lost_timeout)
                                {
                                        ERROR << "serial port timeout (" <<
conn_lost_timeout << " sec), device may be unpowered"; conn_lost = true; throw
-2;
                                }
                                timer += 0.1;
                                boost::this_thread::sleep(boost::posix_time::milliseconds(100));
                        }
                        timer = 0; // reset timer because data was received

                        // convert string to hex
                        serial_read_data_hex = string_to_hex(serial_read_data);
                        if (debug)
                        {
                                INFO << "serial_read_data_hex = " <<
serial_read_data_hex;
                        }

                        // remove any initial ACK's from previous commands
                        while (serial_read_data_hex.substr(0, 2) == cc_ack)
                        {
                                serial_read_data_hex.erase(0, 2); // erase 06
                        }
                        // discern response
                        if (serial_read_data_hex == s_ok + cc_cr)
                        {
                                s_ePort_ok = true;
                                INFO << "~~~ ePort OK: enabled, initialized, and
has network connection (Idle)";
                        }
                        else if (serial_read_data_hex == s_busy + cc_cr)
                        {
                                s_ePort_busy = true;
                                INFO << "~~~ ePort is busy";
                        }
                        else if (serial_read_data_hex == s_initializing + cc_cr)
                        {
                                s_ePort_initializing = true;
                                INFO << "~~~ ePort initializing";
                        }
                        else if (serial_read_data_hex == s_disabled + cc_cr)
                        {
                                s_ePort_disabled = true;
                                if (debug)
                                {
                                        INFO << "~~~ ePort is disabled";
                                }
                        }
                        else if (serial_read_data_hex == s_expecting_swipe +
cc_cr)
                        {
                                s_ePort_expecting_swipe = true;
                                INFO << "~~~ ePort is waiting for a card swipe";
                        }
                        else if (serial_read_data_hex == s_authorizing + cc_cr)
                        {
                                s_ePort_authorizing = true;
                                INFO << "~~~ ePort is authorizing a card";
                        }
                        else if (serial_read_data_hex ==
s_expecting_trans_result + cc_cr)
                        {
                                s_ePort_expecting_transaction_result = true;
                                INFO << "~~~ ePort is waiting for the result of
the transaction from the Kiosk";
                        }
                        else if (serial_read_data_hex == s_end_button_pressed +
cc_cr) // Note: ePort must be enabled to see this response
                        {
                                s_ePort_end_button_pressed = true;
                                WARNING << "~~~ ePort end button was pressed";
                        }
                        else if (serial_read_data_hex == s_fail_network + cc_cr)
                        {
                                s_ePort_fail_network = true;
                                ERROR << "~~~ ePort provider network error";
                        }
                        else if (serial_read_data_hex == s_fail_modem + cc_cr)
                        {
                                s_ePort_fail_modem = true;
                                ERROR << "~~~ ePort modem error";
                        }
                        else if (serial_read_data_hex == s_fail_server + cc_cr)
                        {
                                s_ePort_fail_server = true;
                                ERROR << "~~~ ePort server error";
                        }
                        else // check for more complex statuses
                        {
                                if ((pos = serial_read_data_hex.find(s_auth_ok +
cc_rs)) != std::string::npos)
                                {
                                        // Example output: (segfault issue)
                                        //
321E3530301E3F3F3F3F3F3F2A2A2A2A3F3F3F3F41BF0D
                                        // 2500??????****????A�
                                        s_ePort_auth_ok = true;
                                        // AUTH_OK [RS] Auth-Amt [RS] Masked
card # Data [Crc][Cr]
                                        // find control character positions
                                        rs_pos_1 =
serial_read_data_hex.find(cc_rs, pos); rs_pos_2 =
serial_read_data_hex.find(cc_rs, rs_pos_1 + 2); cr_pos =
serial_read_data_hex.find(cc_cr, rs_pos_2 + 2);
                                        // extract hex responses
                                        auth_amount_hex =
serial_read_data_hex.substr(rs_pos_1 + 2, rs_pos_2 - (rs_pos_1 + 2));
                                        masked_card_num_data_hex =
serial_read_data_hex.substr(rs_pos_2 + 2, (cr_pos - 4) - (rs_pos_2 + 2)); if
(debug) INFO << "pos = " << pos << "; rs_pos_1 = " << rs_pos_1 << "; rs_pos_2 =
" << rs_pos_2 << "; cr_pos = " << cr_pos << "; auth_amount_hex = " <<
auth_amount_hex << "; masked_card_num_data_hex = " << masked_card_num_data_hex;
                                        // convert hex responses to ascii
                                        auth_amount_str =
hex_str_to_ascii_str(auth_amount_hex); masked_card_num_data_str =
hex_str_to_ascii_str(masked_card_num_data_hex); cc_last_4 =
masked_card_num_data_str.substr((masked_card_num_data_str.size() - 4), 4);
                                        // print response
                                        INFO << "~~~ Authorization OK >> amount
= " << auth_amount_str << "; masked card # data = " << masked_card_num_data_str
<< "; cc_last_4 = " << cc_last_4;
                                }
                                else if ((pos =
serial_read_data_hex.find(s_auth_decl + cc_rs)) != std::string::npos)
                                {
                                        s_ePort_auth_decl = true;
                                        // AUTH_DECL [RS] Auth Code [RS] Msg
[Crc][Cr]
                                        // find control character positions
                                        rs_pos_1 =
serial_read_data_hex.find(cc_rs, pos); rs_pos_2 =
serial_read_data_hex.find(cc_rs, rs_pos_1 + 2); cr_pos =
serial_read_data_hex.find(cc_cr, rs_pos_2 + 2);
                                        // extract hex responses
                                        auth_decl_code_hex =
serial_read_data_hex.substr(rs_pos_1 + 2, rs_pos_2 - (rs_pos_1 + 2));
                                        auth_decl_msg_hex =
serial_read_data_hex.substr(rs_pos_2 + 2, (cr_pos - 4) - (rs_pos_2 + 2)); if
(debug) INFO << "pos = " << pos << "; rs_pos_1 = " << rs_pos_1 << "; rs_pos_2 =
" << rs_pos_2 << "; cr_pos = " << cr_pos << "; auth_decl_code_hex = " <<
auth_decl_code_hex << "; auth_decl_msg_hex = " << auth_decl_msg_hex;
                                        // convert hex responses to ascii
                                        auth_decl_code_str =
hex_str_to_ascii_str(auth_decl_code_hex); auth_decl_msg_str =
hex_str_to_ascii_str(auth_decl_msg_hex);
                                        // print response
                                        WARNING << "~~~ Authorization Declined
>> code = " << auth_decl_code_str << "; message = " << auth_decl_msg_str;
                                }
                                else if ((pos =
serial_read_data_hex.find(s_session_to + cc_rs)) != std::string::npos)
                                {
                                        s_ePort_session_to = true;
                                        // SESSION_TO [RS] Msg [CR]
                                        // find control character positions
                                        rs_pos_1 =
serial_read_data_hex.find(cc_rs, pos); cr_pos = serial_read_data_hex.find(cc_cr,
rs_pos_1 + 2);
                                        // extract hex responses
                                        session_timeout_hex =
serial_read_data_hex.substr(rs_pos_1 + 2, cr_pos - (rs_pos_1 + 2)); if (debug)
                                                INFO << "pos = " << pos << ";
rs_pos_1 = " << rs_pos_1 << "; cr_pos = " << cr_pos << "; session_timeout_hex =
" << session_timeout_hex;
                                        // convert hex responses to ascii
                                        session_timeout_str =
hex_str_to_ascii_str(session_timeout_hex);
                                        // print response
                                        WARNING << "~~~ ePort session timeout >>
message = " << session_timeout_str;
                                }
                                else if ((pos =
serial_read_data_hex.find(s_invalid_cmd + cc_rs)) != std::string::npos)
                                {
                                        s_ePort_invalid_cmd = true;
                                        // INVALID_CMD [RS] Cmnd [RS] Msg [CR]
                                        // find control character positions
                                        rs_pos_1 =
serial_read_data_hex.find(cc_rs, pos); rs_pos_2 =
serial_read_data_hex.find(cc_rs, rs_pos_1 + 2); cr_pos =
serial_read_data_hex.find(cc_cr, rs_pos_2 + 2);
                                        // extract hex responses
                                        bad_command_hex =
serial_read_data_hex.substr(rs_pos_1 + 2, rs_pos_2 - (rs_pos_1 + 2));
                                        bad_command_message_hex =
serial_read_data_hex.substr(rs_pos_2 + 2, cr_pos - (rs_pos_2 + 2)); if (debug)
                                                INFO << "pos = " << pos << ";
rs_pos_1 = " << rs_pos_1 << "; rs_pos_2 = " << rs_pos_2 << "; cr_pos = " <<
cr_pos << "; bad_command_hex = " << bad_command_hex << ";
bad_command_message_hex = " << bad_command_message_hex;
                                        // convert hex responses to ascii
                                        bad_command_str =
hex_str_to_ascii_str(bad_command_hex); bad_command_message_str =
hex_str_to_ascii_str(bad_command_message_hex);
                                        // print response
                                        WARNING << "~~~ Invalid command >>
command = " << bad_command_str << "; message = " << bad_command_message_str;
                                }
                                else if ((pos =
serial_read_data_hex.find(s_trans_id + cc_rs)) != std::string::npos)
                                {
                                        s_ePort_trans_id = true;
                                        // ePort_TRANS_ID [RS] TransactionID
[CR]
                                        // find control character positions
                                        rs_pos_1 =
serial_read_data_hex.find(cc_rs, pos); cr_pos = serial_read_data_hex.find(cc_cr,
rs_pos_1 + 2);
                                        // extract hex responses
                                        transaction_id_hex =
serial_read_data_hex.substr(rs_pos_1 + 2, cr_pos - (rs_pos_1 + 2)); if (debug)
                                                INFO << "pos = " << pos << ";
rs_pos_1 = " << rs_pos_1 << "; cr_pos = " << cr_pos << "; transaction_id_hex = "
<< transaction_id_hex;
                                        // convert hex responses to ascii
                                        transaction_id_str =
hex_str_to_ascii_str(transaction_id_hex); transaction_id =
stoi(transaction_id_str);
                                        // print response
                                        INFO << "~~~ Transaction ID acquired >>
transaction_id = " << transaction_id;
                                }
                                else
                                {
                                        WARNING << "~~~ ePort status return
unknown";
                                }
                        }

                        serial_read_data_hex.clear();
                        boost::this_thread::sleep(boost::posix_time::milliseconds(250));
                }
        }
        catch (boost::thread_interrupted)
        {
                INFO << "interrupted";
                return;
        }
        catch (int error)
        {
                ERROR << "error = " << error;
                conn_lost = true;
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                conn_lost = true;
        }

        INFO << "ended";

        return;
}

/// Write

void eport_edge::write_basic_command(int command)
{
        boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

        if (debug)
        {
                INFO << "started";
        }

        std::string data;

        try
        {
                if (debug)
                {
                        INFO << "command = " << command;
                }
                switch (command)
                {
                case C_STATUS: // 1
                {
                        if (debug)
                        {
                                INFO << "get ePort status";
                        }
                        data = hex_str_to_binary(c_status + cc_cr);
                        if (debug)
                                INFO << "data = " << data;
                        write_data(data);
                        break;
                }
                case C_REBOOT: // 2
                {
                        INFO << "reboot ePort";
                        data = hex_str_to_binary(c_reboot + cc_cr);
                        if (debug)
                                INFO << "data = " << data;
                        write_data(data);
                        break;
                }
                case C_RESET: // 3
                {
                        INFO << "reset ePort";
                        data = hex_str_to_binary(c_reset + cc_cr);
                        if (debug)
                                INFO << "data = " << data;
                        write_data(data);
                        break;
                }
                case C_PROCESS_UPDATE: // 4
                {
                        INFO << "update ePort";
                        data = hex_str_to_binary(c_process_update + cc_cr);
                        if (debug)
                                INFO << "data = " << data;
                        write_data(data);
                        break;
                }
                case C_ENABLE: // 5
                {
                        INFO << "enable ePort";
                        // data = "\x35\x0D";
                        data = hex_str_to_binary(c_enable + cc_cr);
                        if (debug)
                                INFO << "data = " << data;
                        write_data(data);
                        break;
                }
                case C_DISABLE: // 6
                {
                        INFO << "disable ePort";
                        // data = "\x36\x0D";
                        data = hex_str_to_binary(c_disable + cc_cr);
                        if (debug)
                                INFO << "data = " << data;
                        write_data(data);
                        break;
                }
                case C_ACQUIRE_SIGNAL_QUALITY: // 9
                {
                        INFO << "acquire signal quality of ePort";
                        data = hex_str_to_binary(c_acquire_signal_quality +
cc_cr); if (debug) INFO << "data = " << data; write_data(data); break;
                }
                case C_ACQUIRE_TIME_AND_DATE: // 10
                {
                        INFO << "acquire time and date from ePort";
                        data = hex_str_to_binary(c_acquire_time_and_date +
cc_cr); if (debug) INFO << "data = " << data; write_data(data); break;
                }
                case C_EVENT_LOG: // 11
                {
                        INFO << "get event log of ePort";
                        data = hex_str_to_binary(c_event_log + cc_cr);
                        if (debug)
                                INFO << "data = " << data;
                        write_data(data);
                        break;
                }
                case C_ACQUIRE_ePORT_CONFIG_DATA: // 12
                {
                        INFO << "acquire ePort configuration data";
                        data = hex_str_to_binary(c_acquire_eport_config_data +
cc_cr); if (debug) INFO << "data = " << data; write_data(data); break;
                }
                case C_ACQUIRE_TRANSACTION_ID: // 13
                {
                        INFO << "acquire transaction ID from ePort";
                        data = hex_str_to_binary(c_acquire_transaction_id +
cc_cr); if (debug) INFO << "data = " << data; write_data(data); break;
                }
                default:
                {
                        ERROR << command << " unhandled";
                        break;
                }
                }
        }
        catch (int error)
        {
                ERROR << "error = " << error;
                throw -2;
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        if (debug)
        {
                INFO << "ended";
        }

        return;
}

void eport_edge::pre_authorize_amount(int pre_auth_amount) // 21
{
        boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

        INFO << "started";

        std::string data, crc_str, crc_str_binary, crc_str_checksum_hex,
pre_auth_amount_hex; int crc_str_checksum; boost::crc_ccitt_type crc_result;

        try
        {
                // convert pre authorize amount to hex, target ASCII numbers
individually pre_auth_amount_hex =
string_to_hex(std::to_string(pre_auth_amount));

                // build CRC string
                crc_str = c_auth_req + cc_rs + pre_auth_amount_hex;
                if (debug)
                        INFO << "crc_str = " << crc_str;

                // convert CRC string to binary
                crc_str_binary = hex_str_to_binary(crc_str);

                // get CRC value from CRC string
                crc_result.process_bytes(crc_str_binary.data(),
crc_str_binary.length()); crc_str_checksum = crc_result.checksum(); if (debug)
                        INFO << "crc_str_checksum = " << crc_str_checksum;

                // convert CRC checksum to hex
                crc_str_checksum_hex = int_to_hex_str(crc_str_checksum);
                if (debug)
                        INFO << "crc_str_checksum_hex = " <<
crc_str_checksum_hex;

                // build write data
                data = crc_str + crc_str_checksum_hex + cc_cr;
                if (debug)
                        INFO << "data = " << data;

                // convert hex data to binary
                data = hex_str_to_binary(data);

                // write binary to serial device
                write_data(data);
        }
        catch (int error)
        {
                ERROR << "error = " << error;
                throw -2;
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        INFO << "ended";

        return;
}

void eport_edge::send_transaction_result(int line_items, int item_quantity, int
item_price, int item_id, std::string item_description) // 22
{
        boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

        INFO << "started";

        std::string data, crc_str, crc_str_binary, crc_str_checksum_hex;
        std::string line_items_hex, item_quantity_hex, item_price_hex,
item_id_hex, item_description_hex; int crc_str_checksum; boost::crc_ccitt_type
crc_result;

        try
        {
                // convert variables to hex
                line_items_hex = string_to_hex(std::to_string(line_items));
                item_quantity_hex =
string_to_hex(std::to_string(item_quantity)); item_price_hex =
string_to_hex(std::to_string(item_price)); item_id_hex =
string_to_hex(std::to_string(item_id)); item_description_hex =
string_to_hex(item_description);

                // build CRC string
                crc_str = c_transaction_result + cc_rs + line_items_hex + cc_rs
+ item_quantity_hex + cc_rs + item_price_hex + cc_rs + item_id_hex + cc_rs +
item_description_hex + cc_gs; if (debug) INFO << "crc_str = " << crc_str;

                // convert CRC string to binary
                crc_str_binary = hex_str_to_binary(crc_str);

                // get CRC value from CRC string
                crc_result.process_bytes(crc_str_binary.data(),
crc_str_binary.length()); crc_str_checksum = crc_result.checksum(); if (debug)
                        INFO << "crc_str_checksum = " << crc_str_checksum;

                // convert CRC checksum to hex
                crc_str_checksum_hex = int_to_hex_str(crc_str_checksum);
                if (debug)
                        INFO << "crc_str_checksum_hex = " <<
crc_str_checksum_hex;

                // build write data
                data = crc_str + crc_str_checksum_hex + cc_cr;
                if (debug)
                        INFO << "data = " << data;

                // convert hex data to binary
                data = hex_str_to_binary(data);

                // write binary to serial device
                write_data(data);
        }
        catch (int error)
        {
                ERROR << "error = " << error;
                throw -2;
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        INFO << "ended";

        return;
}

// Notes: ePort must be enabled first and payload must be true
void eport_edge::display_message(bool msg_origin_payload, bool beep_sound,
std::string msg_line_1, std::string msg_line_2) // 26
{
        boost::mutex::scoped_lock lock(mutex); // prevent multiple threads

        INFO << "started";

        std::string data, crc_str, crc_str_binary, crc_str_checksum_hex;
        std::string msg_origin_payload_hex, beep_sound_hex, msg_line_1_hex,
msg_line_2_hex; int crc_str_checksum; boost::crc_ccitt_type crc_result;

        try
        {
                // convert to hex
                if (msg_origin_payload)
                        msg_origin_payload_hex = "31"; // 1
                else
                        msg_origin_payload_hex = "30"; // 0 (default)
                if (beep_sound)
                        beep_sound_hex = "31"; // 1
                else
                        beep_sound_hex = "30"; // 0
                msg_line_1_hex = string_to_hex(msg_line_1.substr(0, 16));
                msg_line_2_hex = string_to_hex(msg_line_2.substr(0, 16));

                // build CRC string
                crc_str = c_disp_message + cc_rs + msg_origin_payload_hex +
cc_rs + beep_sound_hex + cc_rs + msg_line_1_hex + cc_rs + msg_line_2_hex; if
(debug) INFO << "crc_str = " << crc_str;

                // convert CRC string to binary
                crc_str_binary = hex_str_to_binary(crc_str);

                // get CRC value from CRC string
                crc_result.process_bytes(crc_str_binary.data(),
crc_str_binary.length()); crc_str_checksum = crc_result.checksum(); if (debug)
                        INFO << "crc_str_checksum = " << crc_str_checksum;

                // convert CRC checksum to hex
                crc_str_checksum_hex = int_to_hex_str(crc_str_checksum);
                if (debug)
                        INFO << "crc_str_checksum_hex = " <<
crc_str_checksum_hex;

                // build write data
                data = crc_str + crc_str_checksum_hex + cc_cr;
                if (debug)
                        INFO << "data = " << data;

                // convert hex data to binary
                data = hex_str_to_binary(data);

                // write binary to serial device
                write_data(data);
        }
        catch (int error)
        {
                ERROR << "error = " << error;
                throw -2;
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        INFO << "ended";

        return;
}

/// Other

std::string eport_edge::string_to_hex(std::string str)
{
        std::stringstream ss;
        std::string ret_str;

        try
        {
                ss << std::hex << std::setfill('0');
                for (size_t i = 0; str.length() > i; ++i)
                {
                        ss << std::setw(2) << static_cast<unsigned
int>(static_cast<unsigned char>(str[i]));
                }
                ret_str = ss.str();
                std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(),
::toupper); if (debug) INFO << "ret_str = " << ret_str;
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        return ret_str;
}

std::string eport_edge::int_to_hex_str(int val)
{
        std::stringstream ss;
        std::string ret_str;

        try
        {
                // width of 4 (FFFF) will work up to 65,535
                ss << std::setfill('0') << std::setw(4) << std::hex << val;
                ret_str = ss.str();
                std::transform(ret_str.begin(), ret_str.end(), ret_str.begin(),
::toupper); if (debug) INFO << "ret_str = " << ret_str;
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        return ret_str;
}

std::string eport_edge::hex_str_to_binary(std::string hex_str)
{
        std::string binary_str, extract_str;

        try
        {
                assert(hex_str.length() % 2 == 0); // throw exception if string
length is not even binary_str.reserve(hex_str.length() / 2); for
(std::string::const_iterator pos = hex_str.begin(); pos < hex_str.end(); pos +=
2)
                {
                        extract_str.assign(pos, pos + 2);
                        binary_str.push_back(std::stoi(extract_str, nullptr,
16));
                }
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        return binary_str;
}

std::string eport_edge::hex_str_to_ascii_str(std::string hex_str)
{
        std::string ret_str;

        try
        {
                for (size_t i = 0; i < hex_str.size(); i += 2)
                {
                        std::istringstream iss(hex_str.substr(i, 2));
                        int temp;
                        iss >> std::hex >> temp;
                        ret_str += static_cast<char>(temp);
                        if (debug)
                                INFO << "ret_str = " << ret_str;
                }
        }
        catch (const std::exception &e)
        {
                ERROR << "e.what() = " << e.what();
                throw -1;
        }

        return ret_str;
}

*/