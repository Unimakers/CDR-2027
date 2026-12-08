// TEST 7 C++: lidar.h library, obstacle detection + localisation on the beacons
// RESULTS : N/A
//
// Wiring: LD06 on J5. No motor, no 24V needed.
// Expected, in teleplot (https://teleplot.fr/, 115200 baud):
//   - at boot: "[LIDAR] data on GPIO8" (or GPIO9 + a message to swap the pins)
//   - every second:
//       [LIDAR] ok scans/s=10.0 points=~450 crcFail=0 spots=N pose ...
//       [OBST]  front / rear: YES when something is closer than OBSTACLE_STOP_DISTANCE_MM
//       XY views "lidar" (all points) and "beacons" (bright groups), robot frame:
//       X = robot front, Y = robot left
// Steps:
//   1. LD06_OFFSET_ANGLE: an object close in front of the robot must give
//      "nearest ... @ ~0 deg". Otherwise copy the angle shown into robot_config.h.
//   2. Hand in front, then behind: front=YES, then rear=YES.
//   3. Reflective tape around the lidar: each piece must appear in "beacons" and in spots=N,
//      a white wall must not (tune BEACON_MIN_INTENSITY).
//   4. Beacon positions set in robot_config.h, robot put on the table at about START_X/Y/THETA
//      (within BEACON_MAX_JUMP_MM / BEACON_MAX_HEADING_JUMP_DEG): "pose x=.. y=.. theta=.."
//      must match the real position (err a few tens of mm at most). Then push the robot
//      slowly by hand: the pose must follow it.
// To run it: copy this file over src/main.cpp.

#include <Arduino.h>
#include "config.h"
#include "lidar.h"

// Where the robot is put on the table for step 4 (table frame, see lidar.h)
#define START_X_MM 500.0f
#define START_Y_MM 1000.0f
#define START_THETA_DEG 0.0f

Lidar lidar;

static const char* yesNo(bool b) {
    return b ? "YES" : "no";
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n[TEST] Test 7: lidar library (obstacles + beacons)");
    lidar.begin();
    lidar.setEstimatedPose(START_X_MM, START_Y_MM, START_THETA_DEG);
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
