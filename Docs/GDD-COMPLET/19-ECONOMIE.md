# 19 — L'économie du jeu (26/12/2026)

> **Validé par Ahrmad le 26/12/2026** ; les chiffres se règlent à l'essai. **En jeu depuis le 27/12** (T102 à T105, T107, T108), sauf les voitures d'occasion (T106). Chiffres : `Data/Economie/Regles.csv`. Mesures, sources et changements : `TASKS/T102-economie.md`.
> Liste de tous les prix : `20-PRIX.md`.
> Calculs faits par programme. Les **gains par partie sont des hypothèses** : aucune vraie partie n'est mesurée.

## 1. Résultat (simulation du 27/12)

Parties jouées avant l'achat, en revendant l'ancienne voiture. Une partie = 50 min.

| | Faible | Moyen | Fort |
|---|---|---|---|
| Voleur : 1re voiture achetée | 13 | 5 (≈4 h) | 3 |
| Voleur : la dernière voiture | 477 | 217 (≈181 h) | 98 |
| Policier : 1re voiture achetée | 7 | 5 (≈4 h) | 3 |
| Policier : la dernière voiture | 387 | 242 (≈202 h) | 144 |

## 2. Les 6 règles d'or

1. **Tout a un coût** : achat, usure, réparation, perte, revente.
2. **Jamais bloqué** : arme de base, gilet et voiture de départ gratuits, toujours.
3. **Le dur est sur le durable** (voitures, maison, luxe), pas sur les balles.
4. **Aucun argent réel** n'achète de l'argent ou des objets du jeu.
5. **Le serveur** décide des prix et de l'argent. Les chiffres sont dans `Data/`.
6. **Jamais de remise à zéro** et une voiture achetée n'est **jamais effacée**.

## 3. L'argent qui entre

