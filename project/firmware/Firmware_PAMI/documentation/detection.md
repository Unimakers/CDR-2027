# Bibliothèque detection

Cette bibliothèque prépare l'utilisation d'un télémètre à ultrason.

- Déclaration : [`lib/detection/detection.h`](../lib/detection/detection.h)
- Implémentation : [`lib/detection/detection.cpp`](../lib/detection/detection.cpp)

## Objet

`detection.cpp` construit l'objet global `Ultrasonic detector(TRIGER_PIN, ECHO_PIN)`. Les broches sont définies dans `config.h` :

La bibliothèque `Ultrasonic` fournit l'interface de lecture du capteur. Toutefois, `detection.h` ne déclare pas actuellement `detector` avec `extern`; l'objet n'est donc pas exposé par cet en-tête aux autres fichiers.

## État

L'objet est construit et compilé, mais aucune lecture n'est effectuée dans la séquence active de `src/main.cpp`. La détection ultrason n'interrompt ni ne modifie les déplacements.

[À confirmer] Avant d'utiliser les mesures, exposer l'objet dans l'en-tête et vérifier l'unité renvoyée par `Ultrasonic::read()` avec la version de la bibliothèque installée.
