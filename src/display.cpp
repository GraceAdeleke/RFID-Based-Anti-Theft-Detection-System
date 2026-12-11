#include "display.h"
#include "icon.h"
#include "buzzer_alert.h"
#include "UHFReader.h"
#include "device_manager.h"
#include "connectivity.h"
#include "global_variable.h"
#include "webserver.h"
#include <vector>
extern Connectivity wifi;

// #include "flash_memory.h"

// / ********* GLCD DISplay PIN DECLARATION ************************************
// #define e 25
// #define rw 14
#define rs 5
// U8G2_ST7920_128X32_F_SW_SPI u8g2(U8G2_R0, /* E*/ e, /* R/W*/ rw, /* RS=*/rs, /* reset=*/U8X8_PIN_NONE);     // rs(cs--chip select--5), rw (sid-- mosi--23), e(sclk --- serial clock -- 18)
U8G2_ST7920_128X64_F_HW_SPI u8g2(U8G2_R1, /* CS=*/rs, U8X8_PIN_NONE);
bool notify = false;
long screenTime = 3000;
long currentScreenTime = 0;
// ***************************************************************************

Icon icon(u8g2);
extern Buzzer buzzerAlert;
extern UHFReader uhf;

// Constructor
Glcd::Glcd(U8G2 *display)
{
  this->display = display;
}

void Glcd::begin()
{

  display->begin();
}

void Glcd::setBusClock(double clock)
{
  display->setBusClock(clock);
}

void Glcd::clear()
{
  display->clearBuffer();
  display->sendBuffer();
}

// Implementation of the intro method
void Glcd::intro()
{
  int titleStart = 15;
  int lineSpace = 12;

  // 1. Show Title
  display->clearBuffer();
  display->setFont(u8g2_font_helvB08_tr);
  customCenter("Mobile", titleStart, 0, 63);
  customCenter("Device", titleStart + lineSpace, 0, 63);
  customCenter("Antitheft", titleStart + lineSpace * 2, 0, 63);
  customCenter("System", titleStart + lineSpace * 3, 0, 63);
  display->sendBuffer();

  delay(1000);

  // 2. Show "BY" (Appear)
  int byY = titleStart + lineSpace * 3 + 15; // ~66

  display->setFont(u8g2_font_5x7_tr);
  customCenter("BY", byY, 0, 63);
  display->sendBuffer();

  delay(500);

  // 3. Animate Name sliding up
  int nameStart = byY + 15; // ~81
  int nameSpace = 10;

  for (int i = 128; i >= nameStart; i -= 5)
  {
    display->clearBuffer();
    // Title
    display->setFont(u8g2_font_helvB08_tr);
    customCenter("Mobile", titleStart, 0, 63);
    customCenter("Device", titleStart + lineSpace, 0, 63);
    customCenter("Antitheft", titleStart + lineSpace * 2, 0, 63);
    customCenter("System", titleStart + lineSpace * 3, 0, 63);

    // BY
    display->setFont(u8g2_font_5x7_tr);
    customCenter("BY", byY, 0, 63);

    // Name
    display->setFont(u8g2_font_helvB08_tr);
    customCenter("Adeleke", i, 0, 63);
    customCenter("Grace", i + nameSpace, 0, 63);
    customCenter("Temiloluwa", i + nameSpace * 2, 0, 63);

    display->setFont(u8g2_font_profont10_tr);
    customCenter("20CK027586", i + nameSpace * 3 + 2, 0, 63);

    display->sendBuffer();
  }
  buzzerAlert.playIntro();
  delay(3000);
  display->clearBuffer();
}
// ***************************************************************

// ******** HOME METHOD *************************************************
void Glcd::home(int page)
{
  display->clearBuffer();
  // display->setFont(u8g2_font_5x7_mf);
  display->setFont(u8g2_font_profont10_tr);
  icon.displayNetwork("wifi", wifi.isConnected());
  icon.displayBluetooth(true);
  display->setFont(u8g2_font_4x6_mf);
   display->drawStr(35,11, String(bleSignalStrength).c_str());

  //  Serial.println("wifi connection state: "+ String());
  display->drawHLine(0, 0, 64);
  display->drawVLine(0, 0, 128);
  display->drawVLine(63, 0, 128);

  display->drawHLine(0, 14, 64);

  display->drawHLine(0, 119, 22);
  display->drawHLine(22 + 20, 119, 22);
  display->drawCircle(32, 119, 10, U8G2_DRAW_UPPER_RIGHT | U8G2_DRAW_UPPER_LEFT);

  // customCenter("Menu", 126, 2, 20);

  if (page == 1)
  {

    displayMenu(currentMenu);
    u8g2.setFont(u8g2_font_siji_t_6x10);
    u8g2.drawGlyph(26, 122, 57841);
    display->setFont(u8g2_font_4x6_mf);
    display->drawStr(2, 126, "Enter");
    display->drawStr(46, 126, "Back");
    // customCenter("Select", 126, 2, 20);
  }
  else if (page == 2)
  {
    displayScanUser();
  }
  else if (page == 5)
  {
    // Settings menu
    extern int settingSelection;
    displaySetting(settingSelection);
    u8g2.setFont(u8g2_font_siji_t_6x10);
    u8g2.drawGlyph(26, 122, 57841);
    display->setFont(u8g2_font_4x6_mf);
    display->drawStr(2, 126, "Enter");
    display->drawStr(46, 126, "Back");
  }
  else if (page == 6)
  {
    // BLE Range adjustment screen (handled separately)
    extern bool editingBleRange;
    displayBLERangeSetting(editingBleRange);
    return;  // displayBLERangeSetting handles its own sendBuffer
  }
  else
  {
    displayHome();
    u8g2.setFont(u8g2_font_siji_t_6x10);
    u8g2.drawGlyph(26, 122, 57840);

    display->setFont(u8g2_font_4x6_mf);
    display->drawStr(2, 126, "Menu");
    // customCenter("Menu", 126, 2, 20);
  }

  display->setDrawColor(1); // Restore default
  display->sendBuffer();
}

