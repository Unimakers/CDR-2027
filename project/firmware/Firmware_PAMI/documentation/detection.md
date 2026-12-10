# Bibliothèque detection

Cette bibliothèque prépare l'utilisation d'un télémètre à ultrason.

- Déclaration : [`lib/detection/detection.h`](../lib/detection/detection.h)
- Implémentation : [`lib/detection/detection.cpp`](../lib/detection/detection.cpp)

## Objet global

`Ultrasonic detector(TRIGER_PIN, ECHO_PIN);`

Les broches utilisées sont définies dans `config.h` :

- `TRIGER_PIN`
- `ECHO_PIN`

## Utilisation prévue

Une lecture peut être obtenue avec `detector.read()`. Dans `src/main.cpp`, plusieurs lignes relatives à cette détection sont actuellement commentées.

## État

La bibliothèque est présente et compilée, mais elle n'est pas encore intégrée au processus de mouvement actif du PAMI.

[À confirmer] L'unité de mesure retournée par `Ultrasonic::read()` doit être vérifiée selon les réglages utilisés.
