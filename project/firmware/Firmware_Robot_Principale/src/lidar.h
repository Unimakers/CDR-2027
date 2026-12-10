// LiDAR LD06: obstacle detection.
//
// Call begin() once in setup(). The lidar then runs in its own background task (core 0):
// nothing to call in loop(). Everything else can be called at any time, from the strategy
// or the motion code (core 1).
//
// Typical use:
//   Lidar lidar;                                       // global object
//   setup(): lidar.begin();                            // returns at once
//   moving forward:
//     if (lidar.isObstacleDetected(ObstacleDirection::Front, 300)) { ...brake, wait... }
//
// Robot frame (seen from above, angles in degrees, positive = counter-clockwise):
//   origin = robot center, X = robot front, Y = robot left
//
// Tuning: everything is in robot_config.h, section "LIDAR". printStatus() and
// printTeleplot() show what the lidar sees (https://teleplot.fr/).

#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "robot_config.h" // LD06_*, OBSTACLE_* (and the pins of board_pins.h)

#define LD06_MAX_POINTS 600 // points kept per scan (~450 at 10 turns/s)

// Sector to check for obstacles
enum class ObstacleDirection {
    None,  // no check (e.g. during a rotation)
    Front, // cone of +-OBSTACLE_FRONT_ANGLE_DEG around the robot front
    Rear,  // cone of +-OBSTACLE_REAR_ANGLE_DEG around the robot rear
    All    // 360 degrees
};

// One measure, in the robot frame
struct LidarPoint {
    float angle = 0;       // degrees, -180..180, 0 = robot front
    float distance = 0;    // mm, from the lidar center
    uint8_t intensity = 0; // 0-255
};

class Lidar {
public:
    // Holds the LD06 PWM pin LOW (internal speed control) and starts the background task.
    // The task finds on which pin the data arrives (GPIO8 or GPIO9) and logs it.
    void begin();

    // true if a scan arrived less than LD06_TIMEOUT_MS ago
    bool isScanning();

    // true if at least OBSTACLE_MIN_POINTS points of the sector are closer than
    // stopDistance_mm (measured from the lidar center).
    // Also true when the lidar sends nothing (not started yet, connector...): blind = stop.
    bool isObstacleDetected(ObstacleDirection direction, float stopDistance_mm);

    // Distance of the closest point in the sector, in mm. 0 = nothing seen.
    // angle_deg (optional): its angle in the robot frame.
    float getNearestObstacle(ObstacleDirection direction, float* angle_deg = nullptr);

    // Debug output, call them at most about once per second (printing a scan at 115200 baud
    // takes ~0.4 s; the lidar keeps running meanwhile).
    void printStatus();   // one [LIDAR] line: scans/s, points, CRC errors
    void printTeleplot(); // series "lidar": all points, robot frame

private:
    SemaphoreHandle_t _mutex = nullptr; // protects _points / _pointCount

    LidarPoint _points[LD06_MAX_POINTS]; // last complete scan
    uint16_t _pointCount = 0;

    volatile uint32_t _lastScanMs = 0;
    volatile uint32_t _scanTotal = 0;
    volatile uint16_t _crcFailCount = 0;

    // Background task, see lidar.cpp
    static void lidarTask(void* param);
    void openSerial();
    void processScan();

    uint16_t countPoints(ObstacleDirection direction, float maxDistance_mm, float& nearest_mm, float& nearestAngle_deg);
};
