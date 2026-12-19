# Bibliothèque switch

Cette bibliothèque attend un état stable de la tirette à l'aide de la broche configurée en entrée.

- Déclaration : [`lib/switch/switch.h`](../lib/switch/switch.h)
- Implémentation : [`lib/switch/switch.cpp`](../lib/switch/switch.cpp)

## Fonction

`readSwitchState()` lit l'état électrique brut du sélecteur d'équipe sur `SWITCH_PIN` et retourne `LOW` ou `HIGH`.

`readSwitchLevel()` est déclaré dans `switch.h`, mais aucune définition n'est présente dans `switch.cpp` actuellement; ne pas l'appeler tant qu'il n'est pas implémenté.

Le pin doit être configuré en entrée par le code appelant avant la lecture. `start_init()` le configure en `INPUT_PULLUP`; les constantes actuelles associent `LOW` à `BLUE_TEAM` et `HIGH` à `YELLOW_TEAM`.

Dans `setup()`, deux comparaisons séparées de `readSwitchState()` choisissent la routine d'équipe. `defStart()` relit également le sélecteur pour calculer l'orientation initiale. Ces comparaisons ne doivent pas être fusionnées ou remplacées par une lecture unique sans préserver le comportement prévu. Comme il s'agit de deux `if` indépendants, si la lecture change pendant la première routine, la deuxième comparaison aura lieu après le retour de cette routine.

[Intention à terme, confirmée par l'équipe : vérifier que le sélecteur n'a pas changé pendant l'initialisation et que l'équipe choisie est toujours la bonne. Le code actuel ne mémorise pas encore explicitement l'état initial pour effectuer cette comparaison; la réaction à un changement reste à préciser.]

`waitForTiretteState(wantedState)` reste bloquée jusqu'à lire l'état demandé deux fois de suite.

- Si la première lecture correspond à l'état demandé, elle attend 30 ms puis relit la broche.
- Si l'état n'est pas encore celui demandé, elle attend 10 ms avant de recommencer.
- Si la deuxième lecture confirme l'état, la fonction retourne; sinon, la boucle reprend.
- Les niveaux attendus sont définis par `TIRETTE_INSERTED_STATE` et `TIRETTE_REMOVED_STATE`.

Dans le firmware actuel, cette fonction est appelée par le module `initialization` durant `setup()` :

1. `state.awaitingtirette()` attend l'insertion de l'aimant avant l'initialisation des périphériques.
2. `state.awaitingstartmatch()` attend son retrait avant de laisser commencer `loop()`.

Avec `INPUT_PULLUP`, l'état inséré est `LOW` et l'état retiré est `HIGH` selon les valeurs actuelles de `config.h`.
