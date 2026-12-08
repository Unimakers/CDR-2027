// Robot configuration: what each board slot is used for, and the tuning values.
// Pins come from board_pins.h; this file changes every time an actuator is tried.
// -1 = placeholder, not tuned yet.

#pragma once

#include <stdint.h>
#include "board_pins.h"

// Serial debug output
#define DEBUG_SERIAL true

// match duration
#define MATCH_DURATION 100000UL // in milliseconds (100s)

// ---------------------------------------------------------------------------
// Stepper slots: one line per TMC2209 slot (see the slot table in board_pins.h)
// ---------------------------------------------------------------------------
struct StepperSlot {
    int  stepPin;
    int  dirPin;
    bool inverted;        // true if the motor turns the wrong way
    int  stepsPerRev;     // full steps per motor revolution (200 for a 1.8 deg motor)
    int  microsteps;      // must match the slot's MS1/MS2 solder jumpers
    int  maxSpeedHz;      // for setSpeedInHz(), in steps/s
    int  accelerationHz2; // for setAcceleration(), in steps/s^2
};

const StepperSlot STEPPER_SLOTS[STEPPER_SLOT_COUNT] = {
    // stepPin     dirPin     inverted  stepsPerRev  microsteps  maxSpeedHz  accelerationHz2
    {STEP_1_PIN, DIR_1_PIN, false,    200,          8,         4494,         7490}, // slot 0
    {STEP_2_PIN, DIR_2_PIN, false,    200,          8,         4494,         7490}, // slot 1
    {STEP_3_PIN, DIR_3_PIN, false,    200,          8,         4494,         7490}, // slot 2
    {STEP_4_PIN, DIR_4_PIN, false,    200,          8,         4494,         7490}, // slot 3
};

// ---------------------------------------------------------------------------
// Wheels: always on slots 0 and 1. Slots 2..3 are free for actuators.
// ---------------------------------------------------------------------------
#define WHEEL_LEFT_SLOT 2
#define WHEEL_RIGHT_SLOT 3

//static_assert(WHEEL_LEFT_SLOT == 0 || WHEEL_LEFT_SLOT == 1, "WHEEL_LEFT_SLOT must be 0 or 1");
//static_assert(WHEEL_RIGHT_SLOT == 0 || WHEEL_RIGHT_SLOT == 1, "WHEEL_RIGHT_SLOT must be 0 or 1");
//static_assert(WHEEL_LEFT_SLOT != WHEEL_RIGHT_SLOT, "Both wheels cannot use the same slot");

// ---------------------------------------------------------------------------
// Stepper actuators (slots 2..3): no limit switch, homing is done by driving
// into the mechanical end stop at a fraction of the slot's maxSpeedHz.
// ---------------------------------------------------------------------------
#define ACTUATOR_HOMING_SPEED_PERCENT 20

// ---------------------------------------------------------------------------
// PCA9685 PWM (servos and pumps)
// The frequency is shared by the 16 channels of a chip. 50 Hz is what servos expect;
// pumps only need fully ON / fully OFF, which works at any frequency.
// ---------------------------------------------------------------------------
#define PCA_PWM_FREQUENCY_HZ 50
#define PCA_OSCILLATOR_HZ 25000000 // nominal; measure and adjust if servo angles are off

// Default servo pulse range, can be overridden per servo in the actuator config
#define SERVO_DEFAULT_MIN_PULSE_US 500  // pulse width at 0 deg
#define SERVO_DEFAULT_MAX_PULSE_US 2500 // pulse width at 180 deg

// ---------------------------------------------------------------------------
// LIDAR LD06 (lidar.h). Frames: see the top of lidar.h.
// ---------------------------------------------------------------------------
#define TABLE_LENGTH_MM 3000.0f
#define TABLE_WIDTH_MM 2000.0f

#define LD06_UPSIDE_DOWN false
// Angle, in the lidar's own frame, of the robot front (in degrees). To measure it: run test 7
// with this value at 0, put an object close in front of the robot and copy the
// "nearest ... @ deg" angle.
#define LD06_OFFSET_ANGLE 0.0f
// Lidar center relative to the robot center (X = front, Y = left), in mm. TODO: measure
#define LD06_OFFSET_X 0.0f
#define LD06_OFFSET_Y 0.0f

#define LD06_MIN_DISTANCE 120        // in mm, closer points are ignored: the robot's own chassis. TODO: tune
#define LD06_MAX_DISTANCE 3700       // in mm, table diagonal + beacons outside the table
#define LD06_INTENSITY_THRESHOLD 10  // 0-255, weaker points are noise
#define LD06_TIMEOUT_MS 500          // no scan for this long = lidar lost (10 scans/s normally)

// Obstacle detection: half width of the cones, points needed in one scan (1 = stops on noise)
#define OBSTACLE_FRONT_ANGLE_DEG 30.0f
#define OBSTACLE_REAR_ANGLE_DEG 30.0f
#define OBSTACLE_MIN_POINTS 3
#define OBSTACLE_STOP_DISTANCE_MM 300 // must include the braking distance

// Localisation on the 3 fixed beacon supports (reflective tape).
// Coordinates = center of each reflective face, table frame, for our team; the other team
// uses lidar.mirrorBeacons(true). Beacons outside the table have x or y < 0 or > the table.
// Read them in the rules, then set BEACON_POSITIONS_SET to true.
#define BEACON_COUNT 3 // the triangle matching in lidar.cpp works with 3 beacons
#define BEACON_POSITIONS_SET false
const float BEACON_X_MM[BEACON_COUNT] = {0.0f, 0.0f, 0.0f}; // TODO: from the rules
const float BEACON_Y_MM[BEACON_COUNT] = {0.0f, 0.0f, 0.0f}; // TODO: from the rules

#define BEACON_MIN_INTENSITY 200     // reflective tape is brighter than this. TODO: tune with printTeleplot()
#define BEACON_MIN_POINTS 2          // bright points needed to make a beacon
#define BEACON_MAX_WIDTH_MM 150      // wider bright objects are not beacons
#define BEACON_MAX_GAP_DEG 3.0f      // bright points further apart = 2 different objects
#define BEACON_MAX_DEPTH_JUMP_MM 100 // same, in distance
#define BEACON_MAX_ERROR_MM 60       // measured triangle vs real one: above = rejected
#define BEACON_MAX_JUMP_MM 400       // pose found vs estimated pose (setEstimatedPose): above = rejected
#define BEACON_MAX_HEADING_JUMP_DEG 45.0f // same, for the heading
#define LD06_POSE_MAX_AGE_MS 300    // getRobotPose() refuses an older pose
