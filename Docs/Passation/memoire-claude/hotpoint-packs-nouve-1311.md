---
name: hotpoint-packs-nouve-1311
description: 13/11 — 5 packs du créateur dans D:\Hot Point\Assette\nouve (RPG Engine, 2 kits de tir multijoueur, sons d'armes, civils IA) ; une seule base pour le joueur, étude S16
metadata:
  type: project
---

Le 13/11 au soir, le créateur a déposé 5 packs dans `D:\Hot Point\Assette\nouve`, « prévus pour le multijoueur » : `RPG_Engine_Ultimate_Multiplayer_Framework_5.5` (3,9 Go, « le très complet », un projet entier), `FPSMultiplayerTemplate6-ue-5.7`, `multiplayer-fps-kit--game-dev-pro-5.6`, `Modern_Weapons_Sound_System_-_ALL-IN-ONE_5.5` (avec code C++), `civiliannpcsai-ue-5.6`. Le `.rar` à côté ne s'ouvre pas ([[createur-assets-fournis-integrer]]).

**Why:** il juge notre système de déplacement et d'armes (Narrative Pro + nos armes) « faux » et veut le remplacer par un pack qui a déjà tout.

**How to apply:** consigne §25 de `TASKS/SOUS-SESSIONS-ASSETS-1111.md`. Ne pas empiler les squelettes de jeu : S16 étudie sans Unreal, une seule base pour le joueur, intégration par une option de notre mode de jeu dans `Tools\Jouer.bat` (à côté de `?PionDuPack`) pour comparer avant de retirer Narrative Pro ; sons d'armes à S8 ; civils à S11 quand il relance les civils. Vérifier l'état réel avant de s'y fier : la base choisie sera écrite dans la fiche `TASKS/TS16-systemes-complets.md`.

13/11 (fin de soirée) : étude de S16 → base retenue = `FPSMultiplayerTemplate6` (tir décidé par le serveur), accord du créateur (« Oui, FPS Template »), RPG_Engine en réserve. Ses consignes : « ne continue pas ce système, un asset a été donné » (plus aucun travail sur l'ancien système Narrative, pas même une capture) et « le pack FPS Multiplayer Template 6 possède déjà son son, ne touche pas » : on pose le modèle TEL QUEL, sans retoucher sons, armes ni réglages, et il l'essaie. Le pack de sons d'armes reste en réserve.

14/11 (après-midi) : **décision du QG validée par le créateur, qui remplace ce qui précède : la base du joueur à pied est RPG_Engine** (`ARCHITECTURE.md` §5), copie de `D:\Hot Point\Assette
ouve` ; FPSMultiplayerTemplate6, fps-kit, Narrative Pro pour le joueur, AdvancedShooter et DataDrivenVehicle sont en réserve. Ses mots : « l’asset que je donne doit être corrigé car elle ne fonctionne pas correctement et être améliorée si tu trouves des améliorations ou des bugs » ; ses limites sur les assets restent (pas de provenance, pas de .rar, aucun lien). Socle gelé jusqu’au 21/11, 3 sessions et le chef, consigne `TASKS/CONSIGNE.md`.
