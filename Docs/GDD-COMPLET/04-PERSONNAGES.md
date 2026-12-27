# 04 — LES PERSONNAGES (19/12/2026)

> Objectif : **tous les personnages du jeu**, joueur, contacts du salon, forces IA, civils, métiers. Chacun a **un sens** : un criminel logique, un policier logique, une ville logique.
> Règles d'Ahrmad ✅ : **aucune voix humaine** (les personnages parlent par **bulles de texte, gestes et sons d'ambiance**) ; style dessin animé mûr ✅ (`STYLE.md` §1) ; aucune vraie marque ni logo.
> Base : `Data/Personnages/*`, `Data/PNJ/Civils.csv` (17 civils ✅), `Data/PoliceForces.csv`, `PoliceTenues.csv`, `Source/HotPoint/Personnages`.
> Jeux regardés : GTA Online (contacts qui donnent les missions), Tarkov (confiance des marchands), Payday 2 (contact « Fixeur »), The Division 2 (factions), L.A. Noire (témoins), Ready or Not (civils à secourir, otages), Hunt (personnages à parcours).
> **Aucun mur** : aucun personnage n'est « interdit » de rencontre ou de parole. Les contacts **réagissent** aux actes (confiance, §3.3).

## 1. Le personnage du joueur

### 1.1 Création ✅ + ajouts 🆕

Déjà là ✅ : tenue, peau, cheveux, barbe, corpulence (`Data/Personnages/*`, onglet PERSONNAGE du lobby, T11).
Ajouts 🆕 :

| Ajout | Contenu | État |
|---|---|---|
| **Nom de scène** | Le surnom du criminel (3 à 14 lettres), affiché en jeu et sur la prime | 🆕 |
| **Mobile** | Choix du mobile (`01` §2) : Dette, Fortune, Respect, Frisson, Bande, Liberté | 🆕 |
| **Parcours** | Un passé (§1.2) : petit bonus d'ambiance, aucune règle | 🆕 |
| **Signature** | Symbole laissé sur un coup (`01` §7) | 🆕 |
| **Cicatrices, tatouages, lunettes** | Cosmétique, sans effet de jeu ✅ | 🆕 🎨 |
| **Démarche** | Style de marche (calme, pressée, nonchalante) : visuel | 🆕 |
| **Gestes** | 6 gestes (§1.3) | 🆕 |

### 1.2 Les parcours (le passé du criminel — histoire seulement)

Un parcours donne **une phrase d'histoire** (bulle de texte au lobby), **un objet de départ**, et **un petit lien** avec un contact. **Aucune règle de jeu** n'en dépend.

| Parcours | Phrase | Objet de départ | Contact favorisé |
|---|---|---|---|
| **Ancien mécanicien** | « Je sais ce qu'il y a sous le capot. » | Clé à molette (cosmétique) | Mécano |
| **Ancien chauffeur** | « Les ruelles, je les connais toutes. » | Gants de conduite | Receleur |
| **Ancien infirmier** | « J'ai vu des gens tomber. J'ai appris à les relever. » | 1 pansement | Médecin clandestin |
| **Ancien vigile** | « Les caméras, c'est mon ancien métier. » | Lampe frontale | Fixeur |
| **Ancien banquier** | « L'argent, ça se déplace. Je sais où. » | Costume de luxe (cosmétique) | Blanchisseur |
| **Ancien livreur** | « Je connais chaque porte de service. » | Tenue de livreur | Fixeur |
| **Ancien serrurier** | « Il n'y a pas de porte. Il y a des serrures. » | Crochets 1 | Faussaire |
| **Petit voleur** | « J'ai commencé par un portefeuille. » | Pied-de-biche | Parrain |
| **Ancien militaire** | « Calme. Précis. Pas de bruit. » | Gilet civil 1 | Armurier |
| **Joueur de rue** | « J'ai tout perdu à la table. Je dois me refaire. » | Carte à jouer (cosmétique) | Parrain |

Policier : **Ancien de la rue**, **Fils de policier**, **Ancien secouriste**, **Ancien militaire**, **Ancien détective**, **Lieutenant de garde** (même structure).

### 1.3 Les gestes (sans voix) — 🟡 en attente du choix d'Ahrmad (Mixamo)

Six gestes **communs** (roue, touche G) : **Merci**, **Attention**, **Suivez-moi**, **Stop**, **Rendez-vous**, **Provocation**. Chaque geste joue une animation + un petit **son d'ambiance** (pas de voix). Les gestes se **voient** : un voleur qui fait « Stop » face à un civil le fait **s'arrêter** ✅ (`Commerces_Gestes.csv`).
Autres gestes 🟡 : **s'asseoir**, **s'accroupir** ✅, **mains en l'air** ✅ (reddition), **pouce**, **index sur la bouche** (« chut »), **doigt sur la montre** (« dépêche »), **mains en croix** (annule).

