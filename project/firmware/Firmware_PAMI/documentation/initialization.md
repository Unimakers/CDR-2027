# Bibliothèque initialization

Cette bibliothèque regroupe les attentes liées à la tirette, l'initialisation des servomoteurs et des moteurs, ainsi que l'affichage des erreurs.

- Déclaration : [`lib/initialization/initialization.h`](../lib/initialization/initialization.h)
- Implémentation : [`lib/initialization/initialization.cpp`](../lib/initialization/initialization.cpp)

## Classe `status`

Les objets globaux `state` et `initialize` sont définis dans `lib/initialization/initialization.cpp`.

- `awaitingtirette()` affiche le message d'insertion, attend l'état inséré stable, puis allume `LED_PIN`.
- `awaitingstartmatch()` affiche le message de départ, attend l'état retiré stable, puis éteint `LED_PIN`.
- `initialized()` affiche « Initialised » ; cette méthode n'est pas appelée par le `setup()` actuel.
- `error(message)` affiche le message d'erreur, puis fait clignoter `LED_PIN` indéfiniment.

## Démarrage série et ordre des messages

`start_init()` appelle `Serial.begin(115200)` puis attend au maximum 1,5 seconde que `Serial` soit disponible. Après ce délai, le firmware continue même si le moniteur n'est pas connecté; les messages déjà envoyés ne sont pas conservés pour une connexion ultérieure. Le port USB CDC est activé par les options de compilation dans `platformio.ini`.

Dans les fonctions `blue_init()` et `yellow_init()`, l'ordre actuel est : attente d'insertion de la tirette, initialisation de l'épée, de la catapulte et des moteurs pas-à-pas, affichage de l'équipe et des coordonnées, puis attente du retrait de la tirette.

## Initialisation

- `swordInit()` initialise le servo de l'épée, vérifie sa connexion, puis le place à 0° et à 90°.
- `catapultInit()` initialise et vérifie le servo de la catapulte.
- `stepperInit()` initialise FastAccelStepper, connecte les deux moteurs, applique les broches DIR/ENABLE, la vitesse et l'accélération, puis active les sorties.

Les erreurs de connexion d'un servo ou d'un moteur appellent `state.error(...)` et bloquent la suite du programme.

Si le moniteur série est absent après les 1,5 seconde, le firmware continue.
