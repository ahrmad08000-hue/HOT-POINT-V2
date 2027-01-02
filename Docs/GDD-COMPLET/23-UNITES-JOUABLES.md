# 23 — Unités jouables : Policier → SWAT → Armée

> **02/01/2027, créateur** : aucune IA en vraie partie. Les « SWAT IA » et « militaires IA » de ce document sont des **bots d'essai** ; en partie, seuls les joueurs tiennent ces unités.

01/01 · Rien n'est codé. Vérifié sur `agent/claude/TM3-ville-neuve` (49a208cd).
**[V]** = demandé par le créateur. **[P]** = proposition, à valider.

## 1. La règle [V]

- Départ : policier classique.
- 2 arrestations confirmées avec prison : le SWAT est sélectionnable.
- 5 arrestations confirmées au total : l'armée est sélectionnable (stade ultime).
- Disponible tout de suite, quelle que soit l'heure de la partie.
- Le joueur choisit librement parmi ses unités débloquées.
- Chaque unité a son apparence, son équipement, ses capacités.
- Le serveur compte, sans double comptage.
- Changer d'unité ne redonne ni vie ni santé.
- Séparé de la carrière permanente et de l'économie.
- L'armée jouable n'a pas l'invulnérabilité des militaires IA.

## 2. Avis honnête (risques)

1. **5 arrestations par policier est presque impossible.** 7 places de voleurs, 1 vie chacun. Il faudrait participer à 5 des 7 arrestations. L'armée ne sortirait presque jamais.
2. **Boule de neige.** Une arrestation enlève un voleur ET renforce la police. Il faut des contres.
3. **Petites parties.** Avec moins de 5 voleurs, l'armée demande des réanimations.
4. **Gros travail.** 2 tenues jouables, 4 capacités, réseau. Avant : faire une partie complète et notée.

## 3. Le compteur [P]

- **SWAT** : 2 arrestations auxquelles TU as participé.
- **Armée** : 5 arrestations de l'équipe, et tu as déjà le SWAT (donc 2 à toi).
- Participer = plaquer, menotter, ou être à moins de 20 m à la confirmation (liste déjà faite par `Gardiens()`).
- Une arrestation compte une fois par policier. Jamais deux.
- Seule une arrestation avec au moins un policier humain compte.
- Arrestation par les militaires IA : ne compte pas.
- Voleur qui se déconnecte menotté : compte pour ceux qui le gardaient. Aujourd'hui le code ne crédite personne (liste vide).
- Le compteur survit à la mort et à la reconnexion. Il repart à 0 à chaque partie. Jamais sauvegardé.

Autres choix : tout en personnel (armée très rare) ; tout en équipe (moins de mérite).

## 4. La prison [P] — contradiction à trancher

Règle validée : « ni fourgon ni prison » (menotté sur place 90 s, libérable).
Ta règle du 01/01 : « placement en prison ».

- **A (conseillé)** : rien ne change sur le terrain. À la confirmation, le voleur est **écroué** : il se voit en cellule au commissariat, +1 au compteur. La réanimation clandestine reste possible.
- **B** : transport réel jusqu'à la cellule (fourgon, convoi, évasion possible). Plus de tension, mais gros travail et ancienne règle supprimée.

Aucun code de cellule trouvé dans `Source/HotPoint/Prison` ni `Police`.

## 5. Les unités [P] (chiffres à régler en test)

| | Policier | SWAT | Armée |
|---|---|---|---|
| Gilet | 100 | 150 | 200 |
| Vitesse | 100 % | 90 % (malus « Corsaire » compris) | 70 % (malus existant du « Marteau », rien en plus) |
| Armes | kit actuel | « Corsaire » ou « Bélier » + « Furet 9 » | « Marteau » + « Furet 9 » |
| Tenues existantes | police | SWAT_LOURD, SWAT_ASSAUT | MILITAIRE_COMBAT |
| Bruit des pas | normal | fort | très fort (30 m) |
| Grimper | normal | lent | pas en hauteur |

Pas plus de dégâts par balle (règle du document 22) : le « Marteau » fait 9, le « Corsaire » 10. Toujours 2 armes au plus.

### Policier classique : le chasseur
- Le plus rapide, le plus discret, grimpe partout.
- C'est lui qui rattrape. Il reste utile même quand l'armée est débloquée.

### SWAT : le perceur
- **Bouclier** : arrête les balles de face. Pistolet seulement pendant qu'il est levé. Vitesse 70 %.
- **Brèche** : ouvre une porte fermée en 2 s. Très bruyant (entendu à 60 m).
- Porte le grappin du document 22 (« unité spéciale » de police).
- **Contre** : plaquage par derrière → le bouclier tombe au sol 5 s. Flancs et dos nus.

### Armée : le mur mobile
- **Barrage** : pose herse + barrières en 6 s. 2 par vie. Les voleurs peuvent les ramasser ou les contourner.
- **Fumigène lourd** : coupe la vue d'une rue 12 s, pour les deux camps.
- **Contre** : lent, bruyant, ne monte pas sur les toits. À terre, il lâche des plaques de gilet (+10) pour les voleurs, dans la partie seulement.

## 6. Changer d'unité [P]

