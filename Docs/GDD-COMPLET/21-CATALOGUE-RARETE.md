# 21 — Catalogue des objets et rareté (26/12/2026)

> **Validé par Ahrmad le 26/12/2026** ; les chiffres se règlent à l'essai.
> Script : `Tools/economie/rarete.py`. Prix d'achat : `20-PRIX.md`.
> Aujourd'hui, **30 objets** du catalogue existent en jeu ; les autres usages sont **sur papier**.

## 1. Résumé

- **270 objets**, chacun avec sa rareté et sa description.
- **57 objets se trouvent** en fouillant ; **49 servent à autre chose que vendre (86 %)**, 8 sont en vente seule.
- 5 raretés : Commun (gris), Peu commun (vert), Rare (bleu), Très rare (violet), Légendaire (orange).

## 2. Jeux regardés

| Jeu | Ce qu'on prend |
|---|---|
| DayZ | Un nombre maximum par objet et des lieux précis pour chacun |
| Escape from Tarkov | Le lieu et le contenant décident de ce qu'on trouve |
| Diablo, World of Warcraft | Les couleurs de rareté |
| Borderlands | Des poids : plus c'est rare, moins ça tombe |
| Dark and Darker | On tire d'abord la rareté, puis l'objet |
| The Division 2 | Certains lieux sont bons pour certains objets |
| Arc Raiders | Un objet se vend, se recycle ou se garde |
| Rust, Fallout 4 | Des objets « inutiles » donnent des matières |
| Sea of Thieves | La valeur dépend aussi de qui achète |

Ajouté d'après la conception de butin en général : la **garantie anti-malchance**.

## 3. Comment la rareté est donnée

| Rareté | Objet volé (valeur de revente) | Objet de boutique (prix) |
|---|---|---|
| Commun | moins de 60 $ | moins de 100 $ |
| Peu commun | 60 à 199 $ | 100 à 499 $ |
| Rare | 200 à 599 $ | 500 à 1 999 $ |
| Très rare | 600 à 1 499 $ | 2 000 à 9 999 $ |
| Légendaire | 1 500 $ et plus | 10 000 $ et plus |

Les clés et les badges ont une rareté **fixée à la main** (leur force, pas leur prix).

## 4. Comment on tire un objet (serveur)

À chaque point fouillé, **deux tirages** :

1. **Objet utile** (soin, balles, clé, outil) : 45 % de chance.
2. **Objet de valeur** : chance propre au lieu (tableau ci-dessous). On tire la rareté selon le niveau du lieu, puis l'objet.

Règles :

- Après **4 objets de valeur** sans « Rare », le suivant est au moins **Rare** (si le lieu en a).
- Par partie : **1 Légendaire** et **4 Très rares** au maximum.
- Un objet de boutique n'est trouvable que s'il coûte **200 $ ou moins**.
- **Règle proposée** : un objet de boutique trouvé **ne se revend pas**.
- Dans `Butin.csv`, seules les lignes **au hasard de valeur** sont remplacées (lingot, bijoux, montre en or). Les billets, les butins garantis, les armes, les balles et les soins **ne changent pas** ; les objets utiles s'**ajoutent**, donc on dépense un peu moins au salon.

| Niveau du lieu | Commun | Peu commun | Rare | Très rare | Légendaire |
|---|---|---|---|---|---|
| 1 | 70 % | 25 % | 5 % | 0 | 0 |
| 2 | 45 % | 38 % | 14 % | 3 % | 0 |
| 3 | 25 % | 35 % | 27 % | 11 % | 2 % |
| 4 | 15 % | 28 % | 32 % | 19 % | 6 % |

