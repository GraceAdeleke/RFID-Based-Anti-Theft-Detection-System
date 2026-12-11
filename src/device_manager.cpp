#include "device_manager.h"
#include "button_interrupt.h"
#include "buzzer_alert.h"
#include "display.h"
#include "UHFReader.h"
#include "ble_scan.h"
#include "webserver.h"
#include <vector>
#include <algorithm>

extern Glcd glcd; // GLCD screen Instance
extern Buzzer buzzerAlert;
extern UHFReader uhf; // UHF Reader Instance
extern Flash flashMemory;
extern GadgetWebServer gadgetServer;

// Menu State
int currentMenu = 1;   // 1: Scan, 2: Add, 3: View
int currentScreen = 0; // 0: Home Menu, 1: Scan, 2: Add, 3: View
int page = 0;
int maxPage = 4;
int totalUserCount = 0;      // Total number of users stored        
// Settings State
int settingSelection = 1;  // Current setting menu selection
bool editingBleRange = false;  // Whether we're adjusting BLE range
// signed int bleSignalStrength = -60;  // BLE RSSI threshold (default -60 dBm = ~2-3m)

#define BTN_UP_PIN 26
#define BTN_DOWN_PIN 32
#define BTN_ENTER_PIN 27
#define BTN_BACK_PIN 33
// Initialize Buttons
Button btnUp(BTN_UP_PIN);
Button btnDown(BTN_DOWN_PIN);
Button btnEnter(BTN_ENTER_PIN);
Button btnBack(BTN_BACK_PIN);

void buttonInit()
{
    // Initialize Buttons
    btnUp.begin();
    btnDown.begin();
    btnEnter.begin();
    btnBack.begin();
}
bool scanUserTask(String &epc, int &rssi)
{
    UHFTag tag;
    tag.valid = false;
    epc = "";
    rssi = 0;

    uhf.stopMultiRead(); // Ensure multi-read is stopped
    unsigned long startTime = millis();

    // Scan for 5 seconds
    while (millis() - startTime < 5000)
    {
        // Update scanning animation (non-blocking UI helper)
        glcd.displayScanningAnimation(32);

        // Single tag read
        tag = uhf.readSingleTag();
        if (tag.valid)
        {
            epc = tag.getEPC();
            rssi = tag.getRSSI();
            return true; // Found tag
        }

        // small pause between attempts
        delay(100);
    }

    // Timeout – no tag found
    return false;
}

