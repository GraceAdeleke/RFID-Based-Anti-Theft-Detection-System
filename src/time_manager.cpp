#include "time_manager.h"
#include "global_variable.h"
#include <time.h>

// NTP Servers
const char* ntpServer1 = "pool.ntp.org";
const char* ntpServer2 = "time.nist.gov";
const char* ntpServer3 = "time.google.com";

// Define global time variables
int gHour = 0;
int gHour12 = 12;
int gMinute = 0;
int gSecond = 0;
int gDay = 1;
int gMonth = 1;
int gYear = 2025;
int gDayOfWeek = 0;
String gDayName = "-----";
String gMonthName = "January";
String gTimeStr = "00:00:00";
String gTime12Str = "12:00 AM";
String gDateStr = "01 Jan 2025";
bool gTimeSynced = false;

TimeManager::TimeManager() {
    _gmtOffset = 0;
    _daylightOffset = 0;
    _synced = false;
}

void TimeManager::begin(long gmtOffset, int daylightOffset) {
    _gmtOffset = gmtOffset;
    _daylightOffset = daylightOffset;
    
    // Configure NTP
    configTime(_gmtOffset, _daylightOffset, ntpServer1, ntpServer2, ntpServer3);
    
    Serial.println("[Time] NTP configured");
    Serial.print("[Time] GMT Offset: ");
    Serial.print(_gmtOffset / 3600);
    Serial.println(" hours");
}

bool TimeManager::syncTime(unsigned long timeoutMs) {
    Serial.println("[Time] Syncing with NTP server...");
    
    unsigned long startTime = millis();
    
    while (!updateTimeInfo()) {
        if (millis() - startTime > timeoutMs) {
            Serial.println("[Time] Sync timeout!");
            _synced = false;
            return false;
        }
        delay(500);
        Serial.print(".");
    }
    
    Serial.println();
    Serial.println("[Time] Time synced successfully!");
    Serial.print("[Time] Current time: ");
    Serial.print(getTimeString());
    Serial.print(" ");
    Serial.println(getDateString());
    
    _synced = true;
    return true;
}

bool TimeManager::isSynced() {
    return _synced && updateTimeInfo();
}

bool TimeManager::updateTimeInfo() {
    if (!getLocalTime(&_timeInfo)) {
        return false;
    }
    return _timeInfo.tm_year > (2020 - 1900); // Check if year is valid (after 2020)
}

int TimeManager::getHour() {
    updateTimeInfo();
    return _timeInfo.tm_hour;
}

int TimeManager::getHour12() {
    int hour = getHour();
    if (hour == 0) return 12;
    if (hour > 12) return hour - 12;
    return hour;
}

int TimeManager::getMinute() {
    updateTimeInfo();
    return _timeInfo.tm_min;
}

int TimeManager::getSecond() {
    updateTimeInfo();
    return _timeInfo.tm_sec;
}

int TimeManager::getDay() {
    updateTimeInfo();
    return _timeInfo.tm_mday;
}

int TimeManager::getMonth() {
    updateTimeInfo();
    return _timeInfo.tm_mon + 1; // tm_mon is 0-11
}

int TimeManager::getYear() {
    updateTimeInfo();
    return _timeInfo.tm_year + 1900; // tm_year is years since 1900
}

int TimeManager::getDayOfWeek() {
    updateTimeInfo();
    return _timeInfo.tm_wday; // 0=Sunday
}

String TimeManager::getTimeString() {
    updateTimeInfo();
    char buffer[16];
    sprintf(buffer, "%02d:%02d:%02d", _timeInfo.tm_hour, _timeInfo.tm_min, _timeInfo.tm_sec);
    return String(buffer);
}

String TimeManager::getTime12String() {
    updateTimeInfo();
    char buffer[16];
    int hour = _timeInfo.tm_hour;
    const char* ampm = (hour >= 12) ? "PM" : "AM";
    
    if (hour == 0) hour = 12;
    else if (hour > 12) hour -= 12;
    
    sprintf(buffer, "%02d:%02d %s", hour, _timeInfo.tm_min, ampm);
    return String(buffer);
}

String TimeManager::getDateString() {
    updateTimeInfo();
    char buffer[32];
    sprintf(buffer, "%02d %s %d", 
            _timeInfo.tm_mday, 
            _monthNamesShort[_timeInfo.tm_mon], 
            _timeInfo.tm_year + 1900);
    return String(buffer);
}

String TimeManager::getFullDateString() {
    updateTimeInfo();
    char buffer[64];
    sprintf(buffer, "%s, %02d %s %d", 
            _dayNames[_timeInfo.tm_wday],
            _timeInfo.tm_mday, 
            _monthNames[_timeInfo.tm_mon], 
            _timeInfo.tm_year + 1900);
    return String(buffer);
}

String TimeManager::getDayName() {
    updateTimeInfo();
    return String(_dayNames[_timeInfo.tm_wday]);
}

String TimeManager::getDayNameShort() {
    updateTimeInfo();
    return String(_dayNamesShort[_timeInfo.tm_wday]);
}

String TimeManager::getMonthName() {
    updateTimeInfo();
    return String(_monthNames[_timeInfo.tm_mon]);
}

String TimeManager::getMonthNameShort() {
    updateTimeInfo();
    return String(_monthNamesShort[_timeInfo.tm_mon]);
}

unsigned long TimeManager::getEpoch() {
    updateTimeInfo();
    time_t now;
    time(&now);
    return (unsigned long)now;
}

void TimeManager::setTimezone(long gmtOffset, int daylightOffset) {
    _gmtOffset = gmtOffset;
    _daylightOffset = daylightOffset;
    configTime(_gmtOffset, _daylightOffset, ntpServer1, ntpServer2, ntpServer3);
    Serial.print("[Time] Timezone updated to GMT");
    if (_gmtOffset >= 0) Serial.print("+");
    Serial.println(_gmtOffset / 3600);
}

void TimeManager::updateGlobalTime() {
    if (!updateTimeInfo()) return;
    
    // Update all global time variables
    gHour = _timeInfo.tm_hour;
    gMinute = _timeInfo.tm_min;
    gSecond = _timeInfo.tm_sec;
    gDay = _timeInfo.tm_mday;
    gMonth = _timeInfo.tm_mon + 1;
    gYear = _timeInfo.tm_year + 1900;
    gDayOfWeek = _timeInfo.tm_wday;
    
    // Hour12
    gHour12 = gHour;
    if (gHour12 == 0) gHour12 = 12;
    else if (gHour12 > 12) gHour12 -= 12;
    
    // Day and Month names
    gDayName = String(_dayNamesShort[_timeInfo.tm_wday]);
    gMonthName = String(_monthNames[_timeInfo.tm_mon]);
    
    // Formatted strings
    char buffer[32];
    sprintf(buffer, "%02d:%02d:%02d", gHour, gMinute, gSecond);
    gTimeStr = String(buffer);
    
    const char* ampm = (gHour >= 12) ? "PM" : "AM";
    sprintf(buffer, "%02d:%02d %s", gHour12, gMinute, ampm);
    gTime12Str = String(buffer);
    
    sprintf(buffer, "%02d %s %d", gDay, _monthNamesShort[_timeInfo.tm_mon], gYear);
    gDateStr = String(buffer);
    
    gTimeSynced = _synced;
}
