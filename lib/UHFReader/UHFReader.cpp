#include "UHFReader.h"

UHFReader::UHFReader(Stream &serial) : _serial(serial) {
    _rxIndex = 0;
}

void UHFReader::begin() {
    while (_serial.available()) {
        _serial.read();
    }
}

void UHFReader::flushInput() {
    // Drain any pending bytes from the serial buffer and reset parser state
    unsigned long start = millis();
    while (_serial.available()) {
        _serial.read();
        // prevent infinite loop in case of odd behavior
        if (millis() - start > 50) break;
    }
    _rxIndex = 0;
}

uint8_t UHFReader::calculateChecksum(uint8_t* frame, uint16_t len) {
    uint8_t sum = 0;
    // Checksum is sum of all bytes except Header (BB) and End (7E)
    // Frame passed here should start after BB.
    // Based on doc: "00 27 00 03 22 FF FF Every byte adds up... Withdrawal is 8 bits lower"
    for (uint16_t i = 0; i < len; i++) {
        sum += frame[i];
    }
    return sum;
}

void UHFReader::sendCommand(uint8_t cmd, uint8_t* data, uint16_t len) {
    uint8_t frame[256];
    uint16_t frameLen = 0;

    // 1. Type (00 for Command)
    frame[frameLen++] = TYPE_COMMAND;
    
    // 2. Command Code
    frame[frameLen++] = cmd;
    
    // 3. Length (2 bytes, Big Endian)
    frame[frameLen++] = (len >> 8) & 0xFF;
    frame[frameLen++] = (len & 0xFF);
    
    // 4. Data
    if (data != nullptr && len > 0) {
        memcpy(&frame[frameLen], data, len);
        frameLen += len;
    }
    
    // 5. Checksum
    uint8_t checksum = calculateChecksum(frame, frameLen);
    
    // Send Packet
    _serial.write(UHF_HEAD);
    _serial.write(frame, frameLen);
    _serial.write(checksum);
    _serial.write(UHF_END);
}

bool UHFReader::setPower(UHFPower power) {
    uint8_t data[3];
    // Based on doc table
    switch (power) {
        case POWER_18_5_DBM: data[0] = 0x04; data[1] = 0xE2; break;
        case POWER_20_0_DBM: data[0] = 0x05; data[1] = 0x78; break;
        case POWER_21_5_DBM: data[0] = 0x06; data[1] = 0x0E; break;
        case POWER_23_0_DBM: data[0] = 0x06; data[1] = 0xA4; break;
        case POWER_24_5_DBM: data[0] = 0x07; data[1] = 0x3A; break;
        case POWER_26_0_DBM: data[0] = 0x07; data[1] = 0xD0; break;
        default:             data[0] = 0x07; data[1] = 0xD0; break; // Default max
    }
    
    // Command B6, Length 00 02, Data [2 bytes]
    // But wait, the doc says: BB 00 B6 00 02 [Byte1] [Byte2] [CS] 7E
    // My sendCommand adds Type(00), Cmd(B6), Len(00 02). So I just pass the 2 data bytes.
    
    sendCommand(CMD_SET_POWER, data, 2);
    
    // Wait for response: BB 01 B6 00 01 00 [CS] 7E
    delay(100); // Simple wait
    // TODO: Implement proper response parsing for confirmation
    return true; 
}

bool UHFReader::setRegion(UHFRegion region) {
    uint8_t data[1];
    data[0] = (uint8_t)region;
    sendCommand(CMD_SET_REGION, data, 1);
    delay(100);
    return true;
}

UHFTag UHFReader::readSingleTag() {
    _lastTag.valid = false;
    // Clear any leftover serial data before issuing single read
    flushInput();

    // Command: BB 00 22 00 00 22 7E (no data)
    sendCommand(CMD_READ_SINGLE, nullptr, 0);
    
    // Wait for response
    unsigned long start = millis();
    while (millis() - start < 1000) {
        if (check()) {
            if (_lastTag.valid) {
                return _lastTag;
            }
        }
    }
    return _lastTag; // Invalid if not found
}