void scanAccessoryTask()
{
    // Show scanning screen
    glcd.displayScanningAnimation(32);
    
    // Clear previous BLE scan results and start BLE scanning
    BLEScanner::clearDevices();
    BLEScanner::resumeScanning();  // Start BLE scan now
    
    // Use the readMultipleTags function to scan UHF for 5 seconds
    std::vector<UHFTag> uhfTags = uhf.readMultipleTags(5000);
    
    // Wait a bit more for BLE results to accumulate
    delay(500);
    
    // Stop BLE scanning after we're done
    BLEScanner::stopScanning();
    
    // Get BLE devices
    auto blePhones = BLEScanner::getPhones();
    auto bleWatches = BLEScanner::getWatches();
    auto bleHeadsets = BLEScanner::getHeadsets();
    auto bleComputers = BLEScanner::getComputers();
    auto allBleDevices = BLEScanner::getDevices();
    
    // Beep for each device found
    int totalDevices = uhfTags.size() + allBleDevices.size();
    for (int i = 0; i < min(totalDevices, 5); i++) {  // Max 5 beeps
        buzzerAlert.playButtonPress();
        delay(100);
    }
    
    // Print UHF tags to Serial
    Serial.println("========== Scanned Accessories ==========");
    Serial.println("--- UHF Tags ---");
    for (size_t i = 0; i < uhfTags.size(); i++) {
        Serial.print("  ");
        Serial.print(i + 1);
        Serial.print(". EPC: ");
        Serial.print(uhfTags[i].getEPC());
        Serial.print(" | RSSI: ");
        Serial.println(uhfTags[i].getRSSI());
    }
    Serial.printf("UHF Total: %d\n", uhfTags.size());
    
    // Print BLE devices to Serial
    Serial.println("\n--- BLE Devices ---");
    Serial.printf("  Phones: %d\n", blePhones.size());
    for (const auto& phone : blePhones) {
        Serial.printf("    - MAC: %s | %s | RSSI: %d | Name: %s\n",
            phone.macAddress.c_str(),
            BLEScanner::getManufacturerName(phone.manufacturer).c_str(),
            phone.rssi,
            phone.name.length() > 0 ? phone.name.c_str() : "N/A"
        );
    }
    
    Serial.printf("  Watches: %d\n", bleWatches.size());
    for (const auto& watch : bleWatches) {
        Serial.printf("    - MAC: %s | %s | RSSI: %d | Name: %s\n",
            watch.macAddress.c_str(),
            BLEScanner::getManufacturerName(watch.manufacturer).c_str(),
            watch.rssi,
            watch.name.length() > 0 ? watch.name.c_str() : "N/A"
        );
    }
    
    Serial.printf("  Headsets/Earbuds: %d\n", bleHeadsets.size());
    for (const auto& headset : bleHeadsets) {
        Serial.printf("    - MAC: %s | %s | %s | RSSI: %d | Name: %s\n",
            headset.macAddress.c_str(),
            BLEScanner::getManufacturerName(headset.manufacturer).c_str(),
            BLEScanner::getCategoryName(headset.category).c_str(),
            headset.rssi,
            headset.name.length() > 0 ? headset.name.c_str() : "N/A"
        );
    }
    
    Serial.printf("  Computers: %d\n", bleComputers.size());
    for (const auto& computer : bleComputers) {
        Serial.printf("    - MAC: %s | %s | RSSI: %d | Name: %s\n",
            computer.macAddress.c_str(),
            BLEScanner::getManufacturerName(computer.manufacturer).c_str(),
            computer.rssi,
            computer.name.length() > 0 ? computer.name.c_str() : "N/A"
        );
    }
    
    Serial.printf("BLE Total: %d (Phones: %d, Watches: %d, Headsets: %d, Computers: %d)\n", 
        allBleDevices.size(), blePhones.size(), bleWatches.size(), bleHeadsets.size(), bleComputers.size());
    Serial.println("==========================================");

    // Display categorized result on screen
    int otherCount = bleHeadsets.size();  // Headsets/Earbuds go to "other"
    glcd.drawCategorizedScanResult(
        uhfTags.size(), 
        blePhones.size(), 
        bleWatches.size(), 
        bleComputers.size(), 
        otherCount
    );
    delay(2000);
}

// ============ User Management State Variables ============
std::vector<String> userList;
int userListIndex = 0;
int viewUserPage = 0;  // 0: list, 1: detail, 2: confirm delete
UserData currentViewUser;
CompareResult lastCompareResult;
int compareResultPage = 0;  // Page for compare result navigation

// ============ Helper: Scan all accessories and return as StoredAccessory list ============
std::vector<StoredAccessory> scanAllAccessories() {
    std::vector<StoredAccessory> accessories;
    
    // Show scanning animation
    glcd.displayScanningAnimation(32);
    
    // Clear and start BLE scanning
    BLEScanner::clearDevices();
    BLEScanner::resumeScanning();
    
    // Scan UHF tags for 5 seconds
    std::vector<UHFTag> uhfTags = uhf.readMultipleTags(5000);
    
    // Wait for BLE results
    delay(500);
    BLEScanner::stopScanning();
    
    // Add UHF tags
    for (size_t i = 0; i < uhfTags.size(); i++) {
        StoredAccessory acc;
        acc.id = uhfTags[i].getEPC();
        acc.type = "UHF";
        acc.name = "";
        acc.manufacturer = "";
        accessories.push_back(acc);
    }
    
    // Add BLE devices
    auto bleDevices = BLEScanner::getDevices();
    for (const auto& device : bleDevices) {
        StoredAccessory acc;
        acc.id = device.macAddress;
        acc.type = BLEScanner::getCategoryName(device.category);
        acc.name = device.name;
        acc.manufacturer = BLEScanner::getManufacturerName(device.manufacturer);
        accessories.push_back(acc);
    }
    
    Serial.printf("[DeviceManager] Scanned %d UHF + %d BLE = %d accessories\n", 
        uhfTags.size(), bleDevices.size(), accessories.size());
    
    return accessories;
}