// *****************************************************************************

void Glcd::displayMenu(int menu)
{
  // display->clearBuffer();
  display->setFont(u8g2_font_4x6_mr);
  // customCenter("Menu", 10, 0, 63);

  int yStart = 28;
  int h = 13;
  int spacing = 15;

  // Menu Options
  // 1. Scan User
  if (menu == 1)
  {
    display->drawBox(0, yStart - 10, 64, h);
    display->setDrawColor(0); // Invert text
  }
  else
  {
    display->setDrawColor(1);
  }
  display->drawStr(2, yStart, "1.Scan User ");

  // 2. Add User
  if (menu == 2)
  {
    display->setDrawColor(1); // Reset for box
    display->drawBox(0, yStart + spacing - 10, 64, h);
    display->setDrawColor(0);
  }
  else
  {
    display->setDrawColor(1);
  }
  display->drawStr(2, yStart + spacing, "2.Add User");

  // 3. View User
  if (menu == 3)
  {
    display->setDrawColor(1);
    display->drawBox(0, yStart + 2 * spacing - 10, 64, h);
    display->setDrawColor(0);
  }

  
  else
  {
    display->setDrawColor(1);
  }
  display->drawStr(2, yStart + 2 * spacing, "3.View User");

  // 4. Seeting
  if (menu == 4)
  {
    display->setDrawColor(1);
    display->drawBox(0, yStart + 3 * spacing - 10, 64, h);
    display->setDrawColor(0);
  }

  
  else
  {
    display->setDrawColor(1);
  }
  display->drawStr(2, yStart + 3 * spacing, "4.Setting");

  display->setDrawColor(1); // Restore default
  // display->sendBuffer();
}

void Glcd::displayHome()
{
  // Icon
  displayTime();
  u8g2.setFont(u8g2_font_siji_t_6x10);
  u8g2.drawGlyph(2, 68 + 22, 57460);

  display->setFont(u8g2_font_4x6_mf);
  display->setCursor(12, 68 + 22);
  display->print(String(" User: " + String(totalUserCount)).c_str());

  // IP Address below user count
  display->setCursor(2, 68 + 32);
  if (gadgetServer.isRunning()) {
    display->print((gadgetServer.getIPAddress()).c_str());
  } else {
    display->print("IP: ---.---.---.---");
  }
}

void Glcd::displayScanUser(const char* type)
{
  // Initial Scan User screen
  display->clearBuffer();
  if(strcmp(type, "scan") == 0)
  {
     display->setFont(u8g2_font_open_iconic_all_2x_t);
     display->drawGlyph(24,75, 207); // Plus icon
     display->setFont(u8g2_font_open_iconic_all_2x_t);
  display->drawGlyph(24, 30, 229); // Sun icon\  display->setFont(u8g2_font_nokiafc22_tf);
      display->setFont(u8g2_font_nokiafc22_tf);
  customCenter("Scan User", 45, 0, 63);
  customCenter("Tag", 55, 0, 63);


  }
  else if(strcmp(type, "add") == 0)
  {
    display->setFont(u8g2_font_open_iconic_all_2x_t);
    display->drawGlyph(24, 75, 234); // Plus icon
     display->setFont(u8g2_font_open_iconic_all_2x_t);
  display->drawGlyph(24, 30, 229); // Sun icon
    display->setFont(u8g2_font_nokiafc22_tf);
  customCenter("Scan User", 45, 0, 63);
  customCenter("Tag To ADD", 55, 0, 63);
  }

  display->sendBuffer();
  delay(2000);

  // // Perform user scan (returns EPC and RSSI)
  // String epc;
  // int rssi = 0;
  // bool found = scanUserTask(epc, rssi);

  // // Show result
  // drawScanResult(found, epc, rssi);
  // delay(1500);

  // if(found)
  // {
  //   // If user tag found, proceed to accessory scan
  //   display->clearBuffer();
  //   display->setFont(u8g2_font_open_iconic_all_2x_t);
  //   display->drawGlyph(24, 20, 229); // icon
  //   display->setFont(u8g2_font_nokiafc22_tf);
  //   customCenter("Scan User", 30, 0, 63);
  //   customCenter("Accessory", 40, 0, 63);
  //   display->sendBuffer();
  //   delay(800);

  //   scanAccessoryTask();
  }
  // else
  // {
  //   // No tag found
  //   // buzzerAlert.playWarning();
  //   //     display->clearBuffer();
  //   //     display->setFont(u8g2_font_5x7_tr);
  //   //     customCenter("NO Tag Found!", 30, 0, 63);
  //   //     display->sendBuffer();
  //   //     delay(2000);
  //   }

  // if (found)
  // {
  //   // If user tag found, proceed to accessory scan
  //   display->clearBuffer();
  //   display->setFont(u8g2_font_open_iconic_all_2x_t);
  //   display->drawGlyph(24, 20, 229); // icon
  //   display->setFont(u8g2_font_nokiafc22_tf);
  //   customCenter("Scan User", 30, 0, 63);
  //   customCenter("Accessory", 40, 0, 63);
  //   display->sendBuffer();
  //   delay(800);

  //   scanAccessoryTask();
  // }
  // else
  // {
  //   // No tag found
  //   buzzerAlert.playWarning();
  //       display->clearBuffer();
  //       display->setFont(u8g2_font_5x7_tr);
  //       customCenter("NO Tag Found!", 30, 0, 63);
  //       display->sendBuffer();
  //       delay(2000);
  //   }