std::vector<UHFTag> UHFReader::readMultipleTags(uint16_t durationMs) {
    std::vector<UHFTag> foundTags;
    
    // Clear buffer and stop any previous multi-read
    stopMultiRead();
    delay(30);
    flushInput();
    
    // Start multi-read (continuous)
    uint8_t data[3];
    data[0] = 0x22; // Reserved byte
    data[1] = 0xFF; // Count high byte (65535 = continuous)
    data[2] = 0xFF; // Count low byte
    sendCommand(CMD_READ_MULTI, data, 3);
    
    unsigned long startTime = millis();
    
    // Collect tags for the specified duration
    while (millis() - startTime < durationMs) {
        // Check for incoming packets
        if (check()) {
            if (_lastTag.valid) {
                // Check if this EPC already exists in our list
                String newEpc = _lastTag.getEPC();
                bool exists = false;
                
                for (const UHFTag &t : foundTags) {
                    // Compare EPC bytes
                    bool match = true;
                    for (int i = 0; i < 12; i++) {
                        if (t.epc[i] != _lastTag.epc[i]) {
                            match = false;
                            break;
                        }
                    }
                    if (match) {
                        exists = true;
                        break;
                    }
                }
                
                if (!exists) {
                    // Add new unique tag to list
                    foundTags.push_back(_lastTag);
                }
            }
        }
        
        // Small yield to avoid watchdog issues
        delay(1);
    }
    
    // Stop multi-read
    stopMultiRead();
    delay(30);
    flushInput();
    
    return foundTags;
}

bool UHFReader::startMultiRead(uint16_t count) {
    uint8_t data[3];
    data[0] = 0x22; // "Keep the bytes"
    data[1] = (count >> 8) & 0xFF;
    data[2] = (count & 0xFF);
    // Clear incoming buffer before starting multi-read
    flushInput();
    sendCommand(CMD_READ_MULTI, data, 3);
    return true;
}

bool UHFReader::stopMultiRead() {
    // Clear buffer then send stop command
    flushInput();
    sendCommand(CMD_STOP_MULTI, nullptr, 0);
    return true;
}

bool UHFReader::writeTag(uint8_t* password, uint8_t memBank, uint16_t startAddr, uint8_t* data, uint8_t dataLen) {
    // Construct payload
    // 4 bytes Pass + 1 byte MemBank + 2 bytes StartAddr + 2 bytes DataLen (in words) + Data
    
    uint8_t payload[256];
    int idx = 0;
    
    // Password (4 bytes)
    if (password) {
        memcpy(&payload[idx], password, 4);
    } else {
        memset(&payload[idx], 0, 4);
    }
    idx += 4;
    
    // MemBank
    payload[idx++] = memBank;
    
    // Start Address (Offset)
    payload[idx++] = (startAddr >> 8) & 0xFF;
    payload[idx++] = (startAddr & 0xFF);
    
    // Data Length (in Words = 2 bytes)
    uint16_t wordLen = dataLen / 2;
    payload[idx++] = (wordLen >> 8) & 0xFF;
    payload[idx++] = (wordLen & 0xFF);
    
    // Data
    memcpy(&payload[idx], data, dataLen);
    idx += dataLen;
    
    sendCommand(CMD_WRITE, payload, idx);
    
    // Wait for response
    delay(200);
    // TODO: Parse specific write response
    return true;
}

