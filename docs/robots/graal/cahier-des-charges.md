---
layout: default
title: Cahier des charges
parent: Le Graal
nav_order: 1
---

# Cahier des charges
{: .no_toc}

## Table des matières
{: .no_toc .text-delta }

* TOC
{:toc}

## Contexte

Le Graal est un nouvel élément de jeu pour l'édition 2027 de la Coupe de
Robotique. Il n'existe donc pas encore de modèle de référence sur lequel
s'appuyer pour sa conception.

## Objectifs

Le but du Graal est de gagner le plus de points possible en effectuant des actions prévues dans le règlement.

Pendant la phase de préparation, le Graal doit être placé dans la salle du trône
de l'équipe. Il doit être entièrement contenu dans cette zone sans être
sous le contrôle du robot principal.

Pendant le match, le Graal doit s'élever et se déposer sur un
support placé dans le château : une pierre, une construction déjà réalisée ou
le toit du robot. L'objectif est de monter le Graal aussi haut que possible.

Le Graal doit viser au moins le niveau 1, puis chercher à atteindre le niveau le
plus élevé possible. Le niveau 4, correspondant à une hauteur supérieure à
$$30\ \text{cm}$$ sur le toit du robot, rapporte le plus de points.

Le système d'élévation doit pouvoir être réalisé par ses propres moyens ou avec l'aide du
robot principal. La solution retenue devra être aussi fiable que possible,
avec une prise et un dépôt du Graal vérifiables pendant les essais.

## Public cible

Le Graal est conçu pour les membres de l'équipe **Jeune d'UniMakers** qui participent au
projet. Il sera utilisé pendant les matchs et observé par les participants,
les spectateurs, les jurys ainsi que les équipes qui reprendront la
documentation les années suivantes.

## Contraintes

### Dimensions

Le Graal doit respecter les contraintes générales de construction des PAMI,
sauf pour sa taille minimale : il doit être plus grand qu'un cube de
$$60\ \text{mm}$$ de côté.

### Placement

Le Graal ne doit pas quitter la salle du trône pendant la phase de préparation.
Il ne doit pas sortir du château pendant le match, sous peine d'être retiré du jeu.

Le Graal peut dépasser la hauteur maximale de 175 mm imposée aux autres PAMI afin
de pouvoir s'élever au-dessus de cette limite et accomplir son objectif.

Les actionneurs du robot principal, en revanche, doivent respecter les limites
de hauteur à tout moment du match. Si la manipulation du Graal est assurée par
un actionneur du robot principal, la solution doit donc être compatible avec ces
deux règles.

### Niveaux d'élévation

| Niveau | Support attendu | Points d'élévation |
|---|---|---:|
| 1 | Une pierre à l'horizontale | 5 |
| 2 | Deux pierres à l'horizontale | 10 |
| 3 | Trois pierres à l'horizontale ou une pierre à la verticale | 15 |
| 4 | Sur le toit du robot, à plus de $$30\ \text{cm}$$ libre de tout actionneur | 20 |

L'équipe marque également 5 points si le Graal est présent dans son château à
la fin du match. Un Graal encore tenu par un actionneur n'est pas comptabilisé.

### Intégration au robot principal

L'actionneur du Graal sur le robot principal devra être amovible et facilement
intégrable, sans gêner les actions du robot principal ni augmenter excessivement
son encombrement.

## Critères de réussite

- Le Graal doit être élevé afin d'obtenir au moins les 5 points du niveau 1.
- Le système doit permettre au robot principal de prendre, transporter et
  déposer le Graal sur un support.
- Le Graal doit rester en place de lui-même à la fin du match : il ne doit pas
  être encore maintenu par un actionneur.
- Le Graal doit être présent dans le château à la fin du match.
- Il doit être testé dans des conditions réalistes avant la compétition afin
  de disposer d'un délai suffisant pour améliorer la conception.
- Le budget doit être maîtrisé et les matériaux, pièces et schémas des anciens
  projets doivent être privilégiés lorsqu'ils sont adaptés.