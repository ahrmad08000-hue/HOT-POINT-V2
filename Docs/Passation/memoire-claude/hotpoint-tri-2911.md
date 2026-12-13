---
name: hotpoint-tri-2911
description: "29/11 — tri du projet demandé par le créateur : Git sain (dossier sur la branche de travail), Tools/enregistrer.py, archives-2911, quarantaine_2911, quota LFS de GitHub dépassé"
metadata:
  node_type: memory
  type: project
  originSessionId: 60f81ebf-ffc9-4c52-9668-65361eff6f31
  modified: 2026-11-29T16:58:26.700Z
---

Le 29/11/2026, à la demande du créateur (« partir sur quelque chose de sain, supprimer l'inutile, que les agents consomment moins »), le chef a :
- pointé le dossier `D:\Hot Point\HotPoint` sur la branche de travail `agent/claude/TM3-ville-neuve` (avant : HEAD sur la vieille branche T02u, index faux, 650 lignes d'exclusion) ; sauvegarde de l'ancien état Git : `D:\Hot Point\HorsProjet\sauvegarde_git_2911\` ;
- remplacé l'outil d'enregistrement par `Tools/enregistrer.py "message" <fichiers…> --pousser` (l'ancien `Tools/ville_neuve/enregistrer.py` traduit l'ancienne forme `--seulement=`) ;
- archivé 68 fiches sous l'étiquette Git `archives-2911` (`TASKS/_ARCHIVES.md` ; lecture : `git show archives-2911:TASKS/<nom>`) ;
- déplacé 10,9 Go (vieilles preuves de `Saved/Claude`, journaux d'Unreal, `_A_TRIER`, `Docs/Passation`) dans `D:\Hot Point\HorsProjet\quarantaine_2911\` (liste : `LISTE.md`), rien effacé ;
- réduit `CLAUDE.md` (5 Ko), `TASKS/_JOURNAL.md` (une page), `TASKS/CONSIGNE.md`, `TASKS/_INDEX.md`, l'index de cette mémoire.

**Bloquant connu** : GitHub refuse les objets LFS (« exceeded its LFS budget ») : aucun `.uasset`/`.umap` sur la branche de travail tant que le créateur ne l'a pas réglé ; 35 fichiers attendent sur la branche locale `attente-lfs`.

**How to apply:** à la reprise, lire `TASKS/_JOURNAL.md` d'abord ; ne pas revenir aux anciennes méthodes Git (index à part, `--seulement`) ; le tri du contenu Unreal (51 Go) reste à faire par l'analyse des références d'Unreal, avec l'accord du créateur avant tout déplacement de ses packs (non suivis par Git). Voir [[hotpoint-deux-ateliers-1511]].
