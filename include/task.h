#ifndef TASK_H
#define TASK_H

#include <Arduino.h>
#include "connectivity.h"
#include "time_manager.h"

// Shared instances (accessible globally)
extern Connectivity wifi;
extern TimeManager timeManager;

// Start WiFi and Time task on Core 1
void startWiFiTimeTask(const char* ssid, const char* password, long gmtOffset = 3600);

#endif
