# Simulateur de l'économie : résultat (deuxième passage, 16/11)

> Écrit par `simulateur.py` (même dossier) : `python -I -B simulateur.py`, graine fixe 1511 (même résultat à chaque lancement) ; le programme lit les tables et n'en modifie aucune. 200 voleurs par profil, chacun seul dans une équipe moyenne de 2,5 (L29), jusqu'au niveau 30 puis 40 parties de plus ; M1 à chaque vie perdue, M11 vérifiée.
> **Tout est non vérifié dans le jeu** : tables proposées et hypothèses du programme, aucune vraie partie (mesure : chose n° 15 de la fiche 05).

Mots : **joueur du milieu** = la médiane ; **9 sur 10** = 9 joueurs sur 10 y arrivent avant ; **reste** = ce qu'une partie laisse une fois payés commissions, équipement perdu, soins utilisés, remises en état et radar ; **à court** = partir sans arme achetée ni gilet, faute d'argent.

## 1. Ce qui a changé depuis le premier passage

- **Tables du lot 04 corrigées** (autre session) : une seule `SacObjets.csv` (lot 04, avec la colonne `famille`, lue ici) ; banque, bijouterie et maisons recalées ; fourgon à deux passages (compté comme un grand coup). Plus aucun désaccord entre tables.
- **Réglages appliqués** (avant → maintenant) : `xp_par_niveau` 200 → **235** et `partie_moyenne_xp` 1 550 → **1 750** (`Progression.csv`) ; voitures 500 à 7 600 $ (29 800 $ en tout) → **150 / 200 / 400 / 600 / 800 / 1 050 / 1 350 / 1 700 / 2 150 $** (8 400 $ en tout ; police inchangée, elle ne perd rien ; `Boutique.csv`) ; `kit_complet` C 525 → **495**, D 790 → **700** et `butin_pris_equipe` 1 200 / 2 100 / 4 650 / 7 250 $ → **950 / 1 850 / 3 300 / 5 200 $** (`EconomieCibles.csv`).
- **Deux règles choisies** (section 4) : XP d'extraction **+300 la première de la partie, puis +100 par extraction d'au moins 200 $** (`Experience.csv`, ligne `EXTRACTION_SUIVANTE` ; `Progression.csv`, `extraction_suivante_min`) ; le receleur paie **30 %** de son prix en argent sale froid (`Blanchiment.csv`, `receleur_part_sale_pct`).
- **Mesure corrigée** : l'argent sale gardé pour le prochain radar ne compte plus dans « l'argent qui dort ».

| Chiffre (joueur moyen, joueur du milieu) | Premier passage | Maintenant | Cible |
| --- | --- | --- | --- |
| Parties pour le niveau 12 | 11 | 14 | 12 à 16 |
| Parties pour le niveau 30 | 50 | 64 | 60 à 70 |
| Garage complet (10 voitures) | pas en 84 | 63 | 60 à 70 |
| Parties jouées à court (M11) | 0,5 % | 0,4 % | moins de 2 % |
| Plus longue série à court (milieu / 19 sur 20) | 0 / 1 | 0 / 1 | 2 / 3 au plus |
| Parties où l'arme voulue manque (pire bande) | 60 % (bande C) | 18 % (bande A) | moins de 25 % |
| XP d'une partie (avant le niveau 30) | 1 964 | 1 767 | ± 20 % de `partie_moyenne_xp` |
| Reste d'une partie (moyenne) | 244 $ | 214 $ | — |
| Niveau 30 : prudent / moyen / bon | 49 / 50 / 39 | 68 / 64 / 49 | prudent après le moyen |
| Garage complet : prudent / moyen / bon | 81 / pas en 84 / 72 | 61 / 63 / 46 | — |
| Part du revenu perdue en équipement, niveaux 1 à 30 (prudent et bon entre parenthèses) | 52,1 % | 53,3 % (24 % et 54 %) | — |

