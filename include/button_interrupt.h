#pragma once
#include <Arduino.h>

class Button {
public:
    Button(uint8_t pin, int debounceMs = 100);
    void begin();

    bool checkPress();

private:
    static void IRAM_ATTR isr(void *arg);
    void handlePress();

    uint8_t pin;
    TickType_t debounceDelay;

    volatile bool pressed;

    volatile TickType_t pressStartTime;
    volatile TickType_t pressEndTime;
    volatile bool buttonDown;
};
