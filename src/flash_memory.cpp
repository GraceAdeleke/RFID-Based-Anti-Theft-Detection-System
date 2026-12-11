#include "flash_memory.h"
#include "global_variable.h"


Flash::Flash() {}

void Flash::begin()
{

    if (!SPIFFS.begin(FORMAT_SPIFFS_IF_FAILED))
    {
        Serial.println("SPIFFS Mount Failed");
        //     return;
    }
    preferences.begin("setting", false); // Use "storage" namespace
    // Serial.println("NVS Initialized");
    if (NVS_readString("bleRssi") == "")
    {
        NVS_writeString("bleRssi", "-70");
    }
    // if (NVS_ReadString("old_firmware") == "")
    // {
    //     NVS_WriteString("old_firmware", "1.0");
    // }
    // if (NVS_ReadString("new_firmware") == "")
    // {
    //     NVS_WriteString("new_firmware", "1.0");
    // }
    defaultData();
    listDir(SPIFFS, "/", 0);
}

void Flash::defaultData()
{
bleSignalStrength = NVS_readString("bleRssi").toInt();

}

String Flash::readFile(fs::FS &fs, const char *path)
{
    // Serial.printf("Reading file: %s\r\n", path);

    File file = fs.open(path, "r");
    if (!file || file.isDirectory())
    {
        Serial.println("- failed to open file for reading");
        return "";
    }

    size_t fileSize = file.size();
    if (fileSize == 0)
    {
        Serial.println("- file is empty");
        file.close();
        return "";
    }

    String content;
    while (file.available())
    {
        content += (char)file.read();
    }

    file.close();
    return content;
}

void Flash::listDir(fs::FS &fs, const char *dirname, uint8_t levels)
{
    Serial.printf("Listing directory: %s\r\n", dirname);

    File root = fs.open(dirname);
    if (!root)
    {
        Serial.println("- failed to open directory");
        return;
    }
    if (!root.isDirectory())
    {
        Serial.println(" - not a directory");
        return;
    }

    File file = root.openNextFile();
    while (file)
    {
        if (file.isDirectory())
        {
            Serial.print("  DIR : ");
            Serial.println(file.name());
            if (levels)
            {
                listDir(fs, file.path(), levels - 1);
            }
        }
        else
        {
            Serial.print("  FILE: ");
            Serial.print(file.name());
            Serial.print("\tSIZE: ");
            Serial.println(file.size());
        }
        file = root.openNextFile();
    }
}

void Flash::writeFile(fs::FS &fs, const char *path, const char *message)
{
    Serial.printf("Writing file: %s\r\n", path);

    File file = fs.open(path, FILE_WRITE);
    if (!file)
    {
        Serial.println("- failed to open file for writing");
        return;
    }
    if (file.write((const uint8_t *)message, strlen(message)))
    {
        Serial.println("- file written");
    }
    else
    {
        Serial.println("- write failed");
    }
    file.close();
}

void Flash::appendFile(fs::FS &fs, const char *path, const char *message)
{
    Serial.printf("Appending to file: %s\r\n", path);

    File file = fs.open(path, FILE_APPEND);
    if (!file)
    {
        Serial.println("- failed to open file for appending");
        return;
    }
    if (file.write((const uint8_t *)message, strlen(message)))
    {
        Serial.println("- message appended");
    }
    else
    {
        Serial.println("- append failed");
    }
    file.close();
}

void Flash::deleteFile(fs::FS &fs, String path)
{
    Serial.printf("Deleting file: %s\r\n", path);
    if (fs.remove(path))
    {
        Serial.println("- file deleted");
    }
    else
    {
        Serial.println("- delete failed");
    }
}

void Flash::formatFlash()
{
    bool formatted = SPIFFS.format();

    if (formatted)
    {
        Serial.println("\n\nSuccess formatting");
        // ESP.restart();
    }
    else
    {
        Serial.println("\n\nError formatting");
    }
}

const char *Flash::formatFloatToString(float value)
{
    char *buffer = (char *)malloc(20 * sizeof(char)); // Dynamically allocate memory for the buffer
    if (buffer)
    {
        sprintf(buffer, "%.2f", value); // Format float to string with 2 decimal places
    }
    return buffer; // Return the allocated buffer
}

// ==== NVS Functions ====
void Flash::NVS_writeString(const char *key, const String &value)
{
    preferences.putString(key, value);
    Serial.println("Data Written to NVS: " + String(key) + " = " + value);
}

