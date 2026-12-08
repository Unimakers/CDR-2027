// TEST 6 C++: drive in a square, stop in front of an obstacle seen by the LiDAR LD06,
// start with the tirette
// RESULTS : N/A
//
// Wiring: left wheel on slot WHEEL_LEFT_SLOT, right wheel on slot WHEEL_RIGHT_SLOT
// (robot_config.h), 24V ON, LD06 on J5, tirette on its connector (GPIO21, contact to GND).
// Sequence:
//   1. boot: if the tirette is not in place, insert it (motors enabled, robot holds still)
//   2. pull the tirette -> the robot drives the square forever (forward SQUARE_SIDE_MM,
//      turn 90 deg, x4, pause, repeat)
//   3. put the tirette back -> the wheels decelerate to a stop. Pull it again -> the square
//      restarts from its first side.
//
// Obstacle stop (360 deg, all around the robot):
//   - if at least OBSTACLE_MIN_POINTS points of a scan are between LIDAR_MIN_MM and
//     LIDAR_STOP_MM, the wheels decelerate to a stop. LIDAR_MIN_MM hides the robot's own
//     chassis: if the robot never moves, the lidar sees the chassis -> raise LIDAR_MIN_MM.
//   - when no obstacle has been seen for OBSTACLE_CLEAR_MS, the interrupted move resumes
//     towards its original target: the square keeps its shape
//   - no LiDAR scan for LIDAR_TIMEOUT_MS (connector, power) = stop too
//
// The square is a non-blocking state machine: loop() must come back often to empty the
// LiDAR UART buffer. No teleplot stream here: printing a scan at 115200 baud blocks ~0.4 s,
// the robot would react to obstacles that late. A [DIAG] line is printed every second.
//
// Tuning: side too short/long -> WHEEL_DIAMETER_MM, turns over/under 90 deg -> WHEEL_BASE_MM.
// Serial commands (115200): p = pause/resume (after the current move),
// d = disable motors (free wheels), e = enable.
// To run it: copy this file over src/main.cpp.

#include <Arduino.h>
#include "config.h"
#include "ld06/ld06.h"
#include "steppers.h"

#define WHEEL_DIAMETER_MM 68.0f   // TODO: measure on the robot
#define WHEEL_BASE_MM 250.0f      // TODO: measure (contact point to contact point)
#define WHEEL_SPEED_PERCENT 50    // of the slot maxSpeedHz: slower = shorter braking distance
#define SQUARE_SIDE_MM 500.0f
#define TURN_DIRECTION 1          // 1 = left turns (counter-clockwise square), -1 = right turns
#define SETTLE_MS 300             // pause after each move
#define SQUARE_PAUSE_MS 2000      // pause after each full square
#define SQUARE_STEPS 8            // 4 x (forward + turn)

#define LIDAR_MIN_MM 120          // closer points are ignored (robot chassis, noise). TODO: tune
#define LIDAR_STOP_MM 300         // obstacle closer than this = stop. Must include the braking distance
#define LIDAR_MIN_INTENSITY 10    // weaker points are noise
#define OBSTACLE_MIN_POINTS 3     // points needed in one scan (1 = stops on noise)
#define OBSTACLE_CLEAR_MS 500     // obstacle gone for this long -> the robot restarts
#define LIDAR_TIMEOUT_MS 500      // no scan for this long -> stop (10 scans/s normally)

#define TIRETTE_INSERTED_LEVEL LOW // contact to GND + INPUT_PULLUP. Inverted? set HIGH
#define TIRETTE_DEBOUNCE_MS 50

// Global: the 2 scan buffers take ~38 kB, far too much for the stack
LD06 ld06(Serial1, LD06_PWM_PIN);

static FastAccelStepper* leftWheel = nullptr;
static FastAccelStepper* rightWheel = nullptr;
static bool paused = false;
static bool motorsOn = false;
static bool running = false; // tirette pulled

enum class Phase { WAIT, MOVING, SETTLE, SQUARE_DONE };
static Phase phase = Phase::WAIT;
static int squareStep = 0; // even = forward, odd = turn
static uint32_t phaseAt = 0;
static long targetLeft = 0, targetRight = 0; // absolute targets of the current move
static bool moveInterrupted = false;         // current move stopped by an obstacle