// }

void Glcd::displayScanAccessories()
{
  display->clearBuffer();
    display->setFont(u8g2_font_open_iconic_all_2x_t);
    display->drawGlyph(24, 20, 229); // icon
    display->setFont(u8g2_font_nokiafc22_tf);
    customCenter("Scan User", 30, 0, 63);
    customCenter("Accessory", 40, 0, 63);
    display->sendBuffer();
    delay(800);
}

void Glcd::displaySetting(int selection){
  display->setFont(u8g2_font_4x6_mr);

  int yStart = 28;
  int h = 13;
  int spacing = 15;

  // Menu Options
  // 1. BLE Range
  if (selection == 1)
  {
    display->drawBox(0, yStart - 10, 64, h);
    display->setDrawColor(0); // Invert text
  }
  else
  {
    display->setDrawColor(1);
  }
  display->drawStr(2, yStart, "1.BLE Range");

  // 2. WiFi Settings
  if (selection == 2)
  {
    display->setDrawColor(1); // Reset for box
    display->drawBox(0, yStart + spacing - 10, 64, h);
    display->setDrawColor(0);
  }
  else
  {
    display->setDrawColor(1);
  }
  display->drawStr(2, yStart + spacing, "2.WiFi");

  // 3. About
  if (selection == 3)
  {
    display->setDrawColor(1);
    display->drawBox(0, yStart + 2 * spacing - 10, 64, h);
    display->setDrawColor(0);
  }
  else
  {
    display->setDrawColor(1);
  }
  display->drawStr(2, yStart + 2 * spacing, "3.About");

  display->setDrawColor(1); // Restore default
}

void Glcd::displayBLERangeSetting(bool editing)
{
  display->clearBuffer();
  
  // Header
  display->setFont(u8g2_font_5x7_tr);
  customCenter("BLE Range", 12, 0, 63);
  display->drawHLine(0, 14, 64);
  
  // Current value
  display->setFont(u8g2_font_helvB08_tr);
  String rssiStr = String(bleSignalStrength) + " dBm";
  customCenter(rssiStr.c_str(), 40, 0, 63);
  
  // Range description
  display->setFont(u8g2_font_4x6_mf);
  String rangeDesc;
  if (bleSignalStrength >= -50) {
    rangeDesc = "Very Close <1m";
  } else if (bleSignalStrength >= -55) {
    rangeDesc = "Close 1-2m";
  } else if (bleSignalStrength >= -60) {
    rangeDesc = "Near 2-3m";
  } else if (bleSignalStrength >= -70) {
    rangeDesc = "Medium 3-5m";
  } else if (bleSignalStrength >= -80) {
    rangeDesc = "Far 5-10m";
  } else {
    rangeDesc = "Very Far >10m";
  }
  customCenter(rangeDesc.c_str(), 55, 0, 63);
  
  // Instructions
  if (editing) {
    display->drawFrame(5, 26, 54, 20);  // Highlight box when editing
  }
  
  display->setFont(u8g2_font_4x6_mf);
  if (editing) {
    customCenter("UP/DOWN to adjust", 70, 0, 63);
    customCenter("ENTER to save", 80, 0, 63);
  } else {
    customCenter("ENTER to edit", 70, 0, 63);
    customCenter("BACK to return", 80, 0, 63);
  }
  
  // Visual bar
  int barWidth = map(abs(bleSignalStrength), 40, 100, 50, 5);
  barWidth = constrain(barWidth, 5, 50);
  display->drawFrame(7, 90, 50, 8);
  display->drawBox(7, 90, barWidth, 8);
  
  display->setFont(u8g2_font_4x6_mf);
  display->drawStr(2, 105, "Near");
  display->drawStr(44, 105, "Far");
  
  display->sendBuffer();
}


