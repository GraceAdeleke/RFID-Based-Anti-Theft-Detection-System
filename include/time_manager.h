#ifndef TIME_MANAGER_H
#define TIME_MANAGER_H

#include <Arduino.h>
#include <time.h>

class TimeManager {
public:
    TimeManager();
    
    // Initialize NTP time sync
    // gmtOffset: Timezone offset in seconds (e.g., +1 hour = 3600)
    // daylightOffset: Daylight saving offset in seconds (usually 0 or 3600)
    void begin(long gmtOffset = 0, int daylightOffset = 0);
    
    // Sync time from NTP server (requires WiFi connection)
    bool syncTime(unsigned long timeoutMs = 10000);
    
    // Check if time is synced
    bool isSynced();
    
    // Update global time variables (call in loop)
    void updateGlobalTime();
    
    // Get current time components
    int getHour();       // 0-23
    int getHour12();     // 1-12
    int getMinute();     // 0-59
    int getSecond();     // 0-59
    int getDay();        // 1-31
    int getMonth();      // 1-12
    int getYear();       // e.g., 2025
    int getDayOfWeek();  // 0=Sunday, 6=Saturday
    
    // Get formatted strings
    String getTimeString();      // "14:30:25"
    String getTime12String();    // "02:30 PM"
    String getDateString();      // "29 Dec 2025"
    String getFullDateString();  // "Sunday, 29 December 2025"
    String getDayName();         // "Sunday"
    String getDayNameShort();    // "Sun"
    String getMonthName();       // "December"
    String getMonthNameShort();  // "Dec"
    
    // Get timestamp
    unsigned long getEpoch();
    
    // Set timezone
    void setTimezone(long gmtOffset, int daylightOffset = 0);

private:
    long _gmtOffset;
    int _daylightOffset;
    bool _synced;
    struct tm _timeInfo;
    
    bool updateTimeInfo();
    
    const char* _dayNames[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    const char* _dayNamesShort[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    const char* _monthNames[12] = {"January", "February", "March", "April", "May", "June", 
                                    "July", "August", "September", "October", "November", "December"};
    const char* _monthNamesShort[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", 
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
};

#endif
