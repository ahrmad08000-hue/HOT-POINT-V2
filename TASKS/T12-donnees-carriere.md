# T12 — Données de carrière (20/12)

| Champ | Valeur |
| --- | --- |
| Statut | **terminée** (essais verts) |
| Agent / modèle | Claude / Opus 5.5 |
| Branche | `agent/claude/T12-donnees-carriere` (même commit que la branche de travail) |
| Lire | `Docs/GDD-COMPLET/01`, `02` §5, `08` R1 et R4 |
| Dépend de | rien |
| Réseau | le serveur décide de tout ; le joueur ne peut demander qu'un mobile ; seul le propriétaire reçoit sa carrière |

## Objectif

Donner au jeu la mémoire d'une carrière : pourquoi on joue (mobile), ce qu'on est devenu (rang, notoriété ou mérite, fortune), ce qu'on a vécu (journal, rivaux). Rien de neuf à l'écran : les écrans sont `T22` et `T23`.

Skills utilisés : ue-data-assets-tables, ue-networking-replication.
- **ue-data-assets-tables** — une table = une structure de ligne, jamais un chiffre dans le code, et un contrôle croisé des lignes : `HotPointCarriereTables::Verifier`. Les CSV sont lus sur le disque, comme les autres tables du jeu.
- **ue-networking-replication** — le client envoie un nom, le serveur cherche la vraie donnée et décide : `RpcChoisirMobile` ; `COND_OwnerOnly` sur tout le profil.

## (a) Ce qui existe maintenant

- **14 tables dans `Data/`** : `Motivations`, `ObjectifsVie`, `Mesures`, `Rangs`, `Grades`, `Notoriete`, `NotorietePaliers`, `MeritePolice`, `Plans`, `Signatures`, `Commandes`, `LegendeDepart`, `Bilan`, `Carriere` (réglages).
- **Le profil** `UHotPointCarriere` (`Source/HotPoint/Carriere/`), posé à côté du salon, gardé dans la même sauvegarde. Un ancien profil se relit : sa carrière commence vide.
- **Déjà branché sur la vraie partie** : à la fin, la fortune, le mérite, le journal et les objectifs comptés par la feuille d'XP (alliés délivrés, civils secourus, police semée au palier 4…) avancent seuls.
- Commandes d'essai : `HotPoint.Carriere.Mobile FORTUNE`, `HotPoint.Carriere.Lire`.

## (b) Trous du GDD, corrigés ici (hypothèses, dans `Data/`)

| Trou | Décision | Raison |
|---|---|---|
| 4 paliers annoncés, mais 1 à 3 écrits pour Frisson, Bande, Liberté et les 5 mobiles de police | complétés à 4 | le 4e palier donne le point de compétence (`06`) |
| Aucun bonus de départ pour les mobiles de police | un petit bonus chacun (5 à 10 %) | sinon seul le voleur y gagne |
| Bilan : rien pour une partie **sans plan** | « Victoire » et « Défaite » simples | sans plan, une victoire n'est pas « amère » |
| « Le coup propre » et « Le sauvetage » : leur prime existe déjà sans plan | une petite notoriété en plus ; l'XP n'est pas comptée deux fois | sinon le plan ne sert à rien, ou paie double |
| Bavure = −10 % du mérite de la partie : gratuite en début de partie | −5 points en plus, le mérite de la partie peut descendre sous zéro | on ne commence pas sa partie par une bavure gratuite |
| Notoriété sans plafond par partie | un plafond par source | pas de légende en une soirée |
| `Rangs` et `Grades` répétaient les grades de police | noms et niveaux dans `Rangs`, ce qu'ils ouvrent dans `Grades` | une seule vérité |

**Mobile** : premier choix et premier changement gratuits, puis 300 $ propres. En changer remet les compteurs à zéro ; les paliers déjà touchés restent et ne repaient pas.

| Règle | Un malin en abuse | Le perdant | Identité |
|---|---|---|---|
| Changer de mobile | tourner pour reprendre les primes : impossible, une seule fois par palier | perd ses compteurs en cours | une raison de voler, qu'on peut revoir |
| Notoriété à encaisser | se faire voir sans risque : perdue si on est pris | −5 % et le non-encaissé | le point chaud, c'est toi |

## (c) Preuves

- `HotPoint.T12.Tables`, `.Profil`, `.Reseau` verts (27 s). Réseau : serveur dédié, 2 joueurs, 100 ms, 1 % de pertes ; 4 triches refusées ; l'autre joueur ne reçoit rien. Journal lu : `Saved/Claude/T12/tests.log`.
- Voisins rejoués, tous verts : 44 essais sans réseau (compteur, départs, extraction, vies, profil, progression, salon, lobby) et 3 en réseau (`TL1.Reseau`, `TL1.ServeurDedie`, `TR1.Partie.Reseau`).

## (d) Pas fait, pas vérifié

- **Pas encore branché, parce que c'est une autre tâche** : notoriété gagnée en jeu et encaissée à la sortie, plans (`T26`, `T23`) ; dette, signatures, « Partir et revenir » (`T22`) ; bavures et mérite (`T31`, `T36`) ; effet des bonus de mobile.
- Pas joué à la main dans le vrai lanceur : il n'y a rien à voir avant `T22`.
- L'équilibre des chiffres n'est pas mesuré.
