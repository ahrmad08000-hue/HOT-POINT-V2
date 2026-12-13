# Pictogrammes du salon (chose n° 2 de la fiche 06)

> Session Production, 15/11/2026, soir. Fiche : `TASKS/PRODUCTION-AAA/06_progression-salon.md`, (j) chose n° 2 (5 h, jalon `salon_habille`). Lu : la fiche 06 (B9, B10, B11, B12, (f), (j)), `_SOCLE-COMMUN.md` (N, M, L, A à K), `Docs/Style/salon_maquette_1511/LISEZMOI.md`, `commun.css`, la liste des pictogrammes de `commun.js`, et deux images : `images_v2/01_accueil.png` (validée) et `images_v2/10A_commissariat.png`. Fait sans Unreal.

**105 pictogrammes**, un fichier `.svg` par nom dans ce dossier. **Pour les voir** : ouvrir `planche.html` dans un navigateur (chaque icône en 24 px et en 64 px, sur fond `#121212`, avec des exemples d'assemblage : flammes de la prime, crans de vies, insigne et ses crans, les 8 grades, les nœuds).

## Style (le même pour toutes)
- **Grille** : `viewBox="0 0 64 64"`, fond transparent, dessin entre 5 et 59 (marge pour le trait).
- **Deux couleurs seulement** : blanc `#FFFFFF` pour le trait principal ; **jaune d'or `#FFB020`** pour un seul détail par icône. Cette couleur est celle de la maquette : `commun.css` la nomme `--ambre` et s'en sert pour l'onglet actif, la case choisie et le bouton JOUER ; elle remplace donc le `#F5C518` proposé par défaut.
- **Trait épais** : 5 unités (environ 1,9 px à 24 px, 5 px à 64 px), 4 à 4,5 pour les petits détails, jamais moins de 3,5. Jointures rondes (`stroke-linejoin="round"`), bouts ronds.
- **Coins légèrement coupés** (caisses, billets, plaques, casiers, cartes) pour l'allure « tactique » des panneaux de la maquette.
- **Aucun texte** (ni lettre, ni chiffre, ni signe `$`), **aucune image incrustée**, aucune marque réelle. Personnages : simple silhouette (tête ronde, épaules), jamais réaliste. **Insigne SWAT, insigne de la police et 8 grades : inventés** (chevrons, étoiles, bouclier à coins coupés), sans modèle réel (GD §13).
- **États** : allumé ou pris = or plein ; éteint, perdu ou vide = trait blanc seul (`flamme` / `flamme-vide`, `vie-cran-plein` / `vie-cran-perdu`, `noeud-pris` / `noeud-disponible` / `noeud-verrouille`, `cadenas` / `cadenas-ouvert`, `insigne-swat` / `insigne-swat-verrouille`). La différence se voit à la forme, pas seulement à la couleur.
- **Assemblages** : 4 flammes côte à côte pour la prime (1 dès 250 $, 2 dès 750 $, 3 dès 1 250 $, 4 dès 2 000 $, fiche 06 B7) ; 4 crans pour les vies (« Vies ■■□□ », socle B et B10) ; l'insigne SWAT suivi de 3 crans pour ses 3 parties (B9) ; un grade par point de service (socle G).

## Liste, usage et écrans

Numéros d'écrans de la maquette (`Docs/Style/salon_maquette_1511/images_v2/`) : 1 Accueil, 2 Équipement, 3 Réserve, 4A Boutique et marché, 4B Receleur, 5 Garage, 6 Compétences voleur, 7 Carrière, 8 Fin voleur, 9 Fin policier, 10A Commissariat, 10B Compétences policier. Onglets : JOUER · ÉQUIPEMENT · RÉSERVE · MARCHÉ · GARAGE · COMPÉTENCES · CARRIÈRE (voleur) ; SERVICE · ARMOIRE · RÉSERVE · BOUTIQUE · GARAGE · COMPÉTENCES · CARRIÈRE (police), fiche 06 B11.

### Onglets du haut (10)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `onglet-jouer.svg` | Onglet JOUER : l'accueil où l'on prépare et lance la partie (voleur) | barre du haut ; 1 Accueil |
| `onglet-equipement.svg` | Onglet ÉQUIPEMENT : ce que le voleur emporte en partie | barre du haut ; 2 Équipement |
| `onglet-reserve.svg` | Onglet RÉSERVE : tout ce qu'on possède au salon (les deux camps) | barre du haut ; 3 Réserve |
| `onglet-marche.svg` | Onglet MARCHÉ : marché noir payé en argent sale, et le receleur | barre du haut ; 4A Boutique et marché, 4B Receleur |
| `onglet-boutique.svg` | Onglet BOUTIQUE de la police (argent propre) ; aussi le sous-onglet boutique du voleur | barre du haut police ; 4A Boutique |
| `onglet-garage.svg` | Onglet GARAGE : choix et soin de la voiture de départ | barre du haut ; 5 Garage |
| `onglet-competences.svg` | Onglet COMPÉTENCES : l'arbre à 3 branches | barre du haut ; 6 et 10B Compétences |
| `onglet-carriere.svg` | Onglet CARRIÈRE : personnage, tenues, récompenses, profil, titres | barre du haut ; 7 Carrière |
| `onglet-service.svg` | Onglet SERVICE de la police : prise de service au commissariat (gyrophare) | barre du haut police ; 10A Commissariat |
| `onglet-armoire.svg` | Onglet ARMOIRE de la police : l'équipement de service par grade ; aussi le panneau ARMOIRE | barre du haut police ; 10A Commissariat |

### Barres du haut et du bas (9)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `groupe.svg` | Groupe ou équipe (« 3/4 »), panneau GROUPE / ÉQUIPE | barre du haut ; 1, 8, 9, 10A |
| `inviter.svg` | Inviter un joueur dans son groupe (case vide) | 1 Accueil ; 10A ; barre du bas |
| `chef-de-groupe.svg` | Chef du groupe (couronne au-dessus du nom) | 1 Accueil ; 10A Commissariat |
| `notification.svg` | Cloche des notifications (fin de partie d'un éliminé, contrat réussi, insigne) | barre du haut (tous les écrans) |
| `reglages.svg` | Roue dentée : ouvre les réglages du pack de menus (comme ÉCHAP) | barre du haut (tous les écrans) |
| `argent-propre.svg` | Argent propre (boutique, solde de la police) | barre du haut ; 1, 4A, 9, 10A |
| `argent-sale.svg` | Argent sale (butin extrait, marché noir) : billet taché | barre du haut voleur ; 1, 4A, 4B, 8 |
| `horloge.svg` | Durée et attente : « 40 min + 5 », file d'attente, minute de la partie | barre du bas ; 1, 8, 9 |
| `carte.svg` | Mode de partie « Ville » sous le bouton de lancement | 1 Accueil ; 10A |

### Camps (2)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `camp-voleur.svg` | Camp voleur (cagoule) : carte du choix du camp, bascule, compteur « Voleurs 5/7 » | 1 Accueil ; 8 ; barre du haut |
| `camp-policier.svg` | Camp police (insigne inventé : bouclier et étoile) : carte du choix du camp, compteur « Police 7/7 » | 1 Accueil ; 10A ; 9 |

### Expérience et niveaux (4)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `xp.svg` | Expérience (XP) : gains en XP, barre de niveau, récompenses de contrat | 1 Accueil (contrats) ; 8, 9 |
| `niveau-atteint.svg` | Bandeau « Niveau N atteint » sur l'écran de fin | 8, 9 (fin de partie) |
| `point-competence.svg` | Point de compétence à dépenser (« +1 point », « 1 POINT ») | 6, 10B ; 8, 9 |
| `reputation.svg` | Palier de réputation après le niveau 30 (« 30 ★2 ») | 7 Carrière ; barre du haut |

### Cadenas (2)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `cadenas.svg` | Fermé : niveau trop bas, carte POLICIER avant le niveau 12, article ou case non débloqués | 1, 4A, 6, 10A, 10B |
| `cadenas-ouvert.svg` | Débloqué : bandeau « Débloqué : … », « POLICIER DÉBLOQUÉ » | 8, 9 ; écran « Policier débloqué » |

### Chaleur, butin et prime (5)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `flamme.svg` | Flamme allumée : prime (1 à 4 flammes), chaleur du butin chez le receleur | 1, 4B, 8, 10A |
| `flamme-vide.svg` | Flamme éteinte : cran de flamme pas encore atteint | 1, 4B, 8, 10A |
| `butin-chaud.svg` | Butin chaud : objet ou sac encore « chaud » (moins bien payé au blanchiment) | 4B Receleur ; 8 Fin voleur ; 3 Réserve |
| `prime.svg` | Prime sur la tête du voleur (panneau CHALEUR, « PRIME 1 450 $ ») | 1 Accueil ; 8 ; 10A |
| `recherches.svg` | Les plus recherchés (3 plus fortes primes de la partie) | 10A Commissariat ; 1 Accueil |

### Vies (5)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `vie-cran-plein.svg` | Une vie qui reste (4 crans côte à côte : « Vies ■■□□ ») | 8, 9 ; panneau GROUPE / ÉQUIPE ; même dessin qu'en partie (lot 07) |
| `vie-cran-perdu.svg` | Une vie perdue (cran vide) | 8, 9 ; panneau GROUPE / ÉQUIPE |
| `vies.svg` | Titre de la ligne « Vies » devant les crans | 8, 9 |
| `mort.svg` | Vie perdue par une mort (ligne « Vie 2 · mort à 18:40 ») | 8 Fin voleur |
| `elimine.svg` | Éliminé (4 vies perdues) : titre ÉLIMINÉ, état d'un joueur du groupe, écran de sortie | 8, 9 ; écran de sortie |

### Insigne SWAT et grades de police (inventés) (10)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `insigne-swat.svg` | Insigne SWAT inventé (aucun insigne réel) : panneau INSIGNE SWAT, barre du haut avec ses crans (3 parties), bandeau « Insigne gagné » | 10A ; 9 ; barre du haut police |
| `insigne-swat-verrouille.svg` | Insigne pas encore gagné ou suspendu 24 h (« Major · 3 services sans malus · 1/3 ») | 10A Commissariat |
| `grade-gardien.svg` | Grade 1 : gardien de la paix (0 point de service) | 10A ; 9 ; barre du haut police |
| `grade-brigadier.svg` | Grade 2 : brigadier (100 points) | 10A ; 9 |
| `grade-brigadier-chef.svg` | Grade 3 : brigadier-chef (250 points) | 10A ; 9 |
| `grade-major.svg` | Grade 4 : major (500 points, insigne SWAT possible) | 10A ; 9 |
| `grade-lieutenant.svg` | Grade 5 : lieutenant (900 points) | 10A ; 9 |
| `grade-capitaine.svg` | Grade 6 : capitaine (1 500 points) | 10A ; 9 |
| `grade-commandant.svg` | Grade 7 : commandant (2 400 points) | 10A ; 9 |
| `grade-commissaire.svg` | Grade 8 : commissaire (3 600 points) | 10A ; 9 |

### Équipement et objets (13)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `arme.svg` | Case d'arme (arme 1, arme 2, arme trouvée) | 1 ; 2 Équipement ; 3 Réserve ; 4A |
| `couteau.svg` | Couteau du kit de base (case fixe) | 1 ; 2 Équipement |
| `gilet.svg` | Gilet et plaques (protection) | 1 ; 2 ; 3 ; 4A ; 10A (armoire) |
| `sac.svg` | Sac de butin (6 cases, 8 avec la compétence) | 2 Équipement ; 8 |
| `poche-sure.svg` | Poche sûre : seule chose qui revient après une mort ou une arrestation | 2 Équipement ; 8 (« Revenu à la réserve ») |
| `soin.svg` | Soins emportés | 2 ; 3 ; 4A |
| `munitions.svg` | Munitions | 2 ; 3 ; 4A |
| `cle-molette.svg` | Modifier l'équipement, remise en état de la voiture | 1 Accueil ; 5 Garage |
| `crochet.svg` | Outil de crochetage ; branche « Crochetage » des compétences ; contrat « Crocheter 3 lieux » | 1 ; 2 ; 4A ; 6 |
| `pied-de-biche.svg` | Outil pour forcer (portes, vitrines) | 2 ; 4A |
| `radar.svg` | Radar à police (objet à usage unique du marché noir, niveau 15) | 4A Marché ; 2 Équipement |
| `alerte.svg` | Bloc « CE QUE TU RISQUES » ; refus d'achat ; avertissement | 2 Équipement ; 4A |
| `plafond.svg` | Valeur emportée sous le plafond du niveau (« 3 450 / 4 750 $ ») | 2 Équipement ; retour en jeu (lot 07) |

### Réserve, marché et receleur (8)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `filtre.svg` | Filtres de la réserve et des boutiques | 3 Réserve ; 4A |
| `trier.svg` | Trier (prix, niveau, type) | 3 Réserve ; 4A |
| `revendre.svg` | Revendre un objet de la réserve | 3 Réserve ; 4B |
| `acheter.svg` | Acheter (bouton d'achat, caisse) | 4A Boutique et marché |
| `cote-du-jour.svg` | Cote du jour du receleur (prix qui montent ou descendent) | 4B Receleur |
| `minuterie.svg` | Minuterie du blanchiment (1 min pour 500 $) | 4B Receleur |
| `receleur.svg` | Sous-onglet RECELEUR : estimer et vendre le butin | 4B Receleur |
| `blanchiment.svg` | Blanchir : argent sale changé en argent propre (tranches de 2 000 $) | 4B Receleur |

### Garage (7)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `voiture.svg` | Véhicule de départ (panneau VÉHICULE, « Changer de véhicule »), contrat « Semer la police » | 1 Accueil ; 5 Garage ; 4A |
| `vitesse.svg` | Barre « Vitesse » de la fiche voiture | 5 Garage ; 1 Accueil |
| `acceleration.svg` | Barre « Accélération » | 5 Garage ; 1 Accueil |
| `maniabilite.svg` | Barre « Maniabilité » (virage) | 5 Garage ; 1 Accueil |
| `resistance.svg` | Barre « Résistance » (carrosserie : la voiture trop abîmée tombe en panne) | 5 Garage ; 1 Accueil |
| `traceur.svg` | Pastille « traceur » : la voiture est suivie par la police | 5 Garage |
| `peinture.svg` | Peinture de la voiture | 5 Garage |

### Compétences (11)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `volant.svg` | Branche « Conduite » du voleur | 6 Compétences |
| `haltere.svg` | Branche « Force » du voleur | 6 Compétences |
| `loupe.svg` | Branche « Enquête » de la police ; chercher | 10B Compétences police |
| `poursuite.svg` | Branche « Poursuite » de la police | 10B Compétences police |
| `menottes.svg` | Arrestation : branche « Intervention », arrestations de la fin police, « Vie 3 · arrêté », contrat « Libérer un allié menotté » | 1 ; 8 ; 9 ; 10B |
| `noeud-pris.svg` | Nœud de compétence pris | 6, 10B |
| `noeud-disponible.svg` | Nœud qu'on peut prendre maintenant (assez de points, porte ouverte) | 6, 10B |
| `noeud-verrouille.svg` | Nœud fermé (porte de niveau ou de branche pas atteinte) | 6, 10B |
| `maitrise.svg` | Nœud de maîtrise (Fantôme, Échappée belle, Chef de bande…) | 6, 10B |
| `remise-a-zero.svg` | Remettre ses compétences à zéro | 6, 10B |
| `heritage.svg` | Héritage : rang offert à la police par la branche du voleur la plus remplie | 10B ; écran « Prise de fonction » |

### Fin de partie (9)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `extrait.svg` | Extrait (sorti avec le butin, ou parti avec le convoi) | 8 Fin voleur ; panneau GROUPE |
| `delivre.svg` | Délivré à temps : « Délivré à 22:10 · rien perdu » ; contrat « Délivrer un allié » | 8 Fin voleur ; 1 (contrats) |
| `pas-sorti.svg` | Pas sorti à 45:00 (tout perdu sauf la poche sûre) | 8 Fin voleur ; panneau GROUPE |
| `revenu-reserve.svg` | Bloc « Revenu à la réserve » (extrait, convoi, poche sûre) | 8 Fin voleur |
| `perdu.svg` | Bloc « Perdu » : une ligne par vie perdue | 8 Fin voleur |
| `butin-saisi.svg` | Butin saisi par la police (100 % du sac des arrêtés, armes aux scellés) | 9 Fin police |
| `victoire.svg` | Camp gagnant (+20 % d'XP) ; titres de la semaine | 8, 9 ; 7 Carrière |
| `contrat.svg` | Contrats du jour ; bandeau « Contrat réussi » | 1 Accueil ; 10A ; 8, 9 |
| `valide.svg` | Validé : camp choisi, joueur prêt, contrat FAIT | 1 ; 10A ; 8, 9 |

### Police (4)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `points-service.svg` | Points de service gagnés (grades de police) | 9 Fin police ; 10A |
| `radio.svg` | Appels radio traités ; contrat « Traiter 5 appels » | 9 Fin police ; 10A |
| `herse.svg` | Herses (armoire de la police, compétence « Herses ») | 10A ; 10B |
| `barriere.svg` | Barrière (armoire de la police, « Barrage éclair ») | 10A ; 10B |

### Carrière et récompenses (6)

| Fichier | À quoi il sert | Écrans |
| --- | --- | --- |
| `tenue.svg` | Tenues du personnage | 7 Carrière |
| `recompense.svg` | Récompenses visibles (médaille du secouriste, etc.) ; bandeau « Récompense » | 7 Carrière ; 8, 9 |
| `tatouage.svg` | Récompense « tatouage » (Chaîne brisée, Hirondelle…) | 7 Carrière |
| `ecusson.svg` | Récompense « écusson » de la police (« Traque », doré) | 7 Carrière |
| `plaque-auto.svg` | Récompense « plaque de voiture » (argentée, dorée, de service) | 7 Carrière ; 5 Garage |
| `titre.svg` | Titre de la semaine (un seul porteur) | 7 Carrière |

## Vérifié

- Les 105 fichiers sont du XML valide (lecture par `xml.etree.ElementTree`, `python -I -B`, 15/11) ; aucun ne contient de texte ni d'image incrustée.
- Lisibilité regardée sur des captures de Chrome sans fenêtre (planche et pages d'essai en 24, 64 et 96 px, fond `#121212`), le 15/11 ; six icônes redessinées après ce contrôle (cagoule, pistolet, plafond, résistance, menottes, perdu).

## Non vérifié

- **Import dans Unreal 5.8** : lecture directe des `.svg` par le moteur ou passage par des images (PNG 64 et 128 px, ou texture à champ de distance) : **non vérifié** ; à trancher par la chose n° 4 (kit de style), en lisant les en-têtes 5.8.
- **Rendu sur l'image du jeu** (scène 3D du salon au crépuscule, panneaux noirs translucides, écran 3440 × 1440) : non vérifié.
- **Teinte en jeu** : les parties blanches peuvent être teintées par l'écran (orange `#FF7A3D` voleurs, bleu `#2F9BFF` police, flamme de chaleur orange-rouge, fiche 06 B11) ; choix à faire au kit de style (chose n° 4). Non vérifié.
- **Ressemblance** avec des pictogrammes existants : dessinés sans modèle, contrôlés à l'œil seulement.

## Question au créateur (fiche 06, chose n° 2)

« Les pictogrammes vont-ils avec la maquette ? » (note sur 20). Ce qu'il regarde : `planche.html`.