// ============ Add User Flow ============
// Returns true if user was added successfully
// If fromWeb=true, updates gadgetServer scan status for real-time feedback
bool addUserFlow(bool fromWeb, const String& userName) {
    String userTagId;
    int rssi;
    
    // Step 1: Scan user tag
    Serial.println("[AddUser] Step 1: Scanning user tag...");
    glcd.displayScanUser("add");
    
    if (fromWeb) {
        gadgetServer.setScanState(SCAN_WAITING_USER, "Waiting for user tag scan...");
    }
    
    if (!scanUserTask(userTagId, rssi)) {
        Serial.println("[AddUser] No user tag found");
        glcd.notification2("No Tag","Found", "error");
        if (fromWeb) {
            gadgetServer.setScanState(SCAN_COMPLETE, "No tag found - scan cancelled");
        }
        delay(2000);
        return false;
    }
    
    Serial.printf("[AddUser] User tag found: %s\n", userTagId.c_str());
    
    if (fromWeb) {
        gadgetServer.setScannedUserTag(userTagId);
        gadgetServer.setScanState(SCAN_WAITING_ACCESSORIES, "User tag scanned! Scanning accessories...");
    }
    
    // Check if user already exists
    if (flashMemory.userExists(userTagId)) {
        Serial.println("[AddUser] User already exists!");
        glcd.notification2("User Already", "Exists!", "error");
        if (fromWeb) {
            gadgetServer.setScanState(SCAN_COMPLETE, "User already exists!");
        }
        delay(2000);
        return false;
    }
    
    // Show success for user tag
    glcd.drawScanResult(true, userTagId, rssi);
    buzzerAlert.playSuccess();
    delay(1500);
    
    // Step 2: Scan accessories
    Serial.println("[AddUser] Step 2: Scanning accessories...");
   glcd.displayScanAccessories();
    delay(1000);
    
    std::vector<StoredAccessory> accessories = scanAllAccessories();
    
    // Update web scan status with each accessory found
    if (fromWeb) {
        for (const auto& acc : accessories) {
            gadgetServer.addScannedAccessory(acc.id, acc.type, acc.name);
        }
    }
    
    if (accessories.size() == 0) {
        Serial.println("[AddUser] No accessories found");
        glcd.notification2("No Items", "Found", "error");
        if (fromWeb) {
            gadgetServer.setScanState(SCAN_COMPLETE, "No accessories found - user not saved");
        }
        delay(2000);
        return false;
    }
    
    // Show count
    glcd.drawAccessoryScanResult(accessories.size());
    buzzerAlert.playSuccess();
    delay(1500);
    
    // Step 3: Save user data
    Serial.println("[AddUser] Step 3: Saving user data...");
    UserData user;
    user.userTagId = userTagId;
    user.userName = userName;  // Set optional username (empty if not provided)
    user.accessories = accessories;
    
    if (flashMemory.saveUser(user)) {
        Serial.println("[AddUser] User saved locally!");
        
        // Data is now available via local web server
        if (wifiConnected) {
            Serial.println("[AddUser] Data available at web dashboard");
            glcd.notification2("User", "Added!", "success");
        } else {
            Serial.println("[AddUser] User saved (WiFi not connected)");
            glcd.notification2("User", "Added!", "success");
        }
        
        if (fromWeb) {
            gadgetServer.setScanState(SCAN_COMPLETE, "User added successfully!");
        }
        
        buzzerAlert.playSuccess();
        delay(2000);
        return true;
    } else {
        Serial.println("[AddUser] Failed to save user");
        glcd.notification2("Save", "Failed!", "error");
        if (fromWeb) {
            gadgetServer.setScanState(SCAN_COMPLETE, "Failed to save user");
        }
        delay(2000);
        return false;
    }
}

