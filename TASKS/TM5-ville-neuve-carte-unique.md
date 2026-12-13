# TM5 — La Ville Neuve, seule carte du jeu ; l'ancienne ville retirée (06/12)

## Demande et décision

Créateur : « la map actuelle est officiellement la Ville Neuve qu'on crée, tout se passe directement dans cette ville neuve ; supprimer l'ancienne ville et alléger le jeu. »

- **Carte officielle** : `/Game/VilleNeuve/L_VilleNeuve`, partout : jeu, éditeur, serveur (`Config/DefaultEngine.ini` : `GameDefaultMap`, `EditorStartupMap`, `ServerDefaultMap`), cuisson (`Config/DefaultGame.ini` : `+MapsToCook`, elle seule ; avant, sans liste, toutes les cartes du projet étaient cuites, packs compris), lanceurs (`Tools/Jouer.bat` y était déjà ; `Tools/reseau/*`, `Tools/personnages/essayer_personnages.ps1`, `Tools/joueur/essai_deux_joueurs.ps1` passés dessus). Les contrôles `Tools/joueur/controle_*.py` l'utilisaient déjà.
- **Ancienne ville** = `/Game/Maps/L_Ville` (City Streets agrandie, 109 Mo) et ce que seule elle utilise.
- **Gardé** : `L_Quartier_Proto` (petit quartier gris, banc d'environ 30 essais automatiques, pas une ville), `Content/Maps/Tests/*`, `Content/PNJ/Tests/*`, la carte de démonstration du pack RPG_Engine (repli de quelques contrôles), les parties du pack City Streets que la Ville Neuve utilise (4,0 Go restent), tous les autres packs, les voitures.

## Preuve que rien d'autre ne s'en sert

1. Fermeture des références sans ouvrir Unreal (méthode de `Tools/nettoyage/references_contenu.py`) depuis Config, Source, Data, Plugins et `Tools/Jouer.bat`, avec puis sans `L_Ville` : 1 120 fichiers ne sont atteints que par elle (L_Ville + 1 088 fichiers de `CityStreets` + 31 acteurs externes de ses cartes de démonstration), 5,9 Go.
2. Registre d'Unreal (par le MCP, éditeur ouvert le 06/12 à 22 h 10) : référents de chacun des 1 089 paquets ; ceux hors de la liste (292, en remontant) sont tous dans le pack City Streets et **aucun** n'est atteint par le jeu (`Saved/Claude/TM5/referents_hors_liste.json`). Référents de `L_Ville` : seulement les plans de cinématique du pack (Shot_02 à 48), eux-mêmes inutilisés.

## Ce qui est retiré

- Suivi par Git (`git rm`, récupérable dans l'historique) : `Content/Maps/L_Ville.umap` ; essais et outils qui n'existaient que pour elle : `HotPoint.TM1.Ville`, `HotPoint.Atelier.VilleActeursExternes`, `HotPoint.Atelier.ReleveParis`, l'outil de navigation de Paris, `HotPoint.T02z.Ville`, `HotPoint.T02p.Ville`, `HotPoint.T02p.Poursuite`, `HotPoint.T02p.Choc` (fichiers `Carte/HotPointCarteOutils.cpp`, `Carte/HotPointVilleTest.cpp`, `Tests/HotPointReleveVille.cpp`, `Tests/HotPointOutilNavigationParis.cpp`, sections de `HotPointT02zTest.cpp` et `HotPointT02pTest.cpp`) ; le tour de l'ancienne ville (`Vehicles/Voiture/HotPointTourVille.inl`, `Tools/paris/choisir_tour.py`) ; `Tools/Essayer_poursuite.bat`.
- Non suivi (pack City Streets) : **déplacé**, rien d'effacé, vers `D:\Hot Point\HorsProjet\quarantaine_0612_ancienne_ville\` (liste : `LISTE.md` dedans ; pour remettre : recopier à la racine du projet). Effacement seulement sur le « GO » écrit du créateur.
- **Déplacés plutôt que retirés** : `HotPoint.T02q.Vues` (caméras du pack) et `HotPoint.T02s.Presentation` (solo) tournent sur un sol plat créé par l'essai, le tour d'essai en lieu libre (nouveau `UHotPointTourEssai::ForcerLieuPourEssai`).
- Laissé tel quel : la grille des rues de l'ancienne ville dans le code des IA d'essai (`Vehicles/Poursuite/HotPointRuesVille.*`, essai sans carte `HotPoint.T02p.Rues`) ; une conduite d'IA dans la Ville Neuve demandera sa propre grille.

## Mesure

| | Avant | Après |
|---|---|---|
| `Content/` | 32 765 fichiers, 48,67 Gio | 31 645 fichiers, 43,17 Gio (−5,5 Gio, −1 120 fichiers) |
| Cartes cuites par un empaquetage sans liste | toutes (38 `.umap`) | 1 (Ville Neuve) |

## Essais (06/12, après compilation verte)

- Verts : `T02q.Vues` et `T02s.Presentation` (Solo, Hôte, Dédié) sur le sol plat ; `T02q.Effets` ; `T02p` (Tables, Logique ×8, Rues, Plat 60 et 144, Reseau) ; `T02z.Plat.60` (et PluginTelQuel) ; `TM2.Ville` (Ville Neuve) ; `T01.CarteQuartierProto` (`Saved/Claude/TM5/essais1..3`).
- `T02p.Plat.30` : rouge une fois (civil percuté, écart 78 cm pour 60), vert à la relance : instable, sans lien avec la carte (sol plat de l'essai).
- `TM3.Casse.Ville` rouge : types BLOC et ARBRE_PEUPLIER absents de la carte ; déjà « casse ROUGE » depuis la carte de S9 (commits 35e0672b4, 064ed4b61) ; aucun fichier de la quarantaine n'est cassable. À reprendre par la carte.
- `S13` (photos de l'armurerie) plante sans rendu (`-NullRHI`, lecture d'une image) : essai à lancer avec écran ; non lié.
- `Tools\Jouer.bat` : le jeu démarre dans la Ville Neuve (journal : `LoadMap: /Game/VilleNeuve/L_VilleNeuve`), joueur à pied devant une boutique ; capture regardée : `Saved/Claude/TM5/jouer_ville_neuve_2.png`. Aucune référence manquante vers City Streets dans le journal du jeu.
- Pas mesuré : le temps de chargement (rien de la Ville Neuve n'a changé) ni un empaquetage complet.
