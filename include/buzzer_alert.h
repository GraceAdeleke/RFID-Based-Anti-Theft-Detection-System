#ifndef BUZZER_ALERT_H
#define BUZZER_ALAERT_H
#include <Arduino.h>

#define buzzerPin 25



class Buzzer
{

public:
    Buzzer();
    void playIntro();   // Replaced Intro with playIntro
    void playUpdate();  // Replaced Update with playUpdate
    void playWarning(); // Replaced Warning with playWarning
    void playSuccess(); // Replaced Successful with playSuccess
    void playConnect();      // Replaced Connect with playConnect
    void playDisconnect();   // Replaced Disconnect with playDisconnect
    void playButtonPress();  // New method for button press sound

    private:
   const int _buzzerPin = buzzerPin; //buzzer;
};

#endif