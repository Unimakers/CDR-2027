---
layout: default
title: "Initiation à la programmation embarquée"
parent: Gauthier_Henriques
grand_parent: Journal de bord
---

# Initiation à la programmation embarquée : de la breadboard au robot
{: .no_toc }

## Table des matières
{: .no_toc .text-delta }

* TOC
{:toc}

---

## Présentation

Cette initiation emmène les premières années d'un ESP32 nu sur une breadboard jusqu'à un PAMI qui avance et tourne tout seul. Aucun prérequis en programmation n'est demandé. Le microcontrôleur utilisé du début à la fin est le **Seeed Studio XIAO ESP32-S3**, le même que sur nos PAMI.

À la fin de la séance, chaque binôme sait :

- brancher un microcontrôleur, une LED et un bouton sur breadboard sans rien griller ;
- installer VS Code et PlatformIO, compiler et téléverser un programme ;
- écrire un programme Arduino (`setup()`, `loop()`, entrées/sorties, port série) ;
- programmer un robot qui enchaîne seul un trajet, avec deux fonctions : `go(distance)` et `turn(angle)`.

### Matériel

| Matériel | Quantité | Rôle |
| --- | --- | --- |
| PC portable (Windows, macOS ou Linux) | 1 par binôme | Écrire et téléverser le code |
| Seeed Studio XIAO ESP32-S3, broches soudées | 1 par binôme | Le microcontrôleur |
| Câble USB-C **data** (pas un câble de charge seule) | 1 par binôme | Alimentation + programmation |
| Breadboard | 1 par binôme | Circuit sans soudure |
| LED 5 mm | 2 | Sorties |
| Résistance 220 Ω | 2 | Limiter le courant des LED |
| Bouton poussoir | 1 | Entrée numérique |
| Potentiomètre 10 kΩ | 1 | Entrée analogique |
| Fils de prototypage mâle-mâle | une dizaine | Liaisons |
| Buzzer (optionnel) | 1 | Exercice bonus |
| PAMI monté (carte PAMI 2026, 2 drivers TMC2209, 2 moteurs pas-à-pas, batterie, bouton d'arrêt d'urgence) | partagé entre binômes | Partie robot |

### Déroulé

1. **Breadboard** : découvrir l'ESP32 et allumer une LED sans écrire de code.
2. **VS Code** : installer l'éditeur.
3. **PlatformIO** : installer l'outil de compilation et faire clignoter la LED de la carte.
4. **Programmer sur breadboard** : LED externe, bouton, port série, potentiomètre.
5. **Comprendre le PAMI** : de la carte aux roues.
6. **Programmer le PAMI** : écrire un trajet avec `go()` et `turn()`, puis le déclencher à la tirette, comme en match.

{: .important }
> Conseil aux encadrants : faites installer VS Code et PlatformIO **avant** la séance. Le premier lancement de PlatformIO télécharge ses outils et prend plusieurs minutes ; sur le Wi-Fi de l'école, à 30 en même temps, c'est encore plus long.

---

## Partie 1 — Découvrir l'ESP32 et la breadboard

Avant d'écrire la moindre ligne de code, on allume une LED uniquement avec des fils. Si elle s'allume, la carte est alimentée et le câblage est bon : c'est la base de tout le reste. Sur breadboard, pas de batterie : la XIAO est alimentée uniquement par le câble USB.

### Le microcontrôleur

Un microcontrôleur est un petit ordinateur qui exécute un seul programme, en boucle, dès qu'il est alimenté. Ses broches **GPIO** (General Purpose Input/Output) servent soit de **sortie** (allumer une LED, piloter un moteur), soit d'**entrée** (lire un bouton, un capteur). Sur le XIAO ESP32-S3, une broche est à **0 V** (LOW) ou à **3,3 V** (HIGH).

### La breadboard

- Chaque rangée de 5 trous, d'un même côté de la rainure centrale, est reliée électriquement.
- Les deux côtés de la rainure ne sont **pas** reliés : c'est pour ça qu'on plante les cartes à cheval dessus.
- Les rails sur les bords (ligne rouge et ligne bleue) sont reliés sur toute leur longueur. Par convention : rouge = 3V3, bleu = GND. Attention, sur certaines breadboards les rails sont coupés au milieu.

### Brochage du XIAO ESP32-S3

Carte vue de dessus, prise USB-C vers le haut :