String Flash::NVS_readString(const char *key, const String &defaultValue)
{
    String value = preferences.getString(key, defaultValue);
    // Serial.println("Read from NVS: " + String(key) + " = " + value);
    return value;
}

void Flash::NVS_removeKey(const char *key)
{
    preferences.remove(key);
    Serial.println("Key Removed from NVS: " + String(key));
}

void Flash::NVS_clear()
{
    preferences.clear();
    Serial.println("NVS Cleared");
}

void Flash::NVS_close()
{
    preferences.end();
    Serial.println("NVS Closed");
}

// ============ User Data Management ============

// Get file path for a user
String Flash::getUserFilePath(const String& userTagId) {
    // Clean the tag ID (remove special characters, keep alphanumeric)
    String cleanId = "";
    for (int i = 0; i < userTagId.length() && i < 20; i++) {
        char c = userTagId.charAt(i);
        if (isAlphaNumeric(c)) {
            cleanId += c;
        }
    }
    return "/user_" + cleanId + ".txt";
}

// Serialize user data to string format
// Format: userTagId;userName|accessory1_id,type,name,manufacturer|accessory2_id,type,name,manufacturer|...
String Flash::serializeUserData(const UserData& user) {
    String data = user.userTagId + ";" + user.userName;
    
    for (const auto& acc : user.accessories) {
        data += "|";
        data += acc.id + "," + acc.type + "," + acc.name + "," + acc.manufacturer;
    }
    
    return data;
}

// Deserialize string to user data
UserData Flash::deserializeUserData(const String& data) {
    UserData user;
    user.userTagId = "";
    user.userName = "";
    
    if (data.length() == 0) {
        return user;
    }
    
    int startIdx = 0;
    int pipeIdx = data.indexOf('|');
    
    // First part is user tag ID and optional userName (separated by ;)
    String userPart;
    if (pipeIdx == -1) {
        userPart = data;
    } else {
        userPart = data.substring(0, pipeIdx);
    }
    
    // Parse userTagId and userName
    int semiIdx = userPart.indexOf(';');
    if (semiIdx == -1) {
        user.userTagId = userPart;
    } else {
        user.userTagId = userPart.substring(0, semiIdx);
        user.userName = userPart.substring(semiIdx + 1);
    }
    
    if (pipeIdx == -1) {
        return user;
    }
    
    startIdx = pipeIdx + 1;
    
    // Parse accessories
    while (startIdx < data.length()) {
        pipeIdx = data.indexOf('|', startIdx);
        String accStr;
        
        if (pipeIdx == -1) {
            accStr = data.substring(startIdx);
            startIdx = data.length();
        } else {
            accStr = data.substring(startIdx, pipeIdx);
            startIdx = pipeIdx + 1;
        }
        
        // Parse accessory: id,type,name,manufacturer
        int comma1 = accStr.indexOf(',');
        int comma2 = accStr.indexOf(',', comma1 + 1);
        int comma3 = accStr.indexOf(',', comma2 + 1);
        
        if (comma1 > 0 && comma2 > comma1) {
            StoredAccessory acc;
            acc.id = accStr.substring(0, comma1);
            acc.type = accStr.substring(comma1 + 1, comma2);
            if (comma3 > comma2) {
                acc.name = accStr.substring(comma2 + 1, comma3);
                acc.manufacturer = accStr.substring(comma3 + 1);
            } else {
                acc.name = accStr.substring(comma2 + 1);
                acc.manufacturer = "";
            }
            user.accessories.push_back(acc);
        }
    }
    
    return user;
}

// Save user to SPIFFS
bool Flash::saveUser(const UserData& user) {
    if (user.userTagId.length() == 0) {
        Serial.println("[Flash] Cannot save user: empty tag ID");
        return false;
    }
    
    String path = getUserFilePath(user.userTagId);
    String data = serializeUserData(user);
    
    Serial.printf("[Flash] Saving user to: %s\n", path.c_str());
    Serial.printf("[Flash] Data: %s\n", data.c_str());
    
    writeFile(SPIFFS, path.c_str(), data.c_str());
    
    // Verify write
    String verify = readFile(SPIFFS, path.c_str());
    if (verify == data) {
        Serial.println("[Flash] User saved successfully");
        invalidateUserCache();  // Force reload on next listUsers()
        return true;
    } else {
        Serial.println("[Flash] User save verification failed");
        return false;
    }
}

