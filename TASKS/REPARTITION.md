# Répartition du travail : Claude Code / ChatGPT (Codex) — 18/12/2026

> Décision du créateur (18/12) : ChatGPT (Codex) reçoit **peu de tâches, grosses, entières** (son quota est court) ; il les mène seul, Claude ne les refait ni ne les contrôle ; les deux travaillent sur la **même branche** `agent/claude/TM3-ville-neuve`. Ce document ne crée aucune règle : il répartit. Le détail de chaque chose est dans `TASKS/PRODUCTION-AAA/90_ORDRE-DE-CONSTRUCTION.md` et dans les fiches.

## Codex : une mission à la fois

| Ordre | Mission | Fiche | État |
| --- | --- | --- | --- |
| 1 | Nouveau joueur à pied | `CODEX-mission-nouveau-joueur.md` | rendu et réuni (17/12) ; reste la **note sur 20 du créateur** et le retrait de `RPG_Engine` (Claude) |
| 2 | Supérette piégée complète (`04.5` + coque `08.32`) | `CODEX-mission-superette.md` | **en cours** (branche `agent/codex/superette`) ; à la fin, réunie dans la branche commune |
| 3 | ~~Boucle de partie~~ | — | **reprise par Claude le 18/12 (ordre du créateur)** : fiche `T01-boucle-partie.md` ; ne pas lancer `CODEX-mission-boucle-partie.md` |

Pas d'autre mission pour Codex tant que celle-ci n'est pas finie. À chaque arrêt, il écrit sa note de reprise dans la fiche de sa mission.

## Claude (chef) : tout le reste de l'ordre de construction

- **Boucle de partie** (ordre du créateur du 18/12, soir) : extraction, fin 45:00, bilan, XP et profil serveur, victoire ; fiche `T01-boucle-partie.md`.
- **Lobby complet** (session à part, demande du créateur du 19/12) : `05.4` départ équipé, `05.6` retours et pertes, `07.15` salon ; fiche `TL3-lobby.md`, rapport pour le QG `RAPPORT-QG-LOBBY.md`.
- **J2** : `07.14` « ce que tu risques », `07.13` mini-carte, `08.13` voiture de police, `08.14` voiture saisie, `08.9` feu et explosion, `08.3` heure de départ.
- **Réunir** les branches de Codex dans la branche commune ; retirer `RPG_Engine` après la note du créateur.
- **Rouges connus** : `TM3.Vitres.Reseau`, `TP1.Donnees.Armes`, essais `TSA` périmés ; réparer, ne pas désactiver.
- **Migration 5.9** : restes des tâches 8 (rendu, performance), 9, 10, 11, 13.
- **Après J2** (J3 à J5) : lieux N2 et N3, forces, circulation, salon, sons, langues, comptes ; chaque chose avec sa fiche.
- **Fin de J2** : `08.23` essai privé à 2 PC et `01.17` partie entière de 45 min, **après** la mission 3 de Codex.

## Qui attend qui

- `01.17` et `08.23` attendent la boucle de partie (Claude, `T01`).
- Extraction « à tout moment » : attend le choix du créateur (fiche 96, option B conseillée) ; personne ne l'allume avant.

## Attendu du créateur

Note sur 20 du nouveau joueur (tir, déplacement, saut) · extraction à tout moment (lettre B ou autre, fiche 96) · Mixamo oui ou non · policier au niveau 5 oui ou non · lustre de la bijouterie · tout argent, serveur loué ou compte : « oui » écrit.

## Risques

- **Pas de relecture du travail de Codex** : seule la suite d'essais automatiques protège la branche ; un essai rouge après un push gêne les deux.
- **Une seule branche, deux agents** : `git pull --rebase` avant chaque tâche ; chacun reste dans ses dossiers (« Qui touche quoi » de chaque mission).
- **Un seul PC** : la file d'Unreal (`D:\Hot Point\HorsProjet\FILE-UNREAL.md`) reste la référence.
- **Quota LFS GitHub** : s'il est encore dépassé, aucun nouveau `.uasset` ou `.umap` ne part ; à vérifier.
