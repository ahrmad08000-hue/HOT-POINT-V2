# TN1 — Nettoyage d'un mot interdit (S18, 12/11)

> Demande du créateur (12/11) : supprimer partout un mot (et les liens de ce genre), sans chercher ce que c'est ni d'où ça vient ; purge de GitHub (`push --force` sur `main`) **seulement quand les grosses tâches sont terminées**. Le mot n'est écrit **que** dans `D:\Hot Point\HorsProjet\nettoyage\mots_interdits.txt` (hors dépôt) : **ne jamais le recopier** (fiche, journal, commit, nom de fichier). Limites du créateur : n'ouvrir aucun `.rar`, ne suivre aucun lien, ne pas chercher l'origine, ne pas lire les textes de licence.

## Statut
- **Phase 1 : faite** (outil, passes, miroir réécrit et vérifié, fiche, fichiers Unreal corrigés).
- **Phase 2 (`push --force`, suppression des vieilles branches) : NON FAITE**, attend le message de la session chef « GO purge ».

## 1. Outil pour tout pack à venir
`python -I -B Tools/nettoyage/nettoyer_pack.py <dossier> [--corriger] [--sans-binaires] [--liste-binaires fichier]`
- supprime les raccourcis `.url` (sans les lire) ;
- liste (et avec `--corriger` nettoie) les fichiers texte contenant le motif (retire aussi le mot collé : un lien entier ; UTF-8, UTF-16, CRLF conservés ; une ligne devenue vide disparaît) ;
- liste (et avec `--corriger` renomme) les noms de fichiers/dossiers ;
- liste les `.uasset`/`.umap`/`.uexp` qui contiennent le motif (ASCII ou UTF-16), **sans les modifier** : à corriger dans Unreal par la session propriétaire (« le texte affiché par tel asset ») ;
- les rapports masquent le mot (`***`) ; code de sortie 0 si plus rien. Essais : `python -I -B Tools/nettoyage/test_nettoyer.py` (9 verts). `.rar/.zip/.7z` jamais ouverts.
- **Règle d'arrivée d'un pack** : le lancer sur le dossier du pack avant de l'intégrer.

## 2. Passes du 12/11 (résultats)
Voir le tableau « Résultats » en fin de fiche.

## 3. La purge de l'historique (à exécuter au « GO purge »)

Pourquoi : les fichiers actuels sont propres, mais l'historique Git de GitHub contient encore le mot (31 commits par le contenu, 6 par le message, mesurés sur la copie de GitHub du 12/11).

### Phase 1 — déjà faite, rejouable (aucun envoi)
`python -I -B Tools/nettoyage/miroir_reecrire.py` : clone miroir **de GitHub** dans `D:\Hot Point\HorsProjet\nettoyage\miroir` (sans objets LFS : 47 Mo), `git filter-repo --replace-text` et `--replace-message` avec la règle « retirer le mot et le lien entier collé » (fichier `remplacements.txt`, hors dépôt), puis vérification. **À relancer le jour du GO** pour reprendre les derniers commits poussés.
Vérification faite le 12/11 : 0 occurrence sur `git log --all -G`, `git log --all --grep`, les 52 554 objets (commits, étiquettes, fichiers) et les noms de références. 24 branches + 3 étiquettes réécrites (toutes les branches, y compris `claude/*` et `agent/collab/*`).

### Avant le GO (session chef)
1. Toutes les sous-sessions arrêtées et leur travail **poussé**. Pousser aussi les 3 branches locales qui ne sont pas sur GitHub si elles comptent (`agent/claude/T01-carte-voiture`, `T01b-conduite-nfs`, `T02-voiture-reseau`) — sinon elles restent avec l'ancien historique (voir « dossier partagé »).
2. Vérifier si `main` est protégée sur GitHub (Settings → Branches) : une protection bloque le `push --force`. Le créateur la désactive le temps de la purge.

