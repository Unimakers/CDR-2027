#include <Arduino.h>
#include <ESP32Servo.h>

#include <config.h>
#include <monitoring.h>
#include <steppercontrol.h>

extern Servo sword;
extern Servo catapult;
extern status state;

void status::awaitingtirette()
{
  Serial.println("Please insert tirette\n");
  waitForTiretteState(TIRETTE_INSERTED_STATE);
  digitalWrite(LED_PIN, HIGH);
}

void status::awaitingstartmatch()
{
  Serial.println("Ready for match : remove tirette at signal\n");
  waitForTiretteState(TIRETTE_REMOVED_STATE);
  digitalWrite(LED_PIN, LOW);
}

void status::initialized()
{
  Serial.printf("Initialised\n");
}

void status::error(const char* message)
{
  Serial.println("Error : ");
  Serial.println(message);
  Serial.println("\n");
  while (true)
  {
    digitalWrite(LED_PIN, LOW);
    delay(100);
    digitalWrite(LED_PIN, HIGH);
  }
}

void status::initializing::swordInit()
{
  Serial.println("Initializing sword...\n");
  sword.setPeriodHertz(50);
  sword.attach(SWORD_PIN);
  if (!sword.attached())
  {
    state.error("servomotor sword failed to connect\n");
  }
  else
  {
    Serial.println("Servomotor sword connected\n");
    sword.write(0);
    delay(250);
    sword.write(90);
  }
}

void status::initializing::catapultInit()
{
  Serial.println("Initializing catapult...\n");
  catapult.setPeriodHertz(50);
  catapult.attach(CATAPULT_PIN);
  if (!catapult.attached())
  {
    state.error("servomotor catapult failed to connect\n");
  }
  else
  {
    Serial.println("Servomotor catapult connected\n");
    catapult.write(0);
    delay(250);
    catapult.write(90);
  }
}

void status::initializing::stepperInit()
{
    Serial.println("Initializing Stepmotors...\n");
  engine.init();
  delay(500);

  leftmotor = engine.stepperConnectToPin(LEFT_STEP_PIN, DRIVER_RMT);
  rightmotor = engine.stepperConnectToPin(RIGHT_STEP_PIN, DRIVER_RMT);
  if (leftmotor == nullptr || rightmotor == nullptr)
  {
    if (leftmotor == nullptr && rightmotor == nullptr)
    {
      state.error("both stepmotors failed to connect\n");
    }
    else if (leftmotor == nullptr)
    {
      state.error("left stepmotors failed to connect\n");
    }
    else
    {
      state.error("right stepmotors failed to connect\n");
    }
    return;
  }

  leftmotor->setDirectionPin(LEFT_DIR_PIN);
  rightmotor->setDirectionPin(RIGHT_DIR_PIN);

  leftmotor->setEnablePin(ENABLE_PIN);
  rightmotor->setEnablePin(ENABLE_PIN);

  leftmotor->setSpeedInHz(STEPPER_SPEED_HZ);
  rightmotor->setSpeedInHz(STEPPER_SPEED_HZ);

  leftmotor->setAcceleration(STEPPER_ACCELERATION);
  rightmotor->setAcceleration(STEPPER_ACCELERATION);

  leftmotor->enableOutputs();
  rightmotor->enableOutputs();

  Serial.println("Stepmotors connected\n");
}