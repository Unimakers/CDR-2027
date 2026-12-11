---
layout: default
title: Tests de vitesse
parent: Tests et résultats
grand_parent: Les PAMI
nav_order: 2
---

# Test de vitesse
{: .no_toc}

## Table des matières
{: .no_toc .text-delta }

* TOC
{:toc}

## But du test

Ce test vise à déterminer la vitesse des PAMI à différents niveau de vitesse pic et d'accélération.

Cela permetttra ensuite de déterminer la durée que prendrons les déplacements.

## Conditions du test

* Table de match (vinyle) plane
* Température ambiante
* PAMI pré-calibré pour précision de déplacement linéaire et de rotation

## Procédure du test

On place le PAMI à un point décidé à l'avance avec une grande distance devant lui. Dans le programme, on modifie les variables `STEPPER_SPEED_HZ` et `STEPPER_ACCELERATION` dans `config.h` afin de changer la vitesse et l'accélération testées. 

Conservez le `setup()` du firmware pour l'initialisation des moteurs et remplacez son `loop()` par celui-ci. Le temps est affiché dans le moniteur série à 115200 bauds. Utilisez l'option "Upload and Monitor" dans le menu PlateformeIO afin que le terminal devienne le moniteur série. Bien sûr gardez votre ordinateur branché au PAMI pour prendre les mesures. Sinon, utilisez un chronomètre.

```cpp
void loop()
{
  const float distanceMm = 500.0f; // Modififer selon les valeurs demandées

  float startTime = millis();
  go(distanceMm);
  float durationMs = millis() - startTime;
  durationS= durationMs/60;

  Serial.printf("Deplacement de %.0f mm termine en %f s\n",distanceMm, durationS);

  // Attend un redemarrage pour ne pas enchainer les deplacements.
  waitForTiretteState(TIRETTE_INSERTED_STATE);

  waitForTiretteState(TIRETTE_REMOVED_STATE);
}
```

Après avoir téléversé le programme ci-dessous dans le main, ouvrir le moniteur série à 115200 bauds. La durée du déplacement s'y affiche automatiquement. Repositionner et remettre la tirette en place pour redémarrer le PAMI et répéter l'opération 5 fois par couple de variables, puis calculer la moyenne.
La case commentaire sert à déterminer le comportement du PAMI (début violent, tressautement, patinage...)

## Test