### Phase 2 — au « GO purge » (le créateur a autorisé le `push --force` sur `main` pour cette purge, une fois les grosses tâches finies)
```bash
cd "D:/Hot Point/HorsProjet/nettoyage"
python -I -B "D:/Hot Point/HotPoint/Tools/nettoyage/miroir_reecrire.py"      # clone neuf + réécriture + vérif (doit afficher 0)
cd miroir
git remote add origin https://github.com/ahrmad41-hub/hot-point.git        # filter-repo l'a retiré
git push --force origin "refs/heads/*:refs/heads/*" "refs/tags/*:refs/tags/*"
```
Ne pas pousser `refs/pull/*` (GitHub les refuse). Ensuite, vieilles branches à supprimer de GitHub si le créateur le confirme (liste proposée : `claude/determined-hopper-0wal94`, `claude/festive-newton-4ut0cf`, `claude/vibrant-curie-duc044`, `agent/claude/T02b-conduite-arcade`, `T02c-…`, `T02e-…`, `T02f-…`, `T02p-…`, `T02q-…`, `T02s-…`, `T02t-…`, `T02x-…`, `T02z-…`, `agent/collab/T00-…`) :
`git push origin --delete <branche>` (une par une).

### Remettre d'aplomb le dossier partagé (sans `checkout`, `reset`, ni `stash` ; les fichiers du disque ne bougent pas)
```bash
cd "D:/Hot Point/HotPoint"
git fetch origin --prune                       # les branches de suivi prennent les nouvelles pointes (+refs/heads/*)
for b in $(git for-each-ref --format='%(refname:short)' refs/heads); do
  git rev-parse -q --verify "refs/remotes/origin/$b" >/dev/null && git update-ref "refs/heads/$b" "refs/remotes/origin/$b"
done
git reflog expire --expire=now --all && git gc --prune=now      # efface les anciens objets contenant le mot (les .git font 14 Go : plusieurs minutes)
```
Remarques : (a) `HEAD` du dossier est une autre branche avec des fichiers non enregistrés : après `update-ref`, l'index garde les anciens objets ; le premier `git status` peut montrer des différences sur les fichiers nettoyés seulement ; si besoin, `git read-tree HEAD` ne met à jour que l'index (la session chef décide). (b) Les branches **locales seulement** (voir ci-dessus) ne sont pas réécrites par ce chemin : soit les pousser avant (puis les réécrire avec le miroir), soit les supprimer. (c) Une session qui avait fait un `git fetch` avant la purge doit refaire `fetch` puis `update-ref` de même ; ne jamais fusionner l'ancien historique dans le nouveau (il réintroduirait le mot).