void Glcd::drawScanResult(bool found, String epc, int rssi)
{
  display->clearBuffer();
  if (found)
  {
    buzzerAlert.playSuccess();
     display->setFont(u8g2_font_open_iconic_all_2x_t);
    display->drawGlyph(24, 30, 120); // Sun icon
    display->setFont(u8g2_font_nokiafc22_tf);
    customCenter("Tag Found", 45, 0, 63);
    
  

    display->setFont(u8g2_font_4x6_mf);
    // Split EPC into 2 lines
    String line1 = epc.substring(0, 12);
    String line2 = epc.substring(12);

    customCenter(line1.c_str(), 55, 0, 63);
    customCenter(line2.c_str(), 65, 0, 63);

    // RSSI
    String rssiStr = "RSSI: " + String(rssi);
    customCenter(rssiStr.c_str(), 75, 0, 63);
  }
  else
  {
    // buzzerAlert.playWarning();
    // display->setFont(u8g2_font_open_iconic_all_2x_t);
    // display->drawGlyph(24, 30, 121); // Sun icon
    // display->setFont(u8g2_font_nokiafc22_tf);
    // customCenter("No Tag", 45, 0, 63);
    // customCenter("Found", 55, 0, 63);
    page = 1;
  }
  display->sendBuffer();
}

void Glcd::drawAccessoryScanResult(int count)
{
  display->clearBuffer();
  if (count > 0)
  {
    buzzerAlert.playSuccess();
    display->setFont(u8g2_font_5x7_tr);
    customCenter("Scan Complete", 20, 0, 63);

    display->setFont(u8g2_font_helvB10_tr);
    String countStr = String(count);
    customCenter(countStr.c_str(), 40, 0, 63);

    display->setFont(u8g2_font_4x6_mf);
    customCenter("Items Found", 55, 0, 63);
  }
  else
  {
    buzzerAlert.playWarning();
    display->setFont(u8g2_font_5x7_tr);
    customCenter("No Items", 30, 0, 63);
    customCenter("Found", 45, 0, 63);
  }
  display->sendBuffer();
}

// ============ Categorized Scan Result Display ============
void Glcd::drawCategorizedScanResult(int uhfCount, int phoneCount, int watchCount, int computerCount, int otherCount)
{
  int totalCount = uhfCount + phoneCount + watchCount + computerCount + otherCount;
  int bleCount = phoneCount + watchCount + computerCount + otherCount;
  
  display->clearBuffer();
  
  if (totalCount > 0) {
    buzzerAlert.playSuccess();
    
    // Header
    display->setFont(u8g2_font_5x7_tr);
    customCenter("Scan Complete", 12, 0, 63);
    display->drawHLine(0, 14, 64);
    
    display->setFont(u8g2_font_4x6_mr);
    int y = 26;
    int spacing = 10;
    
    // UHF section
    String uhfStr = "UHF Tags: " + String(uhfCount);
    display->drawStr(2, y, uhfStr.c_str());
    
    // BLE section header
    display->drawHLine(0, y + 2, 64);
    String bleStr = "BLE: " + String(bleCount);
    display->drawStr(2, y + spacing, bleStr.c_str());
    
    // BLE breakdown
    y = y + spacing * 2;
    if (phoneCount > 0) {
      String str = " Phone: " + String(phoneCount);
      display->drawStr(2, y, str.c_str());
      y += spacing;
    }
    if (watchCount > 0) {
      String str = " Watch: " + String(watchCount);
      display->drawStr(2, y, str.c_str());
      y += spacing;
    }
    if (computerCount > 0) {
      String str = " PC: " + String(computerCount);
      display->drawStr(2, y, str.c_str());
      y += spacing;
    }
    if (otherCount > 0) {
      String str = " Other: " + String(otherCount);
      display->drawStr(2, y, str.c_str());
      y += spacing;
    }
    
    // Total at bottom
    display->drawHLine(0, 90, 64);
    display->setFont(u8g2_font_5x7_tr);
    String totalStr = "Total: " + String(totalCount);
    customCenter(totalStr.c_str(), 102, 0, 63);
    
  } else {
    buzzerAlert.playWarning();
    display->setFont(u8g2_font_open_iconic_all_2x_t);
    display->drawGlyph(24, 30, 121); // X icon
    display->setFont(u8g2_font_nokiafc22_tf);
    customCenter("No Items", 45, 0, 63);
    customCenter("Found", 55, 0, 63);
  }
  
  display->sendBuffer();
}

