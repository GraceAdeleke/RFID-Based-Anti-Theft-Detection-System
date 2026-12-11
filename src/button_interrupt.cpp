#include "button_interrupt.h"

Button::Button(uint8_t pin, int debounceMs)
    : pin(pin),
      debounceDelay(pdMS_TO_TICKS(debounceMs)),
      pressed(false),
      pressStartTime(0),
      pressEndTime(0),
      buttonDown(false)
{
    pinMode(pin, INPUT_PULLUP);  // Use internal pull-up resistor
}

void Button::begin() {
    attachInterruptArg(pin, isr, this, CHANGE);
}

void IRAM_ATTR Button::isr(void *arg) {
    Button *self = static_cast<Button *>(arg);
    self->handlePress();
}

void Button::handlePress() {
    TickType_t now = xTaskGetTickCountFromISR();
    int state = digitalRead(pin);

    // INPUT_PULLUP: LOW is pressed, HIGH is released
    if (state == LOW && !buttonDown) {
        // Button just pressed
        pressStartTime = now;
        buttonDown = true;
    }
    else if (state == HIGH && buttonDown) {
        // Button just released
        pressEndTime = now;
        buttonDown = false;

        TickType_t duration = pressEndTime - pressStartTime;

        if (duration >= debounceDelay) {
            pressed = true;
        }
    }
}

bool Button::checkPress() {
    if (pressed) {
        pressed = false;
        return true;
    }
    return false;
}
