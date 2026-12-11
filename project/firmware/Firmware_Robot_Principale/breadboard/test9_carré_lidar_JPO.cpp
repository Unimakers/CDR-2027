// Test JPO: square path with 200 mm sides and LD06 obstacle stop.
// Insert the tirette at boot, then remove it to start or restart the square.
// The square repeats until the tirette is inserted again.

#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "ld06/ld06.h"
#include "steppers.h"

// Local test wiring: wheels on J4/J7 (slots 0/1), tirette to GND, LD06 on J5.
static constexpr int LEFT_WHEEL_SLOT = 0;
static constexpr int RIGHT_WHEEL_SLOT = 1;
static constexpr uint8_t LEFT_STEP_GPIO = 41;
static constexpr uint8_t LEFT_DIR_GPIO = 42;
static constexpr uint8_t RIGHT_STEP_GPIO = 4;
static constexpr uint8_t RIGHT_DIR_GPIO = 5;
static constexpr uint8_t MOTOR_ENABLE_GPIO = 1;
static constexpr uint8_t TIRETTE_GPIO = 21;
static constexpr uint8_t LIDAR_RX_GPIO = 8;
static constexpr uint8_t LIDAR_TX_GPIO = 9;
static constexpr uint8_t LIDAR_PWM_GPIO = 18;
static constexpr uint32_t LIDAR_BAUD = 230400;

static constexpr float WHEEL_DIAMETER_MM = 68.0f;
static constexpr float WHEEL_BASE_MM = 250.0f;
static constexpr float SQUARE_SIDE_MM = 200.0f;
static constexpr int WHEEL_SPEED_PERCENT = 50;
static constexpr int TURN_DIRECTION = 1;
static constexpr int SQUARE_STEPS = 8;
static constexpr uint32_t SETTLE_MS = 300;
static constexpr uint32_t SQUARE_PAUSE_MS = 2000;

static constexpr uint16_t LIDAR_MIN_MM = 120;
static constexpr uint16_t LIDAR_STOP_MM = 300;
static constexpr uint8_t LIDAR_MIN_INTENSITY = 10;
static constexpr uint8_t LOCAL_OBSTACLE_MIN_POINTS = 3;
static constexpr uint32_t OBSTACLE_CLEAR_MS = 500;
static constexpr uint32_t LIDAR_TIMEOUT_MS = 500;
static constexpr uint8_t TIRETTE_INSERTED_LEVEL = LOW;
static constexpr uint32_t TIRETTE_DEBOUNCE_MS = 50;

LD06 ld06(Serial1, LIDAR_PWM_GPIO);

static FastAccelStepper* leftWheel = nullptr;
static FastAccelStepper* rightWheel = nullptr;
static bool paused = false;
static bool motorsOn = false;
static bool running = false;

enum class Phase { WAIT, MOVING, SETTLE, SQUARE_DONE };
static Phase phase = Phase::WAIT;
static int squareStep = 0;
static uint32_t phaseAt = 0;
static long targetLeft = 0;
static long targetRight = 0;
static bool moveInterrupted = false;

static bool obstacle = false;
static uint32_t obstacleSeenAt = 0;
static uint32_t lastScanAt = 0;
static uint16_t nearestMm = 0;
static float nearestDeg = 0.0f;

static bool tiretteIsInserted()
{
  return digitalRead(TIRETTE_GPIO) == TIRETTE_INSERTED_LEVEL;
}

static bool tiretteDebounced()
{
  static bool stable = tiretteIsInserted();
  static bool last = stable;
  static uint32_t changedAt = 0;
  const bool now = tiretteIsInserted();
  if (now != last) {
    last = now;
    changedAt = millis();
  } else if (now != stable && millis() - changedAt >= TIRETTE_DEBOUNCE_MS) {
    stable = now;
  }
  return stable;
}

static int listenOn(int rxPin, int txPin)
{
  Serial1.end();
  Serial1.setRxBufferSize(16384);
  Serial1.begin(LIDAR_BAUD, SERIAL_8N1, rxPin, txPin);
  delay(20);
  while (Serial1.available()) Serial1.read();

  int bytesReceived = 0;
  const uint32_t startedAt = millis();
  while (millis() - startedAt < 1000) {
    while (Serial1.available()) {
      Serial1.read();
      bytesReceived++;
    }
    delay(1);
  }
  Serial.printf("[LIDAR] RX GPIO%d: %d bytes/s\n", rxPin, bytesReceived);
  return bytesReceived;
}