(Pourcentages de départ : si une rareté n'existe pas dans un lieu, le script prend la rareté voisine.)

## 5. Les lieux

Le script **règle les chances** pour que la valeur trouvée reste au budget (vérifié sur 60 000 visites par lieu, écart de 7 % au plus).

| Lieu | Niv. | Points | Objet utile | Objet de valeur | Valeur moyenne par visite |
|---|---|---|---|---|---|
| Superette | 1 | 3 | 45 % | 11,3 % | 20 $ |
| Boulangerie | 1 | 2 | 45 % | 17,5 % | 15 $ |
| Bar | 1 | 2 | 45 % | 10,2 % | 15 $ |
| Tabac | 1 | 2 | 45 % | 0 % | 0 $ |
| Snack | 1 | 2 | 45 % | 12,5 % | 10 $ |
| Marche | 1 | 4 | 45 % | 32,8 % | 60 $ |
| Gare | 1 | 3 | 45 % | 37,6 % | 100 $ |
| Maison | 2 | 3 | 45 % | 9,2 % | 40 $ |
| Pharmacie | 2 | 2 | 45 % | 0 % | 0 $ |
| Boutique | 2 | 2 | 45 % | 43,6 % | 80 $ |
| Armurerie | 3 | 4 | 45 % | 8,3 % | 100 $ |
| Entrepot | 3 | 5 | 45 % | 39 % | 400 $ |
| Tour bureaux | 3 | 4 | 45 % | 22,8 % | 250 $ |
| Bijouterie | 3 | 4 | 45 % | 8,7 % | 100 $ |
| Villa | 3 | 6 | 45 % | 21,9 % | 400 $ |
| Banque | 4 | 6 | 45 % | 6,6 % | 185 $ |
| Cathedrale | 4 | 9 | 45 % | 2,8 % | 130 $ |
| Banque internationale | 4 | 8 | 45 % | 18,6 % | 600 $ |
| Musee | 4 | 5 | 45 % | 28,2 % | 500 $ |

**Attention** : seuls la banque (185 $) et la cathédrale (130 $) reprennent le butin au hasard actuel. **Tous les autres budgets ajoutent de l'argent** et sont mes hypothèses, à tester. Objets des clés et soins non comptés.

## 6. Le catalogue

« achat » = prix en boutique (`$ sale` = marché voleur). « revente » = valeur de l'objet volé (la `19` propose que le receleur en paie la moitié). « se trouve / trouvable » = peut sortir d'une fouille.

### Butin (objets volés) (49)

- **En-cas** — Commun · se trouve  
  Redonne un peu de santé.
- **Cartouche de cigarettes** — Commun · revente 9 $ · se trouve  
  Cigarettes : cadeau à l'Armurier.
- **Caisse** — Commun · revente 25 $ · se trouve · **vente seule**  
  Caisse fermée : petite somme.
- **Radio** — Commun · revente 35 $ · se trouve  
  Donne le canal de la police.
- **Sacoche** — Commun · revente 35 $ · se trouve  
  À fouiller : peut cacher une clé ou un badge.
- **Téléphone** — Commun · revente 35 $ · se trouve  
  Fait un faux appel. Avec des écouteurs : micro-espion.
- **Écouteurs** — Commun · revente 35 $ · se trouve  
  Écouter la molette d'un coffre ou derrière une porte.
- **Cabas** — Commun · revente 50 $ · se trouve · **vente seule**  
  Sac de courses : un peu d'argent.
- **Portefeuille** — Commun · revente 50 $ · se trouve  
  Peut donner une carte bancaire ou des papiers.
- **Sac isotherme** — Commun · revente 50 $ · se trouve · **vente seule**  
  Sac à provisions : un peu d'argent.
- **Sac à main** — Commun · revente 50 $ · se trouve  
  Peut contenir un téléphone.
- **Appareil photo** — Commun · revente 55 $ · se trouve  
  Photographie un code ou un lieu.
- **Sac banane** — Commun · revente 55 $ · se trouve · **vente seule**  
  Petit sac : un peu d'argent.
- **Sac à dos** — Commun · revente 55 $ · se trouve · **vente seule**  
  Sac oublié : un peu d'argent.
- **Carte bancaire** — Peu commun · se trouve  
  Ouvre une porte à pêne sans trace.
- **Repas** — Peu commun · se trouve  
  Repas : redonne plus de santé.
- **Sacoche à outils** — Peu commun · se trouve  
  Contient un pied-de-biche.
- **Trousse de secours volée** — Peu commun · revente 60 $ · se trouve  
  Soins de secours.
- **Disque dur** — Peu commun · revente 80 $ · se trouve  
  Contient le journal d'accès d'un lieu.
- **Tablette** — Peu commun · revente 100 $ · se trouve  
  Montre le plan d'un lieu. Pièce du kit d'effacement.
- **Stylo en or** — Peu commun · revente 120 $ · se trouve  
  Sert au Faussaire pour écrire un faux.
- **Mallette** — Peu commun · revente 140 $ · se trouve  
  Transport discret. Peut contenir un badge.
- **Montre** — Peu commun · revente 140 $ · se trouve  
  Donne l'heure d'un coffre à minuterie.
- **Ordinateur** — Peu commun · revente 140 $ · se trouve  
  Lire ou effacer le journal d'un lieu.
- **Console de jeux** — Peu commun · revente 150 $ · se trouve · **vente seule**  
  Console volée. Se vend ou se démonte.
- **Enveloppe de banque** — Peu commun · revente 150 $ · se trouve  
  Pot-de-vin. Peut contenir un code.
- **Contrat** — Rare · revente 220 $ · se trouve  
  Secret à échanger avec le Parrain.
- **Bijou** — Rare · revente 225 $ · se trouve  
  Cadeau au Receleur. Peut couper le verre.
- **Caisse de munitions** — Rare · revente 250 $ · se trouve  
  Refait des balles. Sert au piège à caisse.
- **Petit tableau** — Rare · revente 300 $ · se trouve  
  Œuvre d'art. Décroché, il peut montrer un coffre. Trophée possible.
- **Registre** — Rare · revente 300 $ · se trouve  
  Dit qui porte quelle clé dans un lieu.
- **Clé USB cryptée** — Rare · revente 350 $ · se trouve  
  Avec une tablette : efface les traces d'accès.
- **Montre en or** — Rare · revente 400 $ · se trouve  
  Cadeau au Parrain. Fait parler de toi.
- **Collier de perles** — Rare · revente 450 $ · se trouve · **vente seule**  
  Bijou chic. Se vend.
- **Bague ornée** — Rare · revente 500 $ · se trouve  
  Diamant qui coupe le verre. Cadeau au Faussaire.
- **Lingot d'or** — Rare · revente 500 $ · se trouve  
  Lourd. Sert de poids sur une dalle piégée.
- **Plaque d'archive** — Rare · revente 500 $ · se trouve · **vente seule**  
  Vieille plaque en métal précieux. Se vend.
- **Caisse d'armes** — Très rare · revente 600 $ · se trouve  
  Armes à prendre sur place ou pièces en métal.
- **Parure de bijoux** — Très rare · revente 600 $ · se trouve  
  Parure de luxe, commandes spéciales.
- **Sac de billets** — Très rare · revente 600 $ · se trouve  
  Argent. Peut soudoyer un vigile 20 s.
- **Vase ancien** — Très rare · revente 600 $ · se trouve  
  Fragile. Lancé, il fait diversion.
- **Plaque trophée** — Très rare · revente 700 $ · se trouve  
  Trophée à exposer. Ne se vend pas.
- **Colis scellé** — Très rare · revente 800 $ · se trouve  
  Colis interdit. Le chien le sent : sert à tromper la police.
- **Sculpture** — Très rare · revente 800 $ · se trouve  
  Lourde. Bloque une porte ou casse une vitrine.
- **Collier de diamants** — Très rare · revente 900 $ · se trouve  
  Son diamant découpe une vitrine sans bruit.
- **Grand tableau** — Très rare · revente 1 200 $ · se trouve  
  Grande œuvre chère. Cache souvent un coffre à code.
- **Petit conteneur** — Légendaire · revente 1 500 $ · se trouve  
  Trop gros : on le vide sur place avec le manifeste.
- **Montre de collection** — Légendaire · revente 2 000 $ · se trouve  
  Montre rare. Trophée ou cadeau au Parrain.
- **Pile de 5 lingots** — Légendaire · revente 2 500 $ · se trouve  
  Cinq lingots, très lourds. Gros gain, grosse fuite.

### Clés, badges et codes (17)

- **Carnet des codes** — Commun  
  Note tous les codes trouvés.
- **Clé de contact** — Commun  
  Ouvre sa voiture sans alarme.
- **Clé de menottes** — Commun  
  Enlève des menottes en 2 s.
- **Clé de porte** — Commun · se trouve  
  Ouvre une porte précise, sans bruit.
- **Pâte à empreinte** — Commun · achat 80 $ sale  
  Prend l'empreinte d'une clé en 3 s.
- **Badge de nuit** — Peu commun · se trouve  
  Badge qui marche seulement la nuit.
- **Post-it** — Peu commun · se trouve  
  Un code écrit : ouvre un clavier ou un coffre.
- **Plan du lieu** — Peu commun · achat 120 $ sale  
  Montre serrures, alarmes et cachettes d'un lieu.
- **Badge d'accès** — Rare · se trouve  
  Ouvre les portes à badge. Laisse une trace au journal.
- **Clé de vitrine** — Rare · se trouve  
  Ouvre les vitrines sans alarme.
- **Double de clé** — Rare  
  Copie d'une clé, 10 usages.
- **Mandat** — Rare  
  Permet à la police d'entrer légalement 10 min.
- **Manifeste du cargo** — Rare · se trouve  
  Dit quel conteneur est le bon.
- **Clé balisée** — Rare · achat 500 $  
  Piège de police : la clé signale le voleur.
- **Cloneur de badge** — Rare · achat 900 $ sale  
  Copie un badge de près.
- **Clé de coffre** — Très rare · se trouve  
  Ouvre un coffre, ou la moitié d'un coffre à 2 clés.
- **Passe-partout** — Très rare · se trouve  
  Toutes les portes de service d'un bâtiment.

### Mêlée (7)

- **Couteau** — Commun  
  Arme discrète. Coupe une corde, crève un pneu, fend un scellé.
- **Matraque** — Commun · achat 60 $  
  Assomme sans tuer. Casse une vitrine fine.
- **Batte** — Commun · achat 80 $ sale  
  Frappe et repousse. Casse une vitre de voiture ou une caméra.
- **Poing américain** — Peu commun · achat 150 $ sale  
  Coups très rapides au corps à corps. Se cache bien.
- **Machette** — Peu commun · achat 220 $ sale  
  Lame longue. Coupe un cadenas fin, un câble de caméra, une bâche.
- **Hache de pompier** — Peu commun · achat 300 $  
  Ouvre une porte en 6 coups. Très bruyante.
- **Bouclier antiémeute** — Très rare · achat 4 500 $  
  Bloque les tirs de face. Tu avances lentement, pistolet seul.

### Armes à feu (21)

- **Fusil d'assaut prêté** — Commun · achat gratuit  
  Fusil prêté au début. Pour essayer avant d'acheter.
- **Pistolet (kit de base)** — Commun · achat gratuit  
  Arme de départ gratuite. Toujours disponible.
- **Pistolet de détresse** — Commun · achat 90 $  
  Lance une fusée qui éclaire 25 m pendant 20 s.
- **Pistolet lourd « Taureau » (voleur)** — Peu commun · achat 180 $ sale  
  Pistolet puissant. Fait sauter un cadenas (bruyant).
- **Revolver** — Peu commun · achat 280 $ sale  
  6 balles très fortes. Gros recul.
- **Mitraillette (voleur)** — Peu commun · achat 300 $ sale  
  Tir rapide à courte portée. Coupe le courant d'un disjoncteur.
- **Pistolet silencieux** — Peu commun · achat 400 $ sale  
  Tir presque inaudible, peu de dégâts.
- **Fusil à pompe « Bélier » (voleur)** — Peu commun · achat 450 $ sale  
  Très fort de près. Peu de balles.
- **Fusil à levier** — Rare · achat 520 $ sale / 5 000 $  
  Gros coup à moyenne portée, tir lent.
- **Compact** — Rare · achat 650 $ sale / 6 500 $  
  Petite arme très rapide qui ne ralentit pas.
- **Fusil d'assaut « Corsaire » (voleur)** — Rare · achat 750 $ sale  
  Arme polyvalente, bonne à moyenne distance.
- **Carabine urbaine** — Rare · achat 780 $ sale / 7 300 $  
  Fusil léger et précis.
- **Fusil de précision « Faucon » (voleur)** — Rare · achat 1 050 $ sale  
  Tir lointain. Lent et lourd.
- **Mitrailleuse** — Rare · achat 1 500 $ sale  
  Beaucoup de balles. Te ralentit, s'entend de très loin.
- **Pistolet lourd « Taureau » (police)** — Rare · achat 1 750 $  
  Pistolet puissant de la police.
- **Mitraillette (police)** — Très rare · achat 3 500 $  
  Tir rapide de la police, pour l'intérieur.
- **Fusil lourd « Autruche »** — Très rare · achat 3 800 $ sale / 21 500 $  
  Énorme dégât à très longue portée. Très lourd.
- **Lance-grenades** — Très rare · achat 4 500 $ sale / 19 000 $  
  Envoie une grenade à 40 m.
- **Fusil à pompe « Bélier » (police)** — Très rare · achat 4 800 $  
  Fusil de la police pour l'intérieur.
- **Fusil d'assaut « Corsaire » (police)** — Très rare · achat 8 500 $  
  Fusil polyvalent de la police.
- **Fusil de précision « Faucon » (police)** — Légendaire · achat 12 000 $  
  Tir lointain de la police.

### Armes non létales (6)

- **Grenade aveuglante** — Commun  
  Même objet que la grenade choc : aveugle 3 s sans blesser.
- **Spray au poivre** — Commun · achat 20 $ sale / 100 $  
  Aveugle 4 s de près. Arrête un chien.
- **Lacrymogène** — Commun · achat 40 $ sale / 350 $  
  Nuage qui gêne la vue et la course.
- **Bâton électrique** — Peu commun · achat 140 $ sale / 1 150 $  
  Paralyse au contact.
- **Taser** — Peu commun · achat 180 $ sale / 1 500 $  
  Paralyse 3 s à 6 m. Grille un lecteur de badge.
- **Fusil à bean-bag** — Peu commun · achat 360 $ sale / 3 000 $  
  Étourdit et repousse à 18 m sans tuer.

### Accessoires d'arme (16)

- **Lampe d'arme** — Peu commun · achat 120 $ · trouvable  
  Éclaire devant toi, et te fait repérer.
- **Viseur point rouge** — Peu commun · achat 120 $ · trouvable  
  Visée plus facile.
- **Cache-flamme** — Peu commun · achat 140 $ · trouvable  
  Flash moins visible la nuit.
- **Poignée verticale** — Peu commun · achat 150 $ · trouvable  
  Arme qui monte moins en tirant.
- **Crosse légère** — Peu commun · achat 170 $ · trouvable  
  Arme sortie plus vite.
- **Pointeur laser** — Peu commun · achat 180 $ sale · trouvable  
  Meilleur tir à la hanche, mais point rouge visible.
- **Compensateur** — Peu commun · achat 200 $ · trouvable  
  Moins de recul.
- **Crosse stable** — Peu commun · achat 200 $ · trouvable  
  Arme qui bouge moins en visée.
- **Frein de bouche** — Peu commun · achat 220 $  
  Moins de recul sur les côtés, mais plus de bruit.
- **Chargeur rapide** — Peu commun · achat 240 $  
  Rechargement plus court.
- **Chargeur étendu** — Peu commun · achat 260 $  
  Plus de balles, rechargement plus long.
- **Viseur holographique** — Peu commun · achat 280 $  
  Visée précise et vue large.
- **Silencieux** — Peu commun · achat 350 $ sale  
  Arme bien moins audible, sans flash. Un peu moins forte.
- **Crosse pliante** — Peu commun · achat 400 $ sale  
  L'arme rentre dans le sac : invisible.
- **Lunette ×4** — Rare · achat 500 $  
  Zoom ×4 pour voir et tirer loin.
- **Lunette ×8** — Rare · achat 900 $  
  Zoom ×8 pour le tir lointain.

### Munitions et grenades (14)

- **Choc** — Commun  
  Étourdit les gardes et les caméras 3 s.
- **Frag** — Commun  
  Explose. Fait sauter un petit conteneur ou un barrage.
- **Fumée** — Commun  
  Cache une fuite, un forçage de coffre, une caméra.
- **Léger (36)** — Commun · achat 20 $ sale / 80 $ · trouvable  
  Balles des pistolets et mitraillettes. Fait sauter un cadenas.
- **Cartouche de détresse** — Commun · achat 40 $ · trouvable  
  Fusée du pistolet de détresse. Signal d'extraction.
- **Lourd (50)** — Commun · achat 60 $ sale / 200 $ · trouvable  
  Balles des fusils. Fait sauter une serrure à clé.
- **Traçante** — Commun · achat 80 $ · trouvable  
  Balles lumineuses : marquer une cible pour l'équipe.
- **Cartouche bean-bag** — Peu commun · achat 120 $ · trouvable  
  Cartouche qui assomme. Casse une vitrine fine à distance.
- **Fumée colorée** — Peu commun · achat 120 $ · trouvable  
  Fumée de couleur : signal pour l'équipe.
- **Éclairante** — Peu commun · achat 140 $ · trouvable  
  Éclaire une zone 20 s. Sert aussi de leurre.
- **Sous-sonique** — Peu commun · achat 160 $ sale · trouvable  
  Tir discret sur serrure ou caméra.
- **Perforante** — Peu commun · achat 180 $ sale / 440 $ · trouvable  
  Traverse la moitié du gilet.
- **Mine de proximité** — Peu commun · achat 300 $  
  T'alerte quand quelqu'un passe. Ne blesse pas.
- **Thermite** — Rare · achat 800 $ sale  
  Perce une porte ou un coffre en 6 s. Très bruyant.

### Soins (9)

- **Café fort** — Commun · achat 10 $ · trouvable  
  Plus d'endurance pendant 60 s.
- **Pansement** — Commun · achat 20 $ · trouvable  
  Rend 15 de santé. Donné à un civil, il se tait 30 s.
- **Auto-injecteur** — Commun · achat 40 $ · trouvable  
  Rend 35 de santé, vite.
- **Dose de relevage** — Peu commun · achat 100 $ · trouvable  
  Relève un équipier à terre.
- **Contre-choc** — Peu commun · achat 140 $ · trouvable  
  Annule l'étourdissement en cours.
- **Trousse de soins** — Peu commun · achat 140 $ · trouvable  
  Rend 60 de santé.
- **Antidouleur** — Peu commun · achat 180 $ sale · trouvable  
  Plus d'étourdissement pendant 20 s.
- **Adrénaline** — Peu commun · achat 240 $ sale  
  Cours plus vite pendant 15 s.
- **Perfusion** — Peu commun · achat 320 $  
  Rend 100 de santé en 12 s, sans bouger.

### Protection (13)

- **Gilet de service** — Commun · achat gratuit  
  Gilet de base du policier.
- **Plaque de rechange** — Commun · achat 30 $ · trouvable  
  Répare 25 de gilet en 3 s.
- **Genouillères** — Commun · achat 40 $ · trouvable  
  Glisser et plonger sans se blesser.
- **Gilet civil léger** — Commun · achat 80 $ · trouvable  
  Protection légère (+30).
- **Plaque renforcée** — Peu commun · achat 120 $ · trouvable  
  +10 de protection pour toujours.
- **Casque léger** — Peu commun · achat 140 $ · trouvable  
  Protège la tête (-30 %).
- **Protège-cou** — Peu commun · achat 160 $ · trouvable  
  Protège le cou.
- **Gilet civil** — Peu commun · achat 200 $ · trouvable  
  Protection moyenne (+50).
- **Casque balistique** — Peu commun · achat 480 $  
  Protège mieux la tête, vue un peu réduite.
- **Gilet lourd** — Rare · achat 500 $  
  Protection lourde (+70).
- **Casque d'intervention** — Très rare · achat 2 800 $  
  Casque à visière de la police.
- **Gilet lourd police** — Très rare · achat 2 800 $  
  Grosse protection, un peu plus lent.
- **Gilet d'intervention** — Très rare · achat 6 000 $  
  Protection maximale avec épaule, plus lent.

### Outils (17)

- **Pied-de-biche** — Commun · achat 20 $ · trouvable  
  Force les portes et les caisses. Fait du bruit.
- **Gants** — Commun · achat 25 $ · trouvable  
  Aucune empreinte laissée.
- **Lampe frontale** — Commun · achat 30 $ · trouvable  
  Éclaire les mains libres, mais te fait repérer.
- **Pince coupante** — Commun · achat 60 $ · trouvable  
  Coupe une grille ou un cadenas.
- **Masque** — Commun · achat 80 $ · trouvable  
  Les caméras ne reconnaissent pas ton visage.
- **Crochet voiture** — Peu commun · achat 120 $ sale · trouvable  
  Ouvre une voiture en 4 s sans casser la vitre.
- **Crochets de précision** — Peu commun · achat 120 $ sale · trouvable  
  Crochète plus vite, défait des menottes.
- **Crochets simples** — Peu commun · achat 150 $ sale · trouvable  
  Crochète les serrures simples sans bruit.
- **Ventouse** — Peu commun · achat 250 $ sale  
  Ouvre une vitrine proprement.
- **Brouilleur d'odeur** — Peu commun · achat 300 $ sale  
  Le chien perd ta piste 90 s.
- **Charge de porte** — Peu commun · achat 350 $ sale  
  Fait sauter une porte renforcée. Entendue à 150 m.
- **Crochets électroniques** — Peu commun · achat 350 $ sale  
  Ouvre les serrures difficiles et électroniques.
- **Perceuse** — Peu commun · achat 400 $ sale  
  Perce un coffre en quelques minutes.
- **Scanner d'alarme** — Peu commun · achat 400 $ sale  
  Montre les alarmes d'un lieu à 15 m.
- **Disqueuse** — Rare · achat 500 $ sale  
  Découpe grilles et conteneurs. Très bruyante.
- **Perceuse silencieuse** — Rare · achat 600 $ sale  
  Perce sans déclencher les vibrations.
- **Brouilleur** — Rare · achat 700 $ sale  
  Coupe caméras et alarmes pendant 60 s.

### Information (13)

- **Radio de police** — Commun  
  Reçoit et lance les appels de police.
- **Carte papier** — Commun · achat 10 $  
  Montre les sorties et les lieux connus.
- **Lampe tactique** — Commun · achat 70 $ · trouvable  
  Éclaire 25 m, mais te fait repérer.
- **Téléphone jetable** — Commun · achat 80 $ sale · trouvable  
  Appelle le passeur ou fait un faux appel.
- **Mégaphone** — Peu commun · achat 130 $ · trouvable  
  Sommation entendue à 30 m.
- **Jumelles** — Peu commun · achat 160 $ · trouvable  
  Voir de loin les gardes et les alarmes.
- **Kit de relevé** — Peu commun · achat 200 $ · trouvable  
  Relève les indices plus vite, ou les efface.
- **Scanner radio** — Peu commun · achat 300 $ sale  
  Écoute la police avec 30 s de retard.
- **Caméra portable** — Rare · achat 700 $  
  Police : garde une preuve. Voleur : repère son plan.
- **Mini-drone** — Rare · achat 900 $ sale / 4 000 $  
  Survole un lieu 20 s. On l'entend.
- **Balise collante** — Rare · achat 1 250 $  
  Suit une voiture pendant 2 min.
- **Lecteur de plaques** — Rare · achat 1 500 $  
  Dit si une plaque correspond à un suspect.
- **Robot-pisteur** — Très rare · achat 5 500 $  
  Petit robot qui explore 40 s à ta place.

### Pièges (8)

- **Verre à briser** — Commun · achat 20 $ · trouvable  
  Craque sous les pas : on t'entend arriver.
- **Fil piège** — Commun · achat 40 $ sale · trouvable  
  Fil qui fait du bruit quand on le touche.
- **Herse portative** — Peu commun · achat 100 $ · trouvable  
  Petite herse : crève un pneu.
- **Alarme portative** — Peu commun · achat 120 $ sale · trouvable  
  Sonne quand quelqu'un passe.
- **Leurre sonore** — Peu commun · achat 200 $ sale · trouvable  
  Imite un tir lointain pour tromper.
- **Détecteur de mouvement** — Peu commun · achat 280 $  
  Montre qui bouge dans un lieu.
- **Leurre de route** — Peu commun · achat 300 $ sale  
  Fausse voiture de police qui fait peur.
- **Caméra jetable** — Peu commun · achat 320 $ sale  
  Vois une zone depuis ton téléphone pendant 5 min.

### Sacs (8)

- **Poche sûre** — Commun  
  1 objet jamais perdu.
- **Sac de base** — Commun  
  Sac gratuit, 6 places.
- **Sac de sport** — Peu commun · achat 450 $  
  8 places, tient dans le coffre d'une voiture.
- **Sac renforcé** — Rare · achat 650 $  
  8 places et plus de poids.
- **Coffre de réserve** — Rare · achat 900 $  
  Plus de place dans ta réserve.
- **Sac discret** — Rare · achat 900 $ sale  
  Sac qu'on ne voit pas sur le dos.
- **Sac de voyage** — Rare · achat 1 550 $  
  10 places, tu es un peu plus lent.
- **2e poche sûre** — Très rare · achat 2 700 $  
  2 objets jamais perdus.

### Tenues (13)

- **Tenues civiles** — Commun  
  Style seulement.
- **Imperméable** — Peu commun · achat 180 $  
  Pas de bruit dans les flaques.
- **Tenue de sport** — Peu commun · achat 240 $  
  Un peu plus rapide, tu passes pour un coureur.
- **Tenue de livreur** — Peu commun · achat 300 $  
  Entre par l'arrière des commerces.
- **Tenue de chantier** — Peu commun · achat 360 $  
  Les gardes de chantier te laissent passer 10 s.
- **Tenue de nuit** — Peu commun · achat 420 $  
  Moins visible la nuit.
- **Tenue de sécurité** — Rare · achat 850 $  
  Les alarmes de commerce te voient moins.
- **Tenue de police (volée)** — Rare · achat 1 050 $ sale  
  Trompe les civils. La police te contrôle de près.
- **Costume de luxe** — Rare · achat 1 800 $  
  Entre dans les lieux chics sans alerte.
- **Lunettes de créateur** — Très rare · achat 2 000 $  
  Signe de réussite : un peu de notoriété, tu es une cible.
- **Chaîne en or** — Très rare · achat 5 000 $  
  Signe de réussite : plus de notoriété, plus visible.
- **Montre en or** — Légendaire · achat 12 000 $  
  Signe de grande réussite, très convoité.
- **Manteau de luxe** — Légendaire · achat 25 000 $  
  Le plus grand signe de richesse du jeu.

### Véhicules et équipement (12)

- **Atelier de désossage** — Commun  
  Transforme une voiture volée en pièces à vendre.
- **Dépanneuse** — Commun  
  Emporte les voitures abandonnées.
- **Plein d'essence** — Commun · achat 40 $  
  Départ avec le plein.
- **Kit de roue de secours** — Peu commun · achat 120 $  
  Répare un pneu crevé.
- **Vélo** — Peu commun · achat 200 $  
  Silencieux, passe partout.
- **Peinture (couleur, motif)** — Peu commun · achat 270 $  
  Change la couleur : ta description change.
- **Herse** — Peu commun · achat 360 $  
  Crève les pneus d'une voiture qui passe.
- **Fausses plaques (jeu de 3)** — Peu commun · achat 450 $ sale  
  La police ne reconnaît plus ta plaque 10 min.
- **Barrage** — Peu commun · achat 480 $  
  Bloque une route.
- **Sirène portative** — Rare · achat 900 $  
  Met une sirène sur une voiture banalisée.
- **Moto** — Très rare · achat 2 500 $  
  Très rapide, un seul passager.
- **Voiture blindée** — Légendaire · achat 25 000 $  
  Résiste aux tirs légers, mais lente.

### Voitures (20)

- **Volute Quadrille (voiture de départ)** — Commun · achat gratuit  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Volute Vrille (voiture de départ)** — Commun · achat gratuit  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Violane Riff** — Rare · achat 900 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Violane Tremolo** — Très rare · achat 2 000 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Volute Schuss** — Très rare · achat 2 500 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Volute Rebond** — Très rare · achat 3 000 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Embrun Furet** — Très rare · achat 4 000 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Volute Boucle** — Très rare · achat 4 500 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Kestrane Cordon** — Très rare · achat 6 000 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Garrick Boucan** — Très rare · achat 6 500 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Garrick Fournaise** — Très rare · achat 9 000 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Violane Fanfare** — Très rare · achat 9 000 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Embrun Frisson** — Légendaire · achat 12 000 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Embrun Fauve** — Légendaire · achat 13 000 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Violane Toccata** — Légendaire · achat 17 000 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Kestrane Vigie** — Légendaire · achat 18 000 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Garrick Molosse** — Légendaire · achat 25 000 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Kestrane Alibi** — Légendaire · achat 25 000 $  
  Voiture de voleur. Pour rouler et fuir ; son coffre garde 1 sac.
- **Embrun Masque** — Légendaire · achat 35 000 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.
- **Kestrane Verdict** — Légendaire · achat 50 000 $  
  Voiture de policier. Pour rouler et fuir ; son coffre garde 1 sac.

### Police (12)

- **Armoire d'armes** — Commun  
  Range les armes au commissariat.
- **Barrière de scène** — Commun  
  Protège les indices.
- **Insignes de grade** — Commun  
  Montre ton grade.
- **Menottes** — Commun  
  Arrêter un suspect.
- **Tableau d'enquête** — Commun  
  Relie les indices au commissariat.
- **Véhicule d'état-major** — Commun  
  Voiture du chef, radio longue portée.
- **Sachet de preuve** — Peu commun · achat 100 $  
  Garde un indice même si la scène est effacée.
- **Panneau de périmètre** — Peu commun · achat 230 $  
  La scène de crime dure 2 fois plus.
- **Trousse de relevé** — Peu commun · achat 300 $  
  Relever les indices d'une scène.
- **Lampe UV** — Rare · achat 550 $  
  Montre les empreintes invisibles.
- **Laisse et récompense** — Rare · achat 1 000 $  
  Fait travailler le chien.
- **Caméra thermique** — Très rare · achat 3 500 $  
  Voit la chaleur des corps à 30 m.

### Décoration (15)

- **Cadre-photo** — Peu commun · achat 200 $  
  Affiche une photo de tes coups.
- **Grande plante** — Peu commun · achat 240 $  
  Décore la planque.
- **Lampadaire** — Peu commun · achat 320 $  
  Décore et éclaire la planque.
- **Table basse** — Peu commun · achat 400 $  
  Décore la planque. Cache possible d'un petit objet.
- **Fauteuil** — Rare · achat 600 $  
  Décore la planque.
- **Tapis** — Rare · achat 800 $  
  Décore la planque.
- **Globe** — Rare · achat 1 400 $  
  Décore la planque.
- **Tableau décoratif** — Rare · achat 1 600 $  
  Décore la planque. Montre ta richesse.
- **Enceinte** — Très rare · achat 2 000 $  
  Musique dans la planque.
- **Vitrine** — Très rare · achat 2 400 $  
  Expose tes trophées.
- **Grand écran** — Très rare · achat 3 600 $  
  Grand écran de la planque.
- **Bar** — Très rare · achat 6 000 $  
  Lieu où l'équipe se retrouve.
- **Billard** — Très rare · achat 8 800 $  
  Jeu dans la planque.
- **Coffre à trophées** — Légendaire · achat 12 000 $  
  Garde tes trophées à l'abri.
- **Mur d'honneur** — Légendaire · achat 16 000 $  
  Montre tes plus gros exploits.
