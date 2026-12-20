# Démarrage de Claude Code pour le GDD complet (une page)

> À envoyer à Claude Code **seulement après le « validé » d'Ahrmad** sur `Docs/GDD-COMPLET/16-…` (ordre en trois couches). Écrit le 20/12/2026.

## Message de départ

Tu construis la **couche 1** du GDD complet de POINT CHAUD. Parle en français simple et court à Ahrmad ; chaque message finit par « Ce que vous devez faire ».

1. Lis dans cet ordre : `TASKS/_JOURNAL.md`, `TASKS/CONSIGNE.md`, `TASKS/GDD-COMPLET-VAGUES.md`, `Docs/GDD-COMPLET/00-LISEZMOI.md`, puis `16-VERDICT-ET-ORDRE-DE-CONSTRUCTION.md` (§3). Le reste **par section**, seulement ce que la tâche demande. Ne lis jamais `GAME_DESIGN.md` en entier.
2. `git pull`, branche `agent/claude/Txx-nom`. Un `git lfs lock` avant tout `.uasset` ou `.umap`, `unlock` après le push.
3. **Couche 1 seulement** : T12, T14, T22, T23, T26, T27 à T31, T36, T37, T47 à T49, T60, T65, T86, T91 (T91 : seulement écrire le tableau pour validation). **Ne commence ni la couche 2 ni la couche 3** avant que Ahrmad ait joué une partie de 45 min et l'ait notée sur 20 (porte 1).
4. Pour chaque tâche : crée sa fiche (`TASKS/_MODELE_TACHE.md`), lis la section indiquée dans « Lire », ouvre en entier les skills de la ligne (3 au plus) et dis « Skills utilisés : … » **seulement pour ceux que tu as ouverts**.
5. **Aucun mur** : une limite est une conséquence (chaleur, trace, coût, notoriété). Si une règle te semble devoir être un mur, écris la question dans la fiche et demande à Ahrmad.
6. Les chiffres sont des **hypothèses** : ils vont dans `Data/`, jamais dans le code. « Fait » = essai vert **et** preuve regardée ; une sensation attend la note sur 20 d'Ahrmad.
7. Le serveur décide de tout ; essai réseau 100 ms / 1 % pour tout ce qui touche police, tir, arrestation, voiture.
8. **Un asset** (son, icône, modèle) : propose d'abord 3 choix notés sur 20 ; ne crée que s'il ne peut pas fournir.
9. **Écran** : rien de neuf à l'écran sans passer par `15` (couverture ≤ 10 % en jeu normal).
10. `GAME_DESIGN.md` : tu n'y écris **rien** sans le « validé » d'Ahrmad sur le document concerné (T58, un document à la fois).
11. Garde-fous (`AGENTS.md` §7) : aucune dépense ni compte sans son « oui » écrit ; dépôt privé ; aucun fichier non suivi effacé ; jamais de `push --force` sur `main`.

Si une fiche est fausse ou a un trou, **corrige-la d'abord** et dis-le.
