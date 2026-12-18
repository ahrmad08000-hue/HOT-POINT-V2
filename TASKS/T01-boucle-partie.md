# T01 — Boucle de partie côté serveur (Claude chef, depuis le 18/12/2026)

> Ordre du créateur (18/12, soir) : « Ta tâche : la boucle de partie côté serveur (extraction, fin de partie à 45:00, bilan, XP et profil serveur, critère de victoire). » Elle passe donc de Codex (mission 3 de `REPARTITION.md`) à Claude ; `REPARTITION.md` et `CODEX-mission-boucle-partie.md` sont corrigés en ce sens. Règles : fiche `PRODUCTION-AAA/01_partie-et-horloge.md` (B6 à B9, (g), (j) n° 7 à 12 et 16) ; GD §1, §19.

Skills utilisés : `ue-networking` (le serveur décide, l'état part au seul joueur concerné, essai 100 ms / 1 % avant « fait ») ; `balance-check` (chaque chiffre comparé à sa cible écrite, sinon « non jugé »).

## 1. Ce qui existe (audit du 18/12, sans rien refaire)

| Partie | État trouvé |
| --- | --- |
| Compteur d'extraction (30 s, cercle 10 m, pause par une force debout qui voit, remise à 3 s, groupe, dépôt, +25 % après 40:00, « Partir ») | écrit et essayé (`UHotPointExtractionPartie`, `HotPoint.TR1.Extraction`) |
| **Qui ouvre les points** | **rien dans le vrai jeu** : `Extraction.csv` `facon` vide = aucun point ouvert ; seule la façon B (passeur) est écrite, éteinte |
| Points sur la carte | 3 sur 9 (Port, Plage, rive nord) |
| Ce que voit le voleur / la police | seulement son propre compteur (canal privé) ; aucune liste des points ouverts, rien à l'écran du nouveau joueur |
| Compteur de victoire (M3), bilan, bouclage, fin 45:00 | écrits (atelier B) ; bilan et écran simple vus le 18/12 (fiche 01 (r)) |
| XP de fin (`UHotPointProgression`) | calculée et envoyée au joueur ; **écrite nulle part** |
| Résultats (`UHotPointResultatsPartie`) | fichier local `Saved/HotPoint/Resultats/*.json` ; **aucun profil ne les lit** (argent sale, XP de carrière perdus d'une partie à l'autre) |

## 2. Décision : quelle extraction allumer

Le créateur veut « s'extraire à tout moment » mais n'a pas choisi comment (fiche 96, question ouverte). GD §19 le dit : « Jusqu'à cette décision, les règles de la section 1 restent la base de travail. » **J'allume donc les départs de la section 1** (10:00, 20:00, 30:00 pendant 2 min, puis continu de 35:00 à 45:00 avec un nouveau tirage toutes les 3 min annoncé 30 s avant), sous le nom de façon `GD1`, sans toucher à A, B, C. Le jour où il répond, `facon` change dans la table et rien d'autre.
- *Abus* : camper un point ouvert 2 min → la rotation et la pause par une force debout l'empêchent (c'est la police qui campe, et elle met le compteur en pause). *Perdant* : le voleur qui rate un départ sait quand vient le suivant (annonce). *Identité* : la sortie se cherche et se défend (*Hunt*, *Tarkov*).

## 3. Ordre de travail (chacun fini, essayé, vu dans le vrai jeu)

1. Départs `GD1` côté serveur + liste des points ouverts envoyée à chacun (voleur : place exacte ; police : le quartier) + écran (direction, distance, barre 30 s) — n° 7 et 8.
2. Profil serveur : argent sale et XP de carrière écrits à la fin, relus au début (n° 11, 16 ; lot 06 n° 7).
3. Écran de fin complet : XP gagnée, niveau, ce qui a été gagné et perdu (06.8, sur l'écran simple du 18/12).
4. Mise en place 20 s (n° 12), fin plus tôt et « Rejouer » (n° 16).

## 4. Note de reprise (à jour à chaque arrêt)

- **18/12** : audit fait, décision `GD1` écrite ; en cours : étape 1.
