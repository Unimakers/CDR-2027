// Bibliothèques inclus dans PIO + built-in
#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>
#include <FastAccelStepper.h>
#include <ESP32Servo.h>
#include <TMCStepper.h>
#include <Wire.h>
#include <Ultrasonic.h>

// Bibliothèques créées
#include <config.h>
#include <monitoring.h>
#include <converting.h>
#include <steppercontrol.h>
#include <tirette.h>

Servo sword, catapult;
status state;
status::initializing initialize;



void setup()
{ // Initialisation
  Serial.begin(115200);
  const unsigned long serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 1500)
  {
    delay(10);
  }
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(TIRETTE_PIN, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);
  Serial.println("Please insert tirette\n");
  state.awaitingtirette();

  initialize.swordInit();
  initialize.stepperInit();

  state.awaitingstartmatch();
  

  // detector.setTimeout(40000UL); // Timeout détecteur ultrason
}

void loop()
{
  goTo(300,0);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(500);
  goTo(300,200);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(500);
  goTo(0,0);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(500);
  goTo(450,150);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(500);
  goTo(200,310);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(500);
  goTo(0,0);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(500);
  sword.write(90);
  sword.write(0);
  delay(500);
  sword.write(90);
  delay(500);
  sword.write(180);
  delay(500);
  sword.write(90);
  delay(500);
  // go(250);
  // turn(90);
  // turn(-180);
  // turn(90);
  // go(-250);
  // delay(250);
  // Serial.println(detector.read());
  // delay(500);  

}