// ============ Scan User Flow ============
// Scans user, loads stored data, scans accessories, compares
CompareResult scanUserFlow() {
    CompareResult emptyResult;
    emptyResult.allMatched = false;
    emptyResult.totalStored = 0;
    emptyResult.totalScanned = 0;
    
    String userTagId;
    int rssi;
    
    // Step 1: Scan user tag
    Serial.println("[ScanUser] Step 1: Scanning user tag...");
    glcd.displayScanUser();
    
    if (!scanUserTask(userTagId, rssi)) {
        Serial.println("[ScanUser] No user tag found");
        glcd.notification2("No Tag", "Found", "error");
        delay(2000);
        return emptyResult;
    }
    
    Serial.printf("[ScanUser] User tag found: %s\n", userTagId.c_str());
    
    // Step 2: Check if user exists
    if (!flashMemory.userExists(userTagId)) {
        Serial.println("[ScanUser] User not registered!");
        glcd.notification2("Not", "Registered", "error");
        delay(2000);
        return emptyResult;
    }
    
    // Load user data
    UserData storedUser = flashMemory.loadUser(userTagId);
    glcd.drawScanResult(true, userTagId, rssi);
    buzzerAlert.playSuccess();
    delay(1000);
    
    // Step 3: Scan accessories
    Serial.println("[ScanUser] Step 3: Scanning accessories...");
    glcd.displayScanAccessories();
    delay(500);
    
    std::vector<StoredAccessory> scannedAccessories = scanAllAccessories();
    
    // Step 4: Compare
    Serial.println("[ScanUser] Step 4: Comparing accessories...");
    CompareResult result = flashMemory.compareAccessories(storedUser, scannedAccessories);
    lastCompareResult = result;
    
    // Print comparison results
    Serial.println("========== Comparison Results ==========");
    Serial.printf("Stored: %d, Scanned: %d\n", result.totalStored, result.totalScanned);
    Serial.printf("Matched: %d, Missing: %d, Extra: %d\n", 
        result.matched.size(), result.missing.size(), result.extra.size());
    
    if (result.missing.size() > 0) {
        Serial.println("--- MISSING Items ---");
        for (const auto& item : result.missing) {
            Serial.printf("  - %s (%s) %s\n", item.id.c_str(), item.type.c_str(), item.name.c_str());
        }
    }
    
    if (result.extra.size() > 0) {
        Serial.println("--- EXTRA Items ---");
        for (const auto& item : result.extra) {
            Serial.printf("  - %s (%s) %s\n", item.id.c_str(), item.type.c_str(), item.name.c_str());
        }
    }
    Serial.println("=========================================");
    
    // Play sound based on result
    if (result.allMatched) {
        buzzerAlert.playSuccess();
    } else {
        buzzerAlert.playWarning();
    }
    
    // Reset compare result page and return (navigation will handle display)
    compareResultPage = 0;
    
    return result;
}

// ============ Scan User Flow (Web Version) ============
// Same as scanUserFlow but updates gadgetServer for real-time web feedback
void scanUserFlowWeb() {
    String userTagId;
    int rssi;
    
    // Step 1: Scan user tag
    Serial.println("[ScanUserWeb] Step 1: Scanning user tag...");
    glcd.displayScanUser();
    gadgetServer.setScanState(SCAN_WAITING_USER, "Waiting for user tag...");
    
    if (!scanUserTask(userTagId, rssi)) {
        Serial.println("[ScanUserWeb] No user tag found");
        glcd.notification2("No Tag", "Found", "error");
        gadgetServer.setScanState(SCAN_COMPLETE, "No tag found");
        gadgetServer.setCompareResult(false, 0, 0, 0, 0, 0);
        delay(2000);
        return;
    }
    
    Serial.printf("[ScanUserWeb] User tag found: %s\n", userTagId.c_str());
    gadgetServer.setScannedUserTag(userTagId);
    
    // Step 2: Check if user exists
    if (!flashMemory.userExists(userTagId)) {
        Serial.println("[ScanUserWeb] User not registered!");
        glcd.notification2("Not", "Registered", "error");
        gadgetServer.setScanState(SCAN_COMPLETE, "User not registered");
        gadgetServer.setCompareResult(false, 0, 0, 0, 0, 0);
        delay(2000);
        return;
    }
    
    // Load user data
    UserData storedUser = flashMemory.loadUser(userTagId);
    glcd.drawScanResult(true, userTagId, rssi);
    buzzerAlert.playSuccess();
    gadgetServer.setScanState(SCAN_WAITING_ACCESSORIES, "User found! Scanning accessories...");
    delay(1000);
    
    // Step 3: Scan accessories
    Serial.println("[ScanUserWeb] Step 3: Scanning accessories...");
    glcd.displayScanAccessories();
    delay(500);
    
    std::vector<StoredAccessory> scannedAccessories = scanAllAccessories();
    
    // Step 4: Compare
    Serial.println("[ScanUserWeb] Step 4: Comparing accessories...");
    CompareResult result = flashMemory.compareAccessories(storedUser, scannedAccessories);
    lastCompareResult = result;
    
    // Send results to web
    gadgetServer.setCompareResult(
        result.allMatched,
        result.totalStored,
        result.totalScanned,
        result.matched.size(),
        result.missing.size(),
        result.extra.size()
    );
    
    // Build status message
    String statusMsg;
    if (result.allMatched) {
        statusMsg = "All accessories matched!";
        buzzerAlert.playSuccess();
    } else {
        statusMsg = String(result.missing.size()) + " missing, " + String(result.extra.size()) + " extra";
        buzzerAlert.playWarning();
    }
    
    gadgetServer.setScanState(SCAN_COMPLETE, statusMsg);
    
    // Print to serial
    Serial.println("========== Web Comparison Results ==========");
    Serial.printf("Matched: %d, Missing: %d, Extra: %d\n", 
        result.matched.size(), result.missing.size(), result.extra.size());
    
    // Reset compare result page for display
    compareResultPage = 0;
}

