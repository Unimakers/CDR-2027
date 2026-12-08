// LiDAR LD06: obstacle detection and beacon localisation, see lidar.h.
//
// Core 0 - lidarTask()                     Core 1 - loop / strategy
//   openSerial(): find the data pin          lidar.isObstacleDetected()
//   loop every 5 ms:                         lidar.getRobotPose()
//     driver.readScan()                        take _mutex
//     new scan -> processScan()                read _points / _pose
//       take _mutex, copy the points           give _mutex
//       give _mutex
//       find the beacons, localise
//       take _mutex, publish, give _mutex
// The task is the only writer: it reads its own data without the mutex.

#include "lidar.h"
#include "ld06/ld06.h"

// 38 kB of scan buffers: global, never on a stack. Only the lidar task uses it.
static LD06 driver(Serial1, LD06_PWM_PIN);

#define LD06_RX_BUFFER_SIZE 4096 // the task empties it every 5 ms (~85 bytes)
#define LD06_PROBE_MS 300        // listening time per pin when looking for the data
#define LD06_PROBE_MIN_BYTES 1000 // a running LD06 sends ~17 kB/s

// Angle brought back into -180..180 degrees
static float normalizeAngle(float deg) {
    while (deg > 180.0f) deg -= 360.0f;
    while (deg <= -180.0f) deg += 360.0f;
    return deg;
}

static float distanceBetween(float x1, float y1, float x2, float y2) {
    return sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
}

// ---------------------------------------------------------------------------
// Background task
// ---------------------------------------------------------------------------

void Lidar::begin() {
    // LOW = the LD06 controls its own speed (~10 turns/s)
    pinMode(LD06_PWM_PIN, OUTPUT);
    digitalWrite(LD06_PWM_PIN, LOW);

    if (!BEACON_POSITIONS_SET) {
        Serial.println("[CONFIG] BEACON_POSITIONS_SET is false: lidar localisation disabled");
    }

    _mutex = xSemaphoreCreateMutex();
    // Core 0 = communication core, the Arduino loop runs on core 1
    xTaskCreatePinnedToCore(lidarTask, "lidar", 6144, this, 1, nullptr, 0);
    Serial.println("[LIDAR] background task started, looking for the LD06 data...");
}