**Objectifs** : 13 tenus sur 14 (section 5).

## 2. Une partie du joueur moyen, bande par bande (B11)

Moyennes par partie ; la bande D compte aussi les 40 parties après le niveau 30.

| Bande | Parties | Butin pris par l'équipe | Extrait | Revenu (extrait + contrats) | Kit complet / retour | Équipement perdu | Commissions | Autres (soins, remises, radar) | Reste | XP | Arme voulue manquante |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A (niv. 1-5) | 5 | 933 $ | 212 $ | 357 $ | 180 / 20 $ | 105 $ | 14 $ | 8 $ | 230 $ | 1 258 | 18 % |
| B (niv. 6-11) | 10 | 1 848 $ | 403 $ | 565 $ | 270 / 80 $ | 261 $ | 41 $ | 10 $ | 253 $ | 1 470 | 6 % |
| C (niv. 12-19) | 19 | 3 312 $ | 706 $ | 866 $ | 480 / 140 $ | 464 $ | 118 $ | 52 $ | 232 $ | 1 695 | 15 % |
| D (niv. 20-30) | 71 | 5 195 $ | 1 147 $ | 1 319 $ | 700 / 210 $ | 689 $ | 191 $ | 236 $ | 202 $ | 2 022 | 4 % |

Calage du moyen sur `EconomieCibles.csv` : vies perdues à 0,04 près, part extraite et fins sans convoi à 3 points près.

## 3. Achats clés : parties jouées avant

