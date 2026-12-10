// LiDAR LD06: obstacle detection, see lidar.h.
//
// Core 0 - lidarTask()                     Core 1 - loop / strategy
//   openSerial(): find the data pin          lidar.isObstacleDetected()
//   loop every 5 ms:                           take _mutex
//     driver.readScan()                        read _points
//     new scan -> processScan()                give _mutex
//       take _mutex, copy the points
//       give _mutex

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

// ---------------------------------------------------------------------------
// Background task
// ---------------------------------------------------------------------------

void Lidar::begin() {
    // LOW = the LD06 controls its own speed (~10 turns/s)
    pinMode(LD06_PWM_PIN, OUTPUT);
    digitalWrite(LD06_PWM_PIN, LOW);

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

// New complete scan in the driver: keep the valid points, in the robot frame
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

void Lidar::printStatus() {
    static uint32_t lastTotal = 0, lastMs = 0;
    uint32_t now = millis();
    uint32_t scans = _scanTotal;
    float scansPerS = (lastMs && now > lastMs) ? (scans - lastTotal) * 1000.0f / (now - lastMs) : 0;
    lastTotal = scans;
    lastMs = now;

    xSemaphoreTake(_mutex, portMAX_DELAY);
    uint16_t points = _pointCount;
    xSemaphoreGive(_mutex);

    Serial.printf("[LIDAR] %s scans/s=%.1f points=%u crcFail=%u\n",
                  isScanning() ? "ok" : "NO SCAN", scansPerS, points, _crcFailCount);
}

void Lidar::printTeleplot() {
    // Copy under the mutex, print outside: printing is slow, the task must not wait
    static LidarPoint points[LD06_MAX_POINTS];
    xSemaphoreTake(_mutex, portMAX_DELAY);
    uint16_t pointCount = _pointCount;
    memcpy(points, _points, pointCount * sizeof(LidarPoint));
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
}