| Source | Règle |
|---|---|
| Butin en billets | Payé en entier (l'XP ne change pas). Argent **sale**. |
| **Gros lot** | Par personne et par partie : tout jusqu'à 2 500 $, puis 50 %, puis 25 % au-delà de 5 000. Le score du camp et l'XP comptent tout. |
| Objets volés | Vendus au **receleur à 50 %** de leur valeur. Receleur niveaux 1 à 4 : 60 / 70 / 80 / 90 %. |
| Blanchiment | Sale → propre : on perd **30 %** (installation niveaux 1 à 3 : 26 / 23 / 20 % ; la compétence Blanchisseur retire encore 1 à 5). Jamais moins de 15 %. |
| Objet chaud | ×0,8 tant qu'il n'est pas refroidi (inchangé, GDD 13). |
| Commandes | Bonus +50 % (inchangé). |
| Objet mis de côté puis revendu | **40 %** (avant 80 %). |
| Police | En argent **propre** : 10 $ par minute de service, 250 $ par arrestation, 25 % du butin saisi (§7). |

## 4. Les voitures

### 4.1 Changer de voiture : la vraie facture

Exemple : Violane Tremolo → Volute Rebond (à régler en deux gestes : revendre, puis commander).

| Ligne | Montant |
|---|---|
| Prix neuf | 3 000 |
| Immatriculation (8 % + 100) | +340 |
| Reprise de l'ancienne (45 % de 1 100) | −495 |
| **À payer (argent propre)** | **2 845** |

Puis, **à chaque partie gagnante où elle sort** : entretien 16, et assurance 40 s'il l'a prise.

### 4.2 Règles

| Sujet | Règle |
|---|---|
| Livraison | Après **1 partie jouée**. Tout de suite : **+10 %**. |
| Entretien | 0,2 % du prix + 10, retiré du gain de la partie. |
| Assurance (facultative) | 1 % du prix + 10. Elle paie la remise en état, sauf **20 %** (franchise). Elle ne verse **jamais** d'argent. L'assurer après l'accident ne sert à rien. |
| Plafond | Entretien et assurance : au plus **25 %** du gain de la partie. **Rien gagné, rien à payer.** |
| Remise en état | Abîmée (moins de 60 % de vie) 1 %, fourrière 2 %, moteur cassé 4 % du prix. Le plus grave compte seul. |
| Tant que ce n'est pas payé | La voiture reste au garage. La voiture de départ reste libre. |
| Après son départ de la ville | Ce qui arrive à sa voiture ne le regarde plus. |
| Reprise | **45 %** du prix. **30 %** si abîmée. Voiture saisie : payer la fourrière avant. Voiture gratuite : 0. |
| Occasion (**pas construite**, T106) | **65 %** du prix. Elle arrive **signalée** : la police lit la plaque jusqu'à une peinture (270). Reprise : 30 %. |
| Plusieurs voitures | Permis. On n'est pas obligé de revendre. |

### 4.3 Voleur

| Voiture | Niv. | **Neuf** | Papiers | Reprise | Entretien / partie | Assurance / partie | Moteur cassé, sans / avec assurance | Achetée à la partie : faible / moyen / fort |
|---|---|---|---|---|---|---|---|---|
| Violane Riff | 3 | **600** | 148 | 270 | 11 | 16 | 24 / 5 | 13 / 5 / 3 |
| Violane Tremolo | 5 | **1 100** | 188 | 495 | 12 | 21 | 44 / 9 | 35 / 15 / 8 |
| Volute Rebond | 8 | **3 000** | 340 | 1 350 | 16 | 40 | 120 / 24 | 60 / 28 / 16 |
| Volute Boucle | 11 | **4 500** | 460 | 2 025 | 19 | 55 | 180 / 36 | 88 / 42 / 22 |
| Garrick Boucan | 14 | **6 500** | 620 | 2 925 | 23 | 75 | 260 / 52 | 116 / 60 / 32 |
| Embrun Frisson | 17 | **9 000** | 820 | 4 050 | 28 | 100 | 360 / 72 | 158 / 82 / 42 |
| Garrick Fournaise | 20 | **12 000** | 1 060 | 5 400 | 34 | 130 | 480 / 96 | 212 / 107 / 54 |
| Kestrane Alibi | 24 | **17 000** | 1 460 | 7 650 | 44 | 180 | 680 / 136 | 306 / 151 / 72 |
| Violane Toccata | 28 | **25 000** | 2 100 | 11 250 | 60 | 260 | 1 000 / 200 | 477 / 217 / 98 |

### 4.4 Policier

| Voiture | Niv. | **Neuf** | Papiers | Reprise | Entretien / partie | Moteur cassé (retenu) | Achetée à la partie : faible / moyen / fort |
|---|---|---|---|---|---|---|---|
| Volute Schuss | 3 | **2 500** | 300 | 1 125 | 15 | 100 | 7 / 5 / 3 |
| Embrun Furet | 5 | **4 000** | 420 | 1 800 | 18 | 160 | 16 / 10 / 7 |
| Kestrane Cordon | 8 | **6 000** | 580 | 2 700 | 22 | 240 | 30 / 19 / 12 |
| Violane Fanfare | 11 | **9 000** | 820 | 4 050 | 28 | 360 | 51 / 32 / 19 |
| Embrun Fauve | 14 | **13 000** | 1 140 | 5 850 | 36 | 520 | 80 / 51 / 31 |
| Kestrane Vigie | 17 | **18 000** | 1 540 | 8 100 | 46 | 720 | 121 / 76 / 46 |
| Garrick Molosse | 20 | **25 000** | 2 100 | 11 250 | 60 | 1 000 | 180 / 112 / 67 |
| Embrun Masque | 24 | **35 000** | 2 900 | 15 750 | 80 | 1 400 | 263 / 164 / 98 |
| Kestrane Verdict | 28 | **50 000** | 4 100 | 22 500 | 110 | 2 000 | 387 / 242 / 144 |

## 5. La vie de chaque objet

| Famille | Achat | Usure / réparation | Perte | Revente |
|---|---|---|---|---|
| Armes voleur | Prix inchangé (déjà cher) | **Entretien 2 %** du prix, payé à chaque partie où elle sort | Perdue si arrêté ou mort | 40 % |
| Mods d'arme | Inchangé | Suit l'arme | Perdus avec l'arme | 40 % |
| Gilets, casques | Inchangé | Revenu abîmé : réparation **20 %**, retirée du gain | Perdu si arrêté ou mort | 40 % |
| Outils, pièges, clés, informations | Inchangé | Usage selon GDD 10 | Perdus si arrêté ou mort | 40 % |
| Balles, soins | **×2** | Consommés | — | Jamais |
| Sacs | **×3** | — | Contenu perdu, sac perdu | 40 % |
| Tenues | **×3** | — | Perdue si arrêté | 40 % |
| Véhicules et accessoires | **×3** (moto 2 500, blindée 25 000) | Comme les voitures | — | 45 % |
| Décors | **×4** | — | Jamais | 40 % |
| Prestige | De 2 000 à 25 000 | — | Jamais | Jamais |
| Matériel police | **×2,5** | Jamais perdu | — | Jamais |

La **poche sûre** garde son rôle : ce qu'elle tient n'est pas perdu. Une revente rend **la même monnaie** que l'achat (sinon on blanchit gratuitement).

**Pourquoi les armes ne montent pas :** testé avec ×2, le joueur moyen perdait plus qu'il ne gagnait. Plus personne ne sortait armé. Un gros équipement perdu coûte déjà environ **4 parties** (1 590).

### Ce que gagne et dépense le joueur moyen (par partie, simulation)

| Niveau | Voleur : gagné (sale) | Voleur : frais et pertes | Policier : gagné (propre) | Policier : retenues |
|---|---|---|---|---|
| 1-5 | 172 | 56 | 643 | 31 |
| 6-11 | 361 | 126 | 635 | 57 |
| 12-19 | 656 | 216 | 621 | 75 |
| 20-30 | 984 | 443 | 630 | 116 |

## 6. La maison et le reste

| Logement | Avant | Neuf | Charges par partie jouée | Fortune demandée |
|---|---|---|---|---|
| Loft | 0 | **0** | 0 | 0 |
| Penthouse | 1 000 | **3 000** | 20 | 5 000 |
| Villa | 5 000 | **8 000** | 40 | 25 000 |
| Manoir | 16 000 | **20 000** | 70 | 80 000 |
| Domaine | 40 000 | **45 000** | 100 | 200 000 |

- Charges : **par partie jouée**, jamais par jour réel. Jamais plus de **10 %** du gain de la partie.
- Installations de la planque : **prix ×1,5** (détail dans `20-PRIX.md`).
- Changer de mobile : 300 → **1 500**.
- Nourriture : 1 / 2 / 4 → **5 / 10 / 20**.
- Réanimation : inchangée (750, puis le double : déjà chère).
- La Dette (20 000) : inchangée.

### Tout avoir (voleur)

| Poste | Prix |
|---|---|
| 9 voitures (immatriculation comprise) | 85 976 |
| Installations de la planque | 104 600 |
| 4 logements | 76 000 |
| Décors | 56 360 |
| Tenues et prestige | 49 200 |
| Sacs | 7 150 |
| **Total** | **≈ 379 000** (plusieurs centaines de parties : personne n'est censé tout avoir vite) |

## 7. Le policier

| Coût | Règle |
|---|---|
| Matériel | Acheté une fois (×2,5), jamais perdu |
| Gain d'une partie | 10 $ par minute de service (45 min au plus), 250 $ par arrestation confirmée, 25 % du butin saisi. Renfort et morts après mise à terre : comme pour l'XP. |
| Voiture de service | Papiers, livraison et reprise comme le voleur ; pas d'assurance ; cassée, elle reste à lui |
| Réparation et bavures | Retenues sur le salaire, **30 % maximum** d'une partie |
| Bavure | 200 par bavure (dans les mêmes 30 %) |
| Soins et balles | Payés par le policier |

## 8. Triche et équilibre (les 3 questions)

| Règle | Comment un malin en abuse | Ce que vit le perdant | Identité |
|---|---|---|---|
| Assurance | Détruire exprès, ou assurer après l'accident | Rien à gagner : aucun argent versé, la couverture est notée au moment du choc | Oui |
| Gros lot | Partager avec son équipe | Sans effet sur une petite partie | Oui : braquer à plusieurs |
| Solde de police | Rester sans rien faire : retiré pour inactivité | Payé même sans arrestation | Oui : un métier |
| Reprise / occasion | Acheter puis revendre | Perd toujours au moins 35 % | Oui : marché noir |
| Objets à 50 % | Attendre le bon prix | Cote qui baisse si on inonde (déjà prévu) | Oui |
| Entretien d'arme | Ne sortir qu'avec le gratuit | Joue avec moins fort | Oui : le risque paie |
| Charges de maison | Rester au loft | Aucun, c'est permis | Oui : le luxe coûte |
| Déconnexion pour sauver son matériel | Quitter avant l'arrestation | Compté comme arrêté (inchangé) | Oui |

## 9. Jeux regardés (recherche web du 26/12)

| Jeu | Ce qu'on prend |
|---|---|
| Escape from Tarkov | Assurance, maison qui coûte, revente au rabais |
| GTA Online | Fourrière, assurance, très long catalogue (environ 636 h pour les véhicules) |
| Gran Turismo 7 | Alerte : trop radin = joueurs furieux, gains remontés |
| NFS Heat / Unbound | L'argent non mis à l'abri se perd |
| Arc Raiders | Alerte : un palier trop géant a été baissé |
| Payday 2 / 3 | Une part du butin seulement devient argent dépensable |
| Hunt: Showdown | Payer son équipement à chaque sortie |
| Forza Horizon 5 / 6 | Alerte : trop de cadeaux = aucune progression |
| Rob Run | Remise à zéro chaque semaine : on ne la prend pas |
| Counter-Strike 2 | Un filet quand on perd (ici : kit et voiture gratuits) |

## 10. Construire (Claude Code)

### Étape 1 — prix seuls (avant la porte 1)

| Tâche | Contenu | Réussi si |
|---|---|---|
| **T101** | Nouveaux prix : `Boutique.csv` (colonne `prix` seule, pas `valeur`), `Planque/Niveaux.csv`, `Planque/Logements.csv`, `Signatures.csv`, `Nourriture.csv`, `Carriere.csv` (mobile), `Planque/Reglages.csv` (blanchir 30, mini 15), valeur des niveaux de blanchiment 5 / 10 / 15 (vérifier qu'elle est bien retirée des 30 %) | Les prix en jeu = `20-PRIX.md` ; les essais qui écrivent les anciens prix (ex. T15 : 299 $) sont mis à jour et passent |

### Étape 2 — règles (27/12)

| Tâche | Contenu | État |
|---|---|---|
| T102 | Receleur à 50 % ; objet mis de côté à 40 % ; gros lot | en jeu |
| T103 | Immatriculation, reprise, livraison | en jeu |
| T104 | Entretien, assurance, fourrière | en jeu |
| T105 | Entretien d'arme, réparation de gilet, revente | en jeu |
| T106 | Occasion signalée | **pas construit** : la police ne lit pas encore les plaques |
| T107 | Charges de maison, solde et retenues de la police | en jeu |
| T108 | Molettes `prix_voiture_pct`, `gain_pct` : `Data/Economie/Regles.csv` | en jeu |

## 11. Risques (honnêtement)

- **Gains non mesurés.** Si une vraie partie rapporte deux fois moins, tout devient beaucoup trop long. → `python -I -B Tools/economie/simuler.py --mesure` après une dizaine de vraies parties, puis régler `gain_pct`.
- **Le gros matériel n'est pas rentable** : le joueur prudent (petit équipement) achète ses voitures plus vite que le moyen. C'est déjà un peu le cas aujourd'hui. → à tester à la porte 1.
- **Niveaux 6 à 19 plats** : on gagne presque pareil, le matériel mange le surplus.
- **La Dette** devient plus longue à rembourser.
- **Beaucoup de frais = beaucoup d'écrans.** Montrer une seule facture en fin de partie.
