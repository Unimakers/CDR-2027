#include <Arduino.h>
#include <ESP32Servo.h>

#include <switch.h>
#include <config.h>
#include <initialization.h>
#include <steppercontrol.h>

extern Servo sword;
extern Servo catapult;
extern float x, y, angle;

status state;
status::initializing initialize;

// attend que la tirette soit posée
void status::awaitingtirette() 
{
  Serial.println("Please insert tirette\n");
  waitForTiretteState(TIRETTE_INSERTED_STATE);
  digitalWrite(LED_PIN, HIGH);
}

// attend que la tirette soit enlevée
void status::awaitingstartmatch() 
{
  Serial.println("Ready for match : remove tirette at signal\n");
  waitForTiretteState(TIRETTE_REMOVED_STATE);
  digitalWrite(LED_PIN, LOW);
}

// état si tout est bon
void status::initialized() 
{
  Serial.printf("Initialised\n");
  
}

// état si il y a une erreur, message Serial custom en fonction de l'erreur + clignotement rapide LED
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

// init et test le branchement servo épée (sword), l'épé doit bouger d'un 1/4 de tour avant de se remettre en position repliée
void status::initializing::swordInit() 
{
  Serial.println("Initializing sword...");
  sword.setPeriodHertz(50);
  sword.attach(SWORD_PIN);
  if (!sword.attached())
  {
    state.error("servomotor sword failed to connect\n");
  }
  else
  {
    Serial.println("Servomotor sword connected");
    sword.write(0);
    delay(250);
    sword.write(90);
  }
}

void status::initializing::catapultInit() // init et test le branchement servo catapulte (catapult)
{                                         // le système de lancement n'est pas testé mécanique par sécurité mais peut se faire sir 
  Serial.println("Initializing catapult...");
  catapult.setPeriodHertz(50);
  catapult.attach(CATAPULT_PIN);
  if (!catapult.attached())
  {
    state.error("servomotor catapult failed to connect\n");
  }
  else
  {
    Serial.println("Servomotor catapult connected");
    // catapult.write(0);
    // delay(250);
    // catapult.write(90);
  }
}

void status::initializing::stepperInit() // init les roues et vérifie qu'elles sont bien branché
{                                        // les roues doivent avoir une certaine résistance
    Serial.println("Initializing Stepmotors...");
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

  Serial.println("Stepmotors connected");
}


void start_init()
{
  Serial.begin(115200);
  const uint32_t serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 500)
  {
    
  }
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(TIRETTE_PIN, INPUT_PULLUP);
  pinMode(SWITCH_PIN, INPUT_PULLUP);

  digitalWrite(LED_PIN, LOW);
  delay(1000);
  digitalWrite(LED_PIN, HIGH);
  coordinates startCoordinates{};
  defStart(startCoordinates);
  x = startCoordinates.x;
  y = startCoordinates.y;
  angle = startCoordinates.angle;
}

// Procédure d'initialisation de l'équipe bleue
void blue_init()
{

  digitalWrite(LED_PIN, LOW);

  state.awaitingtirette();

  initialize.swordInit();
  initialize.catapultInit();
  initialize.stepperInit();

  Serial.printf("PAMI %i\n", N_PAMI);
  Serial.println("Blue team");
  Serial.println("Starting coordinates :");
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);

  state.awaitingstartmatch();
}

// Procédure d'initialisation de l'équipe jaune
void yellow_init()
{
  digitalWrite(LED_PIN, HIGH);
  
  state.awaitingtirette();

  initialize.swordInit();
  initialize.catapultInit();
  initialize.stepperInit();

  Serial.printf("PAMI %i\n", N_PAMI);
  Serial.println("Yellow team");
  Serial.println("starting coordinates :");
  Serial.printf("X : %f\nY : %f\n Angle : %f`\n\n", x, y, angle);

  state.awaitingstartmatch();
}