static void lidarBegin()
{
  pinMode(LIDAR_PWM_GPIO, OUTPUT);
  digitalWrite(LIDAR_PWM_GPIO, LOW);

  if (listenOn(LIDAR_RX_GPIO, LIDAR_TX_GPIO) >= 1000) {
    Serial.printf("[LIDAR] ready on GPIO%d\n", LIDAR_RX_GPIO);
  } else if (listenOn(LIDAR_TX_GPIO, LIDAR_RX_GPIO) >= 1000) {
    Serial.printf("[LIDAR] ready on GPIO%d (TX/RX swapped)\n", LIDAR_TX_GPIO);
  } else {
    Serial.println("[LIDAR] no data on GPIO8/9; movement will remain stopped");
  }
}

static void checkObstacle()
{
  lastScanAt = millis();
  uint16_t closePoints = 0;
  nearestMm = 0;

  for (uint16_t i = 0; i < ld06.getNbPointsInScan(); i++) {
    DataPoint* point = ld06.getPoints(i);
    if (point->distance < LIDAR_MIN_MM || point->intensity < LIDAR_MIN_INTENSITY) continue;

    if (nearestMm == 0 || point->distance < nearestMm) {
      nearestMm = point->distance;
      nearestDeg = point->angle;
    }
    if (point->distance < LIDAR_STOP_MM) closePoints++;
  }

  if (closePoints >= LOCAL_OBSTACLE_MIN_POINTS) {
    if (!obstacle) {
      Serial.printf("[OBSTACLE] %u points within %u mm; stopping\n",
                    closePoints, LIDAR_STOP_MM);
    }
    obstacle = true;
    obstacleSeenAt = millis();
  }
}

static bool robotBlocked()
{
  if (obstacle && millis() - obstacleSeenAt >= OBSTACLE_CLEAR_MS) {
    obstacle = false;
    Serial.println("[OBSTACLE] path clear");
  }

  static bool lidarLost = false;
  const bool lost = millis() - lastScanAt >= LIDAR_TIMEOUT_MS;
  if (lost != lidarLost) {
    lidarLost = lost;
    Serial.println(lost ? "[OBSTACLE] no LiDAR scan; stopping" : "[OBSTACLE] LiDAR back");
  }
  return obstacle || lost;
}

static long distanceToSteps(float distanceMm)
{
  const float stepsPerMm =
      stepperSlotStepsPerRev(LEFT_WHEEL_SLOT) / (PI * WHEEL_DIAMETER_MM);
  return lroundf(distanceMm * stepsPerMm);
}

static long angleToSteps(float angleDeg)
{
  return distanceToSteps(angleDeg * PI / 180.0f * (WHEEL_BASE_MM / 2.0f));
}

static void setMotors(bool enabled)
{
  stepperMotorsEnable(enabled);
  motorsOn = enabled;
}

static bool wheelsRunning()
{
  return (leftWheel && leftWheel->isRunning()) ||
         (rightWheel && rightWheel->isRunning());
}

static void moveWheels(const char* label, long leftSteps, long rightSteps)
{
  Serial.printf("[MOVE] %s: left %+ld, right %+ld microsteps\n",
                label, leftSteps, rightSteps);
  targetLeft = leftWheel->getCurrentPosition() + leftSteps;
  targetRight = rightWheel->getCurrentPosition() + rightSteps;
  leftWheel->moveTo(targetLeft);
  rightWheel->moveTo(targetRight);
}

static void startSquareStep()
{
  if (squareStep % 2 == 0) {
    const long steps = distanceToSteps(SQUARE_SIDE_MM);
    moveWheels("forward", steps, steps);
  } else {
    const long steps = angleToSteps(TURN_DIRECTION * 90.0f);
    moveWheels("turn", -steps, steps);
  }
  phase = Phase::MOVING;
}

static void stopSquare(bool hard)
{
  if (leftWheel) {
    if (hard) leftWheel->forceStop();
    else leftWheel->stopMove();
  }
  if (rightWheel) {
    if (hard) rightWheel->forceStop();
    else rightWheel->stopMove();
  }
  phase = Phase::WAIT;
  moveInterrupted = false;
}

