# Bibliothèque detection

Cette bibliothèque prépare l'utilisation d'un télémètre à ultrason.

- Déclaration : [`lib/detection/detection.h`](../lib/detection/detection.h)
- Implémentation : [`lib/detection/detection.cpp`](../lib/detection/detection.cpp)

## Détection d'obstacle

`detection.cpp` construit le télémètre ultrason `detector`. Les broches sont définies dans `config.h`.
`updateObstacleState()` lit la distance en centimètres (`Ultrasonic::read()` utilise cette unité par défaut) et renvoie un `ObstacleState` :

| Distance | État |
| --- | --- |
| Plus de 30 cm | `ObstacleState::Clear` |
| De 10 à 30 cm inclus | `ObstacleState::Close` |
| Moins de 10 cm | `ObstacleState::Stop` |

La bibliothèque renvoie aussi 0 lorsqu'elle ne reçoit pas d'écho ; cette valeur est traitée comme `Clear`.

Exemple : `ObstacleState state = updateObstacleState();`

L'état est utilisé par `go()` pour adapter les translations. Les rotations ne sont pas affectées.
