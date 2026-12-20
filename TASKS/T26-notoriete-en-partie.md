# T26 — La notoriété en partie et la signature (P9)

| Champ | Valeur |
| --- | --- |
| Statut | construite (20/12) ; la touche E de la signature arrive avec le pont du joueur à pied |
| Agent | Claude (Opus 5.5) |
| Réseau | tout est vu par le serveur ; le joueur demande seulement « je signe » / « je lâche » |
| Branche | `agent/claude/T26-notoriete` |
| Dépend de | T12, T22, T23 |
| Budget prévu | aucun |

Skills utilisés : ue-gameplay-framework, ue-networking-replication.
- **ue-gameplay-framework** — la règle de partie reste côté serveur : `Partie/HotPointPlanPartie`.
- **ue-networking-replication** — « le client envoie une intention, le serveur relit tout » : `RpcSigner(bool)` ; le lieu, les 2 s et l'état sont au serveur.

## (a) Ce qui existe

- **Gagnée en jeu** : extraction, coup sans alerte, poursuite de 2 min au palier 3+, évasion, prime, grand coup (`Data/GrandsCoups.csv`), plan réussi, signature. Chiffres et plafonds : `Data/Notoriete.csv`.
- **Encaissée à l'extraction seulement**. Arrêté : tout ce qui est en jeu est perdu, et −5 % sur ce qui était gardé. Mort, ou pas sorti à la fin : l'en-jeu est perdu.
- Le gros coup réussi : +25 % sur ce qui est encaissé.
- **Signature** : 2 s sur place, dans un lieu qu'on vient de voler, une fois par lieu ; flash info à tous ; rayon des signalements −15 % pendant 10 min.
- **Paliers** : Repéré, un témoin appelle 3 s plus tôt ; Craint, l'employé obéit 1 s plus vite ; Légende vivante, un point chaud de plus par tour de traque au palier 4.
- Bilan : « NOTORIÉTÉ +4,0 % » après le plan.

## (b) Décisions

| Trou | Décision | Raison |
|---|---|---|
| « Rentrer libre » sans extraire ? | non : pas sorti = en jeu perdu | même règle que le butin, une seule chose à retenir |
| Grand coup au lieu ou à la sortie ? | à la sortie, si on a volé ce type de lieu depuis la dernière extraction | un braquage raté n'est pas un grand coup |
| Qui apprend la signature ? | toute la ville, sans le nom du joueur | l'identité reste à découvrir |

- **Abus** : plafonds par partie ; signer sans voler est impossible. **Perdant** : l'arrêté perd la partie en cours, jamais tout. **Identité** : plus on est connu, plus on est chassé.

## (c) Preuves

`T26.Notoriete` vert (gagnée, perdue, encaissée, +25 %, signature lâchée, quittée, faite, double, 10 min). Voisins verts : T12 (réseau 100 ms / 1 %), T22, T23, T65, TL3, T06a, TR1.Piste, TR1.Vies, TR1.Profil.

## (d) Reste à faire / pas vérifié

- 🎨 Le dessin laissé sur le lieu : attend les images des signatures.
- Pas branchés, faute de système : rabais des contacts, tenue décrite plus précisément, tableau d'honneur, signes de richesse, rivaux.
- Pas vérifié à l'écran : la ligne de notoriété du bilan.
