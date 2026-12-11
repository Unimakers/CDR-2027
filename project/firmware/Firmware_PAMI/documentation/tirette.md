# Bibliothèque tirette

Cette bibliothèque attend un état stable de la tirette à l'aide de la broche configurée en entrée.

- Déclaration : [`lib/tirette/tirette.h`](../lib/tirette/tirette.h)
- Implémentation : [`lib/tirette/tirette.cpp`](../lib/tirette/tirette.cpp)

## Fonction

`waitForTiretteState(wantedState)` reste bloquée jusqu'à lire l'état demandé deux fois de suite.

- Si la première lecture correspond à l'état demandé, elle attend 30 ms puis relit la broche.
- Si l'état n'est pas encore celui demandé, elle attend 10 ms avant de recommencer.
- Si la deuxième lecture confirme l'état, la fonction retourne; sinon, la boucle reprend.
- Les niveaux attendus sont définis par `TIRETTE_INSERTED_STATE` et `TIRETTE_REMOVED_STATE`.

Dans le firmware actuel, cette fonction est appelée par le module `monitoring` durant `setup()` :

1. `state.awaitingtirette()` attend l'insertion de l'aimant avant l'initialisation des périphériques.
2. `state.awaitingstartmatch()` attend son retrait avant de laisser commencer `loop()`.

Avec `INPUT_PULLUP`, l'état inséré est `LOW` et l'état retiré est `HIGH` selon les valeurs actuelles de `config.h`.
