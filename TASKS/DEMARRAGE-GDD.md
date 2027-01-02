# Démarrage de Claude Code : construire le GDD maître (01/01/2027)

> **02/01/2027** · Appliquer les §§3, 4, 5, 8 et 13 du GDD maître mis à jour. Le §18 conserve l’historique du 1er janvier. Aucune seconde installation et aucun hébergement. [Suivi](VILLE59.md).

## Le message à donner à Claude Code (à copier tel quel)

```
Nouveau GDD pour POINT CHAUD. Finis d'abord ta tâche en cours et enregistre-la.
Parle-moi en français simple et court ; chaque message finit par « Ce que vous devez faire ».

1. git pull (branche agent/claude/TM3-ville-neuve). Lis CLAUDE.md, TASKS/_JOURNAL.md,
   TASKS/CONSIGNE.md, puis Docs/GDD-COMPLET/24-GDD-MAITRE.md en entier.
2. En cas de désaccord, le GDD maître gagne. Ce qu'il ne reprend pas reste valable.
   Ne retire aucune fonction sans mon oui.
3. Je valide les changements du §18.
4. Suis l'ordre du §16, une étape à la fois : vérifie le code, écris le plan avec les
   essais réseau et de progression, puis construis. Commence par le tir (§9).
5. Les mécaniques V1 (Docs/GDD-COMPLET/22-20-MECANIQUES.md) se font avec l'étape
   qu'elles touchent. SWAT et armée : fiche TASKS/T131 et document 23, avec les
   conditions du GDD maître.
6. Chiffres dans Data/ (CSV). Le serveur décide. Essai réseau 100 ms / 1 %.
7. Une étape n'est finie que jouée et notée sur 20 par moi.
8. Aucune dépense ni compte sans mon oui. Jamais de push --force.
   git lfs lock avant un .uasset ou .umap, unlock après le push.
9. Tiens à jour les fiches, GAME_DESIGN.md et le journal.
```
