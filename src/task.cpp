#include "task.h"
#include "global_variable.h"

// Shared instances
Connectivity wifi;
TimeManager timeManager;

// Task parameters
static const char* _ssid = NULL;
static const char* _password = NULL;
static long _gmtOffset = 3600;

// WiFi & Time Task - runs on Core 1
void wifiTimeTask(void* parameter) {
    Serial.println("[Task] WiFi/Time task started on Core " + String(xPortGetCoreID()));
    
    // Initialize WiFi
    wifi.begin();
    wifi.enableAutoReconnect(true);
    
    // Connect to WiFi
    Serial.println("[Task] Connecting to WiFi...");
    if (wifi.connect(_ssid, _password, 15000)) {
        Serial.println("[Task] WiFi Connected! IP: " + wifi.getIP());
        
        // Sync time after WiFi connects
        timeManager.begin(_gmtOffset);
        if (timeManager.syncTime(10000)) {
            Serial.println("[Task] Time synced!");
            gTimeSynced = true;
        }
    } else {
        Serial.println("[Task] WiFi connection failed!");
    }
    
    // Main loop
    while (true) {
        // Handle WiFi reconnection
        wifi.loop();
        
        // Update global time every second
        static unsigned long lastUpdate = 0;
        if (gTimeSynced && millis() - lastUpdate > 1000) {
            timeManager.updateGlobalTime();
            lastUpdate = millis();
        }
        
        // Re-sync time if WiFi reconnects
        static bool wasConnected = false;
        if (wifi.isConnected() && !wasConnected && !gTimeSynced) {
            timeManager.begin(_gmtOffset);
            if (timeManager.syncTime(10000)) {
                gTimeSynced = true;
            }
        }
        // wasConnected = wifi.isConnected();
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void startWiFiTimeTask(const char* ssid, const char* password, long gmtOffset) {
    _ssid = ssid;
    _password = password;
    _gmtOffset = gmtOffset;
    
    xTaskCreatePinnedToCore(
        wifiTimeTask,       // Task function
        "WiFiTimeTask",     // Name
        4096*2,               // Stack size
        NULL,               // Parameters
        1,                  // Priority
        NULL,               // Task handle
        0                  // Core 1
    );
}