// ============ Accessory Detail Display (for view user) ============
void Glcd::drawAccessoryDetail(int uhfCount, int phoneCount, int watchCount, int computerCount, int otherCount, 
                                const String& phoneManufacturer)
{
  display->clearBuffer();
  
  // Header
  display->setFont(u8g2_font_5x7_tr);
  customCenter("Accessories", 10, 0, 63);
  display->drawHLine(0, 12, 64);
  
  display->setFont(u8g2_font_4x6_mr);
  int y = 24;
  int spacing = 11;
  
  // UHF Tags
  String uhfStr = "UHF: " + String(uhfCount);
  display->drawStr(2, y, uhfStr.c_str());
  y += spacing;
  
  display->drawHLine(0, y - 4, 64);
  display->drawStr(2, y, "BLE Devices:");
  y += spacing;
  
  // Phone with manufacturer
  if (phoneCount > 0) {
    String str = " Phone(" + String(phoneCount) + ")";
    display->drawStr(2, y, str.c_str());
    y += spacing - 2;
    if (phoneManufacturer.length() > 0) {
      String mfr = "  " + phoneManufacturer;
      if (mfr.length() > 14) mfr = mfr.substring(0, 14);
      display->drawStr(2, y, mfr.c_str());
      y += spacing - 2;
    }
  }
  
  // Watch
  if (watchCount > 0) {
    String str = " Watch: " + String(watchCount);
    display->drawStr(2, y, str.c_str());
    y += spacing;
  }
  
  // Computer
  if (computerCount > 0) {
    String str = " PC: " + String(computerCount);
    display->drawStr(2, y, str.c_str());
    y += spacing;
  }
  
  // Other
  if (otherCount > 0) {
    String str = " Other: " + String(otherCount);
    display->drawStr(2, y, str.c_str());
  }
  
  display->sendBuffer();
}

void Glcd::displayScanningAnimation(int y)
{
  // Simple radar/scanning animation
  // Center: 32, y
  int cx = 32;
  int cy = y;

  for (int r = 2; r < 16; r += 2)
  {
    display->clearBuffer();

    // Draw static text
    display->setFont(u8g2_font_5x7_tr);
    customCenter("Scanning...", 60, 0, 63);
    // customCenter(status, 75, 0, 63);

    // Draw expanding circles
    display->drawCircle(cx, cy, r);
    if (r > 10)
      display->drawCircle(cx, cy, r - 8);
    if (r > 18)
      display->drawCircle(cx, cy, r - 16);

    // Draw center dot
    display->drawDisc(cx, cy, 2);

    display->sendBuffer();
    delay(50);
  }
}

// ============ Add User Display ============
void Glcd::displayAddUser()
{
  display->clearBuffer();
  display->setFont(u8g2_font_open_iconic_all_2x_t);
  display->drawGlyph(24, 25, 73); // Plus icon
  display->setFont(u8g2_font_nokiafc22_tf);
  customCenter("Add New", 40, 0, 63);
  customCenter("User", 52, 0, 63);
  display->setFont(u8g2_font_4x6_mf);
  customCenter("Scan tag to start", 70, 0, 63);
  display->sendBuffer();
}

// ============ View Users List ============
void Glcd::displayViewUsers()
{
  // userList and userListIndex are already declared extern in device_manager.h
  
  display->clearBuffer();
  
  // Header
  display->setFont(u8g2_font_5x7_tr);
  customCenter("Users", 10, 0, 63);
  display->drawHLine(0, 12, 64);
  
  if (userList.size() == 0) {
    display->setFont(u8g2_font_nokiafc22_tf);
    customCenter("No Users", 40, 0, 63);
    customCenter("Found", 52, 0, 63);
    display->sendBuffer();
    return;
  }
  
  // Show users (paginated, 4 per page)
  int startIdx = (userListIndex / 4) * 4;
  int yStart = 24;
  int spacing = 12;
  
  display->setFont(u8g2_font_4x6_mr);
  
  for (int i = 0; i < 4 && (startIdx + i) < userList.size(); i++) {
    int idx = startIdx + i;
    String tagId = userList[idx];
    
    // Truncate if too long
    if (tagId.length() > 14) {
      tagId = tagId.substring(0, 11) + "...";
    }
    
    // Highlight selected
    if (idx == userListIndex) {
      display->drawBox(0, yStart + i * spacing - 8, 64, 11);
      display->setDrawColor(0);
    } else {
      display->setDrawColor(1);
    }
    
    display->drawStr(2, yStart + i * spacing, tagId.c_str());
    display->setDrawColor(1);
  }
  
  // Page indicator
  display->setFont(u8g2_font_4x6_mf);
  String pageStr = String(userListIndex + 1) + "/" + String(userList.size());
  customCenter(pageStr.c_str(), 78, 0, 63);
  
  // Instructions
  display->drawStr(2, 90, "Enter");
  display->drawStr(40, 90, "Back");
  
  display->sendBuffer();
}

