#pragma once

#include <Arduino.h>

void waitForTiretteState(uint8_t wantedState);
uint8_t readSwitchState();
bool readSwitchLevel();