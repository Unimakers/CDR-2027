#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>
#include <FastAccelStepper.h>
#include <TMCStepper.h>
#include <Wire.h>
#include <math.h>

// Bibliothèques créées
#include <config.h>
#include <converting.h>
#include <detection.h>
#include <steppercontrol.h>

FastAccelStepperEngine engine;
FastAccelStepper *leftmotor = nullptr;
FastAccelStepper *rightmotor = nullptr;

uint32_t REDUCED_SPEED_HZ = STEPPER_SPEED_HZ / 2;

void setMotorSpeed(uint32_t speedHz)
{
  leftmotor->setSpeedInHz(speedHz);
  rightmotor->setSpeedInHz(speedHz);

  if (leftmotor->isRunning())
    leftmotor->applySpeedAcceleration();
  if (rightmotor->isRunning())
    rightmotor->applySpeedAcceleration();
}

ObstacleState waitUntilPathIsClear()
{
  ObstacleState state = updateObstacleState();
  while (state == ObstacleState::Stop)
  {
    delay(SONAR_PING_INTERVAL);
    state = updateObstacleState();
  }
  return state;
}

void waitForLinearMove(int32_t leftTargetPosition, int32_t rightTargetPosition,
                       ObstacleState state)
{
  while (leftmotor->isRunning() || rightmotor->isRunning())
  {
    delay(SONAR_PING_INTERVAL);
    const ObstacleState nextState = updateObstacleState();

    if (nextState == ObstacleState::Stop)
    {
      leftmotor->stopMove();
      rightmotor->stopMove();
      WaitForMotors();

      const int32_t leftRemainingSteps =
          leftTargetPosition - leftmotor->getCurrentPosition();
      const int32_t rightRemainingSteps =
          rightTargetPosition - rightmotor->getCurrentPosition();

      state = waitUntilPathIsClear();
      setMotorSpeed(state == ObstacleState::Close ? REDUCED_SPEED_HZ : STEPPER_SPEED_HZ);

      if (leftRemainingSteps != 0)
        leftmotor->move(leftRemainingSteps);
      if (rightRemainingSteps != 0)
        rightmotor->move(rightRemainingSteps);
      continue;
    }

    if (nextState != state)
      setMotorSpeed(nextState == ObstacleState::Close ? REDUCED_SPEED_HZ : STEPPER_SPEED_HZ);
    state = nextState;
  }
}

void WaitForMotors() // attend que les moteurs soient arrêtés
{
  while (leftmotor->isRunning() || rightmotor->isRunning()) {
    delay(1);
  }
}

void go(float distanceMm) // Déclacement linéaire prenant en compte l'inversion des moteurs (distance en mm)
{
  const int32_t distanceSteps = static_cast<int32_t>(DistanceToStep(distanceMm));
  const int32_t leftSteps = !LEFT_MOTOR_INVERTED ? distanceSteps : -distanceSteps;
  const int32_t rightSteps = !RIGHT_MOTOR_INVERTED ? distanceSteps : -distanceSteps;

  if (leftSteps == 0 && rightSteps == 0)
    return;

  const ObstacleState state = waitUntilPathIsClear();
  setMotorSpeed(state == ObstacleState::Close ? REDUCED_SPEED_HZ : STEPPER_SPEED_HZ);

  const int32_t leftStartPosition = leftmotor->getCurrentPosition();
  const int32_t rightStartPosition = rightmotor->getCurrentPosition();
  const int32_t leftTargetPosition = leftStartPosition + leftSteps;
  const int32_t rightTargetPosition = rightStartPosition + rightSteps;
  leftmotor->move(leftSteps);
  rightmotor->move(rightSteps);
  waitForLinearMove(leftTargetPosition, rightTargetPosition, state);
  x = update_x(x, angle, distanceMm);
  y = update_y(y, angle, distanceMm);
}

void turn(float turnAngleDeg) // Rotation prenant en compte l'inversion des moteurs (angle en degré)
{
  setMotorSpeed(STEPPER_SPEED_HZ);
  leftmotor->move(!LEFT_MOTOR_INVERTED ? AngleToStep(turnAngleDeg) : -AngleToStep(turnAngleDeg));
  rightmotor->move(!RIGHT_MOTOR_INVERTED ? -AngleToStep(turnAngleDeg) : AngleToStep(turnAngleDeg));
  WaitForMotors();
  angle = updateAngle(angle, turnAngleDeg);
}

void setAngle(float wanted_angleDeg)
{
    float turnAngleDeg = updateAngle(0, wanted_angleDeg - angle);
    turn(-turnAngleDeg);
}

void goTo(float wanted_x, float wanted_y)
{
  // Défini la distance linéaire à parcourir
  float dx = wanted_x - x;
  float dy = wanted_y - y;
  float distanceToGo = sqrt(dx * dx + dy* dy);

  // Défini l'angle de rotation par rapport à l'angle de départ
  float targetAngleDeg = atan2f(dy, dx) * 180 / PI;
  setAngle(targetAngleDeg);
  go(distanceToGo);
}