// ============ User Detail Display ============
void Glcd::displayUserDetail()
{
  extern UserData currentViewUser;
  
  display->clearBuffer();
  
  // Count accessories by type and collect phone manufacturers
  int uhfCount = 0, phoneCount = 0, watchCount = 0, computerCount = 0, otherCount = 0;
  std::vector<String> phoneManufacturerList;
  
  for (const auto& acc : currentViewUser.accessories) {
    if (acc.type == "UHF") {
      uhfCount++;
    } else if (acc.type == "Phone") {
      phoneCount++;
      // Collect manufacturers (allow duplicates to show count)
      if (acc.manufacturer.length() > 0) {
        phoneManufacturerList.push_back(acc.manufacturer);
      }
    } else if (acc.type == "Watch") {
      watchCount++;
    } else if (acc.type == "Computer") {
      computerCount++;
    } else {
      otherCount++;
    }
  }
  
  int bleCount = phoneCount + watchCount + computerCount + otherCount;
  int y = 8;
  
  // === UHF Row ===
  display->setFont(u8g2_font_4x6_mr);
  String uhfStr = "UHF : " + String(uhfCount);
  display->drawStr(2, y, uhfStr.c_str());
  y += 2;
  display->drawHLine(0, y, 64);  // Line under UHF
  y += 8;
  
  // === BLE Row ===
  String bleStr = "BLE : " + String(bleCount);
  display->drawStr(2, y, bleStr.c_str());
  y += 4;
  
  // === Table Header ===
  display->drawHLine(0, y, 64);
  y += 7;
  
  // Column headers: Phone | PC | Other
  display->setFont(u8g2_font_4x6_mr);
  display->drawStr(2, y, "Phone");
  display->drawStr(28, y, "PC");
  display->drawStr(46, y, "Other");
  
  // Vertical dividers for header
  display->drawVLine(25, y - 6, 8);
  display->drawVLine(43, y - 6, 8);
  
  y += 2;
  display->drawHLine(0, y, 64);  // Line under headers
  y += 8;
  
  // === Table Data Rows ===
  // Show phone manufacturers in left column, counts in other columns
  int tableStartY = y;
  int rowHeight = 8;
  int maxRows = 4;  // Max rows to show
  
  // Draw vertical dividers for data area
  int tableHeight = maxRows * rowHeight;
  display->drawVLine(25, tableStartY - 6, tableHeight);
  display->drawVLine(43, tableStartY - 6, tableHeight);
  
  // Phone manufacturers column (left)
  display->setFont(u8g2_font_4x6_mr);
  int phoneRow = 0;
  for (int i = 0; i < phoneManufacturerList.size() && phoneRow < maxRows; i++) {
    String mfr = phoneManufacturerList[i];
    if (mfr.length() > 6) mfr = mfr.substring(0, 6);  // Truncate
    display->drawStr(2, tableStartY + phoneRow * rowHeight, mfr.c_str());
    phoneRow++;
  }
  
  // PC count (middle column) - show count on first row
  if (computerCount > 0) {
    display->drawStr(28, tableStartY, String(computerCount).c_str());
  }
  
  // Other count (right column) - includes watch + other
  int otherTotal = watchCount + otherCount;
  if (otherTotal > 0) {
    display->drawStr(46, tableStartY, String(otherTotal).c_str());
  }
  
  // Move y to after table
  y = tableStartY + tableHeight - 4;
  
  // === Bottom Line ===
  display->drawHLine(0, y, 64);
  y += 8;
  
  // === Total Row ===
  display->setFont(u8g2_font_5x7_tr);
  String totalStr = "Total: " + String(currentViewUser.accessories.size());
  display->drawStr(2, y, totalStr.c_str());
  
  // === Options at bottom ===
  display->setFont(u8g2_font_4x6_mf);
  display->drawStr(2, 120, "Del");
  display->drawStr(45, 120, "Back");
  
  display->sendBuffer();
}

// ============ Confirm Delete Display ============
void Glcd::displayConfirmDelete()
{
  extern UserData currentViewUser;
  
  display->clearBuffer();
  
  display->setFont(u8g2_font_open_iconic_all_2x_t);
  display->drawGlyph(24, 25, 121); // Warning icon
  
  display->setFont(u8g2_font_5x7_tr);
  customCenter("Delete User?", 40, 0, 63);
  
  display->setFont(u8g2_font_4x6_mf);
  String tagId = currentViewUser.userTagId;
  if (tagId.length() > 14) {
    tagId = tagId.substring(0, 11) + "...";
  }
  customCenter(tagId.c_str(), 52, 0, 63);
  
  display->drawHLine(0, 60, 64);
  
  display->setFont(u8g2_font_4x6_mf);
  customCenter("ENTER=Yes  BACK=No", 75, 0, 63);
  
  display->sendBuffer();
}

