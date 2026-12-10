# Bibliothèque tirette

Cette bibliothèque attend un état stable de la tirette à l'aide de la broche configurée en entrée.

- Déclaration : [`lib/tirette/tirette.h`](../lib/tirette/tirette.h)
- Implémentation : [`lib/tirette/tirette.cpp`](../lib/tirette/tirette.cpp)

## Fonction

`waitForTiretteState(wantedState)` reste bloquée jusqu'à lire l'état demandé deux fois de suite.

- Après la première lecture, elle attend 30 ms puis relit la broche.
- Si la lecture n'est pas stable, elle attend 10 ms et recommence.
- Les niveaux attendus sont définis par `TIRETTE_INSERTED_STATE` et `TIRETTE_REMOVED_STATE`.

Dans le firmware actuel, cette fonction est utilisée deux fois dans `setup()` :

1. Attendre l'insertion de l'aimant.
2. Attendre son retrait avant d'exécuter `loop()`.
