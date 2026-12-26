# 19 — L'économie du jeu (26/12/2026)

> **Validé par Ahrmad le 26/12/2026** ; les chiffres se règlent à l'essai. Étape 1 (prix) en jeu depuis T101 ; « après la porte 1 » ne bloque plus.
> Liste de tous les prix : `20-PRIX.md`.
> Calculs faits par programme. Les **gains par partie sont des hypothèses** : aucune vraie partie n'est mesurée.

## 1. Résultat

| | Aujourd'hui | Étape 1 : prix seuls | Étape 2 : toutes les règles |
|---|---|---|---|
| Voleur : 1re voiture achetée | 1 partie | 3 parties | 4 parties |
| Voleur : les 9 voitures | 25 parties (≈21 h) | 176 (≈147 h) | 361 (≈301 h) |
| Policier : 1re voiture achetée | 1 partie | 6 parties | 6 parties |
| Policier : les 9 voitures | 39 parties (≈32 h) | 159 (≈132 h) | 209 (≈174 h) |

Une partie = 50 min.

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
| Butin en billets | Inchangé (l'XP ne change pas). Argent **sale**. |
| Objets volés | Vendus au **receleur à 50 %** de leur valeur. Receleur niveaux 1 à 4 : 60 / 70 / 80 / 90 %. |
| Blanchiment | Sale → propre : on perd **30 %** (installation niveaux 1 à 3 : 25 / 20 / 15 %). Jamais moins de 15 %. |
| Objet chaud | ×0,8 tant qu'il n'est pas refroidi (inchangé, GDD 13). |
| Commandes | Bonus +50 % (inchangé). |
| Objet mis de côté puis revendu | **40 %** (avant 80 %). |
| Police | Salaire de partie, en argent **propre** (inchangé). |

## 4. Les voitures

### 4.1 Changer de voiture : la vraie facture

Exemple : Violane Tremolo → Volute Rebond.

| Ligne | Montant |
|---|---|
| Prix neuf | 3 000 |
| Immatriculation (8 % + 100) | +340 |
| Reprise de l'ancienne (45 %) | −900 |
| **À payer (argent propre)** | **2 440** |

Puis, **à chaque partie où elle sort** : entretien 15 + assurance 20.

### 4.2 Règles

| Sujet | Règle |
|---|---|
| Livraison | Après **1 partie jouée**. Tout de suite : **+10 %**. |
| Entretien | 0,2 % du prix + 10, seulement si la voiture sort. |
| Assurance (facultative) | 0,4 % du prix + 10 par partie. Elle paie réparation et fourrière, sauf **10 %** (franchise). Elle ne verse **jamais** d'argent. |
| Sans assurance | Abîmée 5 %, fourrière (saisie) 10 %, détruite 15 % du prix. |
| Tant que ce n'est pas payé | La voiture reste au garage. La voiture de départ reste libre. |
| Reprise | **45 %** du prix. **30 %** si abîmée. Voiture saisie : payer la fourrière avant. Voiture gratuite : 0. |
| Occasion | **65 %** du prix. Elle arrive **signalée** : la police lit la plaque jusqu'à une peinture (270). Reprise : 30 %. |
| Plusieurs voitures | Permis. On n'est pas obligé de revendre. |

### 4.3 Voleur

| Voiture | Niv. | Avant | **Neuf** | Immatriculation | Occasion | Reprise | Entretien / partie | Assurance / partie | Détruite (sans assurance) | Achetée à la partie |
|---|---|---|---|---|---|---|---|---|---|---|
| Violane Riff | 3 | 150 | **900** | 170 | 600 | 405 | 10 | 15 | 135 | 4 (≈3 h) |
| Violane Tremolo | 5 | 200 | **2 000** | 260 | 1 300 | 900 | 15 | 20 | 300 | 20 (≈17 h) |
| Volute Rebond | 8 | 400 | **3 000** | 340 | 1 950 | 1 350 | 15 | 20 | 450 | 38 (≈32 h) |
| Volute Boucle | 11 | 600 | **4 500** | 460 | 2 900 | 2 025 | 20 | 30 | 675 | 53 (≈44 h) |
| Garrick Boucan | 14 | 800 | **6 500** | 600 | 4 200 | 2 925 | 25 | 35 | 975 | 76 (≈63 h) |
| Garrick Fournaise | 17 | 1 050 | **9 000** | 800 | 5 900 | 4 050 | 30 | 45 | 1 350 | 109 (≈91 h) |
| Embrun Frisson | 20 | 1 350 | **12 000** | 1 050 | 7 800 | 5 400 | 35 | 60 | 1 800 | 156 (≈130 h) |
| Violane Toccata | 24 | 1 700 | **17 000** | 1 450 | 11 000 | 7 650 | 45 | 80 | 2 550 | 230 (≈192 h) |
| Kestrane Alibi | 28 | 2 150 | **25 000** | 2 100 | 16 500 | 11 250 | 60 | 110 | 3 750 | 361 (≈301 h) |

### 4.4 Policier

| Voiture | Niv. | Avant | **Neuf** | Immatriculation | Occasion | Reprise | Entretien / partie | Assurance / partie | Détruite (sans assurance) | Achetée à la partie |
|---|---|---|---|---|---|---|---|---|---|---|
| Volute Schuss | 3 | 500 | **2 500** | 300 | 1 650 | 1 125 | 15 | 20 | 375 | 6 (≈5 h) |
| Embrun Furet | 5 | 800 | **4 000** | 420 | 2 600 | 1 800 | 20 | 25 | 600 | 15 (≈12 h) |
| Kestrane Cordon | 8 | 1 400 | **6 000** | 580 | 3 900 | 2 700 | 20 | 35 | 900 | 24 (≈20 h) |
| Violane Fanfare | 11 | 2 100 | **9 000** | 800 | 5 900 | 4 050 | 30 | 45 | 1 350 | 36 (≈30 h) |
| Embrun Fauve | 14 | 2 800 | **13 000** | 1 150 | 8 500 | 5 850 | 35 | 60 | 1 950 | 50 (≈42 h) |
| Kestrane Vigie | 17 | 3 800 | **18 000** | 1 550 | 11 500 | 8 100 | 45 | 80 | 2 700 | 70 (≈58 h) |
| Garrick Molosse | 20 | 4 800 | **25 000** | 2 100 | 16 500 | 11 250 | 60 | 110 | 3 750 | 98 (≈82 h) |
| Embrun Masque | 24 | 6 000 | **35 000** | 2 900 | 23 000 | 15 750 | 80 | 150 | 5 250 | 141 (≈118 h) |
| Kestrane Verdict | 28 | 7 600 | **50 000** | 4 100 | 32 500 | 22 500 | 110 | 210 | 7 500 | 209 (≈174 h) |

« Achetée à la partie » : joueur moyen qui n'achète que des voitures, sans reprise.

### 4.5 Selon le joueur

| Joueur (étape 2) | Voleur : 9 voitures | Avec reprise | Policier : 9 voitures | Avec reprise |
|---|---|---|---|---|
| prudent | 293 (≈244 h) | 214 (≈178 h) | 281 (≈234 h) | 204 (≈170 h) |
| moyen | 361 (≈301 h) | 264 (≈220 h) | 209 (≈174 h) | 153 (≈128 h) |
| bon | 135 (≈112 h) | 102 (≈85 h) | 141 (≈118 h) | 104 (≈87 h) |

## 5. La vie de chaque objet

| Famille | Achat | Usure / réparation | Perte | Revente |
|---|---|---|---|---|
| Armes voleur | Prix inchangé (déjà cher) | **Entretien 2 %** du prix, payé à chaque partie où elle sort | Perdue si arrêté ou mort | 40 % |
| Mods d'arme | Inchangé | Suit l'arme | Perdus avec l'arme | 40 % |
| Gilets, casques | Inchangé | Abîmé : réparation **20 %** | Perdu si arrêté ou mort | 40 % si réparé |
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

### Ce qu'il reste au joueur moyen (voleur, par partie, argent propre)

| Niveau | Aujourd'hui | Étape 2 | Part du butin mangée par le matériel (étape 2) |
|---|---|---|---|
| 1-5 | 237 | 151 | 22 % |
| 6-11 | 305 | 178 | 42 % |
| 12-19 | 390 | 161 | 59 % |
| 20-30 | 628 | 374 | 56 % |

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
| 9 voitures (immatriculation comprise) | 87 130 |
| Installations de la planque | 104 600 |
| 4 logements | 76 000 |
| Décors | 56 360 |
| Tenues et prestige | 49 200 |
| Sacs | 7 150 |
| **Total** | **380 440** (≈ 1034 parties, 862 h) |

## 7. Le policier

| Coût | Règle |
|---|---|
| Matériel | Acheté une fois (×2,5), jamais perdu |
| Voiture de service | Mêmes règles que le voleur |
| Réparation et bavures | Retenues sur le salaire, **30 % maximum** d'une partie |
| Bavure | 200 par bavure (dans les mêmes 30 %) |
| Soins et balles | Payés par le policier |

## 8. Triche et équilibre (les 3 questions)

| Règle | Comment un malin en abuse | Ce que vit le perdant | Identité |
|---|---|---|---|
| Assurance | Détruire exprès | Rien à gagner : aucun argent versé, franchise payée | Oui |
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

### Étape 2 — règles (après la porte 1)

| Tâche | Contenu | Réussi si |
|---|---|---|
| T102 | Receleur à 50 % (niveaux : +10 / +20 / +30 / +40) ; objet mis de côté à 40 % | Un objet de 500 extrait rapporte 250 |
| T103 | Immatriculation, reprise, livraison | La facture de l'exemple 4.1 est exacte |
| T104 | Entretien, assurance, fourrière | L'assurance ne fait jamais gagner d'argent |
| T105 | Entretien d'arme, réparation de gilet, revente | Aucun achat-revente ne rapporte |
| T106 | Occasion signalée | La police lit la plaque jusqu'à la peinture |
| T107 | Charges de maison, retenues police | Plafonds de 10 % et 30 % respectés |
| T108 | Molettes dans `Salon.csv` : `prix_voiture_pct`, `gain_pct` (100) | Changer 1 chiffre change tout, sans code |

## 11. Risques (honnêtement)

- **Gains non mesurés.** Si une vraie partie rapporte deux fois moins, tout dure deux fois plus. → mesurer 20 parties à la porte 1, puis régler les molettes.
- **Étape 2 peut être trop dure** : 361 parties pour les voitures. Gran Turismo 7 a dû reculer. **Mon conseil : faire l'étape 1 seule, tester, puis décider l'étape 2.**
- **Le gros matériel n'est pas rentable** : le joueur prudent (petit équipement) achète ses voitures plus vite que le moyen. C'est déjà un peu le cas aujourd'hui. → à tester à la porte 1.
- **Niveaux 6 à 19 plats** : on gagne presque pareil, le matériel mange le surplus.
- **La Dette** devient plus longue à rembourser.
- **Beaucoup de frais = beaucoup d'écrans.** Montrer une seule facture en fin de partie.
