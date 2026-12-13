# Le cycle complet d'un système (règle du créateur, 06/11/2026)

> Mot pour mot : « Pour des tâches en particulier, créer des sous-sessions afin qu'il n'oublie rien et afin qu'ils se concentrent dans le développement de système, on veut vraiment créer quelque chose de complet ; chaque élément doit avoir un cycle complet, il ne doit pas y avoir d'éléments manquants ou de remarques pour pouvoir le développer. »
> Et : « ne pas inventer les chiffres au hasard mais analyser les jeux appréciés par les joueurs, afin de prendre une décision » ; « trouver la bonne méthode avant ; on se renseigne ».

## La règle

- **Un système = une session dédiée** (banque, commerces et commerçants, distributeurs, commissariat, argent et sac, etc. : liste dans `TASKS/JEU-COMPLET.md`). Elle ne travaille que sur son système et ses dossiers (`TASKS/_ENCHAINEMENT.md` §4).
- **Chaque élément du système fait tout son cycle** (les 12 étapes ci-dessous) avant d'être dit « terminé ».
- **Aucun élément manquant, aucune remarque laissée sans suite** : pas de « à faire plus tard », « remarque », « TODO », « hors de cette tâche » dans une fiche ou dans le code. Un point ouvert devient soit du travail fait, soit **une question au créateur** (2 ou 3 choix, une recommandation) qui bloque l'élément jusqu'à sa réponse.
- **Aucun chiffre au hasard** : chaque valeur (butin, délai, capacité, prix, distance) part d'un tableau comparatif de jeux appréciés, avec sources et avis des joueurs. Un chiffre déjà fixé par `GAME_DESIGN.md` ne change que sur décision du créateur.

## Les 12 étapes d'un élément

| # | Étape | Ce qui doit exister à la fin |
| --- | --- | --- |
| 1 | **Se renseigner** | Tableau : comment les jeux appréciés le font (chiffres, sources, avis des joueurs) ; méthode technique éprouvée dans UE 5.8 (en-têtes cités : `C:\Program Files\Epic Games\UE_5.8\Engine\...`). |
| 2 | **Fiche complète** | Tous les éléments du système listés, rien d'implicite. Pour chacun : ce que fait le bandit, ce que fait la police, ce que fait le PNJ, ce que voit et entend chaque joueur, ce qui se passe si ça rate, ses chiffres (sourcés), sa place sur la carte. Les décisions du créateur demandées **en une seule fois**. |
| 3 | **Données** | Les réglages dans un CSV de `Data/` (lisible, modifiable sans code). |
| 4 | **Serveur** | Le serveur décide de tout ; le client ne fait que demander ; rien de ce que le client écrit chez lui ne compte. |
| 5 | **Contenu** | Modèles, animations, sons, effets, dans le style validé (`STYLE.md`) ; place sur la carte demandée à la session carte (`carte-tm3`) ; marques et logos réels ou fictifs autorisés selon `GAME_DESIGN.md` et `STYLE.md`. |
| 6 | **Interface** | Ce que le joueur voit et entend : message, son de retour, repère sur la carte, appel radio de la police. |
| 7 | **Les deux camps et les PNJ** | Chaque action d'un bandit a sa réponse de la police (signalement, piste : `GAME_DESIGN.md` §5) ; chaque PNJ concerné réagit (se rendre, donner, appeler, fuir). |
| 8 | **Liens avec le reste du jeu** | Chaleur et statut « recherché », arrestation et saisie, argent et sac, sauvegarde persistante, réapparition et recharge du lieu, heure du jeu (ouvert ou fermé). |
| 9 | **Essais automatiques** | Solo ; réseau à 2 joueurs simulés (retard 50 ms par sens, 1 % de pertes) ; serveur dédié ; charge à 14 joueurs, selon la population maximale du jeu, avec marge de sécurité si l'élément le demande ; un client tricheur est refusé. Tous verts. |
| 10 | **Essai du créateur** | Dans la ville neuve : note sur 20 et une phrase ; réglages du CSV, des paramètres ou du panneau selon les besoins. |
| 11 | **Revue « rien ne manque »** | Un agent indépendant relit la fiche, le code et les essais contre ces 12 étapes ; chaque manque trouvé est **corrigé**, pas noté. |
| 12 | **Clôture** | `GAME_DESIGN.md` à jour (par la session documents), ligne au journal, enregistrement poussé. |

## Le tableau de suivi (en tête de chaque fiche de système)

Une ligne par élément, une colonne par étape (1 à 12), chaque case : ✅ fait (avec la preuve : fichier, essai, commit), ⏳ en cours, ❓ question posée au créateur (date). Un élément n'est « terminé » que si ses 12 cases sont ✅.
