# Bibliothèque steppercontrol

Cette bibliothèque pilote les moteurs pas-à-pas avec FastAccelStepper.

- Déclaration : [`lib/steppercontrol/steppercontrol.h`](../lib/steppercontrol/steppercontrol.h)
- Implémentation : [`lib/steppercontrol/steppercontrol.cpp`](../lib/steppercontrol/steppercontrol.cpp)

## Objets principaux

- `engine` : moteur FastAccelStepper global.
- `leftmotor` : pointeur vers le moteur gauche.
- `rightmotor` : pointeur vers le moteur droit.

## Fonctions

- `WaitForMotors()` : attend que les deux moteurs soient à l'arrêt.
- `go(distanceMm)` : avance ou recule. Les distances sont données en millimètres.
- `turn(angle)` : effectue une rotation relative en degrés.
- `setAngle(wanted_angleDeg)` : tourne jusqu'à atteindre l'angle absolu demandé.
- `goTo(wanted_x, wanted_y)` : tourne vers la cible, avance à la bonne distance puis met à jour `x` et `y`.

Les déplacements passent par `converting.cpp` pour convertir les distances et angles en pas.

## Initialisation

Dans `src/main.cpp`, `engine.init()` doit être appelé avant la connexion des moteurs. Ensuite, les moteurs sont reliés avec `stepperConnectToPin()`, puis leurs broches DIR/ENABLE, leur vitesse, leur accélération et leurs sorties sont configurés.
