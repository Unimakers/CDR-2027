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
- `setAngle(wanted_angleDeg)` : calcule la rotation relative vers l'orientation absolue demandée, commande la rotation et met à jour `angle`.
- `goTo(wanted_x, wanted_y)` : calcule la distance et l'orientation vers la cible, appelle `setAngle()`, avance puis met à jour `x` et `y`.

Les distances et angles sont transmis à `converting.cpp` pour être convertis en pas. `go()`, `turn()`, `setAngle()` et `goTo()` sont bloquantes. Pendant les translations (`go()` et la partie translation de `goTo()`), le télémètre règle la vitesse à 5000 pas/s en état `Clear` et à 2500 pas/s en état `Close`. En état `Stop`, les moteurs décélèrent jusqu'à l'arrêt ; la translation reprend ensuite la distance restante dès que l'état redevient `Close` ou `Clear`. Les rotations restent à la vitesse par défaut et ne sont pas interrompues par le détecteur.

L'orientation `angle` est suivie par le firmware à partir des commandes, sans encodeur. `setAngle()` normalise l'écart vers l'orientation cible et appelle `turn()` avec le signe inversé, conformément aux conventions de rotation du code actuel. `updateAngle()` arrondit au degré près et normalise entre -180° et 180°. Les coordonnées mises à jour par `goTo()` sont donc une estimation logicielle du déplacement.

## Initialisation

Dans `src/main.cpp`, `engine.init()` doit être appelé avant la connexion des moteurs. Ensuite, les moteurs sont reliés avec `stepperConnectToPin()` en utilisant `DRIVER_RMT`, puis leurs broches DIR/ENABLE, leur vitesse, leur accélération et leurs sorties sont configurées. Le démarrage actuel effectue cette séquence dans `status::initializing::stepperInit()` de `initialization.cpp`.