// ============ Compare Result Display ============
// resultPage: 0=summary, 1+=item details
void Glcd::displayCompareResult(int resultPage)
{
  extern CompareResult lastCompareResult;
  
  display->clearBuffer();
  
  int missingCount = lastCompareResult.missing.size();
  int extraCount = lastCompareResult.extra.size();
  int totalPages = 1;  // Summary page
  if (missingCount > 0) totalPages++;
  if (extraCount > 0) totalPages++;
  
  if (resultPage == 0) {
    // ===== SUMMARY PAGE =====
    // Header with icon
    display->setFont(u8g2_font_open_iconic_all_2x_t);
    if (lastCompareResult.allMatched) {
      display->drawGlyph(24, 20, 120); // Check icon
    } else {
      display->drawGlyph(24, 20, 121); // X icon
    }
    
    display->setFont(u8g2_font_5x7_tr);
    if (lastCompareResult.allMatched) {
      customCenter("ALL MATCHED!", 35, 0, 63);
    } else {
      customCenter("MISMATCH!", 35, 0, 63);
    }
    display->drawHLine(0, 38, 64);
    
    display->setFont(u8g2_font_4x6_mr);
    int y = 48;
    int spacing = 10;
    
    // Stats in table format
    String line1 = "Stored:" + String(lastCompareResult.totalStored) + " Scan:" + String(lastCompareResult.totalScanned);
    display->drawStr(2, y, line1.c_str());
    y += spacing;
    
    // display->drawHLine(0, y - 4, 64);
    
    // Matched
    String matchedStr = "Matched: " + String(lastCompareResult.matched.size());
    display->drawStr(2, y, matchedStr.c_str());
    y += spacing;
    
    // Missing (highlighted if any)
    if (missingCount > 0) {
      display->drawBox(0, y - 7, 64, 10);
      display->setDrawColor(0);
    }
    String missingStr = "Missing: " + String(missingCount);
    display->drawStr(2, y, missingStr.c_str());
    display->setDrawColor(1);
    y += spacing;
    
    // Extra
    String extraStr = "Extra: " + String(extraCount);
    display->drawStr(2, y, extraStr.c_str());
    
    // Navigation hint
    display->drawHLine(0, 100, 64);
    display->setFont(u8g2_font_4x6_mf);
    if (missingCount > 0 || extraCount > 0) {
      customCenter("DOWN for details", 110, 0, 63);
    }
    customCenter("BACK to exit", 120, 0, 63);
    
  } else if (resultPage == 1 && missingCount > 0) {
    // ===== MISSING ITEMS PAGE =====
    display->setFont(u8g2_font_5x7_tr);
    customCenter("MISSING ITEMS", 10, 0, 63);
    display->drawHLine(0, 12, 64);
    
    display->setFont(u8g2_font_4x6_mr);
    int y = 22;
    int spacing = 12;
    int maxItems = 7;  // Max items per screen
    
    for (int i = 0; i < missingCount && i < maxItems; i++) {
      const auto& item = lastCompareResult.missing[i];
      
      // Type icon/label
      String typeStr;
      if (item.type == "UHF") {
        typeStr = "[U]";
      } else if (item.type == "Phone") {
        typeStr = "[P]";
      } else if (item.type == "Computer") {
        typeStr = "[C]";
      } else if (item.type == "Watch") {
        typeStr = "[W]";
      } else {
        typeStr = "[?]";
      }
      
      // Truncate ID
      String idStr = item.id;
      if (idStr.length() > 10) {
        idStr = idStr.substring(0, 4) + ".." + idStr.substring(idStr.length() - 4);
      }
      
      String line = typeStr + " " + idStr;
      display->drawStr(2, y + i * spacing, line.c_str());
    }
    
    if (missingCount > maxItems) {
      String more = "+" + String(missingCount - maxItems) + " more";
      display->drawStr(2, y + maxItems * spacing, more.c_str());
    }
    
    // Navigation
    display->drawHLine(0, 108, 64);
    display->setFont(u8g2_font_4x6_mf);
    String pageInfo = "Page " + String(resultPage + 1) + "/" + String(totalPages);
    customCenter(pageInfo.c_str(), 118, 0, 63);
    
  } else if ((resultPage == 1 && missingCount == 0 && extraCount > 0) || 
             (resultPage == 2 && extraCount > 0)) {
    // ===== EXTRA ITEMS PAGE =====
    display->setFont(u8g2_font_5x7_tr);
    customCenter("EXTRA ITEMS", 10, 0, 63);
    display->drawHLine(0, 12, 64);
    
    display->setFont(u8g2_font_4x6_mr);
    int y = 22;
    int spacing = 12;
    int maxItems = 7;
    
    for (int i = 0; i < extraCount && i < maxItems; i++) {
      const auto& item = lastCompareResult.extra[i];
      
      // Type icon/label
      String typeStr;
      if (item.type == "UHF") {
        typeStr = "[U]";
      } else if (item.type == "Phone") {
        typeStr = "[P]";
      } else if (item.type == "Computer") {
        typeStr = "[C]";
      } else if (item.type == "Watch") {
        typeStr = "[W]";
      } else {
        typeStr = "[?]";
      }
      
      // Truncate ID
      String idStr = item.id;
      if (idStr.length() > 10) {
        idStr = idStr.substring(0, 4) + ".." + idStr.substring(idStr.length() - 4);
      }
      
      String line = typeStr + " " + idStr;
      display->drawStr(2, y + i * spacing, line.c_str());
    }
    
    if (extraCount > maxItems) {
      String more = "+" + String(extraCount - maxItems) + " more";
      display->drawStr(2, y + maxItems * spacing, more.c_str());
    }
    
    // Navigation
    display->drawHLine(0, 108, 64);
    display->setFont(u8g2_font_4x6_mf);
    String pageInfo = "Page " + String(resultPage + 1) + "/" + String(totalPages);
    customCenter(pageInfo.c_str(), 118, 0, 63);
  }
  
  display->sendBuffer();
}

void Glcd::customCenter(const char *str, int height, int start, int end)
{
  int x = display->getStrWidth(str);
  int width = (((end - start) - x) / 2) + start; //* 8;
  display->setCursor(width, height);
  display->print(str);
}

int Glcd::backStart(const char *str, int height, int end)
{
  int x = display->getStrWidth(str);
  int width = end - x; //* 8;
  display->setCursor(width, height);
  display->print(str);
  return width; // Return the starting position for the next string
}

void Glcd::frontStart(const char *str, int height, int start)
{

  display->setCursor(start, height);
  display->print(str);
}

