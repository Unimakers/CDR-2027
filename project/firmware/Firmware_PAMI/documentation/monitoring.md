# Bibliothèque monitoring

Cette bibliothèque fournit une classe minimale pour afficher l'état du démarrage sur le port série.

- Implémentation : [`lib/monitoring/monitoring.h`](../lib/monitoring/monitoring.h)

## Classe `Status`

- `initializing()` affiche « Initializing... ».
- `initialized()` affiche « Initialised » sans retour à la ligne.
- `error()` affiche « Erreur ».

La variable globale `Status status;` est créée dans `src/main.cpp`.

## À améliorer

[À confirmer] Ajouter des codes d'état ou des affichages LED pourrait remplacer les messages série actuels. Le format des messages n'est pas encore normalisé.
