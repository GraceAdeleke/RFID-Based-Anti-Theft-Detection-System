#include "ble_scan.h"


// BLE Scanner instance
BLEScanner bleScanner;

// Static members
BLEScan* BLEScanner::pBLEScan = nullptr;
std::vector<BLEDeviceInfo> BLEScanner::scannedDevices;
SemaphoreHandle_t BLEScanner::deviceMutex = nullptr;
bool BLEScanner::isScanning = false;
TaskHandle_t BLEScanner::scanTaskHandle = nullptr;

// Known Manufacturer IDs
#define APPLE_ID        0x004C
#define SAMSUNG_ID      0x0075
#define GOOGLE_ID       0x00E0
#define MICROSOFT_ID    0x0006
#define SONY_ID         0x012D
#define HUAWEI_ID       0x027D
#define XIAOMI_ID       0x038F

// BLE Appearance Codes (Bluetooth SIG)
#define APPEARANCE_UNKNOWN          0
#define APPEARANCE_PHONE            64
#define APPEARANCE_COMPUTER         128
#define APPEARANCE_WATCH            192
#define APPEARANCE_WATCH_SPORTS     193
#define APPEARANCE_CLOCK            256
#define APPEARANCE_DISPLAY          320
#define APPEARANCE_HEADSET          960
#define APPEARANCE_HEARING_AID      961
#define APPEARANCE_EARBUD           962
#define APPEARANCE_HEADPHONES       963
#define APPEARANCE_GENERIC_AUDIO    2112

// BLE Scan Callback Class
class BLEScanCallbacks : public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice advertisedDevice) override {
        // Filter by RSSI
        if (advertisedDevice.getRSSI() < BLEScanner::getRssiThreshold()) {
            return;
        }

        BLEDeviceInfo deviceInfo;
        deviceInfo.macAddress = String(advertisedDevice.getAddress().toString().c_str());
        deviceInfo.name = advertisedDevice.haveName() ? String(advertisedDevice.getName().c_str()) : "";
        deviceInfo.rssi = advertisedDevice.getRSSI();
        deviceInfo.manufacturer = MANUFACTURER_UNKNOWN;
        deviceInfo.category = CATEGORY_UNKNOWN;
        deviceInfo.appearance = 0;
        deviceInfo.manufacturerId = 0;

        // Check manufacturer data
        if (advertisedDevice.haveManufacturerData()) {
            std::string md = advertisedDevice.getManufacturerData();
            if (md.length() >= 2) {
                uint16_t mfgId = ((uint8_t)md[1] << 8) | (uint8_t)md[0];
                deviceInfo.manufacturerId = mfgId;
                
                // Identify manufacturer and set default category based on manufacturer
                switch (mfgId) {
                    case APPLE_ID:
                        deviceInfo.manufacturer = MANUFACTURER_APPLE;
                        deviceInfo.category = CATEGORY_PHONE;  // Default to iPhone
                        // Parse Apple continuity protocol for more specific device type
                        if (md.length() >= 3) {
                            uint8_t appleType = (uint8_t)md[2];
                            switch (appleType) {
                                case 0x01: case 0x03: case 0x05: case 0x07:
                                case 0x09: case 0x10: case 0x0C:
                                    deviceInfo.category = CATEGORY_PHONE;
                                    break;
                                case 0x06: case 0x08:  // AirPods/HomeKit
                                    deviceInfo.category = CATEGORY_EARBUDS;
                                    break;
                                case 0x12:  // Find My (AirTag)
                                    deviceInfo.category = CATEGORY_TRACKER;
                                    break;
                                case 0x0B:  // Watch
                                    deviceInfo.category = CATEGORY_WATCH;
                                    break;
                            }
                        }
                        break;
                    case SAMSUNG_ID:
                        deviceInfo.manufacturer = MANUFACTURER_SAMSUNG;
                        deviceInfo.category = CATEGORY_PHONE;  // Default Samsung = Phone (Galaxy)
                        break;
                    case GOOGLE_ID:
                        deviceInfo.manufacturer = MANUFACTURER_GOOGLE;
                        deviceInfo.category = CATEGORY_PHONE;  // Default Google = Phone (Pixel)
                        break;
                    case MICROSOFT_ID:
                        deviceInfo.manufacturer = MANUFACTURER_MICROSOFT;
                        deviceInfo.category = CATEGORY_COMPUTER;  // Microsoft = Computer (Windows PC/Surface)
                        break;
                    case SONY_ID:
                        deviceInfo.manufacturer = MANUFACTURER_SONY;
                        deviceInfo.category = CATEGORY_HEADSET;  // Sony = Headset (WH-1000XM, etc.)
                        break;
                    case HUAWEI_ID:
                        deviceInfo.manufacturer = MANUFACTURER_HUAWEI;
                        deviceInfo.category = CATEGORY_PHONE;  // Default Huawei = Phone
                        break;
                    case XIAOMI_ID:
                        deviceInfo.manufacturer = MANUFACTURER_XIAOMI;
                        deviceInfo.category = CATEGORY_PHONE;  // Default Xiaomi = Phone
                        break;
                    default:
                        deviceInfo.manufacturer = MANUFACTURER_OTHER;
                        break;
                }
            }
        }