void Glcd::customCenterButton(const char *str, int height, int start, int end)
{
  int x = display->getStrWidth(str);
  int width = (((end - start) - x) / 2) + start; //* 8;

  display->drawButtonUTF8(width, height, U8G2_BTN_BW1, 0, 2, 2, str);
}

void Glcd::displayTime()
{
  // snprintf(time, sizeof(time), "%s:%s%s", hourChar, minuteChar, dayTime);
  // Set the font and cursor, and print the time
  // display->setFont(u8g2_font_5x7_mf);
  // display->setCursor(93, 9);
  // display->print(rtc.readTime());

    display->setFont(u8g2_font_open_iconic_weather_2x_t);
  display->drawGlyph(24, 24 + 10, 69); // Sun icon

  // Display Day (Bold)
  display->setFont(u8g2_font_luBIS10_tr);

  customCenter(gDayName.c_str(), 42 + 10, 0, 63);

  // Display Date (Bold Italic)
  display->setFont(u8g2_font_timR08_tr);
  customCenter(gDateStr.c_str(), 54 + 10, 0, 63);

  // Display Time (Bold)
  display->setFont(u8g2_font_helvB08_tr);
  customCenter(gTime12Str.c_str(), 68 + 10, 0, 63);
}

void Glcd::notification(const char *msg, const char *type)
{

  if (strcmp(type, "update") == 0)
  {
    buzzerAlert.playUpdate();
  }

  else if (strcmp(type, "warning") == 0)
  {
    buzzerAlert.playWarning();
  }

  else if (strcmp(type, "success") == 0)
  {
    buzzerAlert.playSuccess();
  }
  // vTaskDelay(1000);
  notify = true;
  // display->clearBuffer();
  // display->sendBuffer();

  display->clearBuffer();

  // display->setFont(u8g2_font_streamline_business_t);
  // display->drawGlyph(50, 10, 54);
  display->setFont(u8g2_font_5x7_tr);
  customCenter(msg, 30, 0, 63);
  delay(10);
  customCenter("Successful", 45, 0, 63);
  display->sendBuffer();
  vTaskDelay(2000);
  notify = false;
}

void Glcd::notification2(const char *msg, const char *msg2, const char *type)
{

  display->clearBuffer();
  if (strcmp(type, "update") == 0)
  {
    buzzerAlert.playUpdate();
  }

  else if (strcmp(type, "error") == 0)
  {
    buzzerAlert.playWarning();
     display->setFont(u8g2_font_open_iconic_all_2x_t);
    display->drawGlyph(24, 30, 121); // Sun icon
  }

  else if (strcmp(type, "success") == 0)
  {
    buzzerAlert.playSuccess();
     display->setFont(u8g2_font_open_iconic_all_2x_t);
    display->drawGlyph(24, 30, 120); // Sun icon
  }
  // vTaskDelay(1000);

  notify = true;
  // display->clearBuffer();
  // display->sendBuffer();

  // display->setFont(u8g2_font_streamline_business_t);
  // display->drawGlyph(50, 26, 54);

   
    display->setFont(u8g2_font_nokiafc22_tf);
    customCenter(msg, 45, 0, 63);
    delay(100);
    customCenter(msg2, 55, 0, 63);
  // display->setFont(u8g2_font_5x7_tr);
  // customCenter(msg, 30, 0, 63);
  // delay(10);
  // customCenter(msg2, 45, 0, 63);
  display->sendBuffer();
  vTaskDelay(2000);
  notify = false;
}

void Glcd::displayWait(const char *msg)
{

  display->clearBuffer();
  // display->setFont(u8g2_font_streamline_business_t);
  // display->drawGlyph(50, 26, 54);
  display->setFont(u8g2_font_5x7_tr);
  customCenter(msg, 30, 0, 63);
  delay(100);
  customCenter("Please Wait", 45, 0, 63);
  display->sendBuffer();
}

void Glcd::displayUpdate(int percent, const char *msg, const char *msg2, bool displayMetric, int wait)
{
  display->clearBuffer();
  // display->setFont(u8g2_font_streamline_all_t);
  // display->drawGlyph(50, 22, 345);
  display->setFont(u8g2_font_5x7_tr);
  customCenter(msg, 20, 0, 63);

  if (displayMetric)
  {
    // Center the bar in 64px width
    // Bar width 50px, x = (64-50)/2 = 7
    display->drawRFrame(7, 35, 50, 10, 2);
    // Inner box width max 46px
    display->drawBox(9, 37, percent * 46 / 100, 6);

    display->setFont(u8g2_font_5x7_tr);
    customCenter((String(percent) + "%").c_str(), 60, 0, 63);
  }

  display->setFont(u8g2_font_5x7_tr);
  // customCenter(msg2, 32, 0, 127);
  display->sendBuffer();
  delay(wait);
}

String Glcd::convertFloatToVersion(float version)
{
  int major = int(version);                // Extract the major version
  int minor = int((version - major) * 10); // Extract the first decimal
  int patch = int(round((version * 100))) % 10;

  String versions = String(major) + "." + String(minor) + "." + String(patch);

  return versions;
}
