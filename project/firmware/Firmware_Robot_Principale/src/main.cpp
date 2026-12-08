// TEST 8 C++: switches on the PCF8574 + push buttons + tirette
// RESULTS : N/A
//
// Reads every input of the board and prints a line each time one changes:
//   - switch1..switch5 on the PCF8574 ICM1 (I2C, PCF_ADDR), P7..P3, contact to GND
//   - Button1 (GPIO48), Button2 (GPIO47), tirette (GPIO21), contact to GND, INPUT_PULLUP
// A full state line is also printed every STATUS_PERIOD_MS.
// Expected: everything "open" at rest, "CLOSED" while the switch / button is pressed.
//   - PCF not at PCF_ADDR: the test scans 0x20-0x27 (PCF8574) and 0x38-0x3F (PCF8574A),
//     uses the address found and says which value to put in board_pins.h
//   - "[PCF] not found" anywhere = PCF not powered (3V3), not soldered, SDA/SCL: run test 1
//   - a switch always CLOSED = short to GND / connector wired backwards
//   - Button1 stuck or weird: GPIO48 also drives the onboard RGB LED of the DevKitC-1 v1.0
// No 24V needed: USB is enough (3V3 powers the PCF).
// To run it: copy this file over src/main.cpp.

#include <Arduino.h>
#include <Wire.h>
#include "config.h"

#define POLL_PERIOD_MS 20     // also acts as debounce
#define STATUS_PERIOD_MS 2000

struct GpioInput {
    const char *name;
    uint8_t pin;
};

static const GpioInput GPIO_INPUTS[] = {
    {"Button1", BUTTON_1_PIN},
    {"Button2", BUTTON_2_PIN},
    {"Tirette", TIRETTE_PIN},
};
#define GPIO_INPUT_COUNT (sizeof(GPIO_INPUTS) / sizeof(GPIO_INPUTS[0]))

// ---------------------------------------------------------------------------
// PCF8574
// ---------------------------------------------------------------------------

static uint8_t pcfAddr = PCF_ADDR; // replaced by the scan if the PCF is elsewhere

static bool i2cPresent(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

// PCF8574(T) = 0x20 + A2A1A0, PCF8574A(T) = 0x38 + A2A1A0
static bool pcfFind() {
    if (i2cPresent(pcfAddr)) return true;
    Serial.printf("[PCF] no answer at PCF_ADDR 0x%02X, scanning 0x20-0x27 and 0x38-0x3F...\n", PCF_ADDR);
    const uint8_t bases[] = {0x20, 0x38};
    for (uint8_t base : bases) {
        for (uint8_t a = base; a < base + 8; a++) {
            if (i2cPresent(a)) {
                pcfAddr = a;
                Serial.printf("[PCF] found at 0x%02X -> set PCF_ADDR to 0x%02X in board_pins.h\n", a, a);
                return true;
            }
        }
    }
    return false;
}

// Quasi-bidirectional pins: writing 1 turns on the weak pull-up so the pin can be read.
static bool pcfWrite(uint8_t value) {
    Wire.beginTransmission(pcfAddr);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}

// Returns false if the PCF does not answer.
static bool pcfRead(uint8_t &value) {
    if (Wire.requestFrom(pcfAddr, (uint8_t)1) != 1) return false;
    value = Wire.read();
    return true;
}

static bool switchClosed(uint8_t pcfValue, int i) {
    return !(pcfValue & (1 << SWITCH_PCF_BIT[i])); // closed switch = 0
}

// ---------------------------------------------------------------------------

static uint8_t lastPcf = 0xFF;
static bool pcfOk = false;
static bool lastGpio[GPIO_INPUT_COUNT];

static const char *stateStr(bool closed) { return closed ? "CLOSED" : "open"; }

static void printStatus() {
    Serial.print("[STATE]");
    if (pcfOk) {
        for (int i = 0; i < SWITCH_COUNT; i++)
            Serial.printf(" sw%d=%s", i + 1, stateStr(switchClosed(lastPcf, i)));
        Serial.printf(" (raw 0x%02X)", lastPcf);
    } else {
        Serial.print(" PCF=absent");
    }
    for (size_t i = 0; i < GPIO_INPUT_COUNT; i++)
        Serial.printf(" %s=%s", GPIO_INPUTS[i].name, stateStr(lastGpio[i]));
    Serial.println();
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    Serial.println("\n[TEST] Test 8: PCF8574 switches + buttons + tirette");

    for (size_t i = 0; i < GPIO_INPUT_COUNT; i++) {
        pinMode(GPIO_INPUTS[i].pin, INPUT_PULLUP);
        lastGpio[i] = digitalRead(GPIO_INPUTS[i].pin) == LOW;
    }

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN); // default 100 kHz, required by the PCF8574
    pcfOk = pcfFind() && pcfWrite(0xFF) && pcfRead(lastPcf);
    if (pcfOk) Serial.printf("[PCF] using 0x%02X\n", pcfAddr);
    else Serial.println("[PCF] not found on the bus: 3V3 on the PCF? SDA/SCL? run test 1");

    printStatus();
    Serial.println("[TEST] press the switches and buttons...");
}

void loop() {
    static uint32_t lastPoll = 0, lastStatus = 0;
    uint32_t now = millis();
    if (now - lastPoll < POLL_PERIOD_MS) return;
    lastPoll = now;

    // PCF switches
    uint8_t pcf;
    bool ok = pcfRead(pcf);
    if (ok != pcfOk) {
        pcfOk = ok;
        Serial.println(ok ? "[PCF] back on the bus" : "[PCF] lost (no answer)");
        if (ok) pcfWrite(0xFF); // after a power loss the outputs restart at 0xFF anyway
    }
    if (ok && pcf != lastPcf) {
        for (int i = 0; i < SWITCH_COUNT; i++) {
            bool was = switchClosed(lastPcf, i), is = switchClosed(pcf, i);
            if (was != is) Serial.printf("[PCF] switch%d (P%d) -> %s\n", i + 1, SWITCH_PCF_BIT[i], stateStr(is));
        }
        uint8_t unused = (pcf ^ lastPcf) & 0x07; // P0..P2 are not connected
        if (unused) Serial.printf("[PCF] warning: unconnected pin P0..P2 changed, raw 0x%02X\n", pcf);
        lastPcf = pcf;
    }

    // ESP32 buttons + tirette
    for (size_t i = 0; i < GPIO_INPUT_COUNT; i++) {
        bool closed = digitalRead(GPIO_INPUTS[i].pin) == LOW;
        if (closed != lastGpio[i]) {
            Serial.printf("[GPIO] %s (GPIO%d) -> %s\n", GPIO_INPUTS[i].name, GPIO_INPUTS[i].pin, stateStr(closed));
            lastGpio[i] = closed;
        }
    }

    if (now - lastStatus >= STATUS_PERIOD_MS) {
        lastStatus = now;
        printStatus();
    }
}