### 1.4 Les rôles d'équipe (🆕, logiques, **jamais imposés**)

Dans une équipe de 4, chacun **joue ce qu'il veut**. Un **rôle** n'est qu'une **étiquette** gagnée par les **compétences** (`06`), qui apparaît au profil et au bilan.

| Rôle voleur | Ce qu'il fait | Compétences-clés | Équivalent dans un vrai braquage |
|---|---|---|---|
| **Le Cerveau** | Plan, repérage, ordre | RÉSEAU | Le planificateur |
| **Le Chauffeur** | Conduit, fuit | CAVALE | Le conducteur |
| **Le Muscle** | Menace, protège | BUTIN | Le gros bras |
| **Le Crocheteur** | Ouvre, perce | OMBRE | Le perceur |
| **L'Éclaireur** | Repère les gardes et caméras | OMBRE/RÉSEAU | Le guetteur |
| **Le Médecin** | Soigne, relève | BUTIN (Secouriste) | Le soigneur |

| Rôle policier | Ce qu'il fait | Compétences-clés |
|---|---|---|
| **Chef d'équipe** | Ordres, radio | INTERVENTION |
| **Éclaireur** | Observe, écoute | ENQUÊTE/FLAIR |
| **Technicien** | Caméras, scènes | ENQUÊTE |
| **Maître-chien** | Chien pisteur | FLAIR |
| **Négociateur** | Reddition, otages | FLAIR/INTERVENTION |
| **Poursuiveur** | Voiture, moto | POURSUITE |

**Aucun rôle n'est interdit** : un joueur peut tout faire seul. Le rôle donne **un petit bonus d'équipe** (+5 % d'XP de bilan quand 3 rôles différents jouent ensemble).

## 2. Les forces IA

### 2.1 Existantes ✅

| Force | Tenues | Armes | Comportement |
|---|---|---|---|
| **POLICE** | patrouille, été, intervention | pistolet, mitraillette, pompe | patrouille, sommation, poursuite ✅ |
| **SWAT** | lourd, assaut | fusil d'assaut | arrive au palier 4 ✅ |
| **MILITAIRE** | combat, patrouille | fusil d'assaut, mitrailleuse | **invincible, ne tire pas** ✅ (décision d'Ahrmad, `00` §7 B) |

### 2.2 À ajouter (🆕, chacun avec un rôle réel)

