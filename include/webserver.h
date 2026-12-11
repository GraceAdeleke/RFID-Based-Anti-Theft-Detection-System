#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiServer.h>
#include <WebSocketsServer.h>
#include <vector>

// Scan state for real-time updates
enum ScanState {
    SCAN_IDLE,
    SCAN_WAITING_USER,
    SCAN_WAITING_ACCESSORIES,
    SCAN_COMPLETE
};

// Web action type
enum WebAction {
    ACTION_NONE,
    ACTION_ADD_USER,
    ACTION_SCAN_USER
};

class GadgetWebServer {
public:
    GadgetWebServer();
    
    void begin();
    void handleClient();  // Call in loop
    
    String getIPAddress();
    bool isRunning();
    
    // Scan state management
    void setScanState(ScanState state, const String& message = "");
    void setScannedUserTag(const String& tag);
    void addScannedAccessory(const String& id, const String& type, const String& name);
    void clearScanData();
    ScanState getScanState();
    
    // Web action management
    bool isWebActionRequested();
    void clearWebActionRequest();
    WebAction getWebAction();
    String getWebScanUserName();
    
    // Compare results for scan user
    void setCompareResult(bool allMatched, int totalStored, int totalScanned, 
                          int matchedCount, int missingCount, int extraCount);
    
    // Broadcast to all WebSocket clients
    void broadcastScanStatus();

private:
    WiFiServer _httpServer;
    WebSocketsServer _wsServer;
    bool _running;
    
    // State
    ScanState _scanState;
    String _scanMessage;
    String _scannedUserTag;
    String _webScanUserName;
    WebAction _webAction;
    bool _webActionRequested;
    
    // Compare results
    bool _compareAllMatched;
    int _compareTotalStored;
    int _compareTotalScanned;
    int _compareMatchedCount;
    int _compareMissingCount;
    int _compareExtraCount;
    
    struct ScannedItem {
        String id;
        String type;
        String name;
    };
    std::vector<ScannedItem> _scannedAccessories;
    
    // HTTP handling
    void handleHttpClient(WiFiClient& client);
    String getPostBody(WiFiClient& client, int contentLength);
    
    // Response builders
    String getIndexHTML();
    String getUsersJSON();
    String getAccessoriesJSON(const String& userTagId);
    String getScanStatusJSON();

public:
    // WebSocket event handler (public for callback wrapper)
    void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);
};

extern GadgetWebServer gadgetServer;

#endif