### `STEPPER_SPEED_HZ` = 1000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Moyenne de temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|-------------------------|------------------------|----------|
| 1000 | 1000  | ... | ... | ... | ... |
| 1000 | 2000  | ... | ... | ... | ... |
| 1000 | 3000  | ... | ... | ... | ... |
| 1000 | 4000  | ... | ... | ... | ... |
| 1000 | 5000  | ... | ... | ... | ... |
| 1000 | 6000  | ... | ... | ... | ... |
| 1000 | 7000  | ... | ... | ... | ... |
| 1000 | 8000  | ... | ... | ... | ... |
| 1000 | 9000  | ... | ... | ... | ... |
| 1000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 2000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 2000 | 1000  | ... | ... | ... | ... |
| 2000 | 2000  | ... | ... | ... | ... |
| 2000 | 3000  | ... | ... | ... | ... |
| 2000 | 4000  | ... | ... | ... | ... |
| 2000 | 5000  | ... | ... | ... | ... |
| 2000 | 6000  | ... | ... | ... | ... |
| 2000 | 7000  | ... | ... | ... | ... |
| 2000 | 8000  | ... | ... | ... | ... |
| 2000 | 9000  | ... | ... | ... | ... |
| 2000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 3000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 3000 | 1000  | ... | ... | ... | ... |
| 3000 | 2000  | ... | ... | ... | ... |
| 3000 | 3000  | ... | ... | ... | ... |
| 3000 | 4000  | ... | ... | ... | ... |
| 3000 | 5000  | ... | ... | ... | ... |
| 3000 | 6000  | ... | ... | ... | ... |
| 3000 | 7000  | ... | ... | ... | ... |
| 3000 | 8000  | ... | ... | ... | ... |
| 3000 | 9000  | ... | ... | ... | ... |
| 3000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 4000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 4000 | 1000  | ... | ... | ... | ... |
| 4000 | 2000  | ... | ... | ... | ... |
| 4000 | 3000  | ... | ... | ... | ... |
| 4000 | 4000  | ... | ... | ... | ... |
| 4000 | 5000  | ... | ... | ... | ... |
| 4000 | 6000  | ... | ... | ... | ... |
| 4000 | 7000  | ... | ... | ... | ... |
| 4000 | 8000  | ... | ... | ... | ... |
| 4000 | 9000  | ... | ... | ... | ... |
| 4000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 5000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 5000 | 1000  | ... | ... | ... | ... |
| 5000 | 2000  | ... | ... | ... | ... |
| 5000 | 3000  | ... | ... | ... | ... |
| 5000 | 4000  | ... | ... | ... | ... |
| 5000 | 5000  | ... | ... | ... | ... |
| 5000 | 6000  | ... | ... | ... | ... |
| 5000 | 7000  | ... | ... | ... | ... |
| 5000 | 8000  | ... | ... | ... | ... |
| 5000 | 9000  | ... | ... | ... | ... |
| 5000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 6000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 6000 | 1000  | ... | ... | ... | ... |
| 6000 | 2000  | ... | ... | ... | ... |
| 6000 | 3000  | ... | ... | ... | ... |
| 6000 | 4000  | ... | ... | ... | ... |
| 6000 | 5000  | ... | ... | ... | ... |
| 6000 | 6000  | ... | ... | ... | ... |
| 6000 | 7000  | ... | ... | ... | ... |
| 6000 | 8000  | ... | ... | ... | ... |
| 6000 | 9000  | ... | ... | ... | ... |
| 6000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 7000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 7000 | 1000  | ... | ... | ... | ... |
| 7000 | 2000  | ... | ... | ... | ... |
| 7000 | 3000  | ... | ... | ... | ... |
| 7000 | 4000  | ... | ... | ... | ... |
| 7000 | 5000  | ... | ... | ... | ... |
| 7000 | 6000  | ... | ... | ... | ... |
| 7000 | 7000  | ... | ... | ... | ... |
| 7000 | 8000  | ... | ... | ... | ... |
| 7000 | 9000  | ... | ... | ... | ... |
| 7000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 8000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 8000 | 1000  | ... | ... | ... | ... |
| 8000 | 2000  | ... | ... | ... | ... |
| 8000 | 3000  | ... | ... | ... | ... |
| 8000 | 4000  | ... | ... | ... | ... |
| 8000 | 5000  | ... | ... | ... | ... |
| 8000 | 6000  | ... | ... | ... | ... |
| 8000 | 7000  | ... | ... | ... | ... |
| 8000 | 8000  | ... | ... | ... | ... |
| 8000 | 9000  | ... | ... | ... | ... |
| 8000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 9000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 9000 | 1000  | ... | ... | ... | ... |
| 9000 | 2000  | ... | ... | ... | ... |
| 9000 | 3000  | ... | ... | ... | ... |
| 9000 | 4000  | ... | ... | ... | ... |
| 9000 | 5000  | ... | ... | ... | ... |
| 9000 | 6000  | ... | ... | ... | ... |
| 9000 | 7000  | ... | ... | ... | ... |
| 9000 | 8000  | ... | ... | ... | ... |
| 9000 | 9000  | ... | ... | ... | ... |
| 9000 | 10000 | ... | ... | ... | ... |

### `STEPPER_SPEED_HZ` = 10000

| `STEPPER_SPEED_HZ` | `STEPPER_ACCELERATION` | Distance | Temps mesuré | Vitesse correspondante | Remarque |
|--------------------|------------------------|----------|--------------|------------------------|----------|
| 10000 | 1000  | ... | ... | ... | ... |
| 10000 | 2000  | ... | ... | ... | ... |
| 10000 | 3000  | ... | ... | ... | ... |
| 10000 | 4000  | ... | ... | ... | ... |
| 10000 | 5000  | ... | ... | ... | ... |
| 10000 | 6000  | ... | ... | ... | ... |
| 10000 | 7000  | ... | ... | ... | ... |
| 10000 | 8000  | ... | ... | ... | ... |
| 10000 | 9000  | ... | ... | ... | ... |
| 10000 | 10000 | ... | ... | ... | ... |
