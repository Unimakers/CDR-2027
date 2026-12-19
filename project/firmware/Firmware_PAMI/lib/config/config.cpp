#include <Arduino.h>

#include <switch.h>
#include <config.h>

void defStart(coordinates& startingCoordinates)
{
  if (N_PAMI == 1 && readSwitchState() == BLUE_TEAM)
  {
    startingCoordinates.x = 0.0f; // (mm)
    startingCoordinates.y = 0.0f; // (mm)
    startingCoordinates.angle = 180.0f; // (degres)
  }
  else if (N_PAMI == 1 && readSwitchState() == YELLOW_TEAM)
  {
    startingCoordinates.x = 0.0f; // (mm)
    startingCoordinates.y = 0.0f; // (mm)
    startingCoordinates.angle = 0.0f; // (degres)
  }
  else if (N_PAMI == 2 && readSwitchState() == BLUE_TEAM)
  {
    startingCoordinates.x = 0.0f; // (mm)
    startingCoordinates.y = 0.0f; // (mm)
    startingCoordinates.angle = 180.0f; // (degres)
  }
  else if (N_PAMI == 2 && readSwitchState() == YELLOW_TEAM)
  {
    startingCoordinates.x = 0.0f; // (mm)
    startingCoordinates.y = 0.0f; // (mm)
    startingCoordinates.angle = 0.0f; // (degres)
  }
  else if (N_PAMI == 3 && readSwitchState() == BLUE_TEAM)
  {
    startingCoordinates.x = 0.0f; // (mm)
    startingCoordinates.y = 0.0f; // (mm)
    startingCoordinates.angle = 180.0f; // (degres)
  }
  else if (N_PAMI == 3 && readSwitchState() == YELLOW_TEAM)
  {
    startingCoordinates.x = 0.0f; // (mm)
    startingCoordinates.y = 0.0f; // (mm)
    startingCoordinates.angle = 0.0f; // (degres)
  }
  else if (N_PAMI == 4 && readSwitchState() == BLUE_TEAM)
  {
    startingCoordinates.x = 0.0f; // (mm)
    startingCoordinates.y = 0.0f; // (mm)
    startingCoordinates.angle = 180.0f; // (degres)
  }
  else if (N_PAMI == 4 && readSwitchState() == YELLOW_TEAM)
  {
    startingCoordinates.x = 0.0f; // (mm)
    startingCoordinates.y = 0.0f; // (mm)
    startingCoordinates.angle = 0.0f; // (degres)
  }
  else
  {
    Serial.printf("N_PAMI doit etre entre 1 et 4\n");
  }
}