        // Check BLE Appearance for device category (only override if we get specific info)
        if (advertisedDevice.haveAppearance()) {
            uint16_t appearance = advertisedDevice.getAppearance();
            deviceInfo.appearance = appearance;
            
            // Only override category if appearance gives us specific device type info
            // Category based on appearance code ranges
            if (appearance >= 64 && appearance < 128) {
                deviceInfo.category = CATEGORY_PHONE;
            } else if (appearance >= 128 && appearance < 192) {
                deviceInfo.category = CATEGORY_COMPUTER;
            } else if (appearance >= 192 && appearance < 256) {
                deviceInfo.category = CATEGORY_WATCH;
            } else if (appearance >= 960 && appearance < 1024) {
                // Audio devices
                if (appearance == APPEARANCE_HEADSET || appearance == APPEARANCE_HEADPHONES) {
                    deviceInfo.category = CATEGORY_HEADSET;
                } else if (appearance == APPEARANCE_EARBUD || appearance == APPEARANCE_HEARING_AID) {
                    deviceInfo.category = CATEGORY_EARBUDS;
                }
            } else if (appearance >= 2112 && appearance < 2176) {
                // Generic audio source
                deviceInfo.category = CATEGORY_HEADSET;
            }
            // If appearance is 0 or unrecognized, keep the manufacturer-based category
        }

        // Guess category from device name if still unknown (fallback)
        if (deviceInfo.category == CATEGORY_UNKNOWN && deviceInfo.name.length() > 0) {
            String nameLower = deviceInfo.name;
            nameLower.toLowerCase();
            
            // Phone keywords
            if (nameLower.indexOf("phone") >= 0 || nameLower.indexOf("iphone") >= 0 ||
                nameLower.indexOf("galaxy") >= 0 || nameLower.indexOf("pixel") >= 0 ||
                nameLower.indexOf("oneplus") >= 0 || nameLower.indexOf("huawei") >= 0 ||
                nameLower.indexOf("xiaomi") >= 0 || nameLower.indexOf("redmi") >= 0 ||
                nameLower.indexOf("oppo") >= 0 || nameLower.indexOf("vivo") >= 0 ||
                nameLower.indexOf("realme") >= 0 || nameLower.indexOf("android") >= 0) {
                deviceInfo.category = CATEGORY_PHONE;
            }
            // Watch keywords
            else if (nameLower.indexOf("watch") >= 0 || nameLower.indexOf("band") >= 0 ||
                     nameLower.indexOf("fit") >= 0 || nameLower.indexOf("mi band") >= 0 ||
                     nameLower.indexOf("gear") >= 0 || nameLower.indexOf("active") >= 0) {
                deviceInfo.category = CATEGORY_WATCH;
            }
            // Headset/Earbuds keywords
            else if (nameLower.indexOf("airpod") >= 0 || nameLower.indexOf("buds") >= 0 ||
                     nameLower.indexOf("pods") >= 0 || nameLower.indexOf("earbuds") >= 0 ||
                     nameLower.indexOf("earbud") >= 0 || nameLower.indexOf("tws") >= 0) {
                deviceInfo.category = CATEGORY_EARBUDS;
            }
            else if (nameLower.indexOf("headphone") >= 0 || nameLower.indexOf("headset") >= 0 ||
                     nameLower.indexOf("wh-") >= 0 || nameLower.indexOf("wf-") >= 0 ||
                     nameLower.indexOf("xm3") >= 0 || nameLower.indexOf("xm4") >= 0 ||
                     nameLower.indexOf("xm5") >= 0 || nameLower.indexOf("beats") >= 0 ||
                     nameLower.indexOf("bose") >= 0 || nameLower.indexOf("jbl") >= 0) {
                deviceInfo.category = CATEGORY_HEADSET;
            }
            // Tablet keywords
            else if (nameLower.indexOf("ipad") >= 0 || nameLower.indexOf("tab") >= 0 ||
                     nameLower.indexOf("tablet") >= 0) {
                deviceInfo.category = CATEGORY_TABLET;
            }
        }

