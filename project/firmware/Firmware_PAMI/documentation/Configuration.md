# Configuration

Toute la configuration matérielle centrale du PAMI est définie dans [`lib/config/config.h`](../lib/config/config.h).
Ce fichier doit être utilisé comme référence lors des essais et des modifications du câblage.

---

## Broches moteurs

```cpp
// PIN moteurs pas-à-pas
#define RIGHT_STEP_PIN 1
#define LEFT_STEP_PIN 4

#define RIGHT_DIR_PIN 2
#define LEFT_DIR_PIN 3

// PIN activation des moteurs pas-à-pas
#define ENABLE_PIN 7

// Si un moteur tourne dans le sens inverse, mettre sur "true"
#define LEFT_MOTOR_INVERTED  true
#define RIGHT_MOTOR_INVERTED false
```

| Fonction | Constante | GPIO configurée |
|----------|-----------|-----------------|
| STEP moteur droit | `RIGHT_STEP_PIN` | 1 |
| STEP moteur gauche | `LEFT_STEP_PIN` | 4 |
| DIR moteur droit | `RIGHT_DIR_PIN` | 2 |
| DIR moteur gauche | `LEFT_DIR_PIN` | 3 |
| ENABLE des moteurs | `ENABLE_PIN` | 7 |

Le moteur gauche tourne donc dans le sens inverse par rapport au moteur droit dans les fonctions de déplacement. Modifier uniquement ces constantes si les essais montrent que le sens réel est incorrect.

---

## Géométrie du robot

```cpp
// Pour les déplacements linéaires
#define WHEEL_DIAMETER_MM    60.6f   // Diamètre extérieur des roues (en mm)
#define MICROSTEPS           16      // Microstepping réglé sur le TMC2209
#define GEAR_RATIO           1.0f    // 1.0 = pas de réduction
#define MOTOR_STEPS_PER_REV  200     // Pas par tour de moteur (1.8 deg/pas motor)

// Pour les rotations et virages
#define WHEEL_BASE_MM 91.45f  // Distance entre les deux points de contact des roues (en mm)
```

Ces valeurs permettent au firmware de convertir les millimètres en pas moteur et les angles en rotations.

[À confirmer] Le diamètre des roues doit être mesuré sur le PAMI réel.
[À confirmer] `WHEEL_BASE_MM` doit correspondre à l'entraxe réellement utilisé pour les essais.

**Vérification rapide :** appeler `go(500)` depuis `loop()`, mesurer la distance réelle parcourue, puis ajuster `WHEEL_DIAMETER_MM` si nécessaire. Vérifier également `WHEEL_BASE_MM` lors des rotations sur place.

### Microstepping TMC2209

La valeur de `MICROSTEPS` doit correspondre aux niveaux MS1/MS2 envoyés au driver :

| MS1 | MS2 | Microstepping |
|-----|-----|---------------|
| 0   | 0   | 1/8 |
| 1   | 0   | 1/2 |
| 0   | 1   | 1/4 |
| 1   | 1   | **1/16** ← valeur par défaut |

```cpp
#define MICROSTEPS           16      // Microstepping réglé sur le TMC2209
#define TMC2209_MS1_VALUE  HIGH      // HIGH pour 1/16
#define TMC2209_MS2_VALUE  HIGH      // HIGH pour 1/16
```

[À confirmer] `MICROSTEPS` doit correspondre aux niveaux `TMC2209_MS1_VALUE` et `TMC2209_MS2_VALUE`.

Selon les niveaux habituels du TMC2209, `HIGH/HIGH` correspond à 1/16 microstepping. Cette valeur doit correspondre à `MICROSTEPS`.

---

## Vitesses et accélérations

```cpp
#define STEPPER_SPEED_HZ       5000  // Vitesse des moteurs pas-à-pas en Hz
#define STEPPER_ACCELERATION   2000  // Accélération des moteurs pas-à-pas
```

Ces constantes sont utilisées par les deux moteurs dans `setup()`. Réduire la vitesse ou l'accélération si les moteurs perdent des pas.

---

## Tirette et entrée externe

| Élément | Constante | GPIO/état |
|---------|-----------|-----------|
| Tirette | `TIRETTE_PIN` | 9 |
| Aimant inséré | `TIRETTE_INSERTED_STATE` | `LOW` |
| Aimant retiré | `TIRETTE_REMOVED_STATE` | `HIGH` |
| Entrée externe | `SWITCH_PIN` | 8 |

La broche de la tirette est configurée en `INPUT_PULLUP`.

```cpp
#define TIRETTE_PIN               9
#define TIRETTE_INSERTED_STATE    LOW
#define TIRETTE_REMOVED_STATE     HIGH
```

Au démarrage, `readSwitchState()` lit le sélecteur d'équipe : `LOW` correspond à `BLUE_TEAM`, `HIGH` à `YELLOW_TEAM`. La tirette utilise une autre broche : le firmware attend son insertion (`LOW`) avant d'initialiser les périphériques, puis son retrait (`HIGH`) avant d'autoriser `loop()` à s'exécuter.

`setup()` compare séparément les lectures du sélecteur aux deux constantes d'équipe. `defStart()` lit aussi le sélecteur pour déterminer l'orientation initiale. Voir la note sur l'intention de vérifier que l'équipe sélectionnée n'a pas changé dans [la documentation du module switch](switch.md).

---

## LED d'état

```cpp
#define LED_PIN 21
```

Cette broche est pilotée par le module `initialization` pendant les attentes de la tirette et en cas d'erreur. Le code configure également `LED_BUILTIN` en sortie dans `setup()`.

---

## Servomoteurs

```cpp
#define CATAPULT_PIN 5
#define SWORD_PIN    6
```

- `SWORD_PIN` est utilisé par `src/main.cpp`, connecté au servo de l'épée, à 50 Hz.
- `CATAPULT_PIN` est utilisé par `catapultInit()`, appelée dans la séquence de démarrage.

---

## Télémètre à ultrason

| Élément | Constante | Valeur |
|---------|-----------|--------|
| Signal de déclenchement | `TRIGER_PIN` | 44 |
| Réception Echo | `ECHO_PIN` | 43 |
| Intervalle de mesure | `SONAR_PING_INTERVAL` | 33 |

L'objet `detector` est construit dans `lib/detection/detection.cpp`, mais aucune lecture du télémètre n'est utilisée dans la séquence active de `loop()`. `SONAR_PING_INTERVAL` est défini dans `config.h`, mais n'est pas utilisé par le code actuel.

---

## Position initiale

`defStart()` dans `lib/config/config.cpp` initialise actuellement `x` et `y` à `0 mm`. Pour `N_PAMI` entre 1 et 4, l'angle dépend de l'équipe : `180°` pour le bleu et `0°` pour le jaune. Ces valeurs sont copiées vers `x`, `y` et `angle` par `start_init()`.

les coordonnées actuelles sont provisoires et leur correspondance avec les positions réelles de départ n'a pas été fournie.

---

## Durée du match

```cpp
// À utiliser ultérieurement
#define MATCH_DURATION_MS 100000UL  // Durée du match : 100 secondes
```

Cette constante n'est pas encore déclarée dans `lib/config/config.h`, mais elle est conservée pour une logique future de durée maximale du match.
