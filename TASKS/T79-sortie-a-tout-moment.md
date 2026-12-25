# T79, T80, T81, T83 — Sortir à tout moment : le fourgon du passeur et la navette

| Champ | Valeur |
|---|---|
| État | **construit et essayé le 25/12** ; attend la note du créateur |
| Règles | `Docs/GDD-COMPLET/14` (tout), `11` pour ce que sait la police |
| Branche | `agent/claude/T79-sortie`, copie `D:\Hot Point\HorsProjet\AtelierPolice` |
| Réseau | le serveur décide de tout : appel, lieu, conduite, montée, arrêt, butin |
| Skills lus | `ue-networking` (une demande, le serveur vérifie ; état propre à un joueur envoyé à lui seul), `ue-ai-navigation` (le chemin se refait, le but se vérifie à l'arrivée) |

## (a) Ce que vit le joueur

1. **T maintenue 2 s** (voleur) : il appelle. L'appel dure 10 s, il peut bouger. La police apprend le **quartier** (250 m), jamais le point.
2. Un **fourgon roule vraiment** dans les rues (45 à 90 s) jusqu'à un lieu calme, loin de la police.
3. Il attend 60 s au plus. **E maintenue 2 s** : à bord (4 places ; 10 s réservées au groupe de l'appelant, puis à qui veut). La montée se suspend tant qu'une force de l'ordre debout le voit à moins de 30 m. **G** à côté : le sac part, le joueur reste.
4. Il fuit sur **350 m**. La police peut l'arrêter comme toute voiture (moteur cassé, voiture coincée 5 s) : tous dehors avec leurs sacs, sonnés 3 s, et la poursuite continue à pied. S'il passe, ils sont sortis de la partie avec leur butin.
5. **La navette** : un minibus passe à heures fixes aux 3 sorties (première à 5:00, toutes les 9 min à chacune, donc une toutes les 3 min quelque part), 30 s à l'arrêt, horaires sur la carte. Partie, on ne l'arrête plus.

Commission sur les dollars, partout : 20 % avant 15:00, 10 % jusqu'à 30:00, rien ensuite.

## (b) Décisions prises (et pourquoi)

| Règle écrite | Ce que je fais | Raison |
|---|---|---|
| le fourgon part d'un des 6 garages cachés | il part d'une rue **hors de vue de tous**, à la bonne distance (le départ de la police en voiture, déjà éprouvé) | un garage fixe se camperait ; rien à construire |
| la fuite dure 20 s | elle dure **350 m** (20 s à allure normale) | en secondes, ralentir le fourgon ne servait à rien à la police |
| navette par bateau, 3 quais | un **minibus**, aux 3 sorties qui existent | aucune des 3 n'est au bord de l'eau ; même code que le fourgon, visible et audible |
| panneau d'horaires au quai | les heures sur la **carte (M)** | le panneau est un objet à fournir ; à ajouter ensuite |
| « raccrocher » | supprimé | laisser repartir le fourgon à vide coûte déjà 2 min |
| 3 sorties de ville | 3 points au bord du plan des rues | la ville n'a pas de route qui en sort ; le fourgon disparaît hors de vue |
| modèle du fourgon | le monospace **Embrun Caravelle**, déjà dans le jeu | un vrai fourgon est un modèle à fournir (`ASSETS-A-FOURNIR.md`) |

Trois questions. *Abus* : appeler pour attirer la police ailleurs est permis, mais trahit son quartier et bloque le groupe 2 min ; sortir très tôt coûte 20 %. *Le perdant* : fourgon arrêté, il garde son sac et ses jambes. *Identité* : la fuite est la scène finale du braquage, et elle se joue en voiture.

## (c) Méthode

- **Une seule base** : `Source/HotPoint/Partie/Filieres/HotPointFilieres` remplace l'ancien passeur (façon B, écrite mais éteinte, retirée avec ses essais, repris ici). Les départs fixes restent dans le code, éteints : `facon` de `Data/Partie/Extraction.csv` vaut `FILIERES` ; `GD1` y revient.
- **Conduite** : le pilote et l'évitement de la police (08.15). L'évitement sort du policier pour servir aux deux : `Vehicles/Poursuite/HotPointEvitement`.
- **Passager** : le composant qui met déjà le joueur au volant (`UHotPointConduitePack`) sait maintenant l'asseoir à l'arrière : corps caché et attaché, siège avec sa caméra, aucune arme.
- **La police voit** le fourgon comme la voiture d'un recherché, dès qu'un recherché est à bord : elle le poursuit et le saisit sans code nouveau.
- **Lieux** : `Tools/sortie/aires.py` calcule 24 rues calmes bien réparties depuis le plan (écart minimal 177 m) ; à relancer si le tracé change.

## (d) Ce qui a été essayé

| Essai | Résultat |
|---|---|
| `HotPoint.T79` (5 essais : règles, navette, fourgon, fourgon arrêté, serveur dédié à 2 invités, 100 ms et 1 % de perte) | verts |
| Vraie ville, 8 appels (`Tools/joueur/controle_sortie.py`) | le fourgon est venu 8 fois sur 8, en 35 à 61 s ; 6 sorties, 1 fourgon arrêté par la police, 1 voleur menotté avant de monter |
| Paliers | sans police : 0 choc ; palier 3 : percuté à 45 km/h et presque saisi, il passe ; palier 4 : cassé net par un choc à 120 km/h |
| Navettes | les 3 arrêts desservis à l'heure |
| Images du lanceur | regardées : appel, fourgon, fuite, écran « EXTRAIT », carte |
| Vitesse | 30 images/s, la limite de ces essais : ne dit rien de la vitesse maximale |

**Réparé en passant** : l'évitement, qui sert aussi à la police. Une voiture garée juste après un virage était touchée à 36 km/h (0 à 8 chocs selon le trajet) ; elle regarde maintenant ses premiers mètres avec toute sa caisse, et passe au pas dans un virage encombré. Depuis, sur 4 passages : 0, 0, 2 et 3 chocs, 25 km/h au pire. Mieux, pas parfait : le coin (-255 ; 293) de la ville d'essai accroche encore parfois.

**Plantage trouvé et réparé** (défaut ancien du klaxon et de la sirène, pas du fourgon) : quand l'oreille du joueur saute d'un coup (réapparition, changement de caméra) près d'une voiture qui klaxonne, l'effet de passage devenait négatif et le son lisait avant son début ; le jeu se fermait. Borné comme le son du moteur ; essai ajouté à `HotPoint.SonsVoitures.Signaux`. Ma copie n'avait pas les sons des voitures (hors du dépôt) : elle ne pouvait pas le montrer ; ils y sont maintenant.

## (e) Reste à faire

- **Modèles à fournir** : un vrai fourgon, son conducteur (le siège avant est vide), le panneau d'horaires. Voir `ASSETS-A-FOURNIR.md`.
- **T88** : le téléphone dans la main (aujourd'hui, une ligne de texte tant qu'on tient T).
- **T84, T82** (couche 3) : cabines, trappe.
- **Pas vérifié** : 4 passagers dans le même fourgon avec de vrais joueurs ; déconnexion à bord ; le klaxon à l'oreille ; moins d'un voleur sur quatre sorti avant 20:00 (demande de vraies parties).
- Plusieurs recherchés à bord : la police n'en « voit » qu'un à la fois ; la chaleur des autres peut baisser pendant les 20 s de fuite.
- Revenir aux départs fixes : `facon` = `GD1` dans `Data/Partie/Extraction.csv`.
