// TEST 7 C++: lidar.h library, obstacle detection
// RESULTS : N/A
//
// Wiring: LD06 on J5. No motor, no 24V needed.
// Expected, in teleplot (https://teleplot.fr/, 115200 baud):
//   - at boot: "[LIDAR] data on GPIO8" (or GPIO9 + a message to swap the pins)
//   - every second:
//       [LIDAR] ok scans/s=10.0 points=~450 crcFail=0
//       [OBST]  front / rear: YES when something is closer than OBSTACLE_STOP_DISTANCE_MM
//       XY view "lidar" (all points), robot frame: X = robot front, Y = robot left
// Steps:
//   1. LD06_OFFSET_ANGLE: an object close in front of the robot must give
//      "nearest ... @ ~0 deg". Otherwise copy the angle shown into robot_config.h.
//   2. Hand in front, then behind: front=YES, then rear=YES.
// To run it: copy this file over src/main.cpp.

#include <Arduino.h>
#include "config.h"
#include "lidar.h"

Lidar lidar;

static const char* yesNo(bool b) {
    return b ? "YES" : "no";
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n[TEST] Test 7: lidar library (obstacles)");
    lidar.begin();
}

void loop() {
    // The lidar runs on its own: loop() only prints
    static uint32_t lastPrint = 0;
    if (millis() - lastPrint < 1000) return;
    lastPrint = millis();

    lidar.printStatus();

    float nearestAngle;
    float nearest = lidar.getNearestObstacle(ObstacleDirection::All, &nearestAngle);
    Serial.printf("[OBST] front=%s rear=%s (stop below %d mm) nearest=%.0f mm @ %.0f deg\n",
                  yesNo(lidar.isObstacleDetected(ObstacleDirection::Front, OBSTACLE_STOP_DISTANCE_MM)),
                  yesNo(lidar.isObstacleDetected(ObstacleDirection::Rear, OBSTACLE_STOP_DISTANCE_MM)),
                  OBSTACLE_STOP_DISTANCE_MM, nearest, nearestAngle);

    lidar.printTeleplot();
}
