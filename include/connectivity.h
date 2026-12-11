#ifndef CONNECTIVITY_H
#define CONNECTIVITY_H

#include <Arduino.h>
#include <WiFi.h>

// WiFi connection status
enum WiFiStatus {
    WIFI_STATUS_DISCONNECTED,
    WIFI_STATUS_CONNECTING,
    WIFI_STATUS_CONNECTED,
    WIFI_STATUS_FAILED
};

class Connectivity {
public:
    Connectivity();
    
    // Initialize WiFi
    void begin();
    
    // Connect to WiFi network
    bool connect(const char* ssid, const char* password, unsigned long timeoutMs = 10000);
    
    // Disconnect from WiFi
    void disconnect();
    
    // Check connection status
    bool isConnected();
    WiFiStatus getStatus();
    
    // Get network info
    String getSSID();
    String getIP();
    int getRSSI();
    
    // Reconnect if disconnected
    bool reconnect();
    
    // Set credentials for auto-reconnect
    void setCredentials(const char* ssid, const char* password);
    
    // Auto-reconnect handler (call in loop)
    void loop();
    
    // Enable/disable auto-reconnect
    void enableAutoReconnect(bool enable);
    bool isAutoReconnectEnabled();

private:
    String _ssid;
    String _password;
    WiFiStatus _status;
    bool _autoReconnect;
    unsigned long _lastReconnectAttempt;
    unsigned long _reconnectInterval;
};

#endif
