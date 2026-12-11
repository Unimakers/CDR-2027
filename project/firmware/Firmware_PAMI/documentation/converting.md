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

- `DistanceToStep(distanceMm)` : convertit une distance en millimètres en pas moteur. Le calcul actuel applique un facteur `/2`.
- `StepToDistance(step)` : convertit un nombre de pas en millimètres, avec le facteur inverse correspondant.
- `AngleToStep(angleDeg)` : convertit un angle en degrés en pas moteur. Le calcul actuel utilise `WHEEL_BASE_MM / 4`.
- `update_x(x, angleDeg, distanceMm)` : calcule X avec le cosinus de l'angle.
- `update_y(y, angleDeg, distanceMm)` : calcule Y avec le sinus de l'angle.
- `updateAngle(starting_angleDeg, turn_angleDeg)` : additionne l'angle de départ et la rotation, arrondit au degré, puis normalise le résultat entre -180° et 180°.

Les fonctions trigonométriques convertissent les degrés en radians. Les coordonnées restent des `float`; `x`, `y` et `angle` sont initialisés depuis `START_X`, `START_Y` et `START_ANGLE`.

Les conversions utilisent `WHEEL_DIAMETER_MM`, `MOTOR_STEPS_PER_REV`, `MICROSTEPS`, `GEAR_RATIO` et `WHEEL_BASE_MM` de `config.h`. Les facteurs `/2` et `/4` sont ceux du code actuel : les confirmer par calibration sur le robot avant de les modifier.
