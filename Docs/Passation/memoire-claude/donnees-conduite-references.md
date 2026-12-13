---
name: donnees-conduite-references
description: Données publiques de conduite lues le 18/10 (Forza Horizon 4, GT7, Assetto Corsa, FM7) et leurs chiffres repères, pour régler T02e sans rien de Rockstar
metadata:
  type: reference
---

Le créateur a conseillé (18/10) de « collecter des données via Hugging Face ». Sources lues (rien repris dans le projet,
listées dans `Docs/Licences/LISTE.md`) :
- **Forza Horizon 4** « Data Out » 60 Hz : https://github.com/geeooff/forza-data-web (dossier `Samples`, Apache-2.0).
  Paquet de 324 octets précédé de int64 + int32 ; Steer s8 @320 (/127), Speed @256 (m/s), AngularVelocityY @48 (rad/s),
  AccelerationX @20, Roll @64. Volant tout-ou-rien comme un clavier. Repères : lacet à 50 % en 0,22 s, 90 % en 0,39 s ;
  plein braquage 28,6°/s 1,50 g à 110 km/h, 22,1°/s 1,43 g à 150, 15,4°/s 1,18 g à 170 ; roulis ~1,6°/g ; glisse ~3°.
- GT7 (huggingface.co/datasets/rpqueiroz/gt7-trial-mountain-962c, CC-BY-4.0), AssettoCorsaGym
  (huggingface.co/datasets/dasgringuen/assettoCorsaGym, CC-BY-4.0, ne jamais ouvrir les .pkl), FM7
  (github.com/austinbaccus/forza-map-visualization, MIT, 9 Hz) : roulis 0,5 à 2°/g, retard volant → lacet 0,16 à 0,27 s.
- Caméra : aucune donnée publique ; principe Gran Turismo 4 (silentsblog.com, 2022) : ressort raide, écart plafonné.
- Exclu : tout ce qui vient de GTA V. Kaggle demande un compte (interdit sans « oui » du créateur).

Lié : [[createur-verdict-conduite-style]], [[createur-preferences]]
