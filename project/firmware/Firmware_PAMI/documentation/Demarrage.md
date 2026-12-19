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
| Servo de la catapulte | `CATAPULT_PIN` | GPIO 5, initialisé pendant la séquence de démarrage |
| LED d'état | `LED_PIN` | GPIO 21 |
| Télémètre ultrason | `TRIGER_PIN` / `ECHO_PIN` | GPIO 44 / GPIO 43, non utilisé dans la séquence active |
| Sélecteur d'équipe | `SWITCH_PIN` | GPIO 8, entrée avec pull-up interne |

---

## 4. Compiler et flasher

Dans VS Code, la barre PlatformIO en bas de l'écran propose :

| Bouton | Action |
|--------|--------|
| ✓ Build | Compile le projet |
| → Upload | Compile et flashe la carte |
| 🔌 Monitor | Ouvre le moniteur série (115200 baud) |

Raccourci clavier : `Ctrl+Alt+U` pour uploader directement.

Le port USB CDC est activé au démarrage dans `platformio.ini`. `start_init()` lance `Serial` à 115200 bauds et attend au plus 1,5 seconde la connexion du moniteur. Si celui-ci n'est pas connecté pendant ce délai, le firmware continue quand même et les messages déjà envoyés ne seront pas rejoués. Pour voir les premiers messages, ouvrez le moniteur avant de redémarrer la carte.

Pour les sorties :

- `Serial.print()` écrit sans ajouter de retour à la ligne.
- `Serial.println()` écrit puis ajoute un retour à la ligne.
- `Serial.printf()` formate plusieurs valeurs, par exemple `Serial.printf("PAMI %i\n", N_PAMI);`; `%i` représente un entier, `%f` un flottant et `\n` un retour à la ligne.

---

## 5. Processus d'initialisation d'un PAMI

Le programme entre dans `setup()` une seule fois, dans [`src/main.cpp`](../src/main.cpp), après chaque démarrage ou remise sous tension.

1. `start_init()` ouvre `Serial` à 115200 bauds et attend au plus 1,5 seconde le moniteur série. Il configure `LED_BUILTIN`, `TIRETTE_PIN` et `SWITCH_PIN`, puis initialise `x`, `y` et `angle` via `defStart()`.
2. `setup()` teste séparément `readSwitchState() == YELLOW_TEAM` et `readSwitchState() == BLUE_TEAM`. Le code ne mémorise pas une seule lecture pour les deux comparaisons.
3. La fonction d'équipe attend l'insertion de la tirette (`LOW`) avec validation de l'état deux fois. Le message « Please insert tirette » est affiché avant cette attente.
4. Après insertion, l'initialisation configure les servos de l'épée et de la catapulte, puis connecte les deux moteurs pas-à-pas et active leurs sorties.
5. Si un servo ou un moteur ne se connecte pas, `state.error()` affiche une erreur et fait clignoter la LED dans une boucle bloquante.
6. Après l'initialisation des périphériques, le firmware affiche le numéro du PAMI, l'équipe et les coordonnées de départ.
7. Le firmware attend le retrait de la tirette (`HIGH`), toujours avec validation de l'état. Ensuite, `setup()` se termine et `loop()` commence.

Le télémètre ultrason est instancié, mais n'est pas lu dans la séquence active. Les coordonnées sont affichées avec `%f`, donc avec le format flottant par défaut (généralement six décimales).

Les appels `Serial.println()` ajoutent déjà un retour à la ligne. Les messages qui contiennent aussi `\n` peuvent donc être suivis d'une ligne vide supplémentaire.

### Séquence pratique pour un match

1. Redémarrer la carte.
2. Ouvrir le moniteur série à 115200 bauds avant le redémarrage si les premiers messages sont nécessaires.
3. Insérer l'aimant dans la tirette pour permettre l'initialisation des périphériques.
4. Attendre le message de retrait de la tirette.
5. Retirer l'aimant au signal pour lancer `loop()`.

Les cibles actuellement exécutées par `loop()` sont `(300, 0)`, `(300, 200)`, `(0, 0)`, `(450, 150)`, `(200, 310)`, puis `(0, 0)`, avec une pause de 500 ms entre les mouvements. Les coordonnées suivies par le firmware sont des estimations issues des déplacements commandés, pas des mesures par retour capteur.

---

## 6. Où trouver les fonctions

| Besoin | Fichiers |
|--------|----------|
| Programmation principale et séquence `setup()`/`loop()` | [`src/main.cpp`](../src/main.cpp) |
| Déplacements linéaires, rotations et positionnement | [`lib/steppercontrol/steppercontrol.cpp`](../lib/steppercontrol/steppercontrol.cpp), [`lib/steppercontrol/steppercontrol.h`](../lib/steppercontrol/steppercontrol.h) |
| Conversion millimètres/pas, coordonnées et angle | [`lib/converting/converting.cpp`](../lib/converting/converting.cpp), [`lib/converting/converting.h`](../lib/converting/converting.h) |
| Broches, vitesses, accélérations et géométrie | [`lib/config/config.h`](../lib/config/config.h) |
| Détection de l'insertion/retrait de la tirette | [`lib/switch/switch.cpp`](../lib/switch/switch.cpp), [`lib/switch/switch.h`](../lib/switch/switch.h) |
| Messages d'état et initialisation des périphériques | [`lib/initialization/initialization.h`](../lib/initialization/initialization.h), [`lib/initialization/initialization.cpp`](../lib/initialization/initialization.cpp) |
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