        // Guess manufacturer from name if still unknown
        if (deviceInfo.manufacturer == MANUFACTURER_UNKNOWN && deviceInfo.name.length() > 0) {
            String nameLower = deviceInfo.name;
            nameLower.toLowerCase();
            
            if (nameLower.indexOf("iphone") >= 0 || nameLower.indexOf("ipad") >= 0 ||
                nameLower.indexOf("airpod") >= 0 || nameLower.indexOf("apple") >= 0 ||
                nameLower.indexOf("macbook") >= 0) {
                deviceInfo.manufacturer = MANUFACTURER_APPLE;
            } else if (nameLower.indexOf("galaxy") >= 0 || nameLower.indexOf("samsung") >= 0 ||
                       nameLower.indexOf("buds") >= 0) {
                deviceInfo.manufacturer = MANUFACTURER_SAMSUNG;
            } else if (nameLower.indexOf("pixel") >= 0 || nameLower.indexOf("google") >= 0) {
                deviceInfo.manufacturer = MANUFACTURER_GOOGLE;
            } else if (nameLower.indexOf("sony") >= 0 || nameLower.indexOf("wh-") >= 0 ||
                       nameLower.indexOf("wf-") >= 0) {
                deviceInfo.manufacturer = MANUFACTURER_SONY;
            } else if (nameLower.indexOf("huawei") >= 0 || nameLower.indexOf("honor") >= 0) {
                deviceInfo.manufacturer = MANUFACTURER_HUAWEI;
            } else if (nameLower.indexOf("xiaomi") >= 0 || nameLower.indexOf("redmi") >= 0 ||
                       nameLower.indexOf("mi band") >= 0 || nameLower.indexOf("poco") >= 0) {
                deviceInfo.manufacturer = MANUFACTURER_XIAOMI;
            }
        }

        // Add device to list (thread-safe)
        BLEScanner::addDevice(deviceInfo);
    }
};

// Initialize BLE Scanner
void BLEScanner::begin() {
    if (deviceMutex == nullptr) {
        deviceMutex = xSemaphoreCreateMutex();
    }
    
    BLEDevice::init("");
    pBLEScan = BLEDevice::getScan();
    pBLEScan->setAdvertisedDeviceCallbacks(new BLEScanCallbacks());
    pBLEScan->setActiveScan(true);
    pBLEScan->setInterval(100);
    pBLEScan->setWindow(99);
    
    Serial.println("[BLE] Scanner initialized");
}

