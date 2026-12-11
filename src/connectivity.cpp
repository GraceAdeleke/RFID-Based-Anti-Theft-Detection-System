#include "connectivity.h"
#include "global_variable.h"
#include "webserver.h"

bool wifiConnected = false;
Connectivity::Connectivity() {
    _status = WIFI_STATUS_DISCONNECTED;
    _ssid = "";
    _password = "";
    _autoReconnect = true;
    _lastReconnectAttempt = 0;
    _reconnectInterval = 10000; // 10 seconds between reconnect attempts
}

void Connectivity::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);
    Serial.println("[WiFi] Initialized");
}

bool Connectivity::connect(const char* ssid, const char* password, unsigned long timeoutMs) {
    _ssid = ssid;
    _password = password;
    _status = WIFI_STATUS_CONNECTING;
    
    Serial.print("[WiFi] Connecting to ");
    Serial.println(ssid);
    
    WiFi.begin(ssid, password);
    
    unsigned long startTime = millis();
    
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - startTime > timeoutMs) {
            Serial.println("\n[WiFi] Connection timeout!");
            _status = WIFI_STATUS_FAILED;
            return false;
        }
        delay(500);
        Serial.print(".");
    }
    
    Serial.println();
    Serial.println("[WiFi] Connected!");
    Serial.print("[WiFi] IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("[WiFi] Signal Strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    
    // Start web server after WiFi connects
    gadgetServer.begin();
    
    _status = WIFI_STATUS_CONNECTED;
    return true;
}

void Connectivity::disconnect() {
    WiFi.disconnect();
    _status = WIFI_STATUS_DISCONNECTED;
    Serial.println("[WiFi] Disconnected");
    wifiConnected = false;
}

bool Connectivity::isConnected() {
    bool connected = (WiFi.status() == WL_CONNECTED);
    _status = connected ? WIFI_STATUS_CONNECTED : WIFI_STATUS_DISCONNECTED;
    wifiConnected = true;
    return connected;
}

WiFiStatus Connectivity::getStatus() {
    // Update status based on actual WiFi state
    if (WiFi.status() == WL_CONNECTED) {
        _status = WIFI_STATUS_CONNECTED;
    } else if (_status == WIFI_STATUS_CONNECTED) {
        _status = WIFI_STATUS_DISCONNECTED;
    }
    return _status;
}

String Connectivity::getSSID() {
    return WiFi.SSID();
}

String Connectivity::getIP() {
    return WiFi.localIP().toString();
}

int Connectivity::getRSSI() {
    return WiFi.RSSI();
}

bool Connectivity::reconnect() {
     wifiConnected = false;
    if (_ssid.length() == 0) {
        Serial.println("[WiFi] No credentials saved for reconnect");
        return false;
    }
    
    Serial.println("[WiFi] Attempting reconnect...");
   
    return connect(_ssid.c_str(), _password.c_str());
}

void Connectivity::setCredentials(const char* ssid, const char* password) {
    _ssid = ssid;
    _password = password;
}

void Connectivity::loop() {
    // Auto-reconnect logic
    if (_autoReconnect && _ssid.length() > 0) {
        if (WiFi.status() != WL_CONNECTED) {
            _status = WIFI_STATUS_DISCONNECTED;
            
            // Check if enough time has passed since last attempt
            if (millis() - _lastReconnectAttempt > _reconnectInterval) {
                _lastReconnectAttempt = millis();
                Serial.println("[WiFi] Connection lost, attempting reconnect...");
                
                WiFi.disconnect();
                delay(100);
                WiFi.begin(_ssid.c_str(), _password.c_str());
                
                // Non-blocking wait (just start the connection)
                _status = WIFI_STATUS_CONNECTING;
            }
        } else {
            if (_status != WIFI_STATUS_CONNECTED) {
                Serial.println("[WiFi] Reconnected!");
                Serial.print("[WiFi] IP: ");
                Serial.println(WiFi.localIP());
            }
            _status = WIFI_STATUS_CONNECTED;
        }
    }
}

void Connectivity::enableAutoReconnect(bool enable) {
    _autoReconnect = enable;
    Serial.print("[WiFi] Auto-reconnect ");
    Serial.println(enable ? "enabled" : "disabled");
}

bool Connectivity::isAutoReconnectEnabled() {
    return _autoReconnect;
}
