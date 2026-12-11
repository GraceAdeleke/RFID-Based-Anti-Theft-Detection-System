#include "icon.h"
#include "display.h"
extern Glcd glcd;
// ******************** ABS ICON *************************
void Icon::displayABS(bool state)
{
    if (state)
    {
        u8g2.setFont(u8g2_font_5x7_mf);
        u8g2.drawButtonUTF8(54, 7, U8G2_BTN_INV, 0, 1, 1, "A.B");
    }
}
// ***************************************************

// ******************** ABS ICON *************************
void Icon::displayNotification(int count)
{
    if (count > 0)
    {
        u8g2.setFont(u8g2_font_5x7_mf);
        u8g2.setCursor(68,9);
        u8g2.print(String(count).c_str());
        u8g2.setFont(u8g2_font_siji_t_6x10);
        u8g2.drawGlyph(58, 9,57463);
    }
}
// ***************************************************

// ******************** LOAD PROTECTION ICON *************************
void Icon::displayLoadProtection(bool state)
{
    if (state)
    {
        u8g2.setFont(u8g2_font_4x6_mf);
        u8g2.drawButtonUTF8(2, 20, U8G2_BTN_INV, 0, 1, 1, "L.P");
    }
}
// ********************* LOCK ICON ***********
void Icon::displayLock(bool state)
{
    u8g2.setFont(u8g2_font_open_iconic_thing_1x_t);
    u8g2.drawGlyph(77, 9, state ? 79 : 68);
}
// *********************************************

//******* NETWORK ICON **********
void Icon::displayNetwork(const char *type, bool state)
{

    if (strcmp(type, "wifi") == 0 && state== true)
    {
        u8g2.setFont(u8g2_font_siji_t_6x10);
        u8g2.drawGlyph(2, 11, 57775);
    }

    // else if (strcmp(type, "gsm") == 0 && gsmState)
    // {
    //     int signal = sim.getSignalQuality();
    //     if (signal <= 9)
    //     {
    //         u8g2.setFont(u8g2_font_siji_t_6x10);
    //         u8g2.drawGlyph(2, 8, 57944);
    //     }
    //     if (signal > 9 && signal <= 14)
    //     {
    //         u8g2.setFont(u8g2_font_siji_t_6x10);
    //         u8g2.drawGlyph(2, 8, 57585);
    //     }
    //     if (signal > 14 && signal <= 19)
    //     {
    //         u8g2.setFont(u8g2_font_siji_t_6x10);
    //         u8g2.drawGlyph(2, 8, 57586);
    //     }
    //     if (signal >= 20)
    //     {
    //         u8g2.setFont(u8g2_font_siji_t_6x10);
    //         u8g2.drawGlyph(2, 8, 57587);
    //     }
    // }
    else
    {
        u8g2.setFont(u8g2_font_siji_t_6x10);
        u8g2.drawGlyph(2, 11, 57879);
    }
}
// ************************************

void Icon::displayRelayState(bool state)
{

    u8g2.setFont(u8g2_font_5x7_mf);
    u8g2.setCursor(30, 8);
    u8g2.print(state ? "_-_" : "_/_");
}

// ********************* NETWORK NAME  ICON ***********
void Icon::displayNetworkName(bool state)
{
    // if (state == true)
    // {
    //     u8g2.setFont(u8g2_font_5x7_mf);
    //     u8g2.setCursor(15, 8);
    //     u8g2.print(sim.getProvider());
    // }
}
// *********************************************

// ************* INTERNET **********************************
void Icon::displayInternet(bool state)
{
    if (state)
    {
        u8g2.setFont(u8g2_font_waffle_t_all);
        u8g2.drawGlyph(13, 9, 58007);
    }
}
// ************************************************************

// ************* BLE **********************************
void Icon::displayBluetooth(bool state)
{
    if (state)
    {
        u8g2.setFont(u8g2_font_waffle_t_all);
        u8g2.drawGlyph(46/2, 12, 57781);
    }
}
// ************************************************************

// ************* MeterMode **********************************
void Icon::displayCheckMeter(bool state)
{
    if (state)
    {
        u8g2.setFont(u8g2_font_profont10_tr);
        glcd.customCenter("CM", 30, 0,15);
    }
}
// ************************************************************