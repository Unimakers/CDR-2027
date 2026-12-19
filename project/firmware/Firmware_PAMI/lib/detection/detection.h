#pragma once

#include <Arduino.h>
#include <Ultrasonic.h>

enum class ObstacleState
{
  Clear,
  Close,
  Stop
};

ObstacleState updateObstacleState();