static void updateSquare()
{
  const bool blocked = robotBlocked();
  const bool canMove = running && !paused && motorsOn && !blocked;

  switch (phase) {
    case Phase::WAIT:
      if (canMove && !wheelsRunning()) {
        squareStep = 0;
        startSquareStep();
      }
      break;

    case Phase::MOVING:
      if (blocked) {
        if (!moveInterrupted) {
          leftWheel->stopMove();
          rightWheel->stopMove();
          moveInterrupted = true;
        }
      } else if (moveInterrupted) {
        if (!wheelsRunning()) {
          Serial.println("[MOVE] resuming interrupted segment");
          leftWheel->moveTo(targetLeft);
          rightWheel->moveTo(targetRight);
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
          Serial.println("[TEST] 20 cm square complete");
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

static void handleSerial()
{
  while (Serial.available()) {
    const char command = Serial.read();
    if (command == 'p') {
      paused = !paused;
      Serial.println(paused ? "[TEST] paused after current segment" : "[TEST] resumed");
    } else if (command == 'd') {
      stopSquare(true);
      setMotors(false);
    } else if (command == 'e') {
      setMotors(true);
    }
  }
}

static bool localPinsMatchBoardConfig()
{
  return STEPPER_SLOTS[LEFT_WHEEL_SLOT].stepPin == LEFT_STEP_GPIO &&
         STEPPER_SLOTS[LEFT_WHEEL_SLOT].dirPin == LEFT_DIR_GPIO &&
         STEPPER_SLOTS[RIGHT_WHEEL_SLOT].stepPin == RIGHT_STEP_GPIO &&
         STEPPER_SLOTS[RIGHT_WHEEL_SLOT].dirPin == RIGHT_DIR_GPIO &&
         MOTORS_EN_PIN == MOTOR_ENABLE_GPIO;
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("[TEST9] JPO square: 200 mm sides + LD06 obstacle stop");
  Serial.println("[TEST9] insert tirette at boot, pull to start; p= pause, d/e= motors");

  pinMode(TIRETTE_GPIO, INPUT_PULLUP);

  steppersBegin();
  if (!localPinsMatchBoardConfig()) {
    Serial.println("[TEST9] local pin map does not match STEPPER_SLOTS/board_pins.h");
    while (true) delay(1000);
  }

  leftWheel = connectStepperSlot(LEFT_WHEEL_SLOT);
  rightWheel = connectStepperSlot(RIGHT_WHEEL_SLOT);
  if (!leftWheel || !rightWheel) {
    stepperMotorsEnable(false);
    Serial.println("[TEST9] ERROR: wheel slot initialization failed");
    while (true) delay(1000);
  }

  const int leftSpeed = STEPPER_SLOTS[LEFT_WHEEL_SLOT].maxSpeedHz * WHEEL_SPEED_PERCENT / 100;
  const int rightSpeed = STEPPER_SLOTS[RIGHT_WHEEL_SLOT].maxSpeedHz * WHEEL_SPEED_PERCENT / 100;
  leftWheel->setSpeedInHz(leftSpeed);
  rightWheel->setSpeedInHz(rightSpeed);

  lidarBegin();
  setMotors(true);

  if (!tiretteIsInserted()) {
    Serial.println("[TEST9] waiting for tirette insertion");
    while (!tiretteDebounced()) {
      if (ld06.readScan()) checkObstacle();
      delay(1);
    }
  }
  Serial.println("[TEST9] tirette inserted; pull it to start");
}

void loop()
{
  static uint32_t scans = 0;
  if (ld06.readScan()) {
    scans++;
    checkObstacle();
  }

  static uint32_t lastDiagnostic = 0;
  if (millis() - lastDiagnostic >= 1000) {
    lastDiagnostic = millis();
    Serial.printf("[DIAG] tirette=%s run=%s segment=%d/%d obstacle=%s nearest=%u mm scans/s=%lu crcFail=%u\n",
                  tiretteDebounced() ? "in" : "out",
                  running ? "on" : "off",
                  squareStep, SQUARE_STEPS,
                  obstacle ? "yes" : "no",
                  nearestMm, (unsigned long)scans,
                  ld06.getChecksumFailCount());
    scans = 0;
  }

  handleSerial();

  const bool inserted = tiretteDebounced();
  if (running && inserted) {
    running = false;
    stopSquare(false);
    Serial.println("[TEST9] tirette inserted; robot stopped");
  } else if (!running && !inserted) {
    running = true;
    Serial.println("[TEST9] tirette pulled; square started");
  }

  updateSquare();
}
