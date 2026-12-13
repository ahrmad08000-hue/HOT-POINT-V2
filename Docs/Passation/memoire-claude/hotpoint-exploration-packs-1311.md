---
name: hotpoint-exploration-packs-1311
description: 13/11 — catalogues des packs explorés sans Unreal, outil lire_uasset.py, qui prend quoi, sources restantes dans Assette
metadata:
  type: project
---

Le créateur (13/11) veut qu'on prenne dans ses packs tout système ou objet utile avant de supprimer les sources ; il autorise à séparer les éléments d'un système pour les explorer, avec tous les outils du PC.

- Catalogues : `Saved/Claude/Ressources/Exploration_1311/` (`armes_tir.md`, `narrative_neostack.md`, `vehicules_police.md`, `deplacements_camera.md`) ; outil `lire_uasset.py` (types, modules, dépendances d'un `.uasset` sans Unreal, `py -3.14 -I`).
- Qui prend quoi : `TASKS/SOUS-SESSIONS-ASSETS-1111.md` §11.
- Pack de police IA = `Content/PoliceAI` (5,3 Go, police en voiture, poursuite, niveaux de recherche, 9 voitures, circulation ; Blueprints solo) confié à S10 (Opus, effort élevé) ; le créateur pense que son asset est meilleur pour « armé, SWAT, IA » : il gagne par défaut. Armé à pied et SWAT : IA de combat de Narrative Pro.
- Restent dans `D:\Hot Point\Assette` jusqu'au « pris » de S16 et S11 : GameAnimationSample, CMC Shooter, plugin de caméra `AuroraDevs_UGC`. Tout le reste est supprimé (copié dans `Content/` ou sans utilité : NeoStack).

**Why:** ne pas perdre d'éléments utiles en allégeant le disque.
**How to apply:** avant de supprimer une source, vérifier la copie fichier par fichier et que la session concernée a écrit « pris ». Voir [[createur-assets-fournis-integrer]], [[createur-assets-sans-essai]], [[hotpoint-chef-procedure-1211]].