// ============ View User Flow ============
// Returns true if users exist, false if no users found
bool viewUserFlow() {
    // Load user list
    userList = flashMemory.listUsers();
    userListIndex = 0;
    viewUserPage = 0;
    
    Serial.printf("[ViewUser] Loaded %d users\n", userList.size());
    
    if (userList.size() == 0) {
        glcd.notification2("No", "Users", "info");
        delay(2000);
        return false;
    }
    
    return true;
}

// ============ Delete User Flow ============
void deleteUserFlow(const String& userTagId) {
    if (flashMemory.deleteUser(userTagId)) {
        // User deleted from local storage
        Serial.println("[DeleteUser] User deleted locally");
        
        glcd.notification2("User", "Deleted!", "success");
        buzzerAlert.playSuccess();
    } else {
        glcd.notification2("Delete", "Failed", "error");
    }
    delay(1500);
    
    // Refresh user list
    userList = flashMemory.listUsers();
    userListIndex = 0;
    viewUserPage = 0;
}







void navigation()
{
    // Check for web-initiated action requests
    if (gadgetServer.isWebActionRequested()) {
        WebAction action = gadgetServer.getWebAction();
        gadgetServer.clearWebActionRequest();
        
        if (action == ACTION_ADD_USER) {
            Serial.println("[Web] Add User requested from web interface");
            String webUserName = gadgetServer.getWebScanUserName();
            addUserFlow(true, webUserName);
        } else if (action == ACTION_SCAN_USER) {
            Serial.println("[Web] Scan User requested from web interface");
            scanUserFlowWeb();
        }
        
        // Refresh display after web action
        page = 1;
    }
    
    // UP Button
    if (btnUp.checkPress())
    {
        buzzerAlert.playButtonPress();
        if (page == 1)  // Main menu
        {
            currentMenu--;
            if (currentMenu < 1)
                currentMenu = maxPage;
        }
        else if (page == 4)  // View Users list
        {
            if (userList.size() > 0) {
                userListIndex--;
                if (userListIndex < 0)
                    userListIndex = userList.size() - 1;
            }
        }
        else if (page == 5)  // Settings menu
        {
            settingSelection--;
            if (settingSelection < 1) settingSelection = 3;
        }
        else if (page == 6)  // BLE Range adjustment page
        {
            bleSignalStrength += 5;
            if (bleSignalStrength > -40) bleSignalStrength = -40;
        }
        else if (page == 9)  // Compare result page - previous page
        {
            if (compareResultPage > 0) {
                compareResultPage--;
            }
        }
    }

    // DOWN Button
    if (btnDown.checkPress())
    {
        buzzerAlert.playButtonPress();
        if (page == 1)  // Main menu
        {
            currentMenu++;
            if (currentMenu > maxPage)
                currentMenu = 1;
        }
        else if (page == 4)  // View Users list
        {
            if (userList.size() > 0) {
                userListIndex++;
                if (userListIndex >= userList.size())
                    userListIndex = 0;
            }
        }
        else if (page == 5)  // Settings menu
        {
            settingSelection++;
            if (settingSelection > 3) settingSelection = 1;
        }
        else if (page == 6)  // BLE Range adjustment page
        {
            bleSignalStrength -= 5;
            if (bleSignalStrength < -100) bleSignalStrength = -100;
        }
        else if (page == 9)  // Compare result page - next page
        {
            int totalPages = 1;
            if (lastCompareResult.missing.size() > 0) totalPages++;
            if (lastCompareResult.extra.size() > 0) totalPages++;
            if (compareResultPage < totalPages - 1) {
                compareResultPage++;
            }
        }
    }

    // ENTER Button
    if (btnEnter.checkPress())
    {
        buzzerAlert.playButtonPress();
        
        if (page == 0)  // Home screen -> Menu
        {
            page = 1;
        }
        else if (page == 1)  // Main menu selections
        {
            if (currentMenu == 1)  // Scan User
            {
                CompareResult result = scanUserFlow();  // Run scan user flow
                if (result.totalStored > 0 || result.totalScanned > 0) {
                    compareResultPage = 0;
                    page = 9;  // Go to compare result page
                } else {
                    page = 1;  // Return to menu if no results
                }
            }
            else if (currentMenu == 2)  // Add User
            {
                addUserFlow(false, "");  // Run add user flow (from device, no web)
                page = 1;  // Return to menu after
            }
            else if (currentMenu == 3)  // View User
            {
                if (viewUserFlow()) {  // Initialize user list, go to page 4 if users exist
                    page = 4;  // Go to view users page
                }
                // If no users, stay on menu (viewUserFlow shows notification)
            }
            else if (currentMenu == 4)  // Settings
            {
                page = 5;
                settingSelection = 1;
            }
        }
        else if (page == 4)  // View Users list - select user
        {
            if (userList.size() > 0 && userListIndex < userList.size()) {
                currentViewUser = flashMemory.loadUser(userList[userListIndex]);
                viewUserPage = 1;  // Go to detail view
                page = 7;  // User detail page
            }
        }
        else if (page == 7)  // User detail - delete option
        {
            viewUserPage = 2;  // Go to confirm delete
            page = 8;
        }
        else if (page == 8)  // Confirm delete - YES
        {
            deleteUserFlow(currentViewUser.userTagId);
            page = 4;  // Return to user list
        }
        else if (page == 5)  // Settings menu
        {
            if (settingSelection == 1)  // BLE Range
            {
                page = 6;
                editingBleRange = true;
            }
        }
        else if (page == 6)  // BLE Range - save
        {
            flashMemory.NVS_writeString("bleRssi", String(bleSignalStrength));
            buzzerAlert.playSuccess();
            editingBleRange = false;
            page = 5;
        }
    }

    // BACK Button
    if (btnBack.checkPress())
    {
        buzzerAlert.playButtonPress();
        
        if (page == 6)  // BLE Range - cancel
        {
            editingBleRange = false;
            page = 5;
        }
        else if (page == 8)  // Confirm delete - NO
        {
            page = 7;  // Back to user detail
        }
        else if (page == 7)  // User detail - back to list
        {
            page = 4;
        }
        else if (page == 4 || page == 5)  // View users or Settings - back to menu
        {
            page = 1;
        }
        else if (page == 9)  // Compare result - back to menu
        {
            page = 1;
        }
        else if (page == 1)  // Menu - back to home
        {
            page = 0;
            currentMenu = 1;
        }
        else if (page > 0)
        {
            page = 1;
        }
    }

    // Update display based on page
    if (page == 4) {
        glcd.displayViewUsers();
    } else if (page == 7) {
        glcd.displayUserDetail();
    } else if (page == 8) {
        glcd.displayConfirmDelete();
    } else if (page == 9) {
        glcd.displayCompareResult(compareResultPage);
    } else {
        glcd.home(page);
    }

    delay(1);
}