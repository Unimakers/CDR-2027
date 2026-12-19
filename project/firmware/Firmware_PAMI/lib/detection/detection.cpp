#include "detection.h"
#include <config.h>

Ultrasonic detector(TRIGER_PIN, ECHO_PIN);

ObstacleState updateObstacleState()
{
  const unsigned int distanceCm = detector.read();

  if (distanceCm == 0 || distanceCm > 30)
    return ObstacleState::Clear;
  if (distanceCm < 10)
    return ObstacleState::Stop;
  return ObstacleState::Close;
}

