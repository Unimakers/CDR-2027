// TEST 5 C++: LiDAR LD06 on the main board
// RESULTS : N/A
//
// Wiring: LD06 on J5 (data on GPIO8, PWM on GPIO18, see board_pins.h). No motor, no 24V needed.
// Expected: the point cloud in teleplot (https://teleplot.fr/, 115200 baud), XY view.
// To run it: copy this file over src/main.cpp.

#include <Arduino.h>
#include "config.h"
#include "ld06/ld06.h"

// Global: the 2 scan buffers take ~38 kB, far too much for the stack
LD06 ld06(Serial1, LD06_PWM_PIN);

// Opens Serial1 with RX on rxPin and counts the bytes received in 1 s
// (a running LD06 sends ~17 kB/s)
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

void setup() {
    Serial.begin(115200);
    delay(1000);

    // PWM input of the LD06 held LOW = internal speed control (~10 turns/s)
    pinMode(LD06_PWM_PIN, OUTPUT);
    digitalWrite(LD06_PWM_PIN, LOW);

    // Big RX buffer: printing a scan at 115200 baud blocks the loop ~0.4 s,
    // the 256-byte default would overflow meanwhile
    Serial1.setRxBufferSize(16384);

    // Do NOT call ld06.init(): it opens Serial1 on the default pins, wrong on this board.
    // The PCB nets "RX"/"TX" may be named from the lidar side: find on which pin the data
    // really arrives and keep it.
    const int MIN_BYTES = 1000;
    if (listenOn(LD06_RX_PIN, LD06_TX_PIN) >= MIN_BYTES) {
        Serial.printf("[LIDAR] OK, data on GPIO%d\n", LD06_RX_PIN);
    } else if (listenOn(LD06_TX_PIN, LD06_RX_PIN) >= MIN_BYTES) {
        Serial.printf("[LIDAR] data on GPIO%d: swap LD06_RX_PIN/LD06_TX_PIN in board_pins.h\n", LD06_TX_PIN);
    } else {
        Serial.println("[LIDAR] no data on GPIO8 nor GPIO9: does the lidar spin? check J5 (5V, GND, TX)");
    }
}

void loop() {
    if (ld06.readScan()) {
        ld06.printScanTeleplot(Serial);
    }
}
