#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H
#include <Arduino.h>
#include "global_variable.h"
#include "flash_memory.h"
#include <vector>

// View user state
extern std::vector<String> userList;
extern int userListIndex;
extern int viewUserPage;  // 0: list, 1: detail, 2: confirm delete
extern UserData currentViewUser;
extern CompareResult lastCompareResult;
extern int compareResultPage;  // Page for compare result navigation

void navigation();
void buttonInit();
bool scanUserTask(String &epc, int &rssi);
void scanAccessoryTask();

// New user management functions
bool addUserFlow();              // Add new user with accessories
CompareResult scanUserFlow();    // Scan user and compare accessories
bool viewUserFlow();             // View user list and details, returns true if users exist
void deleteUserFlow(const String& userTagId);  // Delete a user

// Helper functions
std::vector<StoredAccessory> scanAllAccessories();  // Scan UHF + BLE and return as StoredAccessory list

#endif