| Force | Rôle (comme dans la vraie vie) | Palier | Armes / outils | Tenue |
|---|---|---|---|---|
| **Agent de scène** | Relève les indices, pose des barrières | 1+ | aucune | blouse blanche + casque léger 🎨 |
| **Chien policier** | Piste (`02` §2.6) | 3+ (avec maître-chien) | morsure (−60 % vitesse) | harnais |
| **Négociateur** | Appelle à se rendre ✅ (`02` §4.6) | 3+ | mégaphone | gilet bleu |
| **Médiateur de rue** | Calme les civils, **déplace** les passants | 1+ | aucune | gilet jaune |
| **Policier motard** | Poursuite rapide en moto | 3+ | pistolet | casque + gilet |
| **Policier cavalier** (à l'étude) | Patrouille de parc ou de plage | 1 | matraque | tenue d'été |
| **Pompier** | Éteint les voitures en feu, **secourt** | 2+ | lance, hache | casque + veste |
| **Ambulancier** | **Relève un civil** blessé ; peut relever un voleur ou policier si **non recherché/hostile** | 2+ | trousse | blouse rouge |
| **Hélicoptère** (🆕 à valider) | **Éclaire** une zone de 40 m et **suit** | 4 | projecteur | — |

- Tous sont **IA serveur** (pas de client). Chaque force a **un comportement de procédure** (`02` §7). Aucun n'ignore **par défaut** le voleur ou le policier : l'ambulancier **relève ce qu'on lui montre**, il ne fait pas de choix de camp.
- Les modèles 3D sont **à fournir** ou à choisir parmi **3 choix notés sur 20** 🎨.

## 3. Les contacts du salon (🆕, le monde du criminel)

Le salon est la **planque** du voleur. On y croise des **contacts**. Chaque contact est un **personnage fixe** (modèle 3D, **bulle de texte**, **geste** ; aucune voix ✅) avec **un service**, **une confiance de 1 à 5**, et **un prix**. Ils sont **dans la planque** (`05` P6) ou **aperçus** au marché.

### 3.1 Les contacts du voleur

| Contact | Rôle (réel) | Ce qu'il vend / fait | Panneau (`05`) | Confiance 5 donne |
|---|---|---|---|---|
| **Le Parrain / La Marraine** | Patron de la ville ; **donne la dette** (mobile La Dette) et les **grands contrats** | Contrats (« Le gros coup ») ; **prête** de l'argent propre à intérêt ; offre le titre | P9 Carrière | Rang Caïd débloqué ; la dette est **gelée** |
| **Le Fixeur « Tuyau »** | Propose des **commandes** (objet précis, lieu précis) ✅ (`01` §9) | Commandes ×1,5 ; renseignements sur lieux ; **plan du coup** | P10 Équipement | Commande « lieu rare » + ×1,8 |
| **Le Receleur** | Achète le butin **à la cote du jour** ✅ | Vente de butin ; achat de **trophées** ; **cote** | P8 Marché noir | Prix +15 % |
| **Le Blanchisseur** | Transforme l'argent **sale** en **propre** ✅ (blanchiment) | Blanchiment (frais 30 % → 15 %, `19`) | P8 Marché noir | Frais 15 % |
| **L'Armurier** | Vend, **modifie** les armes (mods, `03` §D) | Atelier d'armes ; armes sales | P3 Atelier d'armes | Mods rares |
| **Le Mécano** | **Répare**, peint, améliore les **voitures** (sans toucher aux PV ✅) | Garage cosmétique et utilitaire | P5 Garage | Plaques valables 20 min au lieu de 10 |
| **Le Médecin clandestin** | Soigne **sans signalement** (✅ `MEDECIN_CLANDESTIN` dans `Signalements.csv`) | Soins hors partie ; **opération** (soin complet, sans signalement) | P4 Protection | −20 % durée de soin |
| **Le Faussaire** | **Fausses plaques**, faux papiers, **déguisements** | Plaques, tenues spéciales | P8 | Plaques ×3 |
| **Le Passeur** | **Extraction** : te récupère à un point (✅ départs ; 🟡 « à tout moment ») | Extraction ; **téléphone jetable** | P10 | Extraction −30 s |
| **L'Indic (voleur)** | Te dit **où la police patrouille** (un petit rayon) | Information (60 s, 150 m) | P10 | Rayon ×0,7 |

### 3.2 Les contacts du policier (au commissariat)

| Contact | Rôle | Ce qu'il fait | Panneau |
|---|---|---|---|
| **Le Commissaire** | Donne l'**ordre de mission** ✅ (`02` §6) et les **grades** | Ordres, médailles | P9 Carrière |
| **Le Quartier-maître** | Armoire d'armes ✅ | Armes, gilets, mods police | P3 Atelier d'armes |
| **Le Scientifique** | Analyse les **indices** (douilles, empreintes) | Relevé avancé : calibre → arme → **propriétaire connu** | P7 Commissariat (laboratoire) |
| **Le Chef du chenil** | Entraîne le **chien** ✅ | Chien (`02` §2.6) | P7 |
| **Le Mécanicien du parc** | Entretien des voitures de police | Garage police | P5 |
| **L'Indic (police)** | Donne une **piste** sur un voleur recherché (pas sa position) | « Dernier lieu probable » | P7 |
| **Le Planton** | Accueil du commissariat | Décor, bulle d'information | P7 |

### 3.3 La confiance (🆕, d'après Tarkov)

- Chaque contact a **5 niveaux de confiance** (1 = inconnu, 5 = intime). La confiance **monte** avec les **actes** (livrer une commande, vendre souvent, réussir un plan) et **descend** avec les **actes inverses** (trahir, voler le contact lui-même, abandonner une commande).
- Chaque niveau **ouvre** : des **objets** (`03`), des **services**, des **prix** meilleurs, de nouvelles **commandes**.
- **Aucun contact n'est « fermé » par une règle de ce GDD.** Un contact qui te **déteste** (confiance 1) te vend **plus cher** et **ne te propose plus de commandes**. Il ne **disparaît** pas : **tu peux le reconquérir**.
- **Voler un contact** (le braquer) est **possible** : confiance à 1, prime des autres contacts +, **vengeance** (ses collègues te chassent) et notoriété +. Le coût est dans les **conséquences**.

### 3.4 Les 3 questions

| Contact | Abus | Ce que vit le perdant | Identité |
|---|---|---|---|
| Parrain | Emprunter sans rembourser | Dette +1 %/jour (max +25 %) ✅ (option `01`) | Oui : la dette est le sens |
| Receleur | Vendre toujours chez lui | Il paie **moins** si tu inondes (cote du jour) | Oui : un marché vivant |
| Médecin | Se soigner tout le temps | Il coûte de l'argent propre ; pas de bonus | Oui : un blessé a besoin de soins |
| Indic | L'utiliser en boucle | Petit rayon, **cooldown 10 min** | Oui : l'information a un prix |
| Scientifique | Tout analyser | Délai 90 s ; **bruit** de laboratoire | Oui : la science demande du temps |

### 3.5 Les goûts des contacts : l'échange (🆕, `10` §1 vie n° 5)

Chaque contact **aime** certains objets. **Offrir** un objet qu'il aime **monte sa confiance** (+1 point de confiance par cadeau, **1 cadeau par contact et par jour de jeu**, jamais un mur : un contact peut recevoir sans limite, il **remercie** une fois). Un cadeau est **pris sur le butin ou l'inventaire**, jamais acheté en partie ✅.

| Contact | Aime | Pourquoi (logique) |
|---|---|---|
| **Parrain / Marraine** | `MONTRE_COLLECTION`, `MONTRE_OR`, trophées ⭐ | Le prestige |
| **Fixeur** | `PLAN_LIEU`, `CONTRAT`, `REGISTRE`, `CLE_USB_CRYPTEE` | L'information |
| **Receleur** | `BIJOUX`, `COLLIER_PERLES`, `LINGOT` | Ce qu'il revend |
| **Blanchisseur** | `SAC_BILLETS`, `ENVELOPPE_BANQUE` | Son métier |
| **Armurier** | `MOD_*`, munitions, `CAISSE_ARMES` | Son atelier |
| **Mécano** | `RESERVOIR_PLEIN`, `KIT_ROUE`, pièces (`DESOSSAGE`) | Les voitures |
| **Médecin clandestin** | `SOIN_TROUSSE`, `TROUSSE_VOLEE`, `SOIN_AUTOINJECTEUR` | Ses soins |
| **Faussaire** | `STYLO_OR`, `BAGUE_ORNEE`, `PORTEFEUILLE` (papiers), `PATE_EMPREINTE` | Ses faux |
| **Passeur** | `GRENADE_FUMEE_COULEUR`, `TELEPHONE_JETABLE` | Les extractions |
| **Indic (voleur)** | `RADIO`, `SCANNER_RADIO`, `TELEPHONE` | Écouter |
| **Scientifique (police)** | `SCELLE_PREUVE`, `DISQUE_DUR`, douilles | Les analyses |

Les **clés de confiance** (doubles de clés, badges falsifiés, codes du jour, plans) sont dans `09` §12.

## 4. Les civils (la ville vit)

### 4.1 Existants ✅ (17 types, `Data/PNJ/Civils.csv`)

homme ordinaire, jeune de cité, gilet jaune, homme d'affaires, femme d'affaires, sans-abri (rien à voler ✅ règle de contenu), touriste, ouvrier du bâtiment, retraitée, joggeuse, femme au foulard, homme en qamis, étudiant, serveur de café, **vigile** ✅, livreur, mère de famille.

### 4.2 À ajouter (🆕, chacun avec un rôle réel)

| Type | Lieux | Objets portés | Rôle de jeu |
|---|---|---|---|
| **Commerçant** | commerces | caisse, portefeuille, téléphone, **clé de la réserve / du coffre** | **Témoin** + ouvre la caisse ; **menacer 6 s** ✅ (clé **ou** code) |
| **Banquier / employé de banque** | banque | badge **niveau 3**, **clé de coffre** (1 sur 2) | **Badge** et **clé** à prendre (`BADGE` ✅, `09` §7.1) ; **menacer 6 s** ✅ |
| **Gardien de musée** | musée | radio, lampe, **clé de vitrine** | Surveille ; **alerte** ✅ ; **tableau à clés** de sa salle (`09` §7.2) |
| **Marin / matelot** | port, yacht | sacoche, cigarettes (cosmétique) | **Témoin** du port |
| **Pêcheur** | port, corniche | canne, seau | Décor + témoin |
| **Photographe** | corniche, centre | appareil photo ✅ | **Témoin** : peut **photographier** un acte (+ traces) |
| **Cycliste** | routes | vélo | **Obstacle** ; fuit |
| **Skateur** | places, parkings | planche, téléphone | **Témoin** jeune ; fuit vite |
| **Chauffeur de taxi** | routes, gares | radio, mallette | **Témoin** ; **voiture civile non volable** ✅ |
| **Éboueur** | routes, résidentiel | gants, sacoche | Décor + témoin |
| **Jardinier** | parc, villas | sécateur (cosmétique) | Décor + témoin |
| **Agent de nettoyage de nuit** | bureaux, banque (nuit) | **badge de nuit** (niveau 1) ✅ | **Accès** : un voleur déguisé en agent **passe** 10 s (`09` §9) ; **le badge** se prend |
| **Journaliste / équipe de reportage** | scène de crime | caméra, micro | **Diffuse** : notoriété +2 % pour le voleur **et** mérite policier ; **cible** de fuite |
| **Médiateur de quartier** | cités | badge | **Calme** les civils |
| **Témoin professionnel** (avocat, etc.) | centre | mallette | Témoignage **précis** |

**Qui porte quelle clé** (vigile : passe-partout ✅ ; homme d'affaires : badge ✅ ; banquier, gardien, nettoyage, commerçant, convoyeur du fourgon : `09` §7.1) est **tiré à chaque partie** avec **2 ou 3 cachettes** possibles par clé (`09` §7.2) : **aucun nouveau type de civil n'est ajouté** pour les clés.

Aucun **enfant** dans cette liste (la mère de famille ✅ porte une poussette que `Civils.csv` marque « jamais volable »). Ce GDD n'en ajoute pas ; **aucune règle ne l'interdit** : si Ahrmad en veut, on les ajoute.

### 4.3 Comportements civils (🆕, bases ✅ `IA/`, `PNJ/Gestes.csv`)

| Comportement | Règle |
|---|---|
| **Voir** | Un civil **voit** à 30 m (ligne de vue) ; il **ne voit pas** un voleur accroupi dans l'ombre (−50 %) |
| **Réagir** | **Fuir** (tir proche), **filmer** (portable ; un civil filme 5 s), **appeler** (police, 8 s), **crier** (alerte ✅ 15 s) |
| **Se rendre utile** | **Aider** un policier si on lui montre un geste « Suivez-moi » |
| **Se souvenir** | Il se souvient de **ta tenue** 60 s (✅ `TEMOIN`) |
| **Se calmer** | Un civil **calmé** par un geste « Stop » s'arrête 5 s |
| **Confiance** | Un civil **qu'on a secouru** (policier) donne **+1** de confiance de **tous** les civils proches (30 s) |
| **Peur** | Un civil **menacé** (arme braquée) **obéit** : il donne son sac ; la **réputation « cruel »** augmente si tu tires |

### 4.4 Les 3 questions

| Règle | Abus | Perdant | Identité |
|---|---|---|---|
| Civil filme 5 s | Voler en pleine rue | Vidéo = **signalement** + notoriété | Oui : la ville voit |
| Journaliste | Voler devant elle | Notoriété +, **chaleur +** | Oui : montrer sa puissance |
| Agent de nettoyage | Se déguiser | Le **badge** disparaît après 10 s ; un garde peut te **démasquer** | Oui : la ruse a un prix |

## 5. Les rivaux et les cibles

- **Rival** (`01` §9) : un joueur qui t'a trahi, tué ou volé ; il apparaît dans ton **journal** avec son **nom de scène** et sa **notoriété**.
- **La cible** : un **PNJ riche** (collectionneur, banquier, propriétaire de yacht) désigné par une **commande** du Fixeur : le voler **paie ×1,5**. Il a **un garde** et **une voiture**. Aucune règle ne le protège : **il se défend**.
- **Le n° 1 des plus recherchés** ✅ (commissariat) : un joueur voleur ; la police a **une prime** ✅ sur lui.

## 6. Ce qui demande des modèles 3D (🎨, 3 choix notés sur 20 d'abord)

Contacts du salon (**10 voleur + 7 police**) · 15 civils nouveaux · 8 forces IA nouvelles · chien · hélicoptère · gestes (Mixamo en attente d'Ahrmad). **Aucun modèle n'est créé sans que l'asset soit proposé en 3 choix** (règle d'Ahrmad ✅).

## 7. Données à créer (`Data/`)

`Parcours.csv` · `Gestes.csv` (complété) · `RolesEquipe.csv` · `Contacts.csv` (17 contacts, services) · `Confiance.csv` (niveaux 1-5, ouvertures) · `ForcesIA.csv` (complète `PoliceForces.csv`) · `Civils.csv` (+15 lignes, + colonne `objets_portes` : clés, badges) · `ComportementsCivils.csv` · `Rivaux.csv` · `Gouts.csv` 🆕 (contact, objets aimés, gain de confiance, §3.5) · `Porteurs.csv` 🆕 (`09` §7).

Tout est **décidé par le serveur** (confiance, rivaux, dette, commandes). Essai réseau : confiance mise à jour, commande livrée, rival ajouté.