void Lidar::lidarTask(void* param) {
    Lidar* self = static_cast<Lidar*>(param);
    self->openSerial();
    driver.setUpsideDown(LD06_UPSIDE_DOWN);
    for (;;) {
        if (driver.readScan()) {
            self->processScan();
        }
        self->_crcFailCount = driver.getChecksumFailCount();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

// Opens Serial1 with RX on rxPin and counts the bytes received during LD06_PROBE_MS
static int countBytesOn(int rxPin, int txPin) {
    Serial1.end();
    Serial1.setRxBufferSize(LD06_RX_BUFFER_SIZE); // only works while the UART is closed
    Serial1.begin(LD06_BAUDRATE, SERIAL_8N1, rxPin, txPin);
    vTaskDelay(pdMS_TO_TICKS(20));
    while (Serial1.available()) Serial1.read(); // glitch bytes of the pin switch
    int n = 0;
    uint32_t t0 = millis();
    while (millis() - t0 < LD06_PROBE_MS) {
        while (Serial1.available()) {
            Serial1.read();
            n++;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    return n;
}

// The PCB nets "RX"/"TX" may be named from the lidar side: listen on both pins in turn
// until the data shows up (also waits for an LD06 powered later), and keep that pin.
// Never call driver.init(): it opens Serial1 on the default pins, wrong on this board.
void Lidar::openSerial() {
    int rxPin = LD06_RX_PIN;
    int txPin = LD06_TX_PIN;
    uint32_t t0 = millis();
    bool warned = false;
    while (countBytesOn(rxPin, txPin) < LD06_PROBE_MIN_BYTES) {
        int swap = rxPin;
        rxPin = txPin;
        txPin = swap;
        if (!warned && millis() - t0 > 5000) {
            Serial.printf("[LIDAR] no data on GPIO%d nor GPIO%d after 5 s: does it spin? check J5 (5V, GND, TX)\n",
                          LD06_RX_PIN, LD06_TX_PIN);
            warned = true;
        }
    }
    Serial.printf("[LIDAR] data on GPIO%d\n", rxPin);
    if (rxPin != LD06_RX_PIN) {
        Serial.println("[LIDAR] TX/RX swapped: swap LD06_RX_PIN and LD06_TX_PIN in board_pins.h");
    }
}

// New complete scan in the driver: keep the valid points in the robot frame, then look
// for the beacons and the robot pose
void Lidar::processScan() {
    xSemaphoreTake(_mutex, portMAX_DELAY);
    _pointCount = 0;
    uint16_t n = driver.getNbPointsInScan();
    for (uint16_t i = 0; i < n && _pointCount < LD06_MAX_POINTS; i++) {
        DataPoint* p = driver.getPoints(i);
        // MIN hides the robot's own chassis; 0 mm = invalid measure
        if (p->distance < LD06_MIN_DISTANCE || p->distance > LD06_MAX_DISTANCE) continue;
        if (p->intensity < LD06_INTENSITY_THRESHOLD) continue;
        LidarPoint& out = _points[_pointCount++];
        out.angle = normalizeAngle(p->angle - LD06_OFFSET_ANGLE); // lidar frame -> robot frame
        out.distance = p->distance;
        out.intensity = p->intensity;
    }
    _lastScanMs = millis();
    _scanTotal++;
    xSemaphoreGive(_mutex);

    // Heavy part outside the mutex: the main code never waits for it
    float spotX[LD06_MAX_SPOTS];
    float spotY[LD06_MAX_SPOTS];
    uint8_t spotCount = 0;
    findSpots(spotX, spotY, spotCount);
    LidarPose pose;
    bool found = BEACON_POSITIONS_SET && locateOnBeacons(spotX, spotY, spotCount, pose);

    xSemaphoreTake(_mutex, portMAX_DELAY);
    for (uint8_t i = 0; i < spotCount; i++) {
        _spotX[i] = spotX[i];
        _spotY[i] = spotY[i];
    }
    _spotCount = spotCount;
    if (found) {
        _pose = pose;
        _poseFound = true;
        _hint = pose; // the next scan is searched around this pose
    }
    xSemaphoreGive(_mutex);
}

// ---------------------------------------------------------------------------
// Beacons
// ---------------------------------------------------------------------------

// A group of consecutive bright points
struct BrightGroup {
    float sumX, sumY;          // to compute the center
    uint8_t count;
    float firstX, firstY;      // ends, to compute the width
    float lastX, lastY;
    float firstAngle, firstDistance;
    float lastAngle, lastDistance;
};

// true if the point (angle, distance) continues the group (same object)
static bool continuesGroup(const BrightGroup& g, float angle, float distance) {
    return fabsf(normalizeAngle(angle - g.lastAngle)) <= BEACON_MAX_GAP_DEG &&
           fabsf(distance - g.lastDistance) <= BEACON_MAX_DEPTH_JUMP_MM;
}

// Beacon candidates = groups of points brighter than BEACON_MIN_INTENSITY, small enough
// to be a beacon. Results in the robot frame (mm from the robot center).
void Lidar::findSpots(float* spotX, float* spotY, uint8_t& spotCount) {
    static BrightGroup groups[LD06_MAX_SPOTS]; // static: keeps the task stack small
    uint8_t groupCount = 0;
    BrightGroup* current = nullptr;

    // The points are in rotation order: neighbours in the array are neighbours in angle
    for (uint16_t i = 0; i < _pointCount; i++) {
        const LidarPoint& p = _points[i];
        if (p.intensity < BEACON_MIN_INTENSITY) continue;
        float rad = p.angle * PI / 180.0f;
        float x = LD06_OFFSET_X + p.distance * cosf(rad);
        float y = LD06_OFFSET_Y + p.distance * sinf(rad);
        if (!current || !continuesGroup(*current, p.angle, p.distance)) {
            if (groupCount >= LD06_MAX_SPOTS) break; // too many bright things, keep the first ones
            current = &groups[groupCount++];
            current->sumX = 0;
            current->sumY = 0;
            current->count = 0;
            current->firstX = x;
            current->firstY = y;
            current->firstAngle = p.angle;
            current->firstDistance = p.distance;
        }
        current->sumX += x;
        current->sumY += y;
        current->count++;
        current->lastX = x;
        current->lastY = y;
        current->lastAngle = p.angle;
        current->lastDistance = p.distance;
    }

    // A beacon sitting where the scan starts is cut in two (end of array + start of array):
    // glue the last group back onto the first one
    if (groupCount >= 2) {
        BrightGroup& first = groups[0];
        BrightGroup& last = groups[groupCount - 1];
        if (continuesGroup(last, first.firstAngle, first.firstDistance)) {
            first.sumX += last.sumX;
            first.sumY += last.sumY;
            first.count += last.count;
            first.firstX = last.firstX;
            first.firstY = last.firstY;
            groupCount--;
        }
    }

    spotCount = 0;
    for (uint8_t g = 0; g < groupCount; g++) {
        const BrightGroup& group = groups[g];
        if (group.count < BEACON_MIN_POINTS) continue; // a single bright point = noise
        float width = distanceBetween(group.firstX, group.firstY, group.lastX, group.lastY);
        if (width > BEACON_MAX_WIDTH_MM) continue; // too wide for a beacon (reflective robot side...)
        spotX[spotCount] = group.sumX / group.count;
        spotY[spotCount] = group.sumY / group.count;
        spotCount++;
    }
}

// Rotation + translation that best puts the 3 matched spots (robot frame) on the beacons
// (table frame): least squares, closed form in 2D. Returns the mean gap in mm.
static float fitPose(const float* spotX, const float* spotY, const int* match,
                     const float* bx, const float* by, LidarPose& pose) {
    float cpx = 0, cpy = 0, cbx = 0, cby = 0; // centers of both triangles
    for (int k = 0; k < BEACON_COUNT; k++) {
        cpx += spotX[match[k]];
        cpy += spotY[match[k]];
        cbx += bx[k];
        cby += by[k];
    }
    cpx /= BEACON_COUNT;
    cpy /= BEACON_COUNT;
    cbx /= BEACON_COUNT;
    cby /= BEACON_COUNT;
    float sumDot = 0, sumCross = 0;
    for (int k = 0; k < BEACON_COUNT; k++) {
        float px = spotX[match[k]] - cpx, py = spotY[match[k]] - cpy;
        float qx = bx[k] - cbx, qy = by[k] - cby;
        sumDot += px * qx + py * qy;
        sumCross += px * qy - py * qx;
    }
    float theta = atan2f(sumCross, sumDot); // robot heading in the table frame
    float c = cosf(theta), s = sinf(theta);
    // Robot center = where the robot-frame origin lands
    pose.x = cbx - (c * cpx - s * cpy);
    pose.y = cby - (s * cpx + c * cpy);
    pose.theta = theta * 180.0f / PI;

    float error = 0;
    for (int k = 0; k < BEACON_COUNT; k++) {
        float px = spotX[match[k]], py = spotY[match[k]];
        error += distanceBetween(pose.x + c * px - s * py, pose.y + s * px + c * py, bx[k], by[k]);
    }
    pose.error = error / BEACON_COUNT;
    return pose.error;
}

// Picks the 3 spots whose triangle matches the known beacon triangle, then computes the
// robot pose that puts them on the beacons. Returns false if no triple matches.
//
// Why the estimated pose is needed: the other team's beacons are usually our triangle
// turned by 180 deg around the table center. Seen from the robot, both triangles look the
// same, so each gives a valid pose: we keep the one close to where the robot thinks it is.
bool Lidar::locateOnBeacons(const float* spotX, const float* spotY, uint8_t spotCount, LidarPose& pose) {
    if (spotCount < BEACON_COUNT) return false;

    xSemaphoreTake(_mutex, portMAX_DELAY);
    bool hintSet = _hintSet;
    LidarPose hint = _hint;
    xSemaphoreGive(_mutex);
    if (!hintSet) return false;

    // Known beacons in the table frame, mirrored for the other team
    float bx[BEACON_COUNT], by[BEACON_COUNT];
    for (int k = 0; k < BEACON_COUNT; k++) {
        bx[k] = _mirrored ? TABLE_LENGTH_MM - BEACON_X_MM[k] : BEACON_X_MM[k];
        by[k] = BEACON_Y_MM[k];
    }
    float side01 = distanceBetween(bx[0], by[0], bx[1], by[1]);
    float side12 = distanceBetween(bx[1], by[1], bx[2], by[2]);
    float side02 = distanceBetween(bx[0], by[0], bx[2], by[2]);
    // Sign of the cross product = turning direction of beacon 0 -> 1 -> 2. Checked on the
    // measured triangle too: rejects the mirror image of an isosceles beacon triangle.
    float knownCross = (bx[1] - bx[0]) * (by[2] - by[0]) - (by[1] - by[0]) * (bx[2] - bx[0]);

    // Try every ordered triple of spots (at most 16 x 15 x 14). Each triple with the right
    // side lengths and turning direction gives a pose; keep the one closest to the hint.
    float bestJump = BEACON_MAX_JUMP_MM;
    bool found = false;
    for (int i = 0; i < spotCount; i++) {
        for (int j = 0; j < spotCount; j++) {
            if (j == i) continue;
            if (fabsf(distanceBetween(spotX[i], spotY[i], spotX[j], spotY[j]) - side01) > BEACON_MAX_ERROR_MM) continue;
            for (int l = 0; l < spotCount; l++) {
                if (l == i || l == j) continue;
                if (fabsf(distanceBetween(spotX[j], spotY[j], spotX[l], spotY[l]) - side12) > BEACON_MAX_ERROR_MM) continue;
                if (fabsf(distanceBetween(spotX[i], spotY[i], spotX[l], spotY[l]) - side02) > BEACON_MAX_ERROR_MM) continue;
                float cross = (spotX[j] - spotX[i]) * (spotY[l] - spotY[i]) - (spotY[j] - spotY[i]) * (spotX[l] - spotX[i]);
                if (cross * knownCross <= 0) continue;

                int match[BEACON_COUNT] = {i, j, l};
                LidarPose candidate;
                if (fitPose(spotX, spotY, match, bx, by, candidate) > BEACON_MAX_ERROR_MM) continue;
                float jump = distanceBetween(candidate.x, candidate.y, hint.x, hint.y);
                if (fabsf(normalizeAngle(candidate.theta - hint.theta)) > BEACON_MAX_HEADING_JUMP_DEG) continue;
                if (jump >= bestJump) continue;
                bestJump = jump;
                pose = candidate;
                found = true;
            }
        }
    }
    if (!found) return false;
    pose.timeMs = _lastScanMs;
    return true;
}

// ---------------------------------------------------------------------------
// Public API (called from the main code)
// ---------------------------------------------------------------------------

bool Lidar::isScanning() {
    return _scanTotal > 0 && millis() - _lastScanMs < LD06_TIMEOUT_MS;
}

// Number of points of the sector closer than maxDistance_mm, and the closest one
uint16_t Lidar::countPoints(ObstacleDirection direction, float maxDistance_mm, float& nearest_mm,
                            float& nearestAngle_deg) {
    nearest_mm = 0;
    nearestAngle_deg = 0;
    if (direction == ObstacleDirection::None || !_mutex) return 0;
    float center = (direction == ObstacleDirection::Rear) ? 180.0f : 0.0f;
    float halfWidth = 180.0f;
    if (direction == ObstacleDirection::Front) halfWidth = OBSTACLE_FRONT_ANGLE_DEG;
    if (direction == ObstacleDirection::Rear) halfWidth = OBSTACLE_REAR_ANGLE_DEG;

    uint16_t count = 0;
    xSemaphoreTake(_mutex, portMAX_DELAY);
    for (uint16_t i = 0; i < _pointCount; i++) {
        const LidarPoint& p = _points[i];
        if (fabsf(normalizeAngle(p.angle - center)) > halfWidth) continue;
        if (nearest_mm == 0 || p.distance < nearest_mm) {
            nearest_mm = p.distance;
            nearestAngle_deg = p.angle;
        }
        if (p.distance < maxDistance_mm) count++;
    }
    xSemaphoreGive(_mutex);
    return count;
}

bool Lidar::isObstacleDetected(ObstacleDirection direction, float stopDistance_mm) {
    if (direction == ObstacleDirection::None) return false;
    if (!isScanning()) return true; // blind: safer to stop than to drive into something
    float nearest, angle;
    return countPoints(direction, stopDistance_mm, nearest, angle) >= OBSTACLE_MIN_POINTS;
}

float Lidar::getNearestObstacle(ObstacleDirection direction, float* angle_deg) {
    float nearest, angle;
    countPoints(direction, 0, nearest, angle);
    if (angle_deg) *angle_deg = angle;
    return nearest;
}

bool Lidar::getRobotPose(LidarPose& pose) {
    if (!_mutex) return false;
    bool fresh = false;
    xSemaphoreTake(_mutex, portMAX_DELAY);
    if (_poseFound && millis() - _pose.timeMs <= LD06_POSE_MAX_AGE_MS) {
        pose = _pose;
        fresh = true;
    }
    xSemaphoreGive(_mutex);
    return fresh;
}

void Lidar::setEstimatedPose(float x_mm, float y_mm, float theta_deg) {
    if (!_mutex) return;
    xSemaphoreTake(_mutex, portMAX_DELAY);
    _hint.x = x_mm;
    _hint.y = y_mm;
    _hint.theta = normalizeAngle(theta_deg);
    _hintSet = true;
    xSemaphoreGive(_mutex);
}

void Lidar::mirrorBeacons(bool mirrored) {
    _mirrored = mirrored;
    Serial.println(mirrored ? "[LIDAR] beacons mirrored (x -> 3000 - x)" : "[LIDAR] beacons as in robot_config.h");
}

void Lidar::printStatus() {
    static uint32_t lastTotal = 0, lastMs = 0;
    uint32_t now = millis();
    uint32_t scans = _scanTotal;
    float scansPerS = (lastMs && now > lastMs) ? (scans - lastTotal) * 1000.0f / (now - lastMs) : 0;
    lastTotal = scans;
    lastMs = now;

    LidarPose pose;
    bool posed = getRobotPose(pose);
    xSemaphoreTake(_mutex, portMAX_DELAY);
    uint16_t points = _pointCount;
    uint8_t spots = _spotCount;
    xSemaphoreGive(_mutex);

    Serial.printf("[LIDAR] %s scans/s=%.1f points=%u crcFail=%u spots=%u ",
                  isScanning() ? "ok" : "NO SCAN", scansPerS, points, _crcFailCount, spots);
    if (posed) {
        Serial.printf("pose x=%.0f y=%.0f theta=%.1f err=%.0f mm\n", pose.x, pose.y, pose.theta, pose.error);
    } else if (!BEACON_POSITIONS_SET) {
        Serial.println("pose disabled (BEACON_POSITIONS_SET)");
    } else if (!_hintSet) {
        Serial.println("pose: call setEstimatedPose() first");
    } else {
        Serial.println("pose none");
    }
}

void Lidar::printTeleplot() {
    // Copy under the mutex, print outside: printing is slow, the task must not wait
    static LidarPoint points[LD06_MAX_POINTS];
    float spotX[LD06_MAX_SPOTS], spotY[LD06_MAX_SPOTS];
    xSemaphoreTake(_mutex, portMAX_DELAY);
    uint16_t pointCount = _pointCount;
    uint8_t spotCount = _spotCount;
    memcpy(points, _points, pointCount * sizeof(LidarPoint));
    memcpy(spotX, _spotX, spotCount * sizeof(float));
    memcpy(spotY, _spotY, spotCount * sizeof(float));
    xSemaphoreGive(_mutex);

    Serial.print(">lidar:");
    for (uint16_t i = 0; i < pointCount; i++) {
        float rad = points[i].angle * PI / 180.0f;
        Serial.print((int)(LD06_OFFSET_X + points[i].distance * cosf(rad)));
        Serial.print(':');
        Serial.print((int)(LD06_OFFSET_Y + points[i].distance * sinf(rad)));
        Serial.print(';');
    }
    Serial.println("|xy");

    Serial.print(">beacons:");
    for (uint8_t i = 0; i < spotCount; i++) {
        Serial.print((int)spotX[i]);
        Serial.print(':');
        Serial.print((int)spotY[i]);
        Serial.print(';');
    }
    Serial.println("|xy");
}
