# T91 — Révélation par le niveau

| Champ | Valeur |
| --- | --- |
| Statut | terminée (20/12) |
| Agent | Claude |
| Modèle | Opus 5.5 |
| Réseau | rien de nouveau n'est envoyé ; le niveau vient du serveur, à son joueur seul |
| Branche | `agent/claude/T91-revelation` |
| Dépend de | T86 |
| Budget prévu | aucun |

Le débutant ne voit que l'essentiel ; chaque outil arrive à son niveau. Le serveur calcule tout dès le niveau 1.

Skills utilisés : ue-ui-umg-slate, ue-data-assets-tables.
- **ue-ui-umg-slate** — l'écran demande, il ne décide pas : `HotPointRevelation::Ouvert(joueur, clé)` avant de montrer.
- **ue-data-assets-tables** — un niveau écrit à deux endroits se contrôle : `HotPointRevelation::Verifier` (boutique, progression).

## (a) Ce qui existe

- `Data/Interface/Revelation.csv` : les 24 lignes du tableau de `16` §3. `pret` = 0 : pas construit, jamais montré ; la tâche qui le construit passe la ligne à 1.
- **Visible aujourd'hui** : niveaux 1 et 2, « REPÉRÉ : la police sait où tu es » ; dès le niveau 3, la cause (« un piège du lieu »).
- **Trois premières parties** : une seule astuce par chargement, choisie par la dernière erreur (repéré, vie perdue, bouclage). Première partie : « Extrais-toi pour garder ton butin ». Ensuite, les astuces tournent comme avant. 4 astuces ajoutées.
- Commandes d'essai : `HotPoint.Revelation.Niveau 3`, `HotPoint.Piste.Signaler ALARME_LIEU`. Photos : `Tools/joueur/controle_revelation.py`.

**Défaut corrigé** : en jouant **seul** (`Jouer.bat`), le voleur ne recevait jamais son propre « repéré » (message et cercle sur la carte). Seuls les clients d'un serveur le lisaient.

## (b) Trous et erreurs du GDD

| Trou | Décision | Raison |
|---|---|---|
| L'astuce est « lue dans le Récit », mais le Récit est T74 (couche 3) | la dernière chose que l'écran a dite au joueur | même information, dès maintenant ; T74 la remplacera |
| Avant le niveau 3, dire quoi quand il est vu ? | qu'il est vu, sans la cause | se faire prendre sans le savoir serait injuste |
| « Banque, niveau 20 ✅ » | **faux** : aucune banque n'a de niveau (`Banque.csv`, 0 partout) ; ligne « pas prête » | à décider dans T22 ; rien n'est fermé aujourd'hui |
| « Policier au niveau 5 par l'Académie ✅ » | **faux** : l'Académie n'existe ni en données ni en code ; seul le niveau 12 marche | — |

La mémoire du débutant est sur le PC du joueur : l'effacer remontre des astuces, rien d'autre.

## (c) Preuves

- `HotPoint.T91.Table`, `.Astuces` verts ; voisins verts : `TR1.Partie`, `.Vies`, `.Piste`, `.Pieges`, `.Recherches`, `L03`, `T65`, `T14`, `TU1`.
- Réseau (`TR1.Partie.Reseau`) : l'écran du voleur montre « repéré » sans cause au niveau 1, avec la cause au niveau 3.
- Photos du vrai jeu regardées : niveau 1, niveau 3, TAB, chargement du débutant. Elles montrent aussi le message unique de T86.
- Une alarme silencieuse ne donne ni message ni astuce : elle reste secrète (essai).
- **Pas vérifié** : trois vraies parties de suite avec la mémoire écrite (coupée pendant les essais) ; à voir à la porte 1.
