
#include <Arduino.h>
#include "display.h"
#include "buzzer_alert.h"
#include "device_manager.h"
#include "UHFReader.h"
#include "task.h"
#include "global_variable.h"
#include "ble_scan.h"
#include "webserver.h"

// WiFi Credentials - Update these with your network details
const char* WIFI_SSID = "Temis Laptop";
const char* WIFI_PASSWORD = "Graceadelekee";

// Timezone offset in seconds (e.g., +1 hour = 3600, Nigeria/WAT = +1 = 3600)
signed int bleSignalStrength = -60;  // BLE RSSI threshold (default -60 dBm = ~2-3m)    
const long GMT_OFFSET = 3600;  // Adjust for your timezone

// Define Button Pins
// Using pins with internal pull-ups (GPIO 34-39 do NOT have pull-ups)


Glcd glcd(&u8g2); // GLCD screen Instance
Buzzer buzzerAlert;
UHFReader uhf(Serial2);
Flash flashMemory;


void setup()
{
    Serial.begin(115200);
    delay(1000);  // Wait for serial to be ready
    Serial.println("=== ESP32 Gadget Tracker Starting ===");
    Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
    
    Serial2.begin(115200, SERIAL_8N1, 16, 17);
    Serial.println("[1] Serial2 initialized");
    
    // Initialize Flash Memory
    flashMemory.begin();
    Serial.println("[2] Flash memory initialized");
    
    // Initialize Display
    glcd.begin();
    // glcd.intro();
    glcd.setBusClock(100000);
    glcd.intro();
    Serial.println("[3] Display initialized");
    
    buttonInit();
    Serial.println("[4] Buttons initialized");
    
    uhf.begin();
    uhf.setPower(POWER_26_0_DBM); // Set max power
    uhf.setRegion(REGION_US);
    Serial.println("[5] UHF reader initialized");

    // Initialize BLE Scanner and start scan task
    Serial.printf("Free Heap before BLE: %d bytes\n", ESP.getFreeHeap());
    BLEScanner::begin();
    Serial.println("[6] BLE Scanner initialized");
    BLEScanner::startScanTask(5, 2000, bleSignalStrength);  // 5s scan, 2s interval, bleSignalStrength RSSI threshold
    Serial.println("[7] BLE Scan task created");

    // Start WiFi and Time task on Core 1
    startWiFiTimeTask(WIFI_SSID, WIFI_PASSWORD, GMT_OFFSET);
    Serial.println("[8] WiFi/Time task started");

    // Web server will be started after WiFi connects (handled in connectivity.cpp)
    Serial.println("[9] Web server ready (starts when WiFi connects)");

    Serial.printf("Free Heap after init: %d bytes\n", ESP.getFreeHeap());
    Serial.println("Ready!");
    Serial.println("Commands: 's' = Single Read, 'm' = Start Multi Read, 'x' = Stop, 't' = Show Time, 'w' = WiFi Status");

    // Play Intro
    // glcd.intro();
}

void loop() {
    // WiFi and Time are now handled by FreeRTOS tasks on Core 1
    
    // Handle web server requests
    gadgetServer.handleClient();
  
    if(totalUserCount != flashMemory.getUserCount()){
totalUserCount = flashMemory.getUserCount();
    }

    // --- Button Handling ---
    navigation();

    delay(10); // Small delay to avoid busy looping
    
}