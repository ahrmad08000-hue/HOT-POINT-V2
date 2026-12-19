# TL3 — LE LOBBY COMPLET (session du lobby, ouverte le 19/12)

> Demande du créateur (19/12) : « il manque le lobby complet. Avec tous les objets qui doivent exister ». Rapport envoyé au QG : `RAPPORT-QG-LOBBY.md` (22 décisions, mes propositions appliquées tant que le QG n'a pas répondu). Elle reprend `05.4` (départ équipé), `05.6` (retours et pertes), `07.15` (salon).

## (a) Fini quand

titre → lobby → Solo / Duo / Trio / Quatuor, camp, équipement, voiture → LANCER → partie avec **exactement** ce qui a été choisi → retour au lobby avec gains et pertes. Preuves : `HotPoint.TL1.*` et `HotPoint.TL3.*` verts, réseau 2 joueurs (100 ms, 1 %), captures regardées.

## (b) Méthode (une seule mise en œuvre)

- **Le lobby est une pièce du même serveur que la ville** : la partie reste en `Attente` tant que personne n'a lancé. Raison : aucun serveur à louer ni compte, et le choix ne change jamais de machine (rien à transmettre, donc rien à falsifier). Plus tard, Nakama remplacera seulement « qui est dans la pièce ».
- **Pas de personnage au lobby** : `AHotPointJeuGameMode::RestartPlayer` refuse de le créer tant que le joueur n'est pas parti. Il naît au lancement, avec son équipement, comme à une réapparition.
- **Allumé seulement quand on le veut** : `-Titre` (lanceur du créateur) ou `-Lobby` (serveur dédié, essais) ; `-SansLobby` l'éteint. Les anciens essais ne changent pas.
- Fichiers : `Salon/HotPointLobbyRegles.*` (équipes, prêts, assemblage : sans monde, donc essayable), `Salon/HotPointLobby.*` (service du serveur, liste publique, canal privé du joueur, mémoire entre deux parties), `Salon/HotPointSalonDepart.cpp` (équiper, rendre, perdre), `UI/HotPointEcranLobby.*` (l'écran).
- **Tout passe par un canal privé** possédé par le contrôleur du joueur (`AHotPointLobbyJoueur`) : le 09/12, les appels posés sur l'état du joueur ne partaient pas. Le client envoie « je veux », jamais un résultat ; un clic = un écart (+1, −1), pas la liste entière, pour que deux clics rapides à 100 ms ne s'effacent pas.

## (c) Décisions (abus · vécu du perdant · identité)

| Règle | Choix | Pourquoi |
| --- | --- | --- |
| Départ | tout le monde prêt : 5 s ; sinon 60 s après la première équipe prête ; arrivée en cours jusqu'à 15:00 | personne ne bloque les autres en ne lançant pas |
| Compléter mon équipe | coché sauf en Solo ; deux équipes ne sont réunies que si les deux l'acceptent | un solo n'est jamais mis avec des inconnus contre son gré |
| Changer d'équipement retire « prêt » | oui, pour lui seul | on ne part pas avec autre chose que ce qu'on voit |
| Perte (voleur) | mort, arrêté, pas sorti à 45:00 : perdu, sauf poche sûre. Parti par l'extraction : tout revient | GD §7.3 ; le kit gratuit revient toujours : jamais bloqué |
| Perte (police) | rien n'est perdu | GD §7.3 |
| Kit de départ | déduit de ce qui revient | sinon lancer puis sortir fabriquerait des soins gratuits |
| Armes tenues | pistolet et fusil d'assaut seulement, les autres marquées « BIENTÔT » et non vendues | le joueur neuf n'en tient que deux ; vendre une arme invisible serait du vol |
| Fusil prêté | gratuit, le temps que les autres armes existent | sinon personne n'essaie le fusil avant le niveau 10 |
| Plus personne en ville | la partie finit tout de suite, une autre s'ouvre | un joueur seul n'attend pas 30 min |
| Policier | niveau 12 de voleur, toute l'équipe | GD §7.1 |
| Voiture achetée | toujours la couleur de sa photo (`Data/Lobby/PeintureVoitures.csv`) ; les voitures de rue restent au hasard | on reçoit ce qu'on a choisi ; et une voiture connue peut être reconnue par la police, ce qui sert l'identité du jeu |
| Voiture du policier | la voiture de service la plus proche dans la cour du commissariat devient la sienne, avec ses clés et le repère DÉPART | avant, il choisissait une voiture et ne la recevait jamais |

## (d) Skills (règle appliquée)

- `ue-networking` : appels serveur seulement depuis un acteur possédé par le joueur ; état répliqué, appels pour les intentions ; argent et réserve au propriétaire seul ; essai en serveur dédié avec retard et pertes.
- `ue-ui-umg-slate` : le mode de saisie est donné par le code qui pose l'écran ; ordre d'affichage explicite ; l'écran est retiré, pas caché.

## (e) Ce qui attend

- Le QG (22 décisions) ; un compte ou de l'argent : Nakama, Steam, serveurs loués, amis.
- La session principale : plus de deux armes en main, apparence du joueur (création du personnage).
- Compétences, receleur et blanchiment, tenues : après le chemin jouable.

## (f) Reprise

Ordre : règles → service → départ équipé → écran → essais → réseau → habillage d'après `Docs/Style/salon_maquette_1511/images_v2/`. État : voir (g).

## (g) État au 19/12, 15 h 45

**Le chemin complet est jouable** : titre → lobby → camp, taille, armes, protection, soins, outils, munitions, voiture → LANCER → ville avec exactement ce choix → retour au lobby avec gains et pertes.

- Six pages : JOUER, ÉQUIPEMENT, RÉSERVE, MARCHÉ (20 articles par page, molette), GARAGE, CARRIÈRE ; plus invitation, menu Échap, bilan. Souris, clavier (A/E, flèches, Entrée, Échap) et manette.
- Habillage : fonds d'après les images validées (`Data/Images`), photos de nos voitures (`Tools/lobby/photos_voitures.py`), icônes du projet détourées (`Tools/lobby/exporter_icones.py`, `icones.py`) dans `Data/Lobby/`. **À inclure dans la version distribuée du jeu** (dossier `Data/`, lu comme les CSV).
- Défauts trouvés aux captures et corrigés : auto-injecteur offert qui revenait en réserve (fabrique d'objets gratuits) ; logo caché par l'onglet ; « CHEF » sur « PAS PRÊT » ; icônes sur fond noir ; joueur né dos à une vitrine, caméra collée à sa tête ; voiture d'une autre couleur que sa photo ; voiture du policier jamais livrée ; texte « Perdue si tu ne sors pas » montré à un policier ; Échap ouvrait le menu pause du pack au lieu du menu du lobby.
- `Tools/Jouer.bat` : même nom de joueur à chaque lancement (`-StableNullID`), sinon l'argent et la réserve repartaient de zéro quand un autre Unreal était ouvert.

### Preuves

- Essais automatiques : `HotPoint.TL1.*` (3), `HotPoint.TL3.*` (2), `HotPoint.T08c.*` (6), `HotPoint.TC1.GarageVille` : 12 verts sur 12.
- Réseau, serveur dédié et 2 joueurs, 100 ms, 1 % de pertes : duo de voleurs (`lobby2`), policier contre voleur (`lobby4`, `lobby5`) dans `Saved/Claude/TJ1/` ; armes, balles, gilet, sac, poche sûre et voiture identiques au choix ; captures regardées.
- Vrai lanceur, joueur seul (`lobby_seul2`) : titre → lobby → partie par de vraies touches ; captures regardées.

### Pas vérifié

- À la main : souris et manette (les essais envoient de vraies touches, pas de vrais clics).
- Équipes de 3 et 4 en réseau ; plus de 2 joueurs en même temps.
- Pertes par une vraie mort ou une vraie arrestation en ville depuis le lobby (la règle est essayée, pas jouée).
- Vraie extraction à la voiture : l'essai la déclenche par le serveur.

## (h) Reprise et suite

- Essais : `.\Tools\lancer_tests.ps1 -Filtre "HotPoint.TL3+HotPoint.TL1"` ; réseau : `.\Tools\joueur\essai_lobby.ps1 -Dossier <nom> [-Police]` ; vrai lanceur : `.\Tools\joueur\controle.ps1 -Script controle_lobby_seul -Dossier <nom> -LigneEnPlus "-Titre"`.
- Commandes d'essai : `HotPoint.Lobby.Demander camp|taille|completer|inviter|repondre|quitter|pret|acheter|prendre|poser|poche|reparer|retour`, `HotPoint.Lobby.Onglet 0..5`.
- Fait le 19/12 au soir (`T11-armes-lobby.md`) : les cinq armes « BIENTÔT » se tiennent, personnage du joueur au lobby et en ville (onglet PERSONNAGE, `HotPoint.Lobby.Onglet 6`), case du fusil cachée sans fusil.
- Attend le QG ou le créateur : 22 décisions du rapport ; Nakama, Steam, serveurs loués (amis, vraie recherche de joueurs).
- Ensuite : compétences, receleur et blanchiment, tenues, sons du lobby.
