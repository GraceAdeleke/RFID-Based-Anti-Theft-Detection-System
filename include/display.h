#ifndef DISPLAY_H
#define DISPLAY_H

// #include "global_variable.h"
// #include "logo.h"
// ******************* DISPLAY INIT **************************************
#include <U8g2lib.h>
#include <U8x8lib.h>
#include <SPI.h>
// #include "buzzer_alert.h"
#include "global_variable.h"

extern U8G2_ST7920_128X64_F_HW_SPI u8g2;
extern bool notify;
extern long screenTime;
extern long currentScreenTime;
// extern Buzzer buzzerAlert;
//******************************************

class Glcd
{
public:
  Glcd(U8G2 *display);

  void begin();
  void setBusClock(double clock);
  void clear();
  void intro(); // New intro method declaration
  void home(int page);
  void displayMenu(int menu);
  void displayHome();
  void displayScanUser(const char* type = "scan");
  void displayScanAccessories();
  void displayAddUser();           // Add user flow screen
  void displayViewUsers();         // View user list screen
  void displayUserDetail();        // View user detail screen
  void displayConfirmDelete();     // Confirm delete user screen
  void displayCompareResult(int resultPage = 0);     // Show comparison results (multi-page)
  void displayAddAccessories();
  void displaySetting(int selection);
  void displayBLERangeSetting(bool editing = false);  // BLE RSSI adjustment screen
  void displayScanningAnimation(int y = 32); // New scanning animation with adjustable Y
  
  // Helpers for Device Manager
  void drawScanningFrame(int r);
  void drawScanResult(bool found, String epc, int rssi);
  void drawAccessoryScanResult(int count);
  void drawCategorizedScanResult(int uhfCount, int phoneCount, int watchCount, int computerCount, int otherCount);
  void drawAccessoryDetail(int uhfCount, int phoneCount, int watchCount, int computerCount, int otherCount, 
                           const String& phoneManufacturer = "");
    
  void customCenter(const char *str, int height, int start, int end);
  int backStart(const char *str, int height, int end);
  void displayError();

  void frontStart(const char *str, int height, int start);
  void customCenterButton(const char *str, int height, int start, int end);
  void notification(const char *msg, const char *type);
  void notification2(const char *msg, const char *msg2, const char *type);
  void displayWait(const char *msg);
  void displayUpdate(int percent, const char *msg, const char *msg2, bool displayMetric, int wait);
  String convertFloatToVersion(float version);

private:
  U8G2 *display;
  char time[10];
  void displayTime();
  char voltageChar[7];
  char currentChar[7];
  char powerChar[7];
  char apparentPowerChar[7];
  char reactivePowerChar[7];
  char energyConsumptionChar[7];
  char pFChar[7];
  char thresholdChar[7];
  char totalUseChar[7];
  char freqChar[5];
  char unitBalChar[9];
};

#endif