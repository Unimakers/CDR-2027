// LiDAR LD06: obstacle detection and localisation on the 3 reflective beacons.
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
//   match start and after each move:
//     lidar.setEstimatedPose(x, y, theta);           // where the robot thinks it is
//   relocating (robot stopped or slow):
//     LidarPose pose;
//     if (lidar.getRobotPose(pose)) { ...use pose.x, pose.y, pose.theta... }
//
// Frames (seen from above, angles in degrees, positive = counter-clockwise):
//   robot frame : origin = robot center, X = robot front, Y = robot left
//   table frame : origin = a table corner, X along the 3000 mm side, Y along the 2000 mm
//                 side, with Y on the left of X seen from above (the beacon positions in
//                 robot_config.h must be given in this frame)
//
// Localisation: the beacons are found as small groups of very bright points (reflective
// tape gives a much higher intensity than anything else). The 3 groups whose triangle has
// the same side lengths as the known beacon triangle are kept, then the robot pose is the
// rotation + translation that puts them on the known beacons. The robot must roughly know
// where it is (setEstimatedPose): the other team's beacons form the same triangle turned by
// 180 deg, the estimate tells which one is ours. The points of one scan are taken over
// 100 ms: localise while stopped or slow, a fast move distorts the triangle and the result
// is rejected.
//
// Tuning: everything is in robot_config.h, section "LIDAR". printStatus() and
// printTeleplot() show what the lidar sees (https://teleplot.fr/).

#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "robot_config.h" // LD06_*, BEACON_*, OBSTACLE_* (and the pins of board_pins.h)

#define LD06_MAX_POINTS 600 // points kept per scan (~450 at 10 turns/s)
#define LD06_MAX_SPOTS 16   // bright groups (beacon candidates) kept per scan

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

// Robot pose found on the beacons, in the table frame
struct LidarPose {
    float x = 0;         // mm
    float y = 0;         // mm
    float theta = 0;     // degrees, -180..180, 0 = robot front along +X
    float error = 0;     // mm, mean gap between the measured and the known beacons
    uint32_t timeMs = 0; // millis() of the scan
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

    // Where the robot thinks it is (start position, then odometry), table frame. Required
    // before any localisation: the beacons only give a pose within BEACON_MAX_JUMP_MM and
    // BEACON_MAX_HEADING_JUMP_DEG of it (see locateOnBeacons() in lidar.cpp for why).
    // Each pose found replaces it, but call it after every move: the lidar cannot localise
    // during a fast move, and the robot may then end up too far from the last pose found.
    void setEstimatedPose(float x_mm, float y_mm, float theta_deg);

    // Last pose found on the beacons. Returns false if there is none from the last
    // LD06_POSE_MAX_AGE_MS (beacons hidden, positions not set, no estimated pose...):
    // pose is then unchanged.
    bool getRobotPose(LidarPose& pose);

    // false = the beacon positions of robot_config.h, true = the other team: x -> 3000 - x.
    void mirrorBeacons(bool mirrored);

    // Debug output, call them at most about once per second (printing a scan at 115200 baud
    // takes ~0.4 s; the lidar keeps running meanwhile).
    void printStatus();   // one [LIDAR] line: scans/s, points, CRC errors, beacons, pose
    void printTeleplot(); // series "lidar" (all points) and "beacons" (bright groups), robot frame

private:
    SemaphoreHandle_t _mutex = nullptr; // protects everything below written by the task

    LidarPoint _points[LD06_MAX_POINTS]; // last complete scan
    uint16_t _pointCount = 0;
    float _spotX[LD06_MAX_SPOTS];        // beacon candidates of the last scan, robot frame, mm
    float _spotY[LD06_MAX_SPOTS];
    uint8_t _spotCount = 0;
    LidarPose _pose;                      // last pose found
    bool _poseFound = false;
    LidarPose _hint;                      // estimated pose, setEstimatedPose() or last pose found
    bool _hintSet = false;

    volatile uint32_t _lastScanMs = 0;
    volatile uint32_t _scanTotal = 0;
    volatile uint16_t _crcFailCount = 0;
    volatile bool _mirrored = false;

    // Background task, see lidar.cpp
    static void lidarTask(void* param);
    void openSerial();
    void processScan();
    void findSpots(float* spotX, float* spotY, uint8_t& spotCount);
    bool locateOnBeacons(const float* spotX, const float* spotY, uint8_t spotCount, LidarPose& pose);

    uint16_t countPoints(ObstacleDirection direction, float maxDistance_mm, float& nearest_mm, float& nearestAngle_deg);
};