### Ce que la purge ne peut PAS faire (à dire au créateur)
1. **Les références `refs/pull/1/head` et `refs/pull/2/head`** (2 demandes de fusion) gardent l'ancien historique visible sur GitHub : seul le support GitHub (« remove cached views / sensitive data ») ou la suppression-recréation du dépôt les efface.
2. **Le stockage LFS** : les anciens objets LFS (`.uasset`, `.umap`) qui contiennent le mot restent sur GitHub ; la réécriture ne touche que les petits fichiers pointeurs. Voir la liste des `.uasset` ci-dessous : une fois corrigés dans Unreal et poussés, les nouveaux objets sont propres, mais les vieux restent stockés (même remède : support GitHub, ou nouveau dépôt).
3. Les copies déjà clonées ailleurs (PC d'Ibrahim) : `git fetch` puis `update-ref` comme ci-dessus, ou nouveau clone.
**Option la plus sûre si le créateur veut un effacement complet : nouveau dépôt GitHub vide + push du miroir réécrit + LFS repoussé depuis le disque** (demande de dépense/compte possible : à lui de décider).

## Résultats (12-13/11)
- Passes de texte et de noms : 0 occurrence dans `Assette`, `HorsProjet`, `HotPoint_Assets`, `PACK_CONDUITE` et le dossier du projet (hors `.git`) ; 9 raccourcis `.url` de `HotPoint_Assets` supprimés ; 3 fichiers de `graphify-out` nettoyés (JSON toujours valides).
- Fichiers Unreal (liste du chef : 47 hors Narrative + 17 FluidFlux, Narrative = S16) : **57 démonstrations non référencées supprimées** avec leurs acteurs externes (594 fichiers pour la première liste) ; **7 assets utiles nettoyés** par `Source/HotPoint/Systemes/HotPointNettoyageProjetTest.cpp` (essai d'atelier `Atelier.NettoyerTexteDuProjet`, cibles lues dans `Saved/Claude/Nettoyage/cibles.txt`) et `Tools/nettoyage/ue_corriger.py` : `WBP_EasyMainMenu` (texte vidé sur le bouton `ContinueBtn_1`), `Preview_Presets` et `Presentation_Scene` (nœud d'affichage du Blueprint de niveau retiré, acteur-texte retiré), `EUW_FluxBuoyancyEditor`, `EUW_FluxSurfaceEditor`, `BP_FluxGlassSplineActor`, `WaveProfileMap`.
- Scan global de `Content` + `Plugins` (12/11 soir, avant FluidFlux) : 0. `Content/FluidFlux` (13/11 00 h 30) : 0. Les copies `Saved/Claude/S16/avant` contiennent encore le motif : à effacer par S16 (hors Git).
- L'essai d'atelier finit en « Fail » à cause d'erreurs de compilation de Blueprints EasySaveGameUI déjà présentes (nœuds JSON), pas du nettoyage.

## PAUSE 13/11 : fait / reste / prochaine étape
- **Fait** : outil `nettoyer_pack.py` (9 essais verts), `miroir_reecrire.py`, miroir réécrit et vérifié (0 sur 52 554 objets), tous les `.uasset`/`.umap` listés corrigés ou supprimés, verrous LFS rendus.
- **Reste** : scan global final de `Content` + `Plugins` (long, ~30 min) à relancer pour confirmer 0 après FluidFlux ; effacement des copies de S16 ; note à S14 (bouton `ContinueBtn_1` vidé).
- **Prochaine étape** : au « GO purge » de la session chef, exécuter la phase 2 ci-dessus (miroir neuf, `push --force`, remise d'aplomb du dossier). Rien n'a été poussé sur GitHub.

## Quarantaine du 13/11 (consigne §19, accord du créateur 20 h 05)
- Outil : `Tools/nettoyage/quarantaine.py` (`--liste` à blanc, `--deplacer`, `--remettre <chemin>`, `--hors-projet`) ; registre recalculé par `ue_atteignables.py` avec les listes « à garder » des sessions (`Saved/Claude/Nettoyage/garder/` : S9, S10, S19 ; S15 rien ; S16 sans réponse) ; vérification `ue_verifier.py`.
- **Déplacé** vers `D:\Hot Point\HorsProjet\quarantaine_1311\` (manifeste `MANIFESTE.tsv`, chemins gardés) : 4 858 fichiers, **39,1 Go** (City 28,0 ; Calysto 5,5 ; PoliceAI 4,5 hors logique de poursuite et sirènes ; CityStreets/WindowCubeMaps 0,9 ; Fab_RunLikeHell ; RoadMarkings ; 78 cartes de démonstration) + hors projet **1,0 Go** (Telechargements_itch, Telechargements_Fab, Content_avant_base_blanche). Gardés : Modular_Police entier (S10), familles de pièces MM00249/251/276/293/294/298 de City (S9, S19), GoodSkyV3 (S15), EasyGameUI, FluidFlux, sons, YI_Luggage, Preview_Presets, Presentation_Scene, tout ce qui est atteint.
- **Vérifié** (21 h 07-21 h 13, aucun autre Unreal ouvert) : 0 paquet atteint manquant ; dépendances dures manquantes identiques à la mesure d'avant (249, sons de Narrative, préexistantes) ; essais TP1, T07a, T07s, sons des voitures, TM3.Reseau : 31 verts, 1 rouge sans lien (`HotPoint.TP1.Donnees.Armes`, règles de rangement, données seules) ; vrai lanceur 100 s : carte en 6,3 s, 0 paquet introuvable sous les dossiers déplacés. Aucun fichier remis.
- **Reste** : effacement définitif au « GO effacement » du chef (14/11 au matin), après lecture des journaux de la nuit (paquets introuvables sous ces dossiers) ; lot suivant (armes, entrepôt, mobilier, intérieurs, mannequins, animations, Narrative Demo avec S16).