bool UHFReader::check() {
    while (_serial.available()) {
        uint8_t b = _serial.read();
        
        // Simple state machine
        if (_rxIndex == 0) {
            if (b == UHF_HEAD) {
                _rxBuffer[_rxIndex++] = b;
            }
        } else {
            _rxBuffer[_rxIndex++] = b;
            
            // Check if we have enough for length
            if (_rxIndex >= 5) {
                // BB Type Cmd LenH LenL
                uint16_t len = (_rxBuffer[3] << 8) | _rxBuffer[4];
                // Total frame size = 1 (BB) + 1 (Type) + 1 (Cmd) + 2 (Len) + Len (Data) + 1 (CS) + 1 (End)
                // Total = 7 + Len
                // Wait, the doc says "00 11 is the package length... 17 bytes".
                // Let's check the example: BB 02 22 00 11 ... 7E
                // 00 11 = 17.
                // The bytes following 00 11 are: D5 30 00 (3) + E2..B402 (12) + EB 98 (2) = 17 bytes.
                // So Length field = number of bytes of Data (including RSSI, PC, EPC, CRC).
                // Then comes Checksum (1 byte) and End (1 byte).
                
                uint16_t totalLen = 5 + len + 2; 
                
                if (_rxIndex >= totalLen) {
                    // We have a full packet
                    if (_rxBuffer[_rxIndex - 1] == UHF_END) {
                        bool result = parsePacket();
                        _rxIndex = 0; // Reset
                        return result;
                    } else {
                        // Invalid packet, maybe lost sync?
                        // Try to find next BB?
                        _rxIndex = 0;
                    }
                }
            }
        }
        
        if (_rxIndex >= 255) _rxIndex = 0; // Overflow protection
    }
    return false;
}

bool UHFReader::parsePacket() {
    // _rxBuffer contains the full packet
    // Packet: BB [Type] [Cmd] [LenH] [LenL] [Data...] [CS] 7E
    
    uint16_t dataLen = (_rxBuffer[3] << 8) | _rxBuffer[4];
    uint8_t receivedCS = _rxBuffer[5 + dataLen];
    
    // Calculate checksum: sum from Type to end of Data
    uint8_t calcCS = calculateChecksum(&_rxBuffer[1], 1 + 1 + 2 + dataLen);
    
    if (receivedCS != calcCS) {
        // Checksum fail - discard packet
        return false;
    }
    
    uint8_t type = _rxBuffer[1];
    uint8_t cmd = _rxBuffer[2];
    
    // Handle error/no-tag response: BB 01 FF 00 01 15 16 7E
    // Type=0x01 (Response), Cmd=0xFF (Error)
    if (type == TYPE_RESPONSE && cmd == 0xFF) {
        // This is a "no tag found" or error frame - valid packet but no tag data
        return false;
    }
    
    // Handle stop multi-read response: BB 01 28 00 01 00 2A 7E
    if (type == TYPE_RESPONSE && cmd == CMD_STOP_MULTI) {
        // Stop command acknowledged - valid packet but no tag data
        return false;
    }
    
    // Handle tag notice frame: BB 02 22 00 11 [RSSI] [PC] [EPC] [CRC] [CS] 7E
    // Type=0x02 (Notice), Cmd=0x22 (Inventory)
    if (type == TYPE_NOTIFICATION && cmd == CMD_READ_SINGLE) {
        // Data format per protocol doc:
        // RSSI (1 byte) + PC (2 bytes) + EPC (12 bytes) + CRC (2 bytes) = 17 bytes (0x11)
        
        if (dataLen < 5) return false; // minimum: RSSI(1)+PC(2)+CRC(2)
        
        // RSSI (signal strength, complement coded)
        _lastTag.rssi = _rxBuffer[5];
        
        // PC (Protocol Control, 2 bytes)
        _lastTag.pc[0] = _rxBuffer[6];
        _lastTag.pc[1] = _rxBuffer[7];
        
        // EPC length = dataLen - RSSI(1) - PC(2) - CRC(2) = dataLen - 5
        uint16_t epcLen = dataLen - 5;
        if (epcLen > 12) epcLen = 12; // cap to buffer size
        
        // Copy EPC
        memset(_lastTag.epc, 0, 12);
        memcpy(_lastTag.epc, &_rxBuffer[8], epcLen);
        _lastTag.epcLen = epcLen;
        
        // CRC (2 bytes after EPC)
        uint16_t crcIdx = 8 + epcLen;
        _lastTag.crc[0] = _rxBuffer[crcIdx];
        _lastTag.crc[1] = _rxBuffer[crcIdx + 1];
        
        _lastTag.valid = true;
        return true;
    }
    
    // Other packet types - valid packet but not a tag
    return false;
}

UHFTag UHFReader::getLastTag() {
    return _lastTag;
}
