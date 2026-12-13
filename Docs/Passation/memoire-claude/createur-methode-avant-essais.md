---
name: createur-methode-avant-essais
description: "06/11 — règle de travail du créateur : se renseigner et trouver la bonne méthode AVANT de faire ; pas d'essais à tâtons pour trouver"
metadata:
  node_type: memory
  type: feedback
  originSessionId: 73d02a00-956d-4f05-955f-4bb9ac4d43e8
  modified: 2026-11-06T13:17:09.146Z
---

« Pour toutes les démarches à l'avenir : ne pas essayer, chercher à comprendre et ensuite faire ; tu ne dois pas essayer pour trouver, mais trouver la bonne méthode avant : on se renseigne » (créateur, 06/11), après une série d'essais ratés sur les civils (rideaux de TRELLIS.2, échelle de l'animation, chemins de rendu).

**Why:** les essais à l'aveugle coûtent du temps, du GPU partagé avec les autres sessions, et donnent des résultats fragiles.

**How to apply:** avant tout nouveau procédé (outil, pipeline, réglage inconnu) : recherche d'abord (documentation officielle, retours de la communauté, comment font les studios ; agents en parallèle si besoin), choisir une méthode éprouvée et l'écrire dans la fiche, puis l'appliquer ; un essai sert à vérifier une méthode choisie, pas à la découvrir. Voir [[createur-pnj-civils]].

Même règle pour les **chiffres de jeu** (06/11, à propos de l'argent, du sac à dos et du rangement) : « ne pas inventer les chiffres au hasard mais analyser les jeux appréciés par les joueurs, afin de prendre une décision ». Toute valeur nouvelle (capacité, prix, butin, délai) part d'un tableau comparatif de jeux appréciés, avec sources et avis des joueurs ; on présente 2 ou 3 options et une recommandation, et le créateur décide.

## 16/11/2026, 9 h 45 : rappel plus ferme, et autorisation large

Mots du créateur : « Je ne peux pas faire d'essai avant 18 heures, donc améliore le jeu. Je ne veux pas que tu essayes jusqu'à trouver la bonne combinaison, mais je veux que tu te renseignes avant, en créant quelque chose de fiable et sûr à 100 % que ça va marcher. Je t'autorise à consulter tous les dépôts, toutes les ressources qu'on a déjà évoqués par le passé et que j'ai donnés ; même s'il te faut d'autres accès, je peux te les donner. »

**How to apply:** (interprétation du chef) quand il est absent, on avance quand même, mais chaque changement suit : méthode et sources écrites d'abord (code source du moteur dans `C:\Program Files\Epic Games\UE_5.8\Engine\Source`, documentation d'Epic, rapports de recherche du projet, skills, ses packs comme référence de structure), une seule mise en œuvre, mesure automatique ; jamais de série d'essais « pour voir ». S'il manque un accès ou une ressource (par exemple l'exemple Lyra d'Epic), le lui demander plutôt que deviner. Donner à chaque session une heure de gel avant son retour (palier vert, captures regardées, liste de ce qu'il doit essayer). Patch (patch.gg) regardé le 16/11 : bibliothèque de jeux de navigateur (très peu de polygones, sons courts), peu utile pour ce projet.

## 16/11/2026 : deux erreurs du chef sur une preuve (lecon a moi, pas un mot du createur)

Saut du joueur : j ai fixe un critere de preuve invente (debout 0,15 s apres le contact) alors que l etat d origine ne le tenait pas lui-meme, et j ai ajoute une precaution (compenser la cadence d un geste) qui ecrivait une valeur deja ecrite par un autre code (accord de recharge). La session a du annuler.

**How to apply:** avant de donner un critere de preuve a une session, faire mesurer d abord l etat d origine avec la meme sonde, et exprimer le critere par rapport a lui (pas pire que l origine + marge). Ne jamais demander qu un second code ecrive une valeur qu un autre code ecrit deja ; preferer la solution neutre. Quand j arrete le tour d une session pour lui faire lire un message, ecrire DANS ce message que l arret vient de moi.
