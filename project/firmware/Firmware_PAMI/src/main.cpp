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
Servo sword;
Status status;



void setup()
{ // Initialisation
  Serial.begin(115200);
  delay(1000);

  pinMode(TIRETTE_PIN, INPUT_PULLUP);
  Serial.println("Place the magnet to initialize.\n");
  waitForTiretteState(TIRETTE_INSERTED_STATE);

  status.initializing();

  sword.setPeriodHertz(50); // fréquence habituelle des servos
  sword.attach(SWORD_PIN);  // déclaration du servo
  sword.write(90);          // position centrale

  // detector.setTimeout(40000UL); // Timeout détecteur ultrason

  // Initialize the FastAccelStepper engine
  engine.init();
  status.initialized();
  delay(500);

  leftmotor = engine.stepperConnectToPin(LEFT_STEP_PIN, DRIVER_RMT);
  rightmotor = engine.stepperConnectToPin(RIGHT_STEP_PIN, DRIVER_RMT);
  if (leftmotor == nullptr || rightmotor == nullptr)
  {
    status.error();
    while (true)
      delay(1000);
  }
  else
  {
    status.initialized();
  }

  leftmotor->setDirectionPin(LEFT_DIR_PIN);
  rightmotor->setDirectionPin(RIGHT_DIR_PIN);
  status.initialized();

  leftmotor->setEnablePin(ENABLE_PIN);
  rightmotor->setEnablePin(ENABLE_PIN);
  status.initialized();

  leftmotor->setSpeedInHz(STEPPER_SPEED_HZ);
  rightmotor->setSpeedInHz(STEPPER_SPEED_HZ);
  status.initialized();

  leftmotor->setAcceleration(STEPPER_ACCELERATION);
  rightmotor->setAcceleration(STEPPER_ACCELERATION);
  status.initialized();

  leftmotor->enableOutputs();
  rightmotor->enableOutputs();
  status.initialized();

  Serial.println("Remove the magnet to start.\n");
  waitForTiretteState(TIRETTE_REMOVED_STATE);
}

void loop()
{
  goTo(300,0);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(2000);
  goTo(0,200);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(2000);
  goTo(0,0);
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);
  delay(2000);



  // sword.write(90);
  // sword.write(0);
  // delay(500);
  // sword.write(90);
  // delay(500);
  // sword.write(180);
  // delay(500);
  // sword.write(90);
  // delay(500);
  // go(250);
  // turn(90);
  // turn(-180);
  // turn(90);
  // go(-250);
  // delay(250);
  // Serial.println(detector.read());
  // delay(500);  

}