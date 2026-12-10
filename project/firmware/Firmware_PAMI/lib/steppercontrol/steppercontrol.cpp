#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>
#include <FastAccelStepper.h>
#include <TMCStepper.h>
#include <Wire.h>
#include <math.h>

// Bibliothèques créées
#include <config.h>
#include <converting.h>
#include <steppercontrol.h>

FastAccelStepperEngine engine;
FastAccelStepper *leftmotor = nullptr;
FastAccelStepper *rightmotor = nullptr;

void WaitForMotors() // attend que les moteurs soient arrêtés
{
  while (leftmotor->isRunning() || rightmotor->isRunning()) {
    delay(1);
  }
}

void go(float distanceMm) // Déclacement linéaire prenant en compte l'inversion des moteurs (distance en mm)
{
  leftmotor->move(!LEFT_MOTOR_INVERTED ? DistanceToStep(distanceMm) : -DistanceToStep(distanceMm));
  rightmotor->move(!RIGHT_MOTOR_INVERTED ? DistanceToStep(distanceMm) : -DistanceToStep(distanceMm));
  WaitForMotors();
}

void turn(float angle) // Rotation prenant en compte l'inversion des moteurs (angle en degré)
{
  leftmotor->move(!LEFT_MOTOR_INVERTED ? AngleToStep(angle) : -AngleToStep(angle));
  rightmotor->move(!RIGHT_MOTOR_INVERTED ? -AngleToStep(angle) : AngleToStep(angle));
  WaitForMotors();
}

void setAngle(float wanted_angleDeg)
{
    float turnAngleDeg = wanted_angleDeg - angle;
    turn(turnAngleDeg);
    angle = updateAngle(angle, turnAngleDeg);
}

void goTo(float wanted_x, float wanted_y)
{
  // Défini la distance linéaire à parcourir
  float dx = wanted_x - x;
  float dy = wanted_y - y;
  float distanceToGo = sqrt(dx * dx + dy* dy);

  // Défini l'angle de rotation par rapport à l'angle de départ
  float targetAngleDeg = atan2f(dy, dx) * 180 / PI;
  float turnAngleDeg = targetAngleDeg - angle;

  if (turnAngleDeg > 180) turnAngleDeg -= 360;
  if (turnAngleDeg < -180) turnAngleDeg += 360;

  turn(-turnAngleDeg);
  angle = updateAngle(angle, turnAngleDeg);

  go(distanceToGo);
  x = update_x(x, angle, distanceToGo);
  y = update_y(y, angle, distanceToGo);
}

// En cours de travail - Ne pas toucher à moins d'être sûr de ce qu'on fait

// void interrupt()
// {
//   if (leftmotor->isRunning() || rightmotor->isRunning())
//   {
//     int32_t Lrestant = leftmotor->targetPos() - leftmotor->getCurrentPosition();
//     int32_t Rrestant = rightmotor->targetPos() - rightmotor->getCurrentPosition();
//     Serial.printf("%i ; %i\n", Lrestant, Rrestant);
//     Serial.printf("%i ; %i\n", Lrestant - Lrestant, Rrestant - Rrestant);
//     leftmotor->move(!LEFT_MOTOR_INVERTED ? Lrestant : -Lrestant);
//     rightmotor->move(!RIGHT_MOTOR_INVERTED ? -Rrestant : Rrestant);
//   }
// }