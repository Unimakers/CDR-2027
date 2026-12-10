# Bibliothèque converting

Cette bibliothèque fait les conversions entre millimètres, pas, angles et coordonnées.

- Déclaration : [`lib/converting/converting.h`](../lib/converting/converting.h)
- Implémentation : [`lib/converting/converting.cpp`](../lib/converting/converting.cpp)

## Variables de position

- `x` : position X suivie en millimètres.
- `y` : position Y suivie en millimètres.
- `angle` : orientation suivie en degrés.

Les valeurs initiales proviennent de `START_X`, `START_Y` et `START_ANGLE`.

## Fonctions

- `DistanceToStep(distanceMm)` : convertit une distance linéaire en pas moteur.
- `StepToDistance(step)` : convertit un nombre de pas en distance.
- `AngleToStep(angleDeg)` : convertit un angle en nombre de pas.
- `update_x(...)` : calcule la nouvelle position X.
- `update_y(...)` : calcule la nouvelle position Y.
- `updateAngle(...)` : calcule la nouvelle orientation.

Cette bibliothèque utilise `WHEEL_DIAMETER_MM`, `MOTOR_STEPS_PER_REV`, `MICROSTEPS`, `GEAR_RATIO` et `WHEEL_BASE_MM` depuis `config.h`.