// Load user from SPIFFS
UserData Flash::loadUser(const String& userTagId) {
    String path = getUserFilePath(userTagId);
    Serial.printf("[Flash] Loading user from: %s\n", path.c_str());
    
    String data = readFile(SPIFFS, path.c_str());
    
    if (data.length() == 0) {
        Serial.println("[Flash] User not found or empty file");
        UserData empty;
        return empty;
    }
    
    return deserializeUserData(data);
}

// Check if user exists
bool Flash::userExists(const String& userTagId) {
    String path = getUserFilePath(userTagId);
    File file = SPIFFS.open(path, "r");
    if (file) {
        bool exists = file.size() > 0;
        file.close();
        return exists;
    }
    return false;
}

// Delete user
bool Flash::deleteUser(const String& userTagId) {
    String path = getUserFilePath(userTagId);
    Serial.printf("[Flash] Deleting user: %s\n", path.c_str());
    
    if (SPIFFS.remove(path)) {
        Serial.println("[Flash] User deleted successfully");
        invalidateUserCache();  // Force reload on next listUsers()
        return true;
    }
    Serial.println("[Flash] Failed to delete user");
    return false;
}

// Update user name
bool Flash::updateUserName(const String& userTagId, const String& userName) {
    UserData user = loadUser(userTagId);
    if (user.userTagId.length() == 0) {
        return false;
    }
    user.userName = userName;
    return saveUser(user);
}

// List all users (with caching)
std::vector<String> Flash::listUsers() {
    // Return cached list if valid
    if (_userCacheValid) {
        return _cachedUsers;
    }
    
    Serial.println("[Flash] Loading users from storage...");
    _cachedUsers.clear();
    
    File root = SPIFFS.open("/");
    if (!root || !root.isDirectory()) {
        _userCacheValid = true;
        return _cachedUsers;
    }
    
    File file = root.openNextFile();
    while (file) {
        String filename = String(file.name());
        
        // Check if it's a user file (file.name() may or may not include leading /)
        if ((filename.startsWith("user_") || filename.startsWith("/user_")) && filename.endsWith(".txt")) {
            // Ensure path has leading / for readFile
            String filePath = filename.startsWith("/") ? filename : "/" + filename;
            String content = readFile(SPIFFS, filePath.c_str());
            UserData user = deserializeUserData(content);
            if (user.userTagId.length() > 0) {
                _cachedUsers.push_back(user.userTagId);
            }
        }
        file = root.openNextFile();
    }
    
    _userCacheValid = true;
    Serial.printf("[Flash] Found %d users\n", _cachedUsers.size());
    return _cachedUsers;
}

// Invalidate cache to force reload on next listUsers()
void Flash::invalidateUserCache() {
    _userCacheValid = false;
}

// Get user count
int Flash::getUserCount() {
    return listUsers().size();
}

// Compare scanned accessories with stored
CompareResult Flash::compareAccessories(const UserData& stored, const std::vector<StoredAccessory>& scanned) {
    CompareResult result;
    result.totalStored = stored.accessories.size();
    result.totalScanned = scanned.size();
    result.allMatched = true;
    
    // Track which scanned items have been matched
    std::vector<bool> scannedMatched(scanned.size(), false);
    
    // Check each stored accessory
    for (const auto& storedAcc : stored.accessories) {
        bool found = false;
        
        for (size_t i = 0; i < scanned.size(); i++) {
            // Match by ID (case insensitive)
            String storedId = storedAcc.id;
            String scannedId = scanned[i].id;
            storedId.toLowerCase();
            scannedId.toLowerCase();
            
            if (storedId == scannedId) {
                result.matched.push_back(storedAcc);
                scannedMatched[i] = true;
                found = true;
                break;
            }
        }
        
        if (!found) {
            result.missing.push_back(storedAcc);
            result.allMatched = false;
        }
    }
    
    // Find extra scanned items not in stored
    for (size_t i = 0; i < scanned.size(); i++) {
        if (!scannedMatched[i]) {
            result.extra.push_back(scanned[i]);
        }
    }
    
    Serial.printf("[Flash] Compare: %d matched, %d missing, %d extra\n", 
        result.matched.size(), result.missing.size(), result.extra.size());
    
    return result;
}
