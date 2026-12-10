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
- Le RPLidar s'alimente en 5V (vérifier la tension admissible)

### Connexions à configurer

Toutes les broches et les constantes mécaniques sont centralisées dans [`lib/config/config.h`](../lib/config/config.h). Vérifier particulièrement les valeurs ci-dessous avant un essai.

| Signal | Broche ESP32-S3 | Remarque |
|--------|-----------------|----------|
| Moteur gauche STEP | `LEFT_STEP_PIN` | Impulsion de pas |
| Moteur gauche DIR | `LEFT_DIR_PIN` | Direction |
| Moteur droit STEP | `RIGHT_STEP_PIN` | |
| Moteur droit DIR | `RIGHT_DIR_PIN` | |
| Sélecteur/détection externe | `SWITCH_PIN` | [À confirmer] Selon l'usage du PAMI |
| Tirette | `TIRETTE_PIN` | Entrée avec pull-up interne |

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
2. La broche `TIRETTE_PIN` est configurée en entrée avec résistance de rappel interne (`INPUT_PULLUP`).
3. Le firmware attend que la tirette passe à `TIRETTE_INSERTED_STATE` (niveau bas par défaut). Cela correspond à l'insertion de l'aimant.
4. Pendant cette attente, le robot ne doit pas bouger.
5. `Status::initializing()` affiche « Initializing... » sur le port série.
6. Le servo de l'épée est relié à `SWORD_PIN`, réglé à 50 Hz et placé à sa position centrale (`90` degrés).
7. Le moteur pas-à-pas engine est initialisé.
8. Les moteurs gauche et droit sont reliés à leurs broches STEP avec le moteur RMT de l'ESP32-S3.
9. Si une connexion échoue, `Status::error()` affiche « Erreur » puis le programme reste bloqué dans une boucle infinie.
10. Les broches DIR et ENABLE sont configurées.
11. La vitesse est fixée à `STEPPER_SPEED_HZ` et l'accélération à `STEPPER_ACCELERATION`.
12. Les sorties des deux moteurs sont activées.
13. Le firmware affiche « Remove the magnet to start. » puis attend que la tirette passe à `TIRETTE_REMOVED_STATE` (niveau haut par défaut).
14. Une fois l'aimant retiré, `setup()` se termine et `loop()` commence.

### Séquence pratique pour un match

1. Mettre le PAMI hors tension ou redémarrer sa carte.
2. Vérifier que l'aimant est absent au démarrage.
3. Allumer le PAMI.
4. Attendre que le message « Place the magnet to initialize. » soit visible.
5. Poser l'aimant.
6. Attendre que « Remove the magnet to start. » soit affiché.
7. Retirer l'aimant pour lancer `loop()`.

Les mouvements exécutés dans `loop()` sont des exemples actuels : aller en `(300, 0)`, puis `(0, 200)`, puis `(0, 0)`, avec une pause de deux secondes entre chaque cible.

---

## 6. Où trouver les fonctions

| Besoin | Fichiers |
|--------|----------|
| Programmation principale et séquence `setup()`/`loop()` | [`src/main.cpp`](../src/main.cpp) |
| Déplacements linéaires, rotations et positionnement | [`lib/steppercontrol/steppercontrol.cpp`](../lib/steppercontrol/steppercontrol.cpp), [`lib/steppercontrol/steppercontrol.h`](../lib/steppercontrol/steppercontrol.h) |
| Conversion millimètres/pas, coordonnées et angle | [`lib/converting/converting.cpp`](../lib/converting/converting.cpp), [`lib/converting/converting.h`](../lib/converting/converting.h) |
| Broches, vitesses, accélérations et géométrie | [`lib/config/config.h`](../lib/config/config.h) |
| Détection de l'insertion/retrait de la tirette | [`lib/tirette/tirette.cpp`](../lib/tirette/tirette.cpp), [`lib/tirette/tirette.h`](../lib/tirette/tirette.h) |
| Messages d'état | [`lib/monitoring/monitoring.h`](../lib/monitoring/monitoring.h) |
| Détection ultrason | [`lib/detection/detection.cpp`](../lib/detection/detection.cpp), [`lib/detection/detection.h`](../lib/detection/detection.h) |

Fonctions de déplacement les plus utilisées :

- `go(distanceMm)` : avance ou recule en ligne droite.
- `turn(angle)` : tourne d'un angle en degrés.
- `setAngle(wantedAngleDeg)` : tourne jusqu'à un angle absolu dans le repère suivi par `angle`.
- `goTo(wanted_x, wanted_y)` : tourne vers une cible puis avance jusqu'à cette cible.
- `WaitForMotors()` : attend l'arrêt complet des deux moteurs.

---

## Étape suivante

→ [Configurer le robot](configuration.md)
