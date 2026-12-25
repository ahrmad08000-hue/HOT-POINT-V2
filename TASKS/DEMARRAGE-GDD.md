# Démarrage de Claude Code : construire le GDD complet (une page)

> Le GDD complet est **validé par délégation du créateur le 20/12/2026** (`Docs/GDD-COMPLET/16-…`). Ce message lance la **couche 1**. Mis à jour le 20/12.

## Le message à donner à Claude Code (à copier tel quel)

```
Tu construis la couche 1 du GDD complet de POINT CHAUD (validé le 20/12).
Parle à Ahrmad en français simple et court ; chaque message finit par « Ce que vous devez faire ».

1. Lis dans l'ordre : CLAUDE.md, TASKS/_JOURNAL.md, TASKS/CONSIGNE.md,
   Docs/GDD-COMPLET/00-LISEZMOI.md, Docs/GDD-COMPLET/16-VERDICT-ET-ORDRE-DE-CONSTRUCTION.md (§3 et §4),
   puis TASKS/GDD-COMPLET-VAGUES.md. Le reste par section, seulement ce que la tâche demande.
   Jamais GAME_DESIGN.md en entier.
2. git pull. Fusionne la branche agent/claude/T58-gdd-complet dans ta branche de travail
   (jamais de push --force sur main). Une branche agent/claude/Txx-nom par tâche.
   git lfs lock avant tout .uasset ou .umap, unlock après le push.
3. Couche 1 seulement, dans cet ordre : T12, T14, T65, T86, T91, T22, T23, T26,
   T27 à T31, T36, T37, T47 à T49, T60.
   (Changé le 25/12 : la couche 2 n'attend plus sa note ; graphismes d'abord, TASKS/TG1-graphismes-ville.md.)
4. Pour chaque tâche : crée sa fiche (TASKS/_MODELE_TACHE.md) depuis la ligne de
   Docs/GDD-COMPLET/07-MANQUE-ET-TACHES.md ; lis la section « Lire » ; ouvre en entier
   les skills de la ligne (3 au plus) et annonce seulement ceux ouverts.
5. Les chiffres vont dans Data/ (CSV), jamais dans le code. Le serveur décide de tout.
   Essai réseau 100 ms / 1 % pour police, tir, arrestation, voiture.
   « Fait » = essai vert ET preuve regardée ; une sensation attend la note sur 20 d'Ahrmad.
6. Aucun mur : une limite est une conséquence (chaleur, trace, coût, notoriété).
7. Un asset (son, icône, modèle) : 3 choix notés sur 20 d'abord ; tu crées seulement
   si Ahrmad ne peut pas fournir.
8. Écran : rien de neuf à l'écran hors des règles de Docs/GDD-COMPLET/15 (couverture ≤ 10 %).
9. Quand une tâche est construite, écris sa règle dans GAME_DESIGN.md (T58, section par section).
10. Garde-fous (AGENTS.md §7) : aucune dépense ni compte sans le « oui » écrit d'Ahrmad ;
    aucun secret dans le dépôt ; aucun fichier non suivi effacé (quarantaine).
Si une fiche est fausse ou a un trou, corrige-la d'abord et dis-le.
Commence par T12.
```

## Pourquoi cet ordre

T12 et T14 posent les **données** ; T65 (Signature) et T86 (écran propre) sont la **base** de tout le reste ; T91 décide **ce que voit le débutant** avant qu'on lui montre quoi que ce soit.