// BLE Scan Task Function
void BLEScanner::bleScanTask(void* parameter) {
    BLEScanConfig* config = (BLEScanConfig*)parameter;
    
    Serial.println("[BLE] Scan task started on Core " + String(xPortGetCoreID()));
    
    while (true) {
        if (isScanning) {
            // Clear previous results
            clearDevices();
            
            Serial.println("[BLE] Starting scan...");
            BLEScanResults foundDevices = pBLEScan->start(config->scanDuration, false);
            
            Serial.printf("[BLE] Scan complete. Found %d devices\n", foundDevices.getCount());
            
            // Print devices found
            printDevices();
            
            pBLEScan->clearResults();
            
            // Wait before next scan
            vTaskDelay(pdMS_TO_TICKS(config->scanInterval));
        } else {
            vTaskDelay(pdMS_TO_TICKS(500));
        }
    }
}

// Start BLE Scan Task
void BLEScanner::startScanTask(int scanDuration, int scanInterval, int rssiThreshold) {
    static BLEScanConfig config;
    config.scanDuration = scanDuration;
    config.scanInterval = scanInterval;
    config.rssiThreshold = rssiThreshold;
    
    if (scanTaskHandle == nullptr) {
        xTaskCreatePinnedToCore(
            bleScanTask,        // Task function
            "BLEScanTask",      // Name
            4096 * 2,           // Stack size
            &config,            // Parameters
            1,                  // Priority
            &scanTaskHandle,    // Task handle
            0                   // Core 0
        );
    }
    
    // Don't start scanning automatically - wait for explicit call to resumeScanning()
    isScanning = false;
    Serial.println("[BLE] Scan task created (not scanning yet - call resumeScanning() to start)");
}

// Stop scanning
void BLEScanner::stopScanning() {
    isScanning = false;
    Serial.println("[BLE] Scanning stopped");
}

// Resume scanning
void BLEScanner::resumeScanning() {
    isScanning = true;
    Serial.println("[BLE] Scanning resumed");
}

// Add device to list (thread-safe)
void BLEScanner::addDevice(const BLEDeviceInfo& device) {
    if (xSemaphoreTake(deviceMutex, portMAX_DELAY) == pdTRUE) {
        // Check if device already exists (update if so)
        bool found = false;
        for (auto& d : scannedDevices) {
            if (d.macAddress == device.macAddress) {
                d = device;  // Update existing device
                found = true;
                break;
            }
        }
        if (!found) {
            scannedDevices.push_back(device);
        }
        xSemaphoreGive(deviceMutex);
    }
}

// Clear all devices
void BLEScanner::clearDevices() {
    if (xSemaphoreTake(deviceMutex, portMAX_DELAY) == pdTRUE) {
        scannedDevices.clear();
        xSemaphoreGive(deviceMutex);
    }
}

// Get all scanned devices
std::vector<BLEDeviceInfo> BLEScanner::getDevices() {
    std::vector<BLEDeviceInfo> devices;
    if (xSemaphoreTake(deviceMutex, portMAX_DELAY) == pdTRUE) {
        devices = scannedDevices;
        xSemaphoreGive(deviceMutex);
    }
    return devices;
}

// Get phones (iPhone, Android, etc.)
std::vector<BLEDeviceInfo> BLEScanner::getPhones() {
    std::vector<BLEDeviceInfo> phones;
    if (xSemaphoreTake(deviceMutex, portMAX_DELAY) == pdTRUE) {
        for (const auto& device : scannedDevices) {
            if (device.category == CATEGORY_PHONE) {
                phones.push_back(device);
            }
        }
        xSemaphoreGive(deviceMutex);
    }
    return phones;
}

// Get watches
std::vector<BLEDeviceInfo> BLEScanner::getWatches() {
    std::vector<BLEDeviceInfo> watches;
    if (xSemaphoreTake(deviceMutex, portMAX_DELAY) == pdTRUE) {
        for (const auto& device : scannedDevices) {
            if (device.category == CATEGORY_WATCH) {
                watches.push_back(device);
            }
        }
        xSemaphoreGive(deviceMutex);
    }
    return watches;
}

