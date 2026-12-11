#ifndef BLE_SCAN_H
#define BLE_SCAN_H

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <vector>
#include "global_variable.h"

// Device Manufacturer
enum DeviceManufacturer {
    MANUFACTURER_UNKNOWN = 0,
    MANUFACTURER_APPLE,
    MANUFACTURER_SAMSUNG,
    MANUFACTURER_GOOGLE,
    MANUFACTURER_MICROSOFT,
    MANUFACTURER_SONY,
    MANUFACTURER_HUAWEI,
    MANUFACTURER_XIAOMI,
    MANUFACTURER_OTHER
};

// Device Category
enum DeviceCategory {
    CATEGORY_UNKNOWN = 0,
    CATEGORY_PHONE,
    CATEGORY_TABLET,
    CATEGORY_WATCH,
    CATEGORY_HEADSET,
    CATEGORY_EARBUDS,
    CATEGORY_COMPUTER,
    CATEGORY_TRACKER,
    CATEGORY_OTHER
};

// BLE Device Info Structure
struct BLEDeviceInfo {
    String macAddress;
    String name;
    int rssi;
    DeviceManufacturer manufacturer;
    DeviceCategory category;
    uint16_t appearance;        // BLE appearance code
    uint16_t manufacturerId;    // Raw manufacturer ID
};

// BLE Scan Configuration
struct BLEScanConfig {
    int scanDuration = 5;      // Seconds per scan
    int scanInterval = 2000;   // Milliseconds between scans
    int rssiThreshold = bleSignalStrength;   // RSSI filter threshold
};

// BLE Scanner Class
class BLEScanner {
public:
    // Initialize BLE Scanner
    static void begin();
    
    // Start BLE Scan Task
    static void startScanTask(int scanDuration = 5, int scanInterval = 2000, int rssiThreshold = bleSignalStrength);
    
    // Stop scanning
    static void stopScanning();
    
    // Resume scanning
    static void resumeScanning();
    
    // Get all scanned devices
    static std::vector<BLEDeviceInfo> getDevices();
    
    // Get devices by category
    static std::vector<BLEDeviceInfo> getPhones();
    static std::vector<BLEDeviceInfo> getWatches();
    static std::vector<BLEDeviceInfo> getHeadsets();
    static std::vector<BLEDeviceInfo> getComputers();
    
    // Get devices by manufacturer
    static std::vector<BLEDeviceInfo> getDevicesByManufacturer(DeviceManufacturer manufacturer);
    
    // Get manufacturer name as string
    static String getManufacturerName(DeviceManufacturer manufacturer);
    
    // Get category name as string
    static String getCategoryName(DeviceCategory category);
    
    // Print all devices to Serial
    static void printDevices();
    
    // Add device to list (called from callback)
    static void addDevice(const BLEDeviceInfo& device);
    
    // Clear all devices
    static void clearDevices();
    
    // Get RSSI threshold
    static int getRssiThreshold();
    
    // Check if scanning is active
    static bool isScanningActive() { return isScanning; }

private:
    static BLEScan* pBLEScan;
    static std::vector<BLEDeviceInfo> scannedDevices;
    static SemaphoreHandle_t deviceMutex;
    static bool isScanning;
    static TaskHandle_t scanTaskHandle;
    
    // Task function
    static void bleScanTask(void* parameter);
};

// Global BLE Scanner instance
extern BLEScanner bleScanner;

#endif
