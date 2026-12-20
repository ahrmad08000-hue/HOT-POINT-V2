# 03 — LES OBJETS : CATALOGUE COMPLET (19/12/2026)

> Objectif : **aucun objet manquant** pour que Claude Code puisse tout construire.
> Base : `Data/Boutique.csv`, `Armes.csv`, `Grenades.csv`, `SacObjets.csv`, `Dispositifs.csv`, `Docs/Propositions/Objets-du-jeu.md` (≈100 objets proposés, jamais validés sauf gilets/soins/pharmacie).
> Jeux regardés : GTA Online (propriétés, véhicules, armes à mods), Payday 2 (outils d'effraction, sacs, mods d'armes), Hunt: Showdown (outils sonores), R6 Siege (gadgets d'information), Ready or Not (non létal, preuves), Tarkov (mods, établis), Arc Raiders (établis, objets à extraire), The Division 2 (équipement par rareté).
> **Aucun mur** (`00` §2) : un objet n'est jamais « interdit à un camp » par une règle de ce GDD. La colonne **Camp** dit **qui le vend** (marché), pas qui peut le porter. Un objet volé à l'autre camp **reste utilisable** (ex. radio de police prise sur un policier relevé).
> Prix : **hypothèses à régler** dans `Data/`. **P** = argent propre, **S** = argent sale.
> **État** : ✅ dans le dépôt · 🟡 écrit, pas construit · 🆕 nouveau.
> Un objet qui demande un modèle 3D : 🎨 (3 choix notés sur 20 d'abord).

## Règles communes (déjà validées ✅, rappelées)

- **2 armes** au plus portées (couteau compris) ✅. Les mods (§D) s'**ajoutent** à l'arme sans prendre de place.
- Le **sac** a des emplacements ✅ (`Sac.csv`) ; la **réserve** du salon garde le reste ✅.
- **Rien ne s'achète en partie** ✅. Tout s'achète **au salon**.
- **Aucun sang** ✅ : les dégâts se voient par flash, secousse, étourdissement.
- Un objet **perdu** (arrêté, mort) suit les règles ✅ de `Butin.csv`.
- Un objet **sans modèle 3D** s'affiche par une **icône** en attendant l'asset.

## A. Armes de mêlée (🆕 sauf couteau)

Mêlée = **silencieuse** (portée d'écoute 8 m) et **sans munitions**. Dégâts seulement à moins de 1,5 m.

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| COUTEAU | Couteau | 25 dégâts, 1/s ✅ | 1 | 0 (kit) | ✅ |
| MATRAQUE | Matraque | 18 dégâts ; **étourdit 1 s** au 3e coup ; non létale | 2 | 60 P | 🆕 |
| BATTE | Batte | 30 dégâts, lente (0,8/s) ; repousse | 3 | 80 S | 🆕 |
| MACHETTE | Machette | 35 dégâts, 1,2/s | 6 | 220 S | 🆕 |
| POING_AMERICAIN | Poing américain | 20 dégâts rapides (2/s) | 4 | 150 S | 🆕 |
| HACHE_POMPIER | Hache de pompier | 40 dégâts ; **ouvre une porte** en 6 coups (bruit) | 9 | 300 P | 🆕 |
| BOUCLIER_ANTIEMEUTE | Bouclier antiémeute | Bloque 80 % des tirs de face ; vitesse −25 % ; main libre : pistolet seul | 14 | 1 800 P | 🆕 🎨 |

## B. Armes à feu : lignes existantes ✅ + nouvelles 🆕

**Existantes ✅** (`Armes.csv`, `Boutique.csv`) : PISTOLET (kit), PISTOLET_LOURD « Taureau », MITRAILLETTE, FUSIL_POMPE « Bélier », FUSIL_ASSAUT « Corsaire », FUSIL_PRECISION « Faucon », MITRAILLEUSE. Prix voleur en **argent sale**, police en **argent propre** (déjà dans la boutique).

**Nouvelles** (même fiche : `Armes.csv`, une ligne par arme, 🎨 modèle à demander) :

| ID | Nom | Rôle | Niveau | Prix | État |
|---|---|---|---|---|---|
| PISTOLET_SILENCIEUX | Pistolet silencieux | Portée d'écoute 15 m (au lieu de 60) ; 10 dégâts | 8 (S) | 400 S | 🆕 |
| REVOLVER | Revolver | 6 balles, 34 dégâts ; recul fort | 4 (S) | 280 S | 🆕 |
| PISTOLET_MITRAILLEUR_COMPACT | Compact | 8,5 dégâts, 12 coups/s, 20 balles ; **léger** (vitesse de déplacement non réduite) | 11 | 650 S / 2 600 P | 🆕 |
| FUSIL_A_LEVIER | Fusil à levier | 40 dégâts, 1/s ; moyenne portée | 10 | 520 S / 2 000 P | 🆕 |
| CARABINE_URBAINE | Carabine urbaine | 22 dégâts, 3,6/s ; précise, légère | 12 | 780 S / 2 900 P | 🆕 |
| PISTOLET_SIGNAL | Pistolet de détresse | Tire une fusée : **éclaire 20 s** une zone de 25 m (visible de loin) | 3 | 90 P | 🆕 |
| LANCE_GRENADE | Lance-grenades | Tire une grenade à 40 m | 22 | 4 500 S / 7 500 P | 🆕 |
| FUSIL_PRECISION_LOURD | Fusil lourd « Autruche » | 90 dégâts, 0,4/s ; lourd | 24 | 3 800 S / 8 500 P | 🆕 |

Aucun mur : **ces armes existent aussi côté police et côté voleur**, selon le marché de chaque camp (ligne P et ligne S).

## C. Armes non létales (🆕, d'après Ready or Not)

Elles **ne font pas baisser la santé** : elles **stoppent**. Le vrai policier les utilise d'abord. Elles servent **aussi** au voleur (marché noir).

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| TASER | Taser | Portée 6 m ; **paralyse 3 s** ; 2 cartouches ; rechargement 40 s | 10 | 600 P | 🆕 |
| SPRAY_POIVRE | Spray au poivre | Portée 2,5 m ; **aveugle 4 s** (vue noire) ; 3 doses | 4 | 40 P | 🆕 |
| FUSIL_BEANBAG | Fusil à bean-bag | 18 m ; **étourdit 2 s** + repousse | 14 | 1 200 P | 🆕 |
| BATON_ELECTRIQUE | Bâton électrique | Mêlée ; paralyse 1,5 s | 12 | 450 P | 🆕 |
| GRENADE_AVEUGLANTE | Grenade aveuglante | Flash 3 s ; **sans dégâts** (existe : CHOC ✅) | 8 | 90 P | ✅ |
| LACRYMO | Lacrymogène | Nuage 8 s ; vue et sprint réduits | 15 | 140 P | 🆕 |

**Les 3 questions** : abus (spammer le taser) → cartouches limitées, rechargement long, **bruit** audible à 25 m. Perdant : paralysé 3 s, **peut être touché**, pas tué d'un coup. Identité : oui, la police arrête **vivant**.

## D. Mods d'armes (🆕, d'après Tarkov et GTA Online)

Chaque arme a **3 emplacements** : **bouche**, **optique**, **crosse/poignée**. Les mods s'**achètent au salon** et s'**installent à l'atelier d'armes** (`05` P3). Un mod est **toujours retirable** (rangé en réserve).

| ID | Nom | Emplacement | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|---|
| MOD_SILENCIEUX | Silencieux | bouche | Portée d'écoute ÷4 ; −10 % dégâts ; **plus de flash** de bouche | 8 | 350 S | 🆕 |
| MOD_COMPENSATEUR | Compensateur | bouche | Recul −20 % | 6 | 200 P | 🆕 |
| MOD_FREIN_BOUCHE | Frein de bouche | bouche | Recul horizontal −30 %, plus bruyant | 7 | 220 P | 🆕 |
| MOD_CACHE_FLAMME | Cache-flamme | bouche | Moins de flash visible ; précision +3 % | 5 | 140 P | 🆕 |
| MOD_POINT_ROUGE | Viseur point rouge | optique | Visée +10 % | 3 | 120 P | 🆕 |
| MOD_HOLOGRAPHIQUE | Viseur holographique | optique | Visée +15 % ; vue plus large | 8 | 280 P | 🆕 |
| MOD_LUNETTE_4X | Lunette ×4 | optique | Zoom ×4 | 12 | 500 P | 🆕 |
| MOD_LUNETTE_8X | Lunette ×8 | optique | Zoom ×8 (fusil de précision) | 16 | 900 P | 🆕 |
| MOD_LASER | Pointeur laser | optique | Précision hanche +25 % ; **visible de loin** (points rouges) | 5 | 180 S | 🆕 |
| MOD_LAMPE | Lampe d'arme | optique | Éclaire 25 m ; **te rend visible** | 4 | 120 P | 🆕 |
| MOD_POIGNEE | Poignée verticale | crosse | Recul vertical −15 % | 5 | 150 P | 🆕 |
| MOD_CROSSE_STABLE | Crosse stable | crosse | Balancement −20 % en visée | 7 | 200 P | 🆕 |
| MOD_CROSSE_LEGERE | Crosse légère | crosse | Sortie de l'arme −25 % | 6 | 170 P | 🆕 |
| MOD_CHARGEUR_ETENDU | Chargeur étendu | crosse | +50 % de balles ; rechargement +20 % plus long | 9 | 260 P | 🆕 |
| MOD_CHARGEUR_RAPIDE | Chargeur rapide | crosse | Rechargement −25 % | 10 | 240 P | 🆕 |
| MOD_CROSSE_PLIANTE | Crosse pliante | crosse | Arme **tient dans le sac** | 11 | 400 S | 🆕 |

Les mods sont des **choix**, jamais des murs : un silencieux **coûte** du dégât ; une lunette ×8 **coûte** de la vision.

## E. Munitions et grenades

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| MUN_LEGER | Léger (36) | ✅ | 1 | 10 S / 40 P | ✅ |
| MUN_LOURD | Lourd (50) | ✅ | 4-5 | 30 S / 100 P | ✅ |
| MUN_PERFORANTE | Perforante | Ignore **50 %** du gilet | 12 | 90 S / 220 P | 🆕 |
| MUN_TRACANTE | Traçante | Traînée **visible de loin** ; précision d'ajustement | 6 | 40 P | 🆕 |
| MUN_SOUS_SONIQUE | Sous-sonique | Portée d'écoute −60 % ; −10 % dégâts | 10 | 80 S | 🆕 |
| MUN_FUSEE | Cartouche de détresse | Pour pistolet de signal ✅ | 3 | 20 P | 🆕 |
| MUN_BEANBAG | Cartouche bean-bag | Pour fusil à bean-bag | 14 | 60 P | 🆕 |
| GRENADE_FRAG | Frag | ✅ `Grenades.csv` | existant | — | ✅ |
| GRENADE_FUMEE | Fumée | ✅ rayon 450 cm, 18 s | existant | — | ✅ |
| GRENADE_CHOC | Choc | ✅ étourdit 3 s | existant | — | ✅ |
| GRENADE_ECLAIRANTE | Éclairante | Éclaire 25 m pendant 20 s | 7 | 70 P | 🆕 |
| GRENADE_FUMEE_COULEUR | Fumée colorée | Signal d'extraction/localisation ; couleur visible | 5 | 60 P | 🆕 |
| GRENADE_THERMITE | Thermite | **Perce** une porte ou un coffre en 6 s ; bruit fort | 18 | 400 S | 🆕 |
| MINE_PROXIMITE | Mine de proximité | **Alerte** celui qui la pose quand quelqu'un passe (pas de dégâts) | 9 | 150 P | 🆕 |

## F. Soins et résistance

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| SOIN_PANSEMENT | Pansement | +15 ✅ | 1 | 10 P | ✅ |
| SOIN_AUTOINJECTEUR | Auto-injecteur | +35 ✅ | 4 | 20 P | ✅ |
| SOIN_TROUSSE | Trousse de soins | +60 ✅ | 9 | 70 P | ✅ |
| SOIN_DOSE_RELEVAGE | Dose de relevage | Relève un allié à terre ✅ | 6 | 50 P | ✅ |
| SOIN_PERFUSION | Perfusion | +100 sur 12 s ; **on ne bouge pas** | 15 | 160 P | 🆕 |
| SOIN_ADRENALINE | Adrénaline | Vitesse +15 % pendant 15 s | 12 | 120 S | 🆕 |
| SOIN_ANTIDOULEUR | Antidouleur | Ignore l'étourdissement 20 s | 10 | 90 S | 🆕 |
| SOIN_ANTI_ETOURDISSEMENT | Contre-choc | Annule un étourdissement | 8 | 70 P | 🆕 |
| SOIN_CAFE | Café fort | Endurance +20 % pendant 60 s | 1 | 6 P | 🆕 |

(Nourriture existante ✅ : `Nourriture.csv`.)

## G. Protection (gilets, plaques, casques)

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| GILET_SERVICE | Gilet de service | ✅ kit police | 1 | 0 | ✅ |
| GILET_CIVIL_1/2/3 | Gilets civils (+30/+50/+70) | ✅ | 2/6/11 | 80/200/500 P | ✅ |
| PLAQUE_RENFORCEE | Plaque renforcée | +10 permanente ✅ | 8 | 120 P | ✅ |
| PLAQUE_RECHANGE | Plaque de rechange | +25 en 3 s ✅ | 4 | 30 P | ✅ |
| GILET_LOURD_POLICE | Gilet lourd police | +90 ; vitesse −5 % | 16 | 1 100 P | 🆕 |
| GILET_INTERVENTION | Gilet d'intervention | +120 ; vitesse −10 % ; **bouclier d'épaule** | 22 | 2 400 P | 🆕 |
| CASQUE_LEGER | Casque léger | −30 % dégâts à la tête | 5 | 140 P | 🆕 |
| CASQUE_BALISTIQUE | Casque balistique | −50 % tête ; vue −5° | 12 | 480 P | 🆕 |
| CASQUE_INTERVENTION | Casque d'intervention | −65 % tête ; viseur de visière | 20 | 1 100 P | 🆕 |
| PROTEGE_COU | Protège-cou | −20 % dégâts au cou | 9 | 160 P | 🆕 |
| GENOUILLERES | Genouillères | Plongée et slide sans perte de santé | 4 | 40 P | 🆕 |

Les gilets sont déjà **voleur et police** ✅ (marché par camp). Tirs à la tête ✅ (`TirTete.csv` : tête ×1,25) : le casque réduit ce bonus.

## H. Effraction et outils (voleur surtout, à toi d'en prendre)

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| OUTIL_PIED_DE_BICHE | Pied-de-biche | ✅ | 1 | 20 P | ✅ |
| OUTIL_CROCHETS_1/2/3 | Crochets 1/2/3 | ✅ | 2/7/15 | 150/120/350 S | ✅ |
| OUTIL_DISQUEUSE | Disqueuse | ✅ | 12 | 500 S | ✅ |
| PERCEUSE | Perceuse | Perce un coffre (160 s ✅ ; −20 % avec la compétence) | 6 | 400 S | 🟡 |
| PERCEUSE_SILENCIEUSE | Perceuse silencieuse | Pour les **vibrations** ✅ | 10 | 600 S | 🟡 |
| BROUILLEUR | Brouilleur | Coupe caméras/alarmes **60 s** (portée 10 m) ✅ dispositif | 8 | 700 S | 🟡 |
| VENTOUSE | Ventouse | Pour **vitrine** ✅ | 6 | 250 S | 🟡 |
| MASQUE_VOLEUR | Masque | Cache le visage (la description change ✅) ; **les caméras ne te voient pas** | 3 | 80 P | 🆕 |
| GANTS | Gants | **Pas d'empreinte** sur les portes/coffres | 2 | 25 P | 🆕 |
| CROCHET_VOITURE | Crochet voiture | Ouvre une voiture en 4 s (au lieu de casser la vitre) | 5 | 120 S | 🆕 |
| PINCE_COUPANTE | Pince coupante | Coupe une grille, un cadenas | 4 | 60 P | 🆕 |
| LAMPE_FRONTALE | Lampe frontale | Éclaire 15 m ; **te rend visible** | 1 | 30 P | 🆕 |
| BROUILLEUR_ODEUR | Brouilleur d'odeur | **Coupe la piste du chien** (§ `02` 2.6) 90 s | 12 | 300 S | 🆕 |
| CHARGE_PORTE | Charge de porte | Ouvre une porte renforcée d'un coup ; **bruit 150 m** | 14 | 350 S | 🆕 |
| SCANNER_ALARME | Scanner d'alarme | Montre les dispositifs d'un lieu à 15 m (sans effet de zone) | 9 | 400 S | 🆕 |

## I. Information, radio, téléphone (🆕, d'après R6 Siege et L.A. Noire)

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| RADIO_POLICE | Radio de police | Appels radio ✅ (`02` 2.5) | 1 (police) | 0 | ✅ |
| SCANNER_RADIO | Scanner radio | Lit les appels police **avec 30 s de retard** | 7 | 300 S | 🟡 |
| TELEPHONE_JETABLE | Téléphone jetable | **Appelle le passeur** (extraction à tout moment, choix B ✅ conseillé) ou le Fixeur | 5 | 80 S | 🆕 |
| CARTE_VILLE | Carte papier | Montre les **points d'extraction** et lieux connus (pas de position joueur) | 1 | 10 P | 🆕 |
| JUMELLES | Jumelles | Zoom ×4, ×8 ; **voient les dispositifs** à 60 m | 5 | 160 P | 🟡 |
| DRONE_MINI | Mini-drone | **Vole 20 s** au-dessus d'un lieu ; voit les gardes et dispositifs ; **audible** à 25 m | 14 | 900 S / 1 600 P | 🆕 🎨 |
| CAMERA_PORTABLE | Caméra portable | Police : garde une **preuve** (la scène) ; voleur : **repère** de ton plan | 15 | 700 P | 🟡 |
| LECTEUR_PLAQUES | Lecteur de plaques | Police : dit si une plaque vue correspond | 10 | 600 P | 🟡 |
| BALISE_COLLANTE | Balise collante | Police : colle une balise sur une voiture ; **piste 2 min** | 15 | 500 P | 🟡 |
| MEGAPHONE | Mégaphone | Police : sommation à 30 m (son existant : alerte) | 4 | 50 P | 🆕 |
| LAMPE_TACTIQUE | Lampe tactique | Éclaire 25 m ; **te rend visible** | 3 | 70 P | 🆕 |
| KIT_RELEVE | Kit de relevé | Police : relever plus vite (**−30 %** de lecture) ; voleur : **effacer** −30 % | 8 | 200 P | 🆕 |
| KIT_ROBOT | Robot-pisteur | Police : roule 40 s, **voit** à 20 m ; fragile | 25 | 2 200 P | 🆕 🎨 |

## J. Véhicules et plaques

Voitures du marché ✅ (`Boutique.csv`, 20 voitures ; toutes les mêmes points de vie ✅ ; conduite gelée ✅).

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| FAUSSES_PLAQUES | Fausses plaques (jeu de 3) | Le lecteur de plaques de la police **ne reconnaît plus** ta voiture 10 min | 6 | 150 S | 🟡 |
| PEINTURE_VOITURE | Peinture (couleur, motif) | Change la **description** de ta voiture ✅ | 4 | 90 P | 🟡 `Peintures.csv` ✅ |
| DESOSSAGE | Atelier de désossage | Transforme une voiture volée en **pièces** vendues (service du Receleur, `05` P8) | 10 | — | 🟡 |
| RESERVOIR_PLEIN | Plein d'essence | 100 % au départ | 1 | 8 P | 🆕 |
| KIT_ROUE | Kit de roue de secours | Réparation des pneus crevés (si la crevaison existe dans `DegatsVoitures.csv`) | 3 | 40 P | 🆕 |
| SIRENE_PORTATIVE | Sirène portative | Police : sirène sur une voiture civile ✅ | 8 | 300 P | 🆕 |
| HERSE | Herse | Crève les pneus ✅ | 5 | 120 P | ✅ |
| BARRAGE | Barrage | Bloque une route ✅ | 5 | 160 P | ✅ |
| VOITURE_REMORQUAGE | Dépanneuse | Remorque une voiture **abandonnée** (pas jouable) | 14 | — | 🆕 |
| MOTO | Moto | **Rapide**, 1 passager | 6 | 500 P | 🆕 🎨 |
| VELO | Vélo | Silencieux, 12 m/s | 1 | 50 P | 🆕 🎨 |
| VOITURE_BLINDEE | Voiture blindée | Résiste aux tirs légers ; **plus lente** | 20 | 2 800 P | 🆕 |

> Les « bus, camions, voitures civiles non volables, scooters décor » sont des **décisions d'Ahrmad** ✅ (`00` §7 B). Aucune n'est modifiée ici. Pour la moto, le vélo, la dépanneuse, la voiture blindée : **à valider** (ce sont des ajouts, pas des levées).

## K. Butin (🆕 ajouts, base `SacObjets.csv` ✅)

Existants ✅ : TELEPHONE, SACOCHE, ECOUTEURS, RADIO, APPAREIL_PHOTO, MALLETTE, MONTRE, ORDINATEUR, MONTRE_OR (400), BIJOUX, LINGOT (500, charge 4), SAC_BILLETS (600), CARTOUCHES, contenants (portefeuille, sac à main, cabas…).

| Catégorie | Nouveaux objets | Valeur | Charge | Où |
|---|---|---|---|---|
| **Art** | TABLEAU_PETIT, TABLEAU_GRAND, SCULPTURE, VASE_ANCIEN | 300 / 1 200 / 800 / 600 | 1 / 3 / 4 / 2 | musée, villa, galerie |
| **Luxe** | COLLIER_DIAMANT, BAGUE_ORNEE, COLLIER_PERLES, STYLO_OR | 900 / 500 / 450 / 120 | 0,2 | bijouterie, penthouse |
| **Électronique** | TABLETTE, CONSOLE_JEUX, DISQUE_DUR, CLE_USB_CRYPTEE | 100 / 150 / 80 / 350 | 0,5 / 1 / 0,3 / 0,1 | magasin, bureau |
| **Documents** | ENVELOPPE_BANQUE, CONTRAT, REGISTRE | 150 / 220 / 300 | 0,1 / 0,2 / 0,6 | banque, bureau |
| **Lingots** | LINGOT (✅), PILE_LINGOTS (5) | 500 / 2 500 | 4 / 18 | banque, coffre |
| **Rares** | MONTRE_COLLECTION, PLAQUE_ARCHIVE, TROPHEE_PLAQUE | 2 000 / 500 / 700 | 0,3 / 0,4 / 2 | villa, yacht |
| **Armes saisies** | CAISSE_ARMES, CAISSE_MUNITIONS | 600 / 250 | 6 / 4 | entrepôt, port |
| **Drogue** (sans mise en scène : **boîte scellée**) | COLIS_SCELLE | 800 | 5 | entrepôt, port |
| **Secours** | TROUSSE_VOLEE | 60 | 2 | ambulance, pharmacie |
| **Cargaison** | CONTENEUR_PETIT (clé) | 1 500 | — (non portable) | port, clé du manifeste ✅ |

- Chaque objet a une **cote du jour** 🟡 (receleur) de ×0,8 à ×1,3.
- **Trophée** : un objet marqué ⭐ peut être **gardé** (vitrine, `05` P6) : il **ne se vend pas**, mais donne **notoriété** (`01` §8).
- Aucun objet n'est « interdit » : un **sac trop lourd ralentit** ✅ (charge ✅ `Sac.csv`), c'est la seule limite.

## L. Sacs et rangement

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| SAC_BASE | Sac de base | 6 emplacements ✅ (`Sac.csv`) ; charge selon les classes `charge_moyen`/`lourd`/`très lourd` ✅ | 1 | 0 | ✅ |
| SAC_RENFORCE | Sac renforcé | 8 emplacements ; charge ×1,3 | 6 | 220 P | 🆕 |
| SAC_VOYAGE | Sac de voyage | 10 emplacements ; charge ×1,6 ; vitesse −5 % | 12 | 520 P | 🆕 |
| SAC_DISCRET | Sac discret | 6 emplacements ; **on ne le voit pas** sur le dos | 9 | 300 S | 🆕 |
| SAC_SPORT | Sac de sport | 8 emplacements ; vitesse +0 ; **tient dans une voiture** | 5 | 150 P | 🆕 |
| POCHE_SURE | Poche sûre ✅ | 1 objet **jamais perdu** ✅ | 1 | 0 | ✅ |
| POCHE_SURE_2 | 2e poche sûre | 2 objets jamais perdus | 15 | 900 P | 🆕 |
| CONTENEUR_DE_RESERVE | Coffre de réserve | Agrandit la réserve du salon | 5 | 300 P | 🆕 |

## M. Tenues et déguisements (🆕)

Les tenues existent déjà ✅ (`Personnages/Tenues`, `PoliceTenues.csv`). Les **déguisements** donnent un **effet logique**, jamais un mur.

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| TENUE_CIVILE_1…10 | Tenues civiles | Style seulement ✅ | 1 | 0 à 120 P | ✅ |
| TENUE_VOLEUR_SPORT | Tenue de sport | Vitesse +3 % ; passe pour un coureur | 3 | 80 P | 🆕 |
| TENUE_CHANTIER | Tenue de chantier | Les gardes d'un **chantier** te **laissent passer** 10 s | 5 | 120 P | 🆕 |
| TENUE_LIVREUR | Tenue de livreur | Les civils ne se méfient pas ; accès aux **arrières** de commerces | 4 | 100 P | 🆕 |
| TENUE_SECURITE | Tenue de sécurité | Les alarmes de **commerces** te voient **moins** (−30 %) | 8 | 280 P | 🆕 |
| TENUE_POLICE_VOLEE | Tenue de police (volée) | **Possible** (voir `00` §7 C) : la police IA te **contrôle de près** (rayon de repérage ×2) ; les civils te **suivent** ; **jamais une raison d'arrêter** ✅ (`GAME_DESIGN.md` §9), dans l'esprit du gilet de police ✅ « objet illégal tant qu'il n'est pas repeint » | 10 | 350 S | 🆕 |
| TENUE_LUXE | Costume de luxe | Accès aux lieux **luxueux** sans alerte (banque, galerie) ; **ne se salit pas** | 12 | 600 P | 🆕 |
| TENUE_NUIT | Tenue de nuit | Vue des IA −15 % la nuit | 7 | 140 P | 🆕 |
| TENUE_PLUIE | Imperméable | Pas de bruit de pas sur les flaques ; description −10 % | 3 | 60 P | 🆕 |
| ACCESSOIRES_PRESTIGE | Montre en or, chaîne, lunettes, manteau | **Notoriété +0,5 %** par partie ✅ (`01` §8) ; **cible** | 8-30 | 400 à 8 000 P | 🆕 |

## N. Pièges, détecteurs, outils d'ambiance (🆕, d'après Hunt: Showdown)

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| ALARME_PORTATIVE | Alarme portative | Pose-la : **sonne 15 s** quand quelqu'un passe ; **toi seul** l'entends bien (portée 20 m) | 7 | 120 S | 🆕 |
| FIL_PIEGE | Fil piège | Fil tendu : **déclenche** un bruit à 40 m ; se voit de près | 5 | 40 S | 🆕 |
| VERRE_BRISE | Verre à briser | Pose sur le sol : **bruit** quand on marche dessus | 3 | 20 P | 🆕 |
| LEURRE_SONORE | Leurre sonore | Joue un **tir lointain** pour tromper les oreilles (portée 80 m) | 10 | 200 S | 🆕 |
| LEURRE_ROUTE | Leurre de route | Fausse voiture de police en feu bleu (visuel) | 12 | 300 S | 🆕 |
| POSE_PNEU_ROUTE | Herse portative | Crève un pneu de passage ✅ (herse) | 6 | 100 P | ✅ |
| CAMERA_PETITE | Caméra jetable | Pose-la, **5 min** ; tu vois sa vue **dans ton téléphone** | 11 | 320 S | 🆕 |
| DETECTEUR_MOUVEMENT | Détecteur de mouvement | Montre les mouvements à 10 m **dans un lieu** | 9 | 280 P | 🆕 |

## O. Objets de police (🆕, base `Police.csv` ✅)

| ID | Nom | Effet | Grade | Prix | État |
|---|---|---|---|---|---|
| MENOTTES | Menottes | ✅ | Gardien | 0 | ✅ |
| BARRIERE_SCENE | Barrière de scène | Protège les indices ✅ (assets déjà importés) | Gardien | 0 | ✅ |
| TROUSSE_RELEVE | Trousse de relevé | Relever indices ✅ | Brigadier | 120 P | 🟡 |
| SCELLE_PREUVE | Sachet de preuve | Garde un indice **10 min** (même si la scène est effacée) | Brigadier | 40 P | 🆕 |
| PANNEAU_PERIMETRE | Panneau de périmètre | Délimite une scène de crime ; **durée ×2** ✅ | Brigadier | 90 P | 🆕 |
| LAMPE_UV | Lampe UV | Fait voir des **empreintes** invisibles | Lieutenant | 220 P | 🆕 |
| KIT_CHIEN | Laisse et récompense | Active le **chien** ✅ (`02` 2.6) | Capitaine | 400 P | 🆕 |
| CAMERA_THERMIQUE | Caméra thermique | Voit les **chaleurs** à 30 m (pas à travers un mur) | Commandant | 1 400 P | 🆕 |
| TABLEAU_ENQUETE | Tableau d'enquête | **Commissariat** : relie les indices ✅ (`05` P7) | Lieutenant | — | 🟡 |
| ARMOIRE_AU_COMMISSARIAT | Armoire d'armes | ✅ (`PoliceCommissariat.csv`) | Gardien | — | ✅ |
| VEHICULE_ETAT_MAJOR | Véhicule d'état-major | Voiture d'ordre ; **radio longue portée** | Commissaire | — | 🆕 |
| INSIGNES | Insignes de grade | Cosmétique ✅ (`01` §4.3) | — | — | 🆕 |

## P. Décoration de la planque et trophées (🆕, `05` P6)

Mobilier du salon (cosmétique) : table, fauteuil, bar, tableau, tapis, plante, lampe, vitrine, coffre de trophées, mur d'honneur, cadre-photo, globe, billard, écran, enceinte (🎨 modèles par lots, `07`). Chaque objet de **décor** a un **prix**, pas d'effet de jeu, mais augmente la **fortune visible** (`01` §8).

## Q. Clés, badges, codes et papiers (🆕, `09`)

> Un objet de cette famille **ouvre** quelque chose, **prouve** quelque chose ou **protège** quelque chose. **Aucun n'est obligatoire** (`09` §1 : toute serrure a au moins 4 voies). Une clé est un objet **unique** (une fiche : serrure, usages, porteur, copie).

| ID | Nom | Effet | Niveau | Prix | État |
|---|---|---|---|---|---|
| CLE_PORTE | Clé de porte | Ouvre **une** porte précise (maison, réserve, bureau) ; 40 usages | — (trouvée) | — | 🆕 |
| CLE_COFFRE | Clé de coffre | Ouvre **un** coffre ; 10 usages ; **la moitié** d'une serrure à deux clés | — (trouvée) | — | 🆕 |
| CLE_VITRINE | Clé de vitrine | Vitrines **sans alarme** (✅ « clé du vendeur », `Dispositifs.csv`) | — (trouvée) | — | 🆕 |
| CLE_VOITURE | Clé de contact | Ouvre **une** voiture : **aucune alarme, aucune chaleur** ; ta voiture de départ (`08` R6) | 1 (la tienne) | 0 | 🆕 |
| PASSE_PARTOUT | Passe-partout | **Toutes les portes de service** d'un bâtiment (pas les coffres) | — (porté par le vigile ✅) | — | 🆕 |
| BADGE | Badge d'accès | ✅ `SacObjets.csv` : niveau **1, 2 ou 3** ; un badge N ouvre les niveaux ≤ N ; **le journal d'accès** garde l'identifiant | — | — | ✅ |
| BADGE_NUIT | Badge de nuit | Niveau 1 **la nuit seulement** | — | — | 🆕 |
| MANIFESTE | Manifeste du cargo | ✅ « clé du manifeste » : **le bon conteneur** (`CONTENEUR_PETIT`) | — | — | ✅ |
| CLE_MENOTTES | Clé de menottes | **Défait** des menottes en **2 s** (au lieu de 5 s ✅) | 1 (police) | 0 | 🆕 |
| DOUBLE_CLE | Double de clé | Comme l'original ; **10 usages**, valable **3 parties** | 8 | — | 🆕 |
| PATE_EMPREINTE | Pâte à empreinte 🎨 | Prend l'empreinte d'une clé **3 s** (porteur distrait ou à terre) | 6 | 80 S | 🆕 |
| CLONEUR_BADGE | Cloneur de badge 🎨 | Copie un badge **8 s à 1 m**, 3 usages ; **le journal accuse le porteur** | 12 | 900 S | 🆕 |
| POSTIT_CODE | Post-it | Porte un **code** lisible ; se photographie (`APPAREIL_PHOTO`) | — (trouvé) | — | 🆕 |
| PLAN_LIEU | Plan du lieu | Montre **serrures, dispositifs, cachettes** d'un lieu | 5 | 120 S | 🆕 |
| CLE_BALISEE | Clé balisée | **Appât de police** : la clé trahit son porteur **2 min** | 15 (police) | 200 P | 🆕 |
| CARNET_CODES | Carnet des codes | **Note** tous les codes trouvés (voleur) | 1 | 0 | 🆕 |
| MANDAT | Mandat | **Entrée légale** de la police (`09` §11) ; valable 10 min | — (radio) | — | 🆕 |

**Les 3 questions** : *Abus* : voler 50 clés → trousseau de **4** places, clé **morte** en 3 min si le porteur est éveillé (`09` §5.2). *Perdant* : le porteur dévalisé **change la serrure**, la police lit le **journal d'accès**. *Identité* : oui, un voleur « prépare » et un policier « suit la procédure ».

## Les 3 questions sur le catalogue

| Famille | Comment un malin en abuse | Ce que vit le perdant | Sert l'identité ? |
|---|---|---|---|
| Armes non létales | Taser en boucle | 2 cartouches, rechargement long, bruit audible | Oui : police qui arrête vivant |
| Mods d'armes | Tout empiler | Chaque mod a un **coût** (bruit, poids, vision) | Oui : un vrai criminel s'équipe |
| Déguisements | Tenue de police volée pour tout | La police IA te **contrôle de près** | Oui : la ruse a un prix |
| Outils d'effraction | Tout ouvrir | Charge du sac, bruit, traces ✅ | Oui : cambrioler, c'est le jeu |
| Information (drone, caméra) | Tout voir | Audible, fragile, courte durée | Oui : l'information gagne |
| Véhicules (moto, blindée) | Rouler vite partout | Moto : 1 passager ; blindée : lente ✅ | Oui : fuir est un choix |
| Trophées | Tout garder | Pas d'argent | Oui : vendre ou garder |

## Données à créer ou compléter (`Data/`)

> **Fait par T14 (20/12), autrement que prévu ci-dessous** : tous les objets sont dans `Data/Catalogue/` (`Objets`, `Chiffres`, `Usages`, `Recettes`, `Armes`…). Un objet n'entre dans les tables du jeu que le jour où sa tâche le construit (`TASKS/T14-catalogue-objets.md`).

`Armes.csv` (+10 lignes) · `Armes_Mods.csv` 🆕 (16 mods) · `NonLetal.csv` 🆕 · `Munitions.csv` (+6) · `Grenades.csv` (+4, mines) · `Soins.csv` (+5) · `Armure.csv` (+6 : gilets, casques) · `Outils.csv` 🆕 · `Information.csv` 🆕 (radio, drone, caméra) · `Vehicules.csv` (+4) · `SacObjets.csv` (+25 butins) · `Sac.csv` (+4 sacs) · `Tenues_Metier.csv` 🆕 · `PiegesJoueur.csv` 🆕 · `ObjetsPolice.csv` 🆕 · `Boutique.csv` (+150 lignes) · `Decor.csv` 🆕 · `Cles.csv` 🆕 (+ `Serrures.csv`, `Voies.csv`, `Porteurs.csv`, `Cachettes.csv`, `Codes.csv`, `Mandats.csv`, `Journal.csv`, `Trousseau.csv`, voir `09` §15) · `Usages.csv`, `Matieres.csv`, `Demontage.csv`, `Recettes.csv` 🆕 (voir `10` §9).

> **Chaque objet de ce catalogue a ses usages, détournements, matière et trace dans `10`** (« les 7 vies d'un objet »). **Les clés, badges et codes** : `09`. Si un objet n'a pas de ligne dans `10`, c'est une **erreur de GDD** à corriger, pas un objet « inutile ».
