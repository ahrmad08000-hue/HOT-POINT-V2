# T22 — L'écran Carrière (P9)

| Champ | Valeur |
| --- | --- |
| Statut | construite (20/12) ; avis d'Ahrmad sur l'écran à la porte 1 |
| Agent | Claude |
| Modèle | Opus 5.5 |
| Réseau | le joueur demande, le serveur décide ; sa carrière ne part qu'à lui |
| Branche | `agent/claude/T22-ecran-carriere` |
| Dépend de | T12 |
| Budget prévu | aucun |

Skill utilisé : ue-ui-umg-slate.
- **ue-ui-umg-slate** — l'écran montre et demande, il ne décide rien : `UI/HotPointPageCarriere.inl` ne fait qu'appeler `UHotPointCarriere::Demander…`.

## (a) Ce qui existe

Salon, onglet CARRIÈRE, six pages :
- **Parcours** : triangle FORTUNE / RÉPUTATION / POUVOIR (policier : mérite), rang et suivant, notoriété, mobile, « Partir et revenir ».
- **Mobile** : choix, 4 paliers, remboursement de La Dette.
- **Journal** : 30 dernières parties. **Signature** : 6 modèles. **Titres et rivaux**. **Prochains articles** (l'ancienne page).
- Ce qui coûte (mobile, signature) demande **deux clics**.
- Mobile La Fortune (+1) et « Partir et revenir » (+2) ajoutent des **places de sac** en ville.
- Essais : `HotPoint.Carriere.Demander signature|titre|payer|partir` ; photos : `Tools/joueur/controle_carriere.py`. `HotPoint.Carriere.Exemple` **remet le profil à neuf** : refusée avec le nom fixe du créateur (`-StableNullID`).

## (b) Trous du GDD, décidés ici

| Trou | Décision | Raison |
|---|---|---|
| « Partir » remet l'argent à zéro, rien sur la réserve | réserve et voitures de voleur partent aussi ; l'écran le dit avant | sinon on achète tout avant de partir |
| Niveau 1 = la police (niveau 12) se refermerait | elle reste ouverte, niveau de policier gardé | on ne perd pas une carrière qu'on n'a pas remise en jeu |
| Argent « à zéro » | l'argent d'un joueur neuf (500 $) | pouvoir acheter de quoi repartir |
| « +2 places de sac » à chaque départ ? | une seule fois | jamais un sac sans fin |
| La Dette : « payer en partie arrête tout » | un versement annule les intérêts de l'absence suivante ; plafond 25 % | payer compte, sans corvée |
| POUVOIR sans formule | rivaux battus, plans, signatures, paliers de mobile, notoriété (`Carriere.csv`) | la confiance des contacts s'y ajoutera |

- **Abus** : changer de mobile efface la dette, mais coûte 300 $ et les compteurs ; un palier ne paie qu'une fois.
- **Perdant** : personne ; aucun gain de dégâts. **Identité** : on voit ce qu'on devient.

## (c) Preuves

- `T22.Carriere` vert (refus sous Légende III à 1 XP près, tout ce qui part et tout ce qui reste, sauvegarde relue) ; `T12.Reseau` étendu : signature, titre et départ d'un tricheur refusés à 100 ms / 1 %.
- Voisins verts : T12, T14, T91, T11, TL1 (3), TL3 (2), TR1.Profil, TR1.Progression (3).
- Photos du vrai jeu regardées, 16:9 et 21:9 ; corrigés : accents des majuscules, changement de mobile en un seul clic.

## (d) Reste à faire

- 🎨 Insignes et signatures : dessins au trait en attendant ses images.
- Laisser sa signature sur un lieu et gagner de la notoriété : T26. Plans : T23. Affaires résolues et bavures : T31, T36. Points de compétence à dépenser : T13.
- Titre vu par les autres joueurs : pas encore, lui seul le voit.
- **Pas vérifié** : les places de sac en ville (seul le calcul est essayé) ; l'usage à la souris et à la manette par un humain.