- Où : armoire du commissariat (point ARMOIRE existant), à la réapparition, coffre d'une voiture de police.
- Durée : 4 s, immobile. Un dégât annule.
- La santé ne change pas. Les vies ne changent pas.
- Le gilet garde le même **pourcentage** (60/100 devient 90/150). Aller-retour = aucun gain.
- Chaque unité garde ses munitions comme on les a laissées. Pleine la première fois seulement.
- Pas de limite de nombre ni de temps d'attente (règle « des conséquences, pas de murs »). Le coût : le trajet et les 4 s à découvert.

## 7. Pour les voleurs [P]

- Quand un policier prend le SWAT ou l'armée : flash radio « SWAT en ville » / « Armée sur le terrain ». Sans position.
- La tenue se voit de loin.
- L'aide au camp en retard (document 22, page 11) s'applique.
- Bavures : mêmes pénalités que le policier classique.
- Aucun avantage payant.

## 8. Anciennes règles → nouvelles

Rien n'est supprimé sans ton accord.

| Aujourd'hui | Problème | Proposition |
|---|---|---|
| SWAT IA (recherche 3-4, assaut 40:00) | aucun | garder |
| Militaires IA du bouclage 44:00, intouchables | aucun | garder, données séparées des joueurs |
| Annonces « SWAT en ville » 20:00, « L'armée boucle » 30:00 (validé R8) | un joueur peut être SWAT à 05:00 | textes « Renforts en alerte » ; annonce d'unité au déblocage |
| Place d'un policier parti : novice, SWAT (après 20:00), militaire (après 30:00) | SWAT/armée sans mérite | toujours policier classique. À vérifier : je n'ai trouvé aucun code qui fait apparaître ce remplaçant (journal et compteur seulement) |
| « SWAT et militaires jamais jouables » | contredit | remplacé par ta demande [V] |
| « ni fourgon ni prison » | contredit « prison » | option A ou B (§4) |
| Idée « SWAT par insigne » (15/11, jamais codée) | doublon | insigne = décor seulement |
| Bouclier anti-émeute prévu en « version 2, rien à coder avant » | le SWAT l'utilise | l'avancer pour le SWAT |
| Types Léger/Tireur/Colosse (document 22, page 7) | se croisent avec les unités | les types restent pour le policier classique ; à revoir à cette tâche |

## 9. Pour le code [P]

- Nouveau fichier `Data/Unites/UnitesPolice.csv` : unité, seuil perso, seuil équipe, gilet, vitesse, armes, capacités.
- Ne jamais réutiliser la ligne MILITAIRE de `PoliceForces.csv` (`intouchable=1`). L'armée jouable n'appelle jamais `ServeurDefinirIntouchable` pour son unité.
- Compteur sur le serveur, rattaché à l'identité du joueur. Crochet : `OnViePerdue` avec la cause `ArrestationConfirmee` et ses `Auteurs`.
- Le client demande une unité ; le serveur vérifie : débloquée, bon lieu, debout, libre.
- Ne touche ni mérite, ni XP, ni argent.

## 10. Tests réseau [P]
Conditions : 2 PC, 100 ms, 1 % de perte, un client tricheur.

1. Demande SWAT avec 1 arrestation → refusée.
2. Le client ne peut pas augmenter son compteur.
3. Deux policiers sur la même arrestation → +1 chacun, une seule fois.
4. Voleur libéré avant confirmation → +0.
5. Voleur déconnecté menotté → +1 aux gardiens.
6. Policier reconnecté → garde compteur et unités. Nouvelle partie → 0.
7. Changement à 40 PV → toujours 40 PV, mêmes vies, même % de gilet.
8. Dégât pendant les 4 s → annulé.
9. Aller-retour d'unité → ni gilet ni munitions en plus.
10. Joueur armée : blessé, mis à terre, tué. Militaire IA : toujours intouchable.
11. Les autres voient la bonne tenue en moins de 1 s.

## 11. Tests de progression [P]

1. 2e arrestation à 03:00 → SWAT disponible à 03:00.
2. 5e arrestation d'équipe avec SWAT → armée disponible.
3. Sans SWAT, 5 arrestations d'équipe → pas d'armée.
4. Aucun changement automatique.
5. Argent, XP, mérite identiques avec ou sans déblocage.
6. Mort puis retour → unités gardées. 2e mort → spectateur.
7. Remplaçant d'un joueur parti → policier classique.

**Mesures en partie** (10 parties) : SWAT débloqué dans environ 1 partie sur 2 ; armée dans moins de 1 sur 6 ; les voleurs gagnent encore au moins 4 parties sur 10.

## 12. Les 10 jeux regardés

| Jeu | Ce qu'on prend |
|---|---|
| Battlefield 1 | mobilité échangée contre puissance ; géant donné au camp qui perd → aide aux voleurs |
| Star Wars Battlefront II (2017) | points gagnés en partie → renfort à la réapparition |
| Natural Selection 2 | exosuit lourde qui ne passe pas partout |
| Titanfall 2 | chacun doit pouvoir goûter la puissance |
| PlanetSide 2 | MAX très blindé mais lent |
| Counter-Strike 2 | prime de défaite contre la boule de neige |
| Evolve | écart trop fort = tout le monde fonce au palier : à éviter |
| GTA | escalade SWAT puis armée |
| Call of Duty BO6 | la série ne boucle pas → déblocage une fois |
| Jailbreak (Roblox) | SWAT payant : à ne PAS faire |

## 13. À décider par toi

1. Armée : 5 arrestations **d'équipe** + SWAT (conseillé), ou 5 personnelles ?
2. Prison : A (conseillé) ou B ?
3. Annonces « renforts en alerte » et remplaçant = policier classique : oui ?