// Obstacle detection, updated on every new scan
static bool obstacle = false; // an obstacle is (or was, < OBSTACLE_CLEAR_MS ago) too close
static uint32_t obstacleSeenAt = 0;
static uint32_t lastScanAt = 0;
static uint16_t nearestMm = 0;   // nearest valid point of the last scan, 0 = none
static float nearestDeg = 0.0f;

// ---------------------------------------------------------------------------
// Tirette
// ---------------------------------------------------------------------------

static bool tiretteIsInserted() {
    return digitalRead(TIRETTE_PIN) == TIRETTE_INSERTED_LEVEL;
}

// Tirette state, only changes after TIRETTE_DEBOUNCE_MS of stable reading
static bool tiretteDebounced() {
    static bool stable = tiretteIsInserted();
    static bool last = stable;
    static uint32_t changedAt = 0;
    bool now = tiretteIsInserted();
    if (now != last) {
        last = now;
        changedAt = millis();
    } else if (now != stable && millis() - changedAt >= TIRETTE_DEBOUNCE_MS) {
        stable = now;
    }
    return stable;
}

// ---------------------------------------------------------------------------
// LiDAR
// ---------------------------------------------------------------------------

// Opens Serial1 with RX on rxPin and counts the bytes received in 1 s (LD06 ~17 kB/s)
static int listenOn(int rxPin, int txPin) {
    Serial1.end();
    Serial1.begin(LD06_BAUDRATE, SERIAL_8N1, rxPin, txPin);
    delay(20);
    while (Serial1.available()) Serial1.read(); // glitch bytes of the pin switch
    int n = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < 1000) {
        while (Serial1.available()) { Serial1.read(); n++; }
        delay(1);
    }
    Serial.printf("[LIDAR] RX on GPIO%d: %d bytes in 1 s\n", rxPin, n);
    return n;
}

// The PCB nets "RX"/"TX" may be named from the lidar side: keep the pin the data arrives on
static void lidarBegin() {
    pinMode(LD06_PWM_PIN, OUTPUT);
    digitalWrite(LD06_PWM_PIN, LOW); // LOW = internal speed control (~10 turns/s)
    Serial1.setRxBufferSize(16384);
    // Do NOT call ld06.init(): it opens Serial1 on the default pins, wrong on this board
    const int MIN_BYTES = 1000;
    if (listenOn(LD06_RX_PIN, LD06_TX_PIN) >= MIN_BYTES) {
        Serial.printf("[LIDAR] OK, data on GPIO%d\n", LD06_RX_PIN);
    } else if (listenOn(LD06_TX_PIN, LD06_RX_PIN) >= MIN_BYTES) {
        Serial.printf("[LIDAR] data on GPIO%d: swap LD06_RX_PIN/LD06_TX_PIN in board_pins.h\n", LD06_TX_PIN);
    } else {
        Serial.println("[LIDAR] no data on GPIO8 nor GPIO9: the robot will not move (check J5)");
    }
}

// Called on every new scan
static void checkObstacle() {
    lastScanAt = millis();
    uint16_t close = 0;
    nearestMm = 0;
    for (uint16_t i = 0; i < ld06.getNbPointsInScan(); i++) {
        DataPoint* p = ld06.getPoints(i);
        if (p->distance < LIDAR_MIN_MM || p->intensity < LIDAR_MIN_INTENSITY) continue;
        if (nearestMm == 0 || p->distance < nearestMm) {
            nearestMm = p->distance;
            nearestDeg = p->angle;
        }
        if (p->distance < LIDAR_STOP_MM) close++;
    }
    if (close >= OBSTACLE_MIN_POINTS) {
        if (!obstacle) {
            Serial.printf("[OBST] obstacle at %u mm, %.0f deg (%u points < %u mm) -> stop\n",
                          nearestMm, nearestDeg, close, (unsigned)LIDAR_STOP_MM);
        }
        obstacle = true;
        obstacleSeenAt = millis();
    }
}

