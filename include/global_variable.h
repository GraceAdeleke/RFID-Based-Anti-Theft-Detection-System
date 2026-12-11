#ifndef GLOBAL_VARIABLE_H
#define GLOBAL_VARIABLE_H


extern int page;
extern int currentMenu;

// Global Time Variables
extern int gHour;        // 0-23
extern int gHour12;      // 1-12
extern int gMinute;      // 0-59
extern int gSecond;      // 0-59
extern int gDay;         // 1-31
extern int gMonth;       // 1-12
extern int gYear;        // e.g., 2025
extern int gDayOfWeek;   // 0=Sunday, 6=Saturday
extern String gDayName;  // "Sunday"
extern String gMonthName;// "December"
extern String gTimeStr;  // "14:30:25"
extern String gTime12Str;// "02:30 PM"
extern String gDateStr;  // "29 Dec 2025"
extern bool gTimeSynced; // true if time is synced
extern bool wifiConnected; // true if WiFi is connected

// BLE Settings
extern signed int bleSignalStrength; // BLE RSSI threshold (e.g., -55 = close, -75 = far)

// Settings State
extern int settingSelection;    // Current setting menu selection
extern bool editingBleRange;    // Whether we're adjusting BLE range
extern int totalUserCount;      // Total number of users stored 

#endif
