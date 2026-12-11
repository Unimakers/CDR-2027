# Démarrage

Ce guide décrit l'installation du firmware, le démarrage d'un PAMI et les emplacements des principales fonctions.

---

## 1. Prérequis logiciels

### VS Code + PlatformIO

1. Télécharger et installer [Visual Studio Code](https://code.visualstudio.com/)
2. Ouvrir VS Code → onglet **Extensions** (icône puzzle à gauche)
3. Rechercher **PlatformIO IDE** et l'installer
4. Redémarrer VS Code

> PlatformIO gère automatiquement le téléchargement du compilateur, des bibliothèques et du flasheur. Pas besoin d'installer quoi que ce soit d'autre.

---

## 2. Ouvrir le projet

1. Cloner ou télécharger ce dépôt
2. Dans VS Code : **Fichier → Ouvrir le dossier** → sélectionner le dossier du projet
3. PlatformIO détecte automatiquement le fichier `platformio.ini` et installe les dépendances

---

## 3. Branchements matériels

### Alimentation

- Le XIAO ESP32-S3 s'alimente via USB (programmation) ou via sa broche 5V (en autonomie)
- Les TMC2209 ont leur propre alimentation moteur (24V recommandé)
- Le télémètre ultrason se branche en respectant les tensions indiquées dans sa documentation.

### Connexions à configurer

Toutes les broches et les constantes mécaniques sont centralisées dans [`lib/config/config.h`](../lib/config/config.h). Le projet PlatformIO cible le Seeed XIAO ESP32-S3. Vérifier particulièrement les valeurs ci-dessous avant un essai.

| Signal | Broche ESP32-S3 | Remarque |
|--------|-----------------|----------|
| Moteur gauche STEP / DIR | `LEFT_STEP_PIN` / `LEFT_DIR_PIN` | GPIO 4 / GPIO 3 |
| Moteur droit STEP / DIR | `RIGHT_STEP_PIN` / `RIGHT_DIR_PIN` | GPIO 1 / GPIO 2 |
| Activation des moteurs | `ENABLE_PIN` | GPIO 7 |
| Tirette | `TIRETTE_PIN` | GPIO 9, entrée avec pull-up interne |
| Servo de l'épée | `SWORD_PIN` | GPIO 6 |
| Servo de la catapulte | `CATAPULT_PIN` | GPIO 5, initialisation non appelée actuellement |
| LED d'état | `LED_PIN` | GPIO 21 |
| Télémètre ultrason | `TRIGER_PIN` / `ECHO_PIN` | GPIO 44 / GPIO 43, non utilisé dans la séquence active |
| Entrée externe | `SWITCH_PIN` | GPIO 8, non utilisée actuellement |

---

## 4. Compiler et flasher

Dans VS Code, la barre PlatformIO en bas de l'écran propose :

| Bouton | Action |
|--------|--------|
| ✓ Build | Compile le projet |
| → Upload | Compile et flashe la carte |
| 🔌 Monitor | Ouvre le moniteur série (115200 baud) |

Raccourci clavier : `Ctrl+Alt+U` pour uploader directement.

---

## 5. Processus d'initialisation d'un PAMI

Le programme entre dans `setup()` une seule fois, dans [`src/main.cpp`](../src/main.cpp), après chaque démarrage ou remise sous tension.

1. Le port série est ouvert à 115200 bauds.
2. Le programme attend l'ouverture du port série, au maximum 1,5 seconde.
3. `LED_BUILTIN` et `TIRETTE_PIN` sont configurées en sortie et en entrée avec pull-up. La LED d'état est éteinte.
4. Le firmware attend l'insertion de la tirette (`TIRETTE_INSERTED_STATE`, `LOW`). L'attente valide l'état deux fois, avec 30 ms entre les lectures.
5. Après insertion, la LED d'état s'allume et `initialize.swordInit()` règle le servo de l'épée à 50 Hz, le teste et le place d'abord à 0°, puis à 90°.
6. `initialize.stepperInit()` initialise le moteur FastAccelStepper et connecte les moteurs gauche et droit aux broches STEP avec le pilote RMT.
7. Les broches DIR et ENABLE sont configurées, la vitesse et l'accélération viennent de `STEPPER_SPEED_HZ` et `STEPPER_ACCELERATION`, puis les sorties moteurs sont activées.
8. Si un moteur ne se connecte pas, `state.error()` affiche le message et fait clignoter la LED dans une boucle bloquante.
9. Le firmware attend le retrait de la tirette (`TIRETTE_REMOVED_STATE`, `HIGH`), toujours avec validation de l'état. La LED d'état s'éteint alors et `setup()` se termine.
10. `loop()` commence et exécute la séquence de déplacements `goTo()` et les commandes du servo de l'épée.

La routine `initialize.catapultInit()` existe, mais `setup()` ne l'appelle pas. Le télémètre ultrason est également instancié, mais n'est pas lu dans la séquence active.

### Séquence pratique pour un match

1. Redémarrer la carte.
2. Insérer l'aimant dans la tirette pour permettre l'initialisation.
3. Attendre le message de retrait de la tirette.
4. Retirer l'aimant au signal pour lancer `loop()`.

Les cibles actuellement exécutées par `loop()` sont `(300, 0)`, `(300, 200)`, `(0, 0)`, `(450, 150)`, `(200, 310)`, puis `(0, 0)`, avec une pause de 500 ms entre les mouvements. Les coordonnées suivies par le firmware sont des estimations issues des déplacements commandés, pas des mesures par retour capteur.

---

## 6. Où trouver les fonctions

| Besoin | Fichiers |
|--------|----------|
| Programmation principale et séquence `setup()`/`loop()` | [`src/main.cpp`](../src/main.cpp) |
| Déplacements linéaires, rotations et positionnement | [`lib/steppercontrol/steppercontrol.cpp`](../lib/steppercontrol/steppercontrol.cpp), [`lib/steppercontrol/steppercontrol.h`](../lib/steppercontrol/steppercontrol.h) |
| Conversion millimètres/pas, coordonnées et angle | [`lib/converting/converting.cpp`](../lib/converting/converting.cpp), [`lib/converting/converting.h`](../lib/converting/converting.h) |
| Broches, vitesses, accélérations et géométrie | [`lib/config/config.h`](../lib/config/config.h) |
| Détection de l'insertion/retrait de la tirette | [`lib/tirette/tirette.cpp`](../lib/tirette/tirette.cpp), [`lib/tirette/tirette.h`](../lib/tirette/tirette.h) |
| Messages d'état et initialisation des périphériques | [`lib/monitoring/monitoring.h`](../lib/monitoring/monitoring.h), [`lib/monitoring/monitoring.cpp`](../lib/monitoring/monitoring.cpp) |
| Objet du télémètre ultrason | [`lib/detection/detection.cpp`](../lib/detection/detection.cpp), [`lib/detection/detection.h`](../lib/detection/detection.h) |

Fonctions de déplacement les plus utilisées :

- `go(distanceMm)` : avance ou recule en ligne droite.
- `turn(angle)` : tourne d'un angle en degrés.
- `setAngle(wantedAngleDeg)` : tourne jusqu'à un angle absolu dans le repère suivi par `angle`.
- `goTo(wanted_x, wanted_y)` : tourne vers une cible puis avance jusqu'à cette cible.
- `WaitForMotors()` : attend l'arrêt complet des deux moteurs.

---

## Étape suivante

→ [Configurer le robot](configuration.md)
