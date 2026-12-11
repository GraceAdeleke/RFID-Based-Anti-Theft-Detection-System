#ifndef ICON_H
#define ICON_H
// #include "global_variable.h"
#include <U8g2lib.h>
#include <U8x8lib.h>
#include <SPI.h>


extern U8G2_ST7920_128X64_F_HW_SPI u8g2;


class Icon
{
public:
    Icon(U8G2 &display) : u8g2(display) {}

    void displayABS(bool state);
    void displayNotification(int count);
    void displayLock(bool state);
    void displayNetwork(bool state);
    void displayRelayState(bool state);
    void displayNetwork(const char *type, bool state);
    void displayNetworkName(bool state);
    void displayInternet(bool state);
    void displayBluetooth(bool state);
    void displayCheckMeter(bool state);
    void displayLoadProtection(bool state);

private:
    U8G2 &u8g2;
};






















































































#endif