// Get headsets and earbuds
std::vector<BLEDeviceInfo> BLEScanner::getHeadsets() {
    std::vector<BLEDeviceInfo> headsets;
    if (xSemaphoreTake(deviceMutex, portMAX_DELAY) == pdTRUE) {
        for (const auto& device : scannedDevices) {
            if (device.category == CATEGORY_HEADSET || device.category == CATEGORY_EARBUDS) {
                headsets.push_back(device);
            }
        }
        xSemaphoreGive(deviceMutex);
    }
    return headsets;
}

// Get computers
std::vector<BLEDeviceInfo> BLEScanner::getComputers() {
    std::vector<BLEDeviceInfo> computers;
    if (xSemaphoreTake(deviceMutex, portMAX_DELAY) == pdTRUE) {
        for (const auto& device : scannedDevices) {
            if (device.category == CATEGORY_COMPUTER) {
                computers.push_back(device);
            }
        }
        xSemaphoreGive(deviceMutex);
    }
    return computers;
}

// Get devices by manufacturer
std::vector<BLEDeviceInfo> BLEScanner::getDevicesByManufacturer(DeviceManufacturer manufacturer) {
    std::vector<BLEDeviceInfo> devices;
    if (xSemaphoreTake(deviceMutex, portMAX_DELAY) == pdTRUE) {
        for (const auto& device : scannedDevices) {
            if (device.manufacturer == manufacturer) {
                devices.push_back(device);
            }
        }
        xSemaphoreGive(deviceMutex);
    }
    return devices;
}

// Get manufacturer name as string
String BLEScanner::getManufacturerName(DeviceManufacturer manufacturer) {
    switch (manufacturer) {
        case MANUFACTURER_APPLE: return "Apple";
        case MANUFACTURER_SAMSUNG: return "Samsung";
        case MANUFACTURER_GOOGLE: return "Google";
        case MANUFACTURER_MICROSOFT: return "Microsoft";
        case MANUFACTURER_SONY: return "Sony";
        case MANUFACTURER_HUAWEI: return "Huawei";
        case MANUFACTURER_XIAOMI: return "Xiaomi";
        case MANUFACTURER_OTHER: return "Other";
        default: return "Unknown";
    }
}

// Get category name as string
String BLEScanner::getCategoryName(DeviceCategory category) {
    switch (category) {
        case CATEGORY_PHONE: return "Phone";
        case CATEGORY_TABLET: return "Tablet";
        case CATEGORY_WATCH: return "Smart Watch";
        case CATEGORY_HEADSET: return "Headset";
        case CATEGORY_EARBUDS: return "Earbuds";
        case CATEGORY_COMPUTER: return "Computer";
        case CATEGORY_TRACKER: return "Tracker";
        case CATEGORY_OTHER: return "Other";
        default: return "Unknown";
    }
}

// Print all devices to Serial
void BLEScanner::printDevices() {
    auto devices = getDevices();
    
    if (devices.empty()) {
        Serial.println("[BLE] No devices found");
        return;
    }
    
    Serial.println("[BLE] ========== Devices Found ==========");
    for (const auto& device : devices) {
        Serial.printf("  MAC: %s\n", device.macAddress.c_str());
        Serial.printf("    Name: %s\n", device.name.length() > 0 ? device.name.c_str() : "N/A");
        Serial.printf("    Manufacturer: %s\n", getManufacturerName(device.manufacturer).c_str());
        Serial.printf("    Category: %s\n", getCategoryName(device.category).c_str());
        Serial.printf("    RSSI: %d dBm\n", device.rssi);
        Serial.println("  ------------------------------------");
    }
    Serial.println("[BLE] ====================================");
    
    // Summary
    auto phones = getPhones();
    auto watches = getWatches();
    auto headsets = getHeadsets();
    Serial.printf("[BLE] Summary: %d Phones, %d Watches, %d Headsets\n", 
        phones.size(), watches.size(), headsets.size());
}

// Get RSSI threshold
int BLEScanner::getRssiThreshold() {
    return bleSignalStrength;  // Default threshold
}