| Broche | GPIO | Côté | Usage dans cette initiation |
| --- | --- | --- | --- |
| D0 | GPIO1 | gauche | Potentiomètre (entrée analogique) |
| D1 | GPIO2 | gauche | Buzzer (bonus) |
| D2 | GPIO3 | gauche | À éviter pour débuter (lue au démarrage) |
| D3 | GPIO4 | gauche | LED 1 |
| D4 | GPIO5 | gauche | LED 2 |
| D5 | GPIO6 | gauche | Bouton |
| D6 | GPIO43 | gauche | À éviter (la carte y envoie des messages au démarrage) |
| 5V | — | droite | Relié au 5 V de l'USB : jamais vers un GPIO |
| GND | — | droite | Masse, rail bleu |
| 3V3 | — | droite | Alimentation 3,3 V, rail rouge |
| D7 à D10 | GPIO44, 9, 8, 7 | droite | Libres |
| LED_BUILTIN | GPIO21 | sur la carte | LED orange, s'allume à LOW |

Source : [fiche XIAO ESP32S3 du MakerSpace](https://doc.makerspace-amiens.fr/docs/references/hardware/xiao-esp32s3/).

### Règles de sécurité

{: .warning }
> - **3,3 V maximum** sur un GPIO : l'ESP32-S3 ne supporte pas le 5 V en entrée.
> - **Débranchez l'USB** avant de modifier le câblage.
> - **Jamais de fil direct** entre 3V3 (ou 5V) et GND : c'est un court-circuit.
> - **Toujours une résistance** en série avec une LED.

### Premier circuit : une LED sans code

1. Plantez la XIAO à cheval sur la rainure centrale, la prise USB-C dépassant du bord.
2. Reliez la broche **GND** au rail bleu et la broche **3V3** au rail rouge.
3. Plantez une résistance de **220 Ω** entre le rail rouge et une rangée libre.
4. Plantez la LED : patte **longue** (anode, +) dans la rangée de la résistance, patte **courte** (cathode, −) dans une autre rangée.
5. Reliez la rangée de la patte courte au rail bleu.
6. Branchez l'USB : la LED s'allume.

La LED reste éteinte ? Vérifiez son sens, que ses pattes ne sont pas dans la même rangée, et que le rail n'est pas coupé au milieu.

Pourquoi 220 Ω : la LED fait chuter environ 2 V, il reste 3,3 − 2 = 1,3 V aux bornes de la résistance, soit 1,3 / 220 ≈ 6 mA. Assez pour bien éclairer, sans risque pour la LED.

### Deuxième circuit : ajouter un bouton

1. Débranchez l'USB.
2. Placez le bouton entre la résistance et la LED, pour que le courant doive le traverser.
3. Rebranchez : la LED ne s'allume que quand vous appuyez.

Astuce : sur un bouton à 4 pattes, utilisez deux pattes **en diagonale**. Elles ne sont reliées que lorsque le bouton est enfoncé.

Ces deux circuits marchent sans programme. Dans la partie 4, c'est l'ESP32 qui décidera d'allumer la LED et qui lira le bouton.

---

## Partie 2 — Installer VS Code

VS Code est l'éditeur dans lequel on écrit le code ; PlatformIO s'installe dedans à l'étape suivante. Téléchargez-le uniquement depuis le site officiel : [code.visualstudio.com](https://code.visualstudio.com/).

### Windows

1. Téléchargez l'installateur Windows (`VSCodeUserSetup-x64.exe`) et lancez-le.
2. Acceptez la licence.
3. Cochez les options suivantes :
   - « Ajouter l'action Ouvrir avec Code » (fichiers et dossiers) ;
   - **« Ajouter à PATH »** : indispensable pour PlatformIO ;
   - « Créer une icône sur le Bureau ».
4. Cliquez sur **Suivant**, puis **Installer**, puis **Terminer** avec « Lancer Visual Studio Code » coché.

### macOS

1. Téléchargez le `.zip` correspondant à votre Mac (Apple Silicon M1 à M4, ou Intel).
2. Dézippez et glissez **Visual Studio Code.app** dans le dossier **Applications**.
3. Lancez-le. Si macOS le bloque : Réglages Système > Confidentialité et sécurité > autoriser Visual Studio Code.
4. Dans VS Code, `Cmd+Maj+P`, tapez « shell command », choisissez **Install 'code' command in PATH**.

### Linux

- Ubuntu / Debian : téléchargez le `.deb`, puis `sudo apt install ./code_*.deb`.
- Arch : `yay -S visual-studio-code-bin`.
- Fedora : suivez les commandes du site officiel (ajout du dépôt Microsoft puis `sudo dnf install code`).

Sous Linux, ajoutez aussi votre utilisateur aux groupes USB, sinon PlatformIO ne verra pas la carte :

```bash
sudo usermod -a -G dialout $USER
sudo usermod -a -G plugdev $USER
```

Déconnectez-vous puis reconnectez-vous pour que ce soit pris en compte.

### Vérifier

Au lancement, vous voyez la page d'accueil, la barre d'activité à gauche (Explorateur, Recherche, Extensions…) et un éditeur vide au centre. Vous pouvez ajouter l'extension **C/C++** de Microsoft (onglet Extensions, `Ctrl+Maj+X`) pour l'autocomplétion.

Source : [Installation de VSCode, MakerSpace Amiens](https://doc.makerspace-amiens.fr/docs/tutorials/software/vscode-platformio/installation-vscode/).

---

## Partie 3 — Installer PlatformIO et premier flash

PlatformIO est l'extension de VS Code qui compile le code et l'envoie (le « flashe ») dans l'ESP32. Il télécharge tout seul le compilateur, les bibliothèques et l'outil de flash. Objectif de cette partie : faire clignoter la LED orange de la carte.

### Installer l'extension

1. Ouvrez l'onglet Extensions (`Ctrl+Maj+X`, ou `Cmd+Maj+X` sur Mac).
2. Cherchez « platformio » et installez **PlatformIO IDE**.
3. Patientez : l'installation peut prendre plusieurs minutes (Python, PlatformIO Core, outils de compilation). Ne fermez pas VS Code.
4. Une icône en forme de tête de fourmi apparaît dans la barre de gauche. Cliquez sur **Reload Now** si VS Code le demande.
5. Vérifiez : icône PlatformIO > **PIO Home** > **Open**. La page d'accueil de PlatformIO doit s'afficher.

### Créer le projet

1. Dans PIO Home, cliquez sur **+ New Project**.
2. Remplissez :
   - **Name** : `initiation-esp32`
   - **Board** : `Seeed Studio XIAO ESP32S3`
   - **Framework** : `Arduino`
3. Cliquez sur **Finish**. La première création télécharge les outils de l'ESP32 : comptez quelques minutes.

PlatformIO crée cette arborescence, la même que celle du code de nos PAMI :

```text
initiation-esp32/
├── platformio.ini   carte, framework, bibliothèques
├── src/
│   └── main.cpp     programme principal
├── include/         fichiers .h
└── lib/             bibliothèques écrites par l'équipe
```

Ouvrez `platformio.ini` et ajoutez la ligne `monitor_speed` (vitesse du port série, utile à la partie 4) :

```ini
[env:seeed_xiao_esp32s3]
platform = espressif32
board = seeed_xiao_esp32s3
framework = arduino
monitor_speed = 115200
```

{: .important }
> Ouvrez toujours dans VS Code le dossier qui contient `platformio.ini` (Fichier > Ouvrir le dossier). Si vous ouvrez un dossier parent, PlatformIO ne détecte pas le projet.

### Le programme Blink

Remplacez le contenu de `src/main.cpp` par :

```cpp
#include <Arduino.h>

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);     // la broche de la LED est une sortie
}

void loop() {
  digitalWrite(LED_BUILTIN, LOW);   // LOW allume la LED orange de la XIAO
  delay(500);                       // attendre 500 ms
  digitalWrite(LED_BUILTIN, HIGH);  // HIGH l'éteint
  delay(500);
}
```

Le `#include <Arduino.h>` en première ligne est obligatoire dans un fichier `.cpp`. Sans lui, la compilation échoue avec `'pinMode' was not declared in this scope`.

### Compiler et téléverser

Tout se fait depuis la barre bleue en bas de VS Code :

| Bouton | Raccourci | Action |
| --- | --- | --- |
| ✓ (Build) | `Ctrl+Alt+B` | Compile le programme. Doit finir par `SUCCESS`. |
| → (Upload) | `Ctrl+Alt+U` | Compile et flashe la carte branchée en USB. |
| 🔌 (Serial Monitor) | — | Ouvre le moniteur série. |

Branchez la carte avec un câble USB-C **data**, puis cliquez sur →. Pas besoin de driver : la XIAO utilise l'USB natif de l'ESP32-S3. **Résultat attendu : la LED orange clignote une fois par seconde.** La LED rouge, elle, indique la charge batterie et ne se commande pas.

### Si le téléversement échoue

Message `Failed to connect` ou port introuvable :

1. Débranchez la carte.
2. Maintenez le bouton **BOOT** (marqué `B`).
3. Rebranchez l'USB en gardant BOOT enfoncé, puis relâchez.
4. Relancez le téléversement.
5. Une fois terminé, appuyez sur **RESET** (marqué `R`) pour démarrer le programme.

Sources : [Installation de PlatformIO](https://doc.makerspace-amiens.fr/docs/tutorials/software/vscode-platformio/installation-platformio/) et [Toolchain et premier flash](https://doc.makerspace-amiens.fr/workshops/microcontroleur/tutorials/toolchain-blink/), MakerSpace Amiens.

---

## Partie 4 — Programmer sur breadboard

On reprend les circuits de la partie 1, mais cette fois c'est l'ESP32 qui commande la LED et qui lit le bouton. Chaque étape remplace le contenu de `src/main.cpp` ; débranchez l'USB avant de toucher au câblage.

### L'essentiel du langage Arduino

| Instruction | Rôle |
| --- | --- |
| `void setup() { … }` | Exécuté **une seule fois** au démarrage : on y configure les broches. |
| `void loop() { … }` | Exécuté **en boucle** ensuite. Il doit rester rapide. |
| `pinMode(broche, OUTPUT)` | Déclare une broche en sortie. `INPUT_PULLUP` : entrée avec résistance interne. |
| `digitalWrite(broche, HIGH)` | Met la broche à 3,3 V (HIGH) ou à 0 V (LOW). |
| `digitalRead(broche)` | Lit l'état d'une entrée : HIGH ou LOW. |
| `analogRead(broche)` | Lit une tension entre 0 et 3,3 V, renvoie un nombre entre 0 et 4095. |
| `delay(ms)` | Attend, en bloquant tout le programme. |
| `millis()` | Nombre de millisecondes depuis le démarrage : sert à attendre sans bloquer. |
| `Serial.begin(115200)` | Démarre le port série (même vitesse que `monitor_speed`). |
| `Serial.println(x)` | Affiche `x` dans le moniteur série, puis va à la ligne. |

### Étape A — Une LED externe

Câblage : D3 (GPIO4) → résistance 220 Ω → patte longue de la LED ; patte courte → GND.

```cpp
#include <Arduino.h>

#define LED1 4   // D3 = GPIO4

void setup() {
  pinMode(LED1, OUTPUT);
}

void loop() {
  digitalWrite(LED1, HIGH);   // ici HIGH allume : la LED est reliée à GND
  delay(500);
  digitalWrite(LED1, LOW);
  delay(500);
}
```

Comparez avec le Blink de la partie 3 : la LED de la carte est reliée au 3,3 V, donc elle s'allume à LOW. Celle de la breadboard est reliée à GND, donc elle s'allume à HIGH.

### Étape B — Un bouton et le port série

Câblage : bouton entre D5 (GPIO6) et GND (deux pattes en diagonale). Pas besoin de résistance : `INPUT_PULLUP` active celle qui est intégrée dans l'ESP32. La broche lit donc HIGH au repos et LOW quand on appuie.

```cpp
#include <Arduino.h>

#define LED1   4   // D3
#define BOUTON 6   // D5

void setup() {
  Serial.begin(115200);
  delay(1500);                    // laisse le temps au PC d'ouvrir le port USB
  pinMode(LED1, OUTPUT);
  pinMode(BOUTON, INPUT_PULLUP);
  Serial.println("Bonjour !");
}

void loop() {
  bool appuye = (digitalRead(BOUTON) == LOW);
  digitalWrite(LED1, appuye ? HIGH : LOW);
  Serial.println(appuye ? "appuye" : "relache");
  delay(200);
}
```

Téléversez, puis ouvrez le moniteur série (🔌). Le message change à chaque appui. Le moniteur se ferme pendant un téléversement : c'est normal, rouvrez-le ensuite.

### Étape C — Attendre sans bloquer avec millis()

Pendant un `delay(500)`, le programme ne fait rien d'autre : un appui sur le bouton serait raté. Avec `millis()`, on regarde l'heure à chaque tour de `loop()` et on n'agit que quand le temps est écoulé. C'est exactement ce que fera le robot : avancer tout en surveillant ses capteurs.

Ajoutez une deuxième LED sur D4 (GPIO5), câblée comme la première.

```cpp
#include <Arduino.h>

#define LED1   4   // D3
#define LED2   5   // D4
#define BOUTON 6   // D5

unsigned long dernierChangement = 0;
bool etatLed1 = false;

void setup() {
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(BOUTON, INPUT_PULLUP);
}

void loop() {
  // Tâche 1 : LED1 clignote toutes les 500 ms, sans bloquer
  if (millis() - dernierChangement >= 500) {
    dernierChangement = millis();
    etatLed1 = !etatLed1;
    digitalWrite(LED1, etatLed1);
  }

  // Tâche 2 : LED2 suit le bouton, instantanément
  digitalWrite(LED2, digitalRead(BOUTON) == LOW);
}
```

### Étape D — Un potentiomètre

Câblage : les deux pattes extérieures du potentiomètre sur 3V3 et GND, la patte du milieu sur D0 (GPIO1).

```cpp
#include <Arduino.h>

#define LED1 4   // D3
#define POT  1   // D0

void setup() {
  Serial.begin(115200);
  pinMode(LED1, OUTPUT);
}

void loop() {
  int valeur = analogRead(POT);                   // 0 (0 V) à 4095 (3,3 V)
  int periode = map(valeur, 0, 4095, 50, 1000);   // convertit en 50 à 1000 ms
  Serial.println(valeur);

  digitalWrite(LED1, HIGH);
  delay(periode);
  digitalWrite(LED1, LOW);
  delay(periode);
}
```

Tournez le bouton du potentiomètre : la valeur affichée et la vitesse de clignotement changent.

### Exercices

1. Faire alterner les deux LED (l'une allumée quand l'autre est éteinte).
2. Inverser l'état de la LED à **chaque appui** sur le bouton (un appui allume, l'appui suivant éteint). Indice : mémorisez l'état précédent du bouton.
3. Afficher dans le moniteur série le nombre d'appuis depuis le démarrage.
4. Faire alterner les deux LED à une vitesse réglée par le potentiomètre, avec `millis()` au lieu de `delay()`.
5. Bonus buzzer sur D1 (GPIO2) : jouer une note à chaque appui avec `tone(2, 440, 200);`.
6. Avancé : une machine à états. La LED1 est allumée 5 secondes, puis la LED2 prend le relais, et un double appui fait sonner le buzzer. Utilisez un `enum` pour les états et un `switch` dans `loop()`.

---

## Partie 5 — Comprendre le PAMI

Le PAMI (Petit Actionneur Mobile Indépendant) est un petit robot de la Coupe qui se déplace seul à partir de la 85e seconde du match. Il utilise le même XIAO ESP32-S3 que sur la breadboard, enfiché sur la carte PAMI 2026 avec deux drivers TMC2209 et deux moteurs pas-à-pas.

### Architecture

```text
                  STEP D3 (GPIO4)
                  DIR  D2 (GPIO3)
             ┌──────────────────────> TMC2209 gauche ──> Moteur + roue gauche
             │
XIAO ESP32-S3├── ENABLE D8 (GPIO7), commun aux deux drivers
             │
             └──────────────────────> TMC2209 droit  ──> Moteur + roue droite
                  STEP D0 (GPIO1)
                  DIR  D1 (GPIO2)
```

| Élément | Broche XIAO | Rôle |
| --- | --- | --- |
| TMC2209 gauche | STEP D3 (GPIO4), DIR D2 (GPIO3) | Alimente le moteur gauche |
| TMC2209 droit | STEP D0 (GPIO1), DIR D1 (GPIO2) | Alimente le moteur droit |
| ENABLE | D8 (GPIO7) | Active les deux drivers |
| Servomoteur épée | D5 (GPIO6) | Actionneur |
| Servomoteur catapulte | D4 (GPIO5) | Actionneur |
| Tirette | D10 (GPIO9) | Départ du match |
| Interrupteur | D9 (GPIO8) | Départ du match |
| Télémètre à ultrason | TRIG D7 (GPIO44), ECHO D6 (GPIO43) | Détection |

Le XIAO ne fournit pas la puissance des moteurs : il envoie seulement des impulsions. Chaque TMC2209 transforme ces impulsions en courant pour son moteur, à partir de la batterie du robot.

### Le moteur pas-à-pas

- À chaque impulsion sur STEP, le moteur tourne d'un angle fixe : 1,8° par pas, soit 200 pas par tour.
- Le TMC2209 découpe chaque pas en 16 micro-pas : le mouvement est plus doux et plus précis.
- Il n'y a pas de capteur sur les roues : le robot sait où il est en comptant les pas qu'il a envoyés. S'il patine ou si un moteur saute des pas, il se trompe sans le savoir. D'où l'étalonnage de la partie 6.

### De la distance au nombre de pas

1. Un tour de roue fait avancer de π × 60,6 ≈ 190 mm.
2. `go(250)` demande donc 250 / 190 ≈ 1,31 tour de roue.
3. `distanceToSteps()` convertit en pas : 1,31 × 3 200 / 2 ≈ 2 100 pas sur chaque moteur. Le « / 2 » est un facteur de calibration repris tel quel du code du PAMI.
4. Pour tourner sur place, les deux roues tournent en sens opposés. Chaque roue parcourt un arc de cercle de rayon 91,45 / 2 mm (la moitié de l'écart entre les roues).

### Le code complet du PAMI

Dans le dépôt CDR-2027, le firmware du PAMI est découpé en bibliothèques. Pour l'initiation, tout est regroupé dans un seul `main.cpp`.

| Fichier | Rôle |
| --- | --- |
| `lib/config/config.h` | Broches, dimensions des roues, vitesse : le seul fichier à modifier pour adapter le robot |
| `lib/converting/` | Conversions distance → pas et angle → pas |
| `lib/steppercontrol/` | Fonctions `go()` et `turn()` |
| `lib/monitoring/` | Messages d'état sur le port série |
| `src/main.cpp` | `setup()` initialise les moteurs et le servo, `loop()` enchaîne les actions |

---

## Partie 6 — Programmer le PAMI

Le robot est autonome : il enchaîne seul un trajet écrit à l'avance, avec deux fonctions : `go(distance en mm)` pour avancer ou reculer, `turn(angle en degrés)` pour tourner sur place. Le code ci-dessous est une version simplifiée, en un seul fichier, du firmware de nos PAMI (`project/firmware/Firmware_PAMI`) : mêmes broches, mêmes réglages, mêmes fonctions.

### Sécurité avant de commencer

{: .warning }
> - Premier essai **roues dans le vide** : posez le PAMI sur une cale.
> - **Ne branchez ou débranchez jamais un moteur** quand la carte est alimentée : cela peut griller le driver TMC2209.
> - Le bouton d'arrêt d'urgence (BAU) coupe la batterie de la carte : enfoncé, les moteurs n'ont plus de puissance. C'est le premier réflexe si le robot part mal.
> - Gardez le BAU enfoncé pour brancher l'USB, téléverser ou toucher au câblage ; ne le relâchez que quand le robot est posé et prêt.

### Créer le projet

Créez un nouveau projet PlatformIO `pilotage-pami` (carte `Seeed Studio XIAO ESP32S3`, framework `Arduino`) avec ce `platformio.ini` :

```ini
[env:seeed_xiao_esp32s3]
platform = espressif32
board = seeed_xiao_esp32s3
framework = arduino
monitor_speed = 115200
lib_deps =
    gin66/FastAccelStepper@^2.0.0
```

La ligne `lib_deps` demande à PlatformIO de télécharger FastAccelStepper, la bibliothèque qui génère les impulsions des moteurs pas-à-pas.

### Étape 1 — Un trajet programmé : le carré

Le code de départ est fourni : configuration du PAMI, constantes, conversions et démarrage des moteurs. À vous d'écrire les parties marquées `TODO` : les fonctions `go()` et `turn()`, puis la configuration des moteurs dans `setup()`.

```cpp
#include <Arduino.h>
#include <FastAccelStepper.h>

// ----- Broches du PAMI (lib/config/config.h) -----
#define RIGHT_STEP_PIN 1   // D0
#define RIGHT_DIR_PIN  2   // D1
#define LEFT_DIR_PIN   3   // D2
#define LEFT_STEP_PIN  4   // D3
#define ENABLE_PIN     7   // D8, commun aux deux drivers

// Si une roue tourne à l'envers, inverser true / false
#define LEFT_MOTOR_INVERTED  true
#define RIGHT_MOTOR_INVERTED false

// ----- Mécanique du PAMI -----
#define WHEEL_DIAMETER_MM   60.6f   // diamètre des roues
#define WHEEL_BASE_MM       91.45f  // écart entre les deux roues
#define MOTOR_STEPS_PER_REV 200     // pas par tour moteur (1,8° par pas)
#define MICROSTEPS          16      // micro-pas réglés sur le TMC2209

#define SPEED_HZ     5000   // vitesse max, en pas par seconde
#define ACCELERATION 2000   // accélération, en pas par seconde²

const float wheelCircumferenceMm = PI * WHEEL_DIAMETER_MM;
const float stepsPerWheelRev = MOTOR_STEPS_PER_REV * MICROSTEPS;

FastAccelStepperEngine engine;
FastAccelStepper *leftmotor = nullptr;
FastAccelStepper *rightmotor = nullptr;

// Distance (mm) -> nombre de pas
long distanceToSteps(float mm) {
  return lroundf(mm / wheelCircumferenceMm * stepsPerWheelRev / 2);  // ÷2 : calibration reprise du code PAMI
}

// Angle (°) -> nombre de pas de chaque roue pour tourner sur place
long angleToSteps(float deg) {
  float arcMm = deg * PI / 180.0f * (WHEEL_BASE_MM / 2);  // distance parcourue par chaque roue
  return distanceToSteps(arcMm);
}

// Attend que les deux moteurs soient arrêtés
void waitForMotors() {
  while (leftmotor->isRunning() || rightmotor->isRunning()) {
    delay(1);
  }
}

// Avancer (mm > 0) ou reculer (mm < 0)
void go(float mm) {
  // TODO 1 : calculer le nombre de pas avec distanceToSteps()
  // TODO 2 : lancer les deux moteurs du même nombre de pas, pour que le robot avance tout droit
  //          (attention aux moteurs inversés : LEFT_MOTOR_INVERTED, RIGHT_MOTOR_INVERTED)
  // TODO 3 : attendre la fin du mouvement
}

// Tourner sur place (deg > 0 dans un sens, deg < 0 dans l'autre)
void turn(float deg) {
  // TODO 4 : comme go(), avec angleToSteps(), mais les deux roues tournent en sens opposés
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  engine.init();
  leftmotor  = engine.stepperConnectToPin(LEFT_STEP_PIN, DRIVER_RMT);
  rightmotor = engine.stepperConnectToPin(RIGHT_STEP_PIN, DRIVER_RMT);
  if (leftmotor == nullptr || rightmotor == nullptr) {
    Serial.println("Erreur : moteurs non initialises");
    while (true) delay(1000);   // on bloque ici
  }

  // TODO 5 : pour chacun des deux moteurs
  //   - donner sa broche de direction
  //   - donner la broche d'activation (commune)
  //   - régler la vitesse et l'accélération
  //   - activer le moteur

  Serial.println("PAMI pret");
  delay(2000);   // 2 s pour poser le robot
}

void loop() {
  for (int i = 0; i < 4; i++) {
    go(250);    // avance de 25 cm
    turn(90);   // quart de tour
  }
  leftmotor->disableOutputs();    // coupe le courant des moteurs
  rightmotor->disableOutputs();
  while (true) delay(1000);       // le carré n'est fait qu'une fois
}
```

Fonctions FastAccelStepper utiles (à appeler sur `leftmotor->` et `rightmotor->`) :

| Fonction | Rôle |
| --- | --- |
| `move(pas)` | Lance le moteur de `pas` pas (négatif = autre sens). Ne bloque pas : le programme continue pendant que le moteur tourne. |
| `isRunning()` | Vaut `true` tant que le moteur tourne. |
| `setDirectionPin(broche)` | Indique la broche DIR du driver. |
| `setEnablePin(broche)` | Indique la broche ENABLE du driver. |
| `setSpeedInHz(v)` | Vitesse maximale, en pas par seconde. |
| `setAcceleration(a)` | Accélération, en pas par seconde². |
| `enableOutputs()` / `disableOutputs()` | Active ou coupe le courant du moteur. |

{: .note }
> **Indices**
> - Un moteur monté à l'envers doit recevoir l'opposé du nombre de pas : `-steps`. L'écriture `condition ? a : b` vaut `a` si la condition est vraie, `b` sinon.
> - `move()` ne bloque pas : sans attente à la fin, `turn()` démarrerait avant la fin de `go()`.
> - Testez d'abord roues dans le vide : avec `go(250)`, les deux roues doivent tourner dans le sens de la marche.

<details markdown="1">
<summary>Solution (encadrants)</summary>

```cpp
void go(float mm) {
  long steps = distanceToSteps(mm);
  leftmotor->move(LEFT_MOTOR_INVERTED ? -steps : steps);
  rightmotor->move(RIGHT_MOTOR_INVERTED ? -steps : steps);
  waitForMotors();
}

void turn(float deg) {
  long steps = angleToSteps(deg);
  leftmotor->move(LEFT_MOTOR_INVERTED ? -steps : steps);
  rightmotor->move(RIGHT_MOTOR_INVERTED ? steps : -steps);
  waitForMotors();
}

// TODO 5, dans setup() :
  leftmotor->setDirectionPin(LEFT_DIR_PIN);
  rightmotor->setDirectionPin(RIGHT_DIR_PIN);
  leftmotor->setEnablePin(ENABLE_PIN);
  rightmotor->setEnablePin(ENABLE_PIN);
  leftmotor->setSpeedInHz(SPEED_HZ);
  rightmotor->setSpeedInHz(SPEED_HZ);
  leftmotor->setAcceleration(ACCELERATION);
  rightmotor->setAcceleration(ACCELERATION);
  leftmotor->enableOutputs();
  rightmotor->enableOutputs();
```

</details>

Téléversez avec le BAU enfoncé, débranchez l'USB et posez le robot. Relâchez le BAU : la carte démarre sur la batterie, le robot attend 2 s, dessine un carré de 25 cm de côté puis s'arrête.

### Étape 2 — Démarrer à la tirette, comme en match

En match, le robot part seul quand on retire la tirette. Le programme mémorise l'état de la tirette au démarrage, puis attend qu'il change : ça marche quel que soit le sens du câblage.

Gardez tout le code de l'étape 1, puis :

1. En haut du fichier, avec les autres broches, ajoutez `#define TIRETTE_PIN 9   // D10`.
2. Dans `setup()`, remplacez `delay(2000);` par `pinMode(TIRETTE_PIN, INPUT_PULLUP);`.
3. Remplacez `loop()` par :

```cpp
void loop() {
  int etatAuDepart = digitalRead(TIRETTE_PIN);   // tirette en place
  Serial.println("En attente de la tirette...");
  while (digitalRead(TIRETTE_PIN) == etatAuDepart) {
    delay(10);                                   // on attend qu'on la retire
  }
  Serial.println("Depart !");

  for (int i = 0; i < 4; i++) {
    go(250);
    turn(90);
  }
  leftmotor->disableOutputs();
  rightmotor->disableOutputs();
  while (true) delay(1000);
}
```

Insérez la tirette, téléversez avec le BAU enfoncé, débranchez l'USB et posez le robot. Relâchez le BAU : le robot attend. Retirez la tirette : il part. Insérez bien la tirette **avant** de relâcher le BAU, sinon c'est son insertion qui lancera le robot.

### Exercices

1. Dans quel sens tourne `turn(90)` : gauche ou droite ?
2. Faire un aller-retour de 50 cm : avancer, faire demi-tour, revenir.
3. Étalonner la distance : lancer `go(500)` et mesurer au mètre. Si l'écart est grand, ajuster `WHEEL_DIAMETER_MM`.
4. Étalonner la rotation : lancer `turn(360)`. Si le robot ne revient pas dans sa position de départ, ajuster `WHEEL_BASE_MM`.
5. Dessiner un triangle équilatéral, puis la première lettre de votre prénom.
6. Doubler `SPEED_HZ` puis `ACCELERATION`. Si les moteurs claquent ou que la trajectoire devient imprécise, ils perdent des pas : redescendez.
7. Règle de la Coupe : un PAMI ne doit pas bouger avant la 85e seconde du match. Après le retrait de la tirette, faites attendre le robot avant de partir (testez avec 5 s au lieu de 85).
8. Bonus servomoteur : sur le PAMI, l'épée est sur D5 (GPIO6). Ajoutez `madhephaestus/ESP32Servo@^3.2.1` dans `lib_deps`, puis `Servo epee; epee.attach(6); epee.write(90);` (0 à 180°), comme dans le `main.cpp` du PAMI. Faites-la frapper à la fin du trajet.
9. Avancé : écrire le trajet dans un tableau d'étapes (par exemple `{'a', 250}, {'t', 90}`) parcouru par une boucle `for`, pour changer de stratégie sans toucher aux fonctions des moteurs.

---

## Dépannage

La plupart des blocages viennent du câble USB, du mode BOOT ou d'un port déjà ouvert ailleurs. Cherchez votre symptôme dans le tableau avant d'appeler un encadrant.

| Symptôme | Cause probable | Solution |
| --- | --- | --- |
| `Failed to connect`, port introuvable | Câble de charge seule, hub USB | Câble USB-C data, branché directement sur le PC ; essayer un autre port ; sinon procédure BOOT (partie 3) |
| Téléversement réussi mais rien ne se passe | Carte restée en mode BOOT | Appuyer sur RESET |
| Erreur d'accès ou port occupé | Moniteur série ouvert (autre fenêtre VS Code, Arduino IDE) | Fermer les autres moniteurs puis relancer |
| `Permission denied` (Linux) | Utilisateur hors du groupe `dialout` | `sudo usermod -aG dialout $USER`, puis se déconnecter et se reconnecter |
| `'pinMode' was not declared in this scope` | `#include <Arduino.h>` manquant | L'ajouter en première ligne de `main.cpp` |
| Moniteur série vide | Vitesses différentes, ou messages envoyés avant l'ouverture du port | Même valeur dans `monitor_speed` et `Serial.begin()` ; `delay(1500);` après `Serial.begin()` |
| Le port apparaît et disparaît en boucle | Le programme plante et redémarre | Mode BOOT, téléverser Blink ; ajouter `monitor_filters = esp32_exception_decoder` pour lire l'erreur |
| PlatformIO ne détecte pas le projet | Mauvais dossier ouvert | Ouvrir le dossier qui contient `platformio.ini` |
| PlatformIO ne démarre pas après installation | Installation corrompue | Désinstaller l'extension, fermer VS Code, supprimer le dossier `.platformio` du dossier utilisateur, réinstaller |
| `tool-chain not found` | Plateforme ESP32 mal installée | PIO Home > Platforms > Installed : désinstaller Espressif 32, le réinstaller, recompiler |
| La LED reste éteinte | LED à l'envers, pattes dans la même rangée | Patte longue côté résistance / GPIO, vérifier les rangées |
| La carte chauffe, le PC signale une surintensité USB | Court-circuit | Débrancher immédiatement et vérifier le câblage |
| Le robot affiche `Erreur : moteurs non initialises` | Broche STEP invalide | Vérifier `LEFT_STEP_PIN` et `RIGHT_STEP_PIN` |
| Les moteurs ne bougent pas, sans message d'erreur | BAU enfoncé, batterie déchargée, drivers mal enfichés | Relâcher le BAU, vérifier la batterie et que les TMC2209 sont bien en place (BAU enfoncé) |
| Une roue tourne à l'envers | Sens du moteur | Inverser `LEFT_MOTOR_INVERTED` ou `RIGHT_MOTOR_INVERTED` |
| Les moteurs claquent, trajectoire imprécise | Perte de pas : trop rapide | Baisser `SPEED_HZ` ou `ACCELERATION` |
| La distance parcourue est fausse | Diamètre de roue mal renseigné | Étalonner avec `go(500)` et ajuster `WHEEL_DIAMETER_MM` |

Guide complet : [ESP32-S3 introuvable, MakerSpace Amiens](https://doc.makerspace-amiens.fr/docs/how-to-guides/esp32-s3-carte-introuvable/).
