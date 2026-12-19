#pragma once

#include <Arduino.h>
#include <FastAccelStepper.h>

#include <config.h>
#include <steppercontrol.h>

class status {
public:
  void awaitingtirette();
  void awaitingstartmatch();
  void initialized();
  void error(const char* message);

  class initializing
  {
  public:
    void swordInit();
    void catapultInit();
    void stepperInit();
  };
};

void start_init();
void blue_init();
void yellow_init();