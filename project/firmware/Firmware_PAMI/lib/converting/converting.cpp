// Bibliothèques inclus dans PIO + built-in
#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>
#include <Wire.h>

// Bibliothèques créées
#include <config.h>
#include <converting.h>

float x = START_X;
float y = START_Y;
float angle = START_ANGLE;

float DistanceToStep(float distanceMm) // converti une distance (en mm) en Steps
{
  return lroundf((distanceMm / wheelCircumferenceMm * stepsPerWheelRevolution)/2);
}

float StepToDistance(float step)
{
    return lround((2*step*wheelCircumferenceMm)/stepsPerWheelRevolution);
}

float AngleToStep(float angleDeg)  // converti un angle (en degré) en Steps
{
  float wheelTravelMm = (angleDeg * PI / 180.0f) * (WHEEL_BASE_MM / 4);
  return lroundf(wheelTravelMm / wheelCircumferenceMm * stepsPerWheelRevolution);
}

float update_x(float x, float angleDeg, float distanceMm)
{
    const float angleRad = angleDeg * (PI / 180.0f);
    return x + cosf(angleRad) * distanceMm;
}

float update_y(float y, float angleDeg, float distanceMm)
{
    const float angleRad = angleDeg * (PI / 180.0f);
    return y + sinf(angleRad) * distanceMm;
}

float updateAngle(float starting_angleDeg, float turn_angleDeg)
{
    float updatedAngle = fmodf(lroundf(starting_angleDeg + turn_angleDeg), 360.0f);
    if (updatedAngle > 180) updatedAngle -= 360;
    if (updatedAngle < -180) updatedAngle += 360;
    return updatedAngle;
}