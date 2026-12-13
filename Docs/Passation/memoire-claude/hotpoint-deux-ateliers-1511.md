---
name: hotpoint-deux-ateliers-1511
description: "15/11 — un seul PC : atelier A (dossier partagé, session Joueur) et atelier B (copie D:\\Hot Point\\HotPoint_B, règles côté serveur, Opus 5.5) ; Production sans Unreal ; le chef intègre"
metadata:
  type: project
---

Le 15/11/2026 au soir, le créateur a dit n'avoir que son PC (pas celui d'Ibrahim pour l'instant) et a proposé plusieurs agents, Opus 5.5 « en extra ou ultracode pour les tâches les plus dures », en laissant le chef décider.

Organisation décidée par le chef (écrite dans `TASKS/CONSIGNE.md`) :
- **Atelier A** : `D:\Hot Point\HotPoint`, session « Joueur » (Fable), tout ce qui touche au joueur du pack, à la sensation et à `Tools\Jouer.bat`.
- **Atelier B** : copie séparée `D:\Hot Point\HotPoint_B`, branche `agent/claude/TR1-regles-atelier-b`, session « Règles de partie » (Opus 5.5) : règles côté serveur dans des dossiers neufs, essais sans image (`-nullrhi`), 6 actions de compilation au plus. Elle n'écrit jamais dans l'atelier A ; **le chef intègre** à un créneau.
- **Production** (Opus 5.5) : dossier de production, images, voix, musique, tables, jamais d'Unreal.
- La file d'Unreal sert aussi aux charges lourdes (essais à plusieurs Unreal, mesures) : l'autre atelier attend ; une mesure prise pendant que l'autre compile ne compte pas.

**Why:** une seule compilation par dossier limitait tout à une chose à la fois ; le dossier de production chiffre environ 560 h jusqu'à la première partie complète.

**How to apply:** ne jamais lancer une troisième session qui compile ; ne pas faire coder en parallèle dans le dossier partagé ; vérifier l'état de l'atelier B (étape 0 : copie, compilation, un essai) avant de compter dessus ; si elle échoue, retour à une seule file. Exception assumée à [[hotpoint-vehicule-pack]] et à la règle « aucune copie sans nécessité » du 18/10 (dite au créateur). Voir [[hotpoint-chef-procedure-1211]], [[chef-gels-regroupes]].

## 16/11/2026 : faire lire un message a une session occupee

Un message envoye pendant le tour d une session reste en file jusqu a la fin de ce tour. stop_session le fait lire tout de suite, MAIS pas toujours : le 16/11 a 11 h, la session Joueur est restee a l arret apres l interruption (erreur, messages en file non relances). Donc : verifier d abord qu aucun Unreal ni compilation ne tourne ; apres l arret, regarder son etat (list_sessions linked) ; si elle est a l arret, lui renvoyer UN message complet qui dit que l arret vient du chef et qui reprend l essentiel des messages en file. Les lignes de la file d Unreal peuvent etre perimees (charge lourde finie plus tot) : controler les processus avant de faire attendre l autre atelier.
