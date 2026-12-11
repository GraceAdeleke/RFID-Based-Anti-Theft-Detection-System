#include "buzzer_alert.h"

Buzzer::Buzzer() {}

void Buzzer::playIntro()
{
  // Ascending futuristic sweep
  tone(_buzzerPin, 1000, 100);
  delay(100);
  tone(_buzzerPin, 1500, 100);
  delay(100);
  tone(_buzzerPin, 2000, 100);
  delay(100);
  tone(_buzzerPin, 2500, 200);
  delay(200);
  noTone(_buzzerPin);
}

void Buzzer::playUpdate()
{
  // Short double blip
  tone(_buzzerPin, 1500, 50);
  delay(70);
  tone(_buzzerPin, 1500, 50);
  delay(50);
  noTone(_buzzerPin);
}

void Buzzer::playWarning()
{
  // Urgent low-high siren
  for (int i = 0; i < 3; i++)
  {
    tone(_buzzerPin, 800, 200);
    delay(200);
    tone(_buzzerPin, 1200, 200);
    delay(200);
  }
  noTone(_buzzerPin);
}

void Buzzer::playSuccess()
{
  // Happy major triad
  tone(_buzzerPin, 1319, 150); // E6
  delay(150);
  tone(_buzzerPin, 1661, 150); // G#6
  delay(150);
  tone(_buzzerPin, 1976, 300); // B6
  delay(300);
  noTone(_buzzerPin);
}

void Buzzer::playButtonPress()
{
    // Single short beep
    tone(_buzzerPin, 1000, 100);
    delay(100);
    noTone(_buzzerPin);
}


void Buzzer::playConnect()  // BLE Connected
{
    // Rising chime
    tone(_buzzerPin, 1047, 150); // C6
    delay(150);
    tone(_buzzerPin, 1568, 150); // G6
    delay(150);
    tone(_buzzerPin, 2093, 300); // C7
    delay(300);
    noTone(_buzzerPin);
}

void Buzzer::playDisconnect()  // BLE Disconnected
{
    // Falling chime
    tone(_buzzerPin, 2093, 150); // C7
    delay(150);
    tone(_buzzerPin, 1568, 150); // G6
    delay(150);
    tone(_buzzerPin, 1047, 300); // C6
    delay(300);
    noTone(_buzzerPin);
}
