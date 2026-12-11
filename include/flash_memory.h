#ifndef FLASH_MEMORY_H
#define FLASH_MEMORY_H
#include <Arduino.h>
#include "FS.h"
#include "SPIFFS.h"
#include <vector>

#include <Preferences.h>
#define FORMAT_SPIFFS_IF_FAILED true

// Accessory structure for storing device info
struct StoredAccessory {
    String id;          // UHF EPC or BLE MAC
    String type;        // "UHF", "Phone", "Watch", "Headset", "Computer", "Earbuds", "Other"
    String name;        // Device name (for BLE devices)
    String manufacturer; // Device manufacturer (Apple, Samsung, etc.)
};

// User data structure
struct UserData {
    String userTagId;                       // User's UHF tag EPC
    String userName;                        // Optional user name
    std::vector<StoredAccessory> accessories;  // List of accessories
};

// Comparison result structure
struct CompareResult {
    std::vector<StoredAccessory> matched;    // Accessories found and matched
    std::vector<StoredAccessory> missing;    // Accessories in file but not scanned
    std::vector<StoredAccessory> extra;      // Accessories scanned but not in file
    int totalStored;
    int totalScanned;
    bool allMatched;
};

class Flash
{

public:
    Flash();
    void begin();
    void listDir(fs::FS &fs, const char *dirname, uint8_t levels);
    String readFile(fs::FS &fs, const char *path);
    void writeFile(fs::FS &fs, const char *path, const char *message);
    void appendFile(fs::FS &fs, const char *path, const char *message);
    void deleteFile(fs::FS &fs, String path);
    void formatFlash();
    const char* formatFloatToString(float value);

    // User Data Management
    bool saveUser(const UserData& user);
    UserData loadUser(const String& userTagId);
    bool userExists(const String& userTagId);
    bool deleteUser(const String& userTagId);
    bool updateUserName(const String& userTagId, const String& userName);
    std::vector<String> listUsers();
    int getUserCount();
    void invalidateUserCache();  // Call to force reload on next listUsers()
    
    // Comparison
    CompareResult compareAccessories(const UserData& stored, const std::vector<StoredAccessory>& scanned);

    // NVS Functions
    void NVS_writeString(const char *key, const String &value);
    String NVS_readString(const char *key, const String &defaultValue = "");
    void NVS_removeKey(const char *key);
    void NVS_clear();
    void NVS_close();
    
private:
    Preferences preferences;
    std::vector<String> _cachedUsers;  // Cached user list
    bool _userCacheValid = false;       // Cache validity flag
    void defaultData();
    String getUserFilePath(const String& userTagId);
    String serializeUserData(const UserData& user);
    UserData deserializeUserData(const String& data);
};

#endif
