#pragma once

#include <FastAccelStepper.h>

extern FastAccelStepperEngine engine;
extern FastAccelStepper *leftmotor;
extern FastAccelStepper *rightmotor;

void WaitForMotors();
void go(float distanceMm);
void turn(float angle);
void setAngle(float wanted_angleDeg);
void goTo(float wanted_x, float wanted_y);