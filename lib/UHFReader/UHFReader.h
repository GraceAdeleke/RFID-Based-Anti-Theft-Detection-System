#ifndef UHF_READER_H
#define UHF_READER_H

#include <Arduino.h>
#include <vector>

// Frame Constants
#define UHF_HEAD 0xBB
#define UHF_END  0x7E

// Command Codes
#define CMD_READ_SINGLE     0x22
#define CMD_READ_MULTI      0x27
#define CMD_STOP_MULTI      0x28
#define CMD_WRITE           0x49
#define CMD_SET_POWER       0xB6
#define CMD_SET_REGION      0x07
#define CMD_SET_CHANNEL     0xAB

// Response Types
#define TYPE_COMMAND        0x00
#define TYPE_RESPONSE       0x01
#define TYPE_NOTIFICATION   0x02

// Region Codes
enum UHFRegion {
    REGION_CHINA2 = 0x01, // 920~925MHz
    REGION_US     = 0x02, // 902.25~927.75MHz
    REGION_EUROPE = 0x03, // 865~868MHz
    REGION_CHINA1 = 0x04, // 840~845MHz
    REGION_KOREA  = 0x06  // 917~923MHz
};

// Power Levels (approximate mapping based on doc)
enum UHFPower {
    POWER_18_5_DBM = 0,
    POWER_20_0_DBM,
    POWER_21_5_DBM,
    POWER_23_0_DBM,
    POWER_24_5_DBM,
    POWER_26_0_DBM
};

struct UHFTag {
    uint8_t epc[12]; // EPC is typically 12 bytes
    uint8_t epcLen; // actual EPC length in bytes
    uint8_t rssi;
    uint8_t pc[2];
    uint8_t crc[2];
    bool valid;

    // Helper to get EPC as Hex String
    String getEPC() {
        String s = "";
        for (int i = 0; i < epcLen && i < 12; i++) {
            if (epc[i] < 0x10) s += "0";
            s += String(epc[i], HEX);
        }
        s.toUpperCase();
        return s;
    }

    // Helper to get RSSI (Signal Strength)
    int getRSSI() {
        return (int)rssi;
    }
};

class UHFReader {
public:
    UHFReader(Stream &serial);
    
    // Setup
    void begin(); // Just clears buffer
    bool setPower(UHFPower power);
    bool setRegion(UHFRegion region);
    
    // Scanning
    UHFTag readSingleTag();
    std::vector<UHFTag> readMultipleTags(uint16_t durationMs = 5000);
    bool startMultiRead(uint16_t count = 65535);
    bool stopMultiRead();
    
    // Check for data in loop()
    // Returns true if a new tag was parsed
    bool check(); 
    UHFTag getLastTag();

    // Write
    // password: 4 bytes (default 00 00 00 00)
    // memBank: 03 (User)
    // startAddr: offset
    // data: array of bytes
    // dataLen: length in bytes (must be multiple of 2)
    bool writeTag(uint8_t* password, uint8_t memBank, uint16_t startAddr, uint8_t* data, uint8_t dataLen);

    // Clear incoming serial buffer and internal parser state
    void flushInput();

private:
    Stream &_serial;
    UHFTag _lastTag;
    
    void sendCommand(uint8_t cmd, uint8_t* data, uint16_t len);
    uint8_t calculateChecksum(uint8_t* frame, uint16_t len);
    
    // Buffer for incoming data
    uint8_t _rxBuffer[256];
    uint16_t _rxIndex;
    
    bool parsePacket();
};

#endif
