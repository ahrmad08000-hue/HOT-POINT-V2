> **ANNULÉE le 18/12 (soir)** : le créateur a confié la boucle de partie à Claude (`TASKS/T01-boucle-partie.md`). Ne pas lancer.

# Mission de Codex : la boucle de partie, de l'extraction au retour au salon (`01.7` à `01.16`, `05.6`, `06.7`, `06.8`)

> Confiée le 18/12/2026, à la demande du créateur : une seule grosse tâche pour Codex (son quota est court), qu'il mène **de bout en bout** ; Claude ne la refait ni ne la contrôle. **À lancer quand la mission supérette (`CODEX-mission-superette.md`) est rendue** : une mission à la fois. Cette fiche ne crée aucune règle : elle cite celles qui existent.

## 1. Le but

Une partie qui va **jusqu'au bout**, à 2 PC (serveur dédié), où le serveur décide de tout :

1. **Extraire** (`01.7`, `01.8`) : fenêtres, 3 points tirés, 30 s sur le point, pause si une force de l'ordre est debout dans le cercle, dépôt du butin au profil (argent sale), convoi et +25 % après 40:00.
2. **Être éliminé** (`01.10`) : Regarder ou Salon, spectateur de son camp.
3. **Finir et gagner** (`01.11`) : compteur de victoire (100 % du butin des arrêtés, 50 % du sac d'un mort ramassé par un policier), +20 % d'XP au camp gagnant, bilan envoyé. La version simple faite le 18/12 (`01.9`, fiche 01 (r)) se **complète**, elle ne se refait pas.
4. **Pertes et retours de fin de partie** (`05.6`), écrits au profil.
5. **XP, niveaux et points calculés par le serveur** (`06.7`) et **écrans de fin** (`06.8` : titre, compteur des camps, vies, butin ou arrestations, revenu et perdu par vie, XP, retour au salon).
6. **Mise en place de 20 s** (`01.12`) : gel, liste des 3 recherchés présents.
7. **Fin plus tôt, résultats envoyés, serveur remis à neuf, « Rejouer »** (`01.16`).

**À la fin** : le créateur lance `Tools\Jouer.bat`, joue une partie, extrait ou se fait arrêter, voit qui gagne et pourquoi, voit son XP monter, revient au salon et peut rejouer. Il note (fiche 01, n° 8, 9, 11, 16 : questions de la colonne de droite).

**Ce qui existe déjà : le vérifier d'abord, ne pas le refaire.** Extraction : `Source/HotPoint/Partie/HotPointExtractionPartie.*`, `HotPointPasseurExtraction.*`, table `Data/Partie/Extraction.csv`, essai `HotPoint.TR1.Extraction` (5 essais verts le 16/11). Fin : `HotPointFinPartie.*`, `HotPointResultatsPartie.*`, `HotPointCompteurPartie.*`. Dire dans la fiche ce qui marche déjà dans le vrai jeu et ce qui manque.

**Hors mission** : l'extraction « à tout moment » (option B, l'appel au passeur) : le créateur n'a pas choisi (fiche 96), **ne pas l'allumer** ; `05.4`, `07.13`, `07.14`, `08.3`, `08.9`, `08.13`, `08.14` (Claude) ; la supérette (autre mission) ; la conduite (gelée à 20/20) ; le tir.

## 2. Les règles (à lire, dans cet ordre)

- `TASKS/PRODUCTION-AAA/01_partie-et-horloge.md` : (b) règles, (f) données, (g) le serveur décide, (i) essais, (j) n° 7 à 12 et 16, (r) l'état au 18/12.
- `TASKS/PRODUCTION-AAA/06_progression-salon.md` (j) n° 7 et 8 ; `05_voleur-economie.md` (j) n° 6 ; `96_EXTRACTION-A-TOUT-MOMENT.md` (pour savoir ce qui reste éteint).
- `GAME_DESIGN.md` : **140 Ko, ne pas le lire en entier** ; `grep -n "^## " GAME_DESIGN.md`, puis seulement l'extraction, la fin de partie, la progression.

## 3. Comment travailler

Même méthode que `TASKS/CODEX-mission-superette.md` §4 (lire d'abord `CLAUDE.md`, `AGENTS.md`, `TASKS/CONSIGNE.md`, haut de `TASKS/_JOURNAL.md` ; file d'Unreal dans `D:\Hot Point\HorsProjet\FILE-UNREAL.md` ; assets du créateur ; serveur qui décide ; essai réseau obligatoire ; en-têtes 5.9 ; décisions d'après de vrais jeux, écrites avec leur raison). Différences :

- **Branche** : la branche commune `agent/claude/TM3-ville-neuve` (décision du créateur du 18/12). Ta copie de travail reste la tienne (jamais `D:\Hot Point\HotPoint`) ; `git pull --rebase` avant chaque tâche, petits commits en français, `git push origin HEAD:agent/claude/TM3-ville-neuve` ; jamais `main`, jamais `push --force`.
- **Essais** : au moins `HotPoint.TR1.Extraction`, `HotPoint.TR1.Fin`, `HotPoint.TR1.Partie`, `HotPoint.L02`, `HotPoint.T07a`, `HotPoint.JoueurPack` verts à la fin, et tes nouveaux essais.
- **Réseau** : `Tools/joueur/essai_serveur_dedie.ps1 -Retard 100 -Pertes 1` avec un **port différent** de celui de Claude (17777) et de la mission supérette (17778) ; déroulés numérotés **70 et suivants**.
- **Quota** : à chaque arrêt, écrire dans la fiche 01, section **(s) Boucle de partie (Codex)**, une « Note de reprise » : fait, preuve, prochaine chose, ce qui n'est pas vérifié. Le prochain démarrage reprend là.

## 4. À rendre

1. La boucle jouable dans `L_VilleNeuve`, poussée sur la branche commune.
2. Fiche 01, section **(s)** : méthode, décisions et leur raison, ce qui est fait, essais (noms, résultats), captures (chemin), ce qui n'est pas vérifié ; fiche 06 : une ligne qui renvoie à (s).
3. `TASKS/CODEX-compte-rendu-boucle-partie.md` (5 à 10 lignes : branche, dernier commit, essais, ce que le créateur doit essayer).

## 5. Qui touche quoi

- **Codex** : `Source/HotPoint/Partie/` (sauf ce que Claude y a fini le 18/12 : on le complète), `Data/Partie/`, `Data/Experience.csv`, le code d'XP et de profil, les écrans de fin (`RemplirEcranFin` : blocs à lui).
- **Claude** : `Source/HotPoint/Salon/`, `Source/HotPoint/Equipement/`, `Data/Salon.csv`, `Data/SoinsDepart.csv` (`05.4`, `07.14`), voitures de police, mini-carte, feu.
- **Fichiers partagés** (`HotPointJoueurPack.cpp`, `HotPointInterfaceJeu.cpp`, `essai_serveur_dedie.ps1`) : n'y ajouter que des blocs à toi, sous une section commentée « 01.7 à 01.16 ».
