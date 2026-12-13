# Carte : événements, rampes, ruelles, objectif 18,5/20 (proposition du 11/11)

Demande du créateur : événements tous les X temps, rampes de cascade, ruelles pour échapper, grands espaces, lumière/ombre/texture au maximum. Repères : *ROB RUN* et *GTA V*.

## Événements (partie de 40 min)

Déjà décidés : départs d'extraction 10:00 / 20:00 / 30:00, yacht vers 18:00, sirène 35:00, SWAT 40:00, militaires 44:00 (`GAME_DESIGN.md` §1).
Proposés en plus (une alerte à tous, un but clair, un risque) :

| Quand (hypothèse) | Événement | Pour qui | Idée prise à |
| --- | --- | --- | --- |
| 6:00 et 26:00 | **Fourgon blindé** sur un trajet fixe ; on l'arrête en travers de la route | Voleurs, la police intercepte | *GTA Online* |
| 14:00 | **Largage de caisse** (fumée visible de loin) : objet rare, tout le monde le voit | Tous | *Warzone / DMZ* |
| 22:00 | **Coupure de courant** dans un quartier 2 min : caméras éteintes, nuit noire | Voleurs | *Payday 2* |
| 28:00 | **Rafle** : la police IA fouille un quartier, les cachettes y sont plus risquées | Voleurs | *GTA V* |
| 32:00 | **Marché noir mobile** : un fourgon vend 3 objets 2 min | Voleurs | *Tarkov* |

Règle de rythme : jamais deux événements en même temps sur le même quartier ; le serveur décide l'ordre et le lieu. À mesurer : les joueurs se plaignent-ils d'être « tirés » vers l'événement ?

## Rampes de cascade et ruelles

- **4 rampes au moins** à des points de poursuite : saut d'un quai à l'autre au-dessus d'un canal, sortie d'un parking à étages, trou d'un chantier, pont levant. Chaque rampe a un **itinéraire sans saut** à côté. Les policiers IA **ne sautent pas** (navigation) ; un policier humain peut.
- **Ruelles à pied** (passages de 1,2 à 2 m, escaliers, cours traversantes) et **passages-garage** étroits où seules les petites voitures passent : la police en grosse voiture ne suit pas. Un bandit qui les connaît s'échappe (comme *ROB RUN*).
- **Grands espaces** : places, boulevards très larges, parc, port. Des zones où l'on voit loin et où l'on roule à fond (comme *GTA V*).

## Passer la carte à 18,5/20

Liste de contrôle, une ligne par axe, à noter sur 20 par le créateur :
- **Lumière** : heure dorée, jour/nuit, lampadaires, vitrines allumées (déjà : `HotPointCiel`) ; ombres douces, pas de zones plates.
- **Textures** : matériaux haute qualité, variations de salissure, routes et trottoirs avec détails.
- **Remplissage** : aucun espace vide ; chaque bâtiment a une fonction et un intérieur (§17).
- **Lisibilité en poursuite** : repères visibles de loin, routes larges, aucune impasse.
- **Outils** : tous ceux du PC (Unreal, Blender par MCP, TRELLIS.2 pour les modèles, bibliothèque Patch pour les matériaux et HDRI : `Docs/Recherche/Patch-gg.md`).

Rien n'est commencé : la session de la carte note chaque axe, apprend la méthode avant de créer, puis demande les assets manquants avec trois choix chacun et une note sur 20.
