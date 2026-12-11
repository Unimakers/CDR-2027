# Bibliothèque monitoring

Cette bibliothèque regroupe les attentes liées à la tirette, l'initialisation des servomoteurs et des moteurs, ainsi que l'affichage des erreurs.

- Déclaration : [`lib/monitoring/monitoring.h`](../lib/monitoring/monitoring.h)
- Implémentation : [`lib/monitoring/monitoring.cpp`](../lib/monitoring/monitoring.cpp)

## Classe `status`

L'objet global `state` est créé dans `src/main.cpp`.

- `awaitingtirette()` affiche le message d'insertion, attend l'état inséré stable, puis allume `LED_PIN`.
- `awaitingstartmatch()` affiche le message de départ, attend l'état retiré stable, puis éteint `LED_PIN`.
- `initialized()` affiche « Initialised » ; cette méthode n'est pas appelée par le `setup()` actuel.
- `error(message)` affiche le message d'erreur, puis fait clignoter `LED_PIN` indéfiniment.

## Initialisation

L'objet `initialize` de type `status::initializing` est également créé dans `src/main.cpp`.

- `swordInit()` initialise le servo de l'épée, vérifie sa connexion, puis le place à 0° et à 90°.
- `catapultInit()` initialise et vérifie le servo de la catapulte, mais n'est pas appelé par `setup()` actuellement.
- `stepperInit()` initialise FastAccelStepper, connecte les deux moteurs, applique les broches DIR/ENABLE, la vitesse et l'accélération, puis active les sorties.

Les erreurs de connexion du servo de l'épée ou des moteurs appellent `state.error(...)` et bloquent la suite du programme.