Ceux du tableau de la fiche 05 (B11). Armes, gilets, radar : avant le premier passage au salon où l'article est ouvert et payable. Voitures : avant de l'acheter (dans l'ordre, en gardant de quoi se rééquiper). Joueur du milieu (9 sur 10).

| Achat | Niv. | Prix | Moyen | Prudent | Bon |
| --- | --- | --- | --- | --- | --- |
| Pistolet lourd « Taureau » | 3 | 180 $ sale | 2 (3) | 2 | 2 |
| Mitraillette | 5 | 300 $ sale | 4 (7) | 4 | 3 |
| Fusil d'assaut « Corsaire » | 10 | 750 $ sale | 11 (14) | 11 | 9 |
| Mitrailleuse | 18 | 1 500 $ sale | 30 (39) | 30 | 24 |
| Gilet civil léger (+30) | 2 | 80 $ propre | 1 (1) | 1 | 1 |
| Gilet lourd (+70) | 11 | 500 $ propre | 12 (14) | 13 | 10 |
| Radar à police (usage unique) | 15 | 2 500 $ sale | 31 (42) | 22 | 25 |
| Violane Riff | 3 | 150 $ propre | 3 (4) | 3 | 3 |
| Volute Rebond | 8 | 400 $ propre | 9 (14) | 9 | 9 |
| Embrun Frisson | 20 | 1 350 $ propre | 36 (56) | 36 | 29 |
| Kestrane Alibi | 28 | 2 150 $ propre | 63 (87) | 61 | 46 |

## 4. Options essayées (deux conseils du premier passage)

Même calage, même graine ; une seule chose change par ligne. « Tables » = les règles retenues.

| Règle | Niveau 30 : prudent / moyen / bon | Niveau 12 | Garage | Arme voulue manquante, A / B / C / D | À court | Part de l'XP venue des extractions |
| --- | --- | --- | --- | --- | --- | --- |
| **Tables** (retenu) | 68 / 64 / 49 | 14 | 63 | 18 / 6 / 15 / 4 % | 0,4 % | 18 % |
| XP : +300 à chaque extraction (règle du premier passage) | 56 / 57 / 43 | 13 | 58 | 26 / 7 / 20 / 4 % | 0,4 % | 26 % |
| XP : +300 la première, puis +300 par extraction d'au moins 200 $ | 63 / 62 / 45 | 14 | 63 | 18 / 6 / 19 / 5 % | 0,4 % | 21 % |
| Receleur tout en propre (règle du premier passage) | 68 / 65 / 49 | 14 | 59 | 19 / 7 / 30 / 5 % | 0,2 % | 18 % |
| Receleur tout en propre, armes du marché noir des niveaux 10 et plus × 0,6 | 68 / 65 / 49 | 14 | 59 | 19 / 7 / 30 / 13 % | 0,2 % | 18 % |

- **XP de l'extraction** : la règle retenue fait payer le risque (niveau 30 du prudent après celui du moyen) et ne paie plus les petits dépôts répétés, ce qui comptera quand on pourra s'extraire à tout moment.
- **Argent sale** : baisser les armes des niveaux 10 et plus ne règle pas la bande C (le moyen y prend déjà l'arme la plus chère que son kit permet, le fusil à pompe du niveau 7) et charge la bande D (il y prend alors un fusil plus cher) ; une part du receleur en sale règle toutes les bandes, au prix de quelques parties de plus pour le garage (le sale se blanchit avant d'acheter une voiture).
- **Calage à refaire** quand la façon de s'extraire « à tout moment » sera décidée (`96_EXTRACTION-A-TOUT-MOMENT.md`) : le modèle garde les dépôts de 10:00, 20:00, 30:00 et le départ avec le convoi.

## 5. Objectifs

| Objectif | Cible | Mesuré | Tenu ? |
| --- | --- | --- | --- |
| M11 : parties jouées à court (joueur moyen) | moins de 2 % | 0,4 % | oui |
| M11 : plus longue série à court (joueur du milieu / 19 sur 20) | 2 / 3 au plus | 0 / 1 | oui |
| Argent jamais sous 0 | jamais | 0 fois | oui |
| Niveau 12 (joueur moyen) | 12 à 16 parties | 14 | oui |
| Niveau 30 (joueur moyen) | 60 à 70 parties | 64 | oui |
| Garage complet (joueur moyen) | 60 à 70 parties | 63 | oui |
| Le risque paie : niveau 30 du prudent plus tard que celui du moyen | oui | 68 contre 64 | oui |
| XP d'une partie (avant le niveau 30) contre `partie_moyenne_xp` | 1 750 XP (± 20 %) | 1 767 | oui |
| Arme voulue remplacée ou absente, bandes A / B / C / D | moins de 25 % | 18 / 6 / 15 / 4 % | oui |
| Kit complet ≤ 60 % du revenu d'une partie, bandes A / B / C / D | 60 % au plus | 50 / 48 / 55 / 53 % | oui |
| Argent qui dort (joueur du milieu), en parties de reste, bandes A / B / C / D | moins de 3 | 2,3 / 2,9 / 0,7 / 7,3 | **non** |
| Butin pris par l'équipe à ± 25 % de `butin_pris_equipe`, bandes A / B / C / D | ± 25 % | 933 / 1 848 / 3 312 / 5 195 $ | oui |
| Parties sans aucun équipement acheté | moins de 30 % | 0 % | oui |
| Joueurs ruinés après le niveau 6 (moins que le gilet léger) | moins de 5 % | 0,0 % | oui |

## 6. Ce qui reste (non vérifié)

- **Argent qui dort** : une fois le garage complet, plus rien d'utile à acheter ; il faut un débouché sans avantage en partie (tenues, saisons, réputation : lot 06 n° 27).
- Risques, chances de déposer, coups par partie et profils sont des **hypothèses** ; seul le moyen est calé, sur d'autres hypothèses (`EconomieCibles.csv`).
- Pas simulés : la carrière de policier, les armes trouvées, la salle des scellés, le sac tombé au sol 4 min (Q1 : ici, tout ce qui est porté est perdu), la revente à 20 %, la baisse de cote après plusieurs ventes, l'effet du radar ou du gilet sur le combat ; le blanchiment est supposé fini avant la partie suivante.
