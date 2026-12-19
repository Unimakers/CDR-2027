#include <Arduino.h>

// Bibliothèques créées
#include <config.h>

void waitForTiretteState(uint8_t wantedState)
{
  while (true)
  {
    if (digitalRead(TIRETTE_PIN) == wantedState)
    {
      delay(30);
      if (digitalRead(TIRETTE_PIN) == wantedState)
      {
        return;
      }
    }
    else
    {
      delay(10);
    }
  }
}

uint8_t readSwitchState()
{
  return digitalRead(SWITCH_PIN);
}