// true = the robot must not move: obstacle too close, or no LiDAR data
static bool robotBlocked() {
    if (obstacle && millis() - obstacleSeenAt >= OBSTACLE_CLEAR_MS) {
        obstacle = false;
        Serial.println("[OBST] path clear");
    }
    static bool lidarLost = false;
    bool lost = millis() - lastScanAt >= LIDAR_TIMEOUT_MS;
    if (lost != lidarLost) {
        lidarLost = lost;
        Serial.println(lost ? "[OBST] no LiDAR scan -> stop (check J5)" : "[OBST] LiDAR back");
    }
    return obstacle || lost;
}

// ---------------------------------------------------------------------------
// Wheels
// ---------------------------------------------------------------------------

// microsteps per mm of wheel travel (same steps/rev on both wheels)
static float stepsPerMm() {
    return stepperSlotStepsPerRev(WHEEL_LEFT_SLOT) / (PI * WHEEL_DIAMETER_MM);
}

static long distanceToSteps(float mm) {
    return lroundf(mm * stepsPerMm());
}

// On-the-spot rotation: each wheel travels an arc of radius WHEEL_BASE_MM / 2
static long angleToSteps(float deg) {
    return distanceToSteps(deg * PI / 180.0f * (WHEEL_BASE_MM / 2.0f));
}

static void setMotors(bool on) {
    stepperMotorsEnable(on);
    motorsOn = on;
}

static bool wheelsRunning() {
    return (leftWheel && leftWheel->isRunning()) || (rightWheel && rightWheel->isRunning());
}

// Relative move of both wheels; remembers the absolute targets to resume after an obstacle
static void moveWheels(const char* label, long leftSteps, long rightSteps) {
    Serial.printf("[MOVE] %s: L %+ld  R %+ld usteps\n", label, leftSteps, rightSteps);
    if (leftWheel) {
        targetLeft = leftWheel->getCurrentPosition() + leftSteps;
        leftWheel->moveTo(targetLeft);
    }
    if (rightWheel) {
        targetRight = rightWheel->getCurrentPosition() + rightSteps;
        rightWheel->moveTo(targetRight);
    }
}

// Starts move number squareStep of the square
static void startSquareStep() {
    if (squareStep % 2 == 0) {
        long s = distanceToSteps(SQUARE_SIDE_MM);
        moveWheels("forward", s, s);
    } else {
        long s = angleToSteps(TURN_DIRECTION * 90.0f);
        moveWheels("turn", -s, s);
    }
    phase = Phase::MOVING;
}

// Stops the square: decelerates (or cuts at once if hard = true), back to WAIT
static void stopSquare(bool hard) {
    if (hard) {
        if (leftWheel) leftWheel->forceStop();
        if (rightWheel) rightWheel->forceStop();
    } else {
        if (leftWheel) leftWheel->stopMove();
        if (rightWheel) rightWheel->stopMove();
    }
    phase = Phase::WAIT;
    moveInterrupted = false;
}

// Square state machine, called on every loop() pass, never blocks
static void updateSquare() {
    bool blocked = robotBlocked();
    bool canMove = running && !paused && motorsOn && !blocked;
    switch (phase) {
    case Phase::WAIT:
        // also wait for the end of a deceleration (tirette put back then pulled quickly)
        if (canMove && !wheelsRunning()) {
            squareStep = 0;
            startSquareStep();
        }
        break;
    case Phase::MOVING:
        if (blocked) {
            if (!moveInterrupted) {
                if (leftWheel) leftWheel->stopMove(); // decelerate, the targets are kept
                if (rightWheel) rightWheel->stopMove();
                moveInterrupted = true;
            }
        } else if (moveInterrupted) {
            // obstacle gone: once fully stopped, finish the move towards the same targets
            if (!wheelsRunning()) {
                Serial.println("[MOVE] resume");
                if (leftWheel) leftWheel->moveTo(targetLeft);
                if (rightWheel) rightWheel->moveTo(targetRight);
                moveInterrupted = false;
            }
        } else if (!wheelsRunning()) {
            phase = Phase::SETTLE;
            phaseAt = millis();
        }
        break;
    case Phase::SETTLE:
        if (canMove && millis() - phaseAt >= SETTLE_MS) {
            squareStep++;
            if (squareStep >= SQUARE_STEPS) {
                Serial.printf("[TEST] square done (uptime %lu ms)\n", millis());
                phase = Phase::SQUARE_DONE;
                phaseAt = millis();
            } else {
                startSquareStep();
            }
        }
        break;
    case Phase::SQUARE_DONE:
        if (canMove && millis() - phaseAt >= SQUARE_PAUSE_MS) {
            squareStep = 0;
            startSquareStep();
        }
        break;
    }
}

static void handleSerial() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 'p') {
            paused = !paused;
            Serial.println(paused ? "[TEST] PAUSED after this move (send p to resume)" : "[TEST] resumed");
        } else if (c == 'd') {
            stopSquare(true);
            setMotors(false);
            Serial.println("[TEST] motors disabled (send e to enable)");
        } else if (c == 'e') {
            setMotors(true);
            Serial.println("[TEST] motors enabled");
        }
    }
}

// ---------------------------------------------------------------------------

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n[TEST] Test 6: square + LiDAR LD06 obstacle stop + tirette");
    Serial.println("[TEST] commands: p = pause/resume, d = disable motors, e = enable");

    pinMode(TIRETTE_PIN, INPUT_PULLUP);
    lidarBegin();

    steppersBegin();
    leftWheel = connectStepperSlot(WHEEL_LEFT_SLOT);
    rightWheel = connectStepperSlot(WHEEL_RIGHT_SLOT);
    if (!leftWheel || !rightWheel) {
        Serial.println("[TEST] ERROR: a wheel is not usable, check robot_config.h");
    }
    if (leftWheel) leftWheel->setSpeedInHz(STEPPER_SLOTS[WHEEL_LEFT_SLOT].maxSpeedHz * WHEEL_SPEED_PERCENT / 100);
    if (rightWheel) rightWheel->setSpeedInHz(STEPPER_SLOTS[WHEEL_RIGHT_SLOT].maxSpeedHz * WHEEL_SPEED_PERCENT / 100);
    Serial.printf("[TEST] %.2f usteps/mm, side %.0f mm = %ld usteps, 90 deg = %ld usteps per wheel\n",
                  stepsPerMm(), SQUARE_SIDE_MM, distanceToSteps(SQUARE_SIDE_MM), angleToSteps(90));
    Serial.printf("[TEST] obstacle stop between %u and %u mm\n", (unsigned)LIDAR_MIN_MM, (unsigned)LIDAR_STOP_MM);
    setMotors(true);

    if (!tiretteIsInserted()) {
        Serial.println("[TEST] insert the tirette...");
        while (!tiretteDebounced()) {
            if (ld06.readScan()) checkObstacle(); // keep the UART buffer empty while waiting
            delay(1);
        }
    }
    Serial.println("[TEST] tirette in place, pull it to start the square");
}

void loop() {
    // Read the UART on every pass: the buffer must never overflow
    static uint32_t scans = 0;
    if (ld06.readScan()) {
        scans++;
        checkObstacle();
    }

    // Diagnostic every second. scans/s should be ~10; nearest = closest point beyond
    // LIDAR_MIN_MM (0 = none). If nearest stays constant while nothing is around,
    // the lidar sees the robot itself: raise LIDAR_MIN_MM.
    static uint32_t lastDiag = 0;
    if (millis() - lastDiag >= 1000) {
        lastDiag = millis();
        Serial.printf("[DIAG] tirette=%s run=%s step=%d/%d obst=%s nearest=%u mm @ %.0f deg scans/s=%lu crcFail=%u\n",
                      tiretteDebounced() ? "in" : "out", running ? "on" : "off", squareStep, SQUARE_STEPS,
                      obstacle ? "YES" : "no", nearestMm, nearestDeg, (unsigned long)scans,
                      ld06.getChecksumFailCount());
        scans = 0;
    }

    handleSerial();

    bool inserted = tiretteDebounced();
    if (running && inserted) {
        running = false;
        stopSquare(false);
        Serial.println("[TEST] tirette inserted -> robot stopped, pull it to restart");
    } else if (!running && !inserted) {
        running = true;
        Serial.println("[TEST] tirette pulled -> square started");
    }

    updateSquare();
}
