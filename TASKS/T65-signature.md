# T65 — Signature : ce qu'on émet

| Champ | Valeur |
| --- | --- |
| Statut | terminée (20/12) |
| Agent | Claude |
| Modèle | Opus 5.5 |
| Réseau | serveur seul ; essai 100 ms / 1 % : aucun client ne reçoit rien |
| Branche | `agent/claude/T65-signature` |
| Dépend de | — |
| Budget prévu | aucun |

Chaque action émet, de 0 à 3, sur cinq canaux : bruit, vue, mouvement, chaleur, ondes. Le serveur sait maintenant le dire pour n'importe quel joueur, au moment où on le lui demande. **Aucun détecteur ne s'en sert encore** (T61, T62) et rien ne change à l'écran (T87).

Skills utilisés : ue-data-assets-tables, ue-networking-replication.
- **ue-data-assets-tables** — tous les chiffres dans les tables, un contrôle croisé : `HotPointSignatureTables::Verifier`.
- **ue-networking-replication** — ce qu'un adversaire ne doit pas savoir ne part jamais sur le réseau : `UHotPointSignature` n'est pas répliqué, et refuse tout appel venu d'un client.

## (a) Ce qui existe

- `Data/Signature/` : `Canaux` (5), `Emissions` (31 actions), `Masques` (13 lieux et temps), `Detecteurs` (10), `Eveil` (4 états), `Reglages`.
- `Source/HotPoint/Signature/HotPointSignatureTables.*` : `Efficace` (masques), `PrecisionM` (rayon du signalement), `Eveil`, `IntensiteBruit`.
- `Source/HotPoint/Signature/HotPointSignature.*` : `Lire(acteur)` ; `ServeurEmettre` (action d'un instant), `ServeurTenir` (action qui dure), `ServeurTir(arme)`. Aucun calcul à chaque image.
- Console : `HotPoint.Signature.Lire` écrit au journal ce que chaque joueur émet.

**Branché dans le jeu** : posture, course, saut, à terre, voiture (moteur, moteur emballé) et **tous les tirs** des joueurs.
**Pas encore branché** : arme sortie, crochetage, perceuse, vitre, porte, sirène, radio, brouilleur, voiture qui refroidit. La tâche qui construit ou lit l'action appelle `ServeurTenir` ou `ServeurEmettre` (une ligne). Les masques (lieu, météo, nuit) sont prêts ; leur choix selon l'endroit est T68.

## (b) Trous du GDD, décidés ici

| Trou | Décision | Raison |
|---|---|---|
| « émission − masque », mais les masques sont déjà écrits en négatif | on **ajoute** le masque | sinon la pluie rendrait plus bruyant |
| Un quartier calme donne +1 bruit | jamais à une action silencieuse | le silence reste le silence |
| Deux actions à la fois | le plus fort de chaque canal, pas la somme | courir et tirer ne fait pas 4 |
| Portées de bruit 10, 30, 80 m | 1 dès 10 m, 2 dès 31 m, 3 dès 81 m | bornes nettes |
| Glissade accroupie | comptée comme une course | sinon glisser serait une course silencieuse |
| « Verrouillé » dans une épicerie | seulement les grands lieux | un petit commerce n'a pas de sas |
| Tir de la carabine et des armes à venir | chaque arme a sa ligne de tir ; l'essai refuse une arme oubliée | — |

**Pour T61** : le document `11` donne au goniomètre 60 m avec une lecture et 25 m avec deux. Avec la règle du `12`, une émission **forte** (radar) lue une fois donne déjà 30 m : à revoir, pour que jouer à deux reste utile.

## (c) Preuves

- Compilation réussie. `HotPoint.T65.Tables`, `.Regles`, `.Composant`, `.Reseau` verts ; journaux lus.
- Réseau (serveur dédié, 2 joueurs, 100 ms, 1 %) : le serveur lit le tir pendant 2 s, puis l'oublie ; les deux clients n'ont rien ; un client ne peut pas effacer sa signature.
- Premier passage **rouge** (`Composant`) : erreur de l'essai, qui n'avançait pas l'horloge du monde ; corrigé.
- 51 essais voisins verts : `TR1.ModeleArme` et `TR1.Munitions` (tir en réseau compris), `TJ1`, `T04`, `TR1.Piste`, `L03`, `T14`.
- **Pas vérifié** : moteur et moteur emballé n'ont pas d'essai à eux (à faire avec T61).
