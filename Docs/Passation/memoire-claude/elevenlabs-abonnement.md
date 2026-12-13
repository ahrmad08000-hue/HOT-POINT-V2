---
name: elevenlabs-abonnement
description: "15/11 — abonnement ElevenLabs du créateur connecté (MCP) : formule Starter, ~39 000 crédits par mois ; voix du jeu ; jamais de dépassement"
metadata:
  node_type: memory
  type: reference
  originSessionId: 60f81ebf-ffc9-4c52-9668-65361eff6f31
  modified: 2026-11-15T12:00:19.450Z
---

Le 15/11/2026 vers 13 h, le créateur a écrit : « pour info important j'ai pris un abonnement ElevenLabs, il est connecté ».

- Connexion vérifiée le jour même (outil `account_get_usage` du serveur MCP ElevenLabs) : formule **Starter**, active, **39 274 crédits par mois** (4 099 déjà utilisés), remise à zéro vers le 14/12/2026, dépassement à 0, 10 emplacements de voix libres.
- Outils vus : parole (`creative_generate_speech`), création de voix (`creative_design_voice`, `creative_save_designed_voice`), liste de voix, image, vidéo, transcription. Pas d'outil vu pour les bruitages ou la musique (non vérifié).
- Usage prévu (décision du chef, dite au créateur) : les **voix du jeu** (radio de police, sommations, cris des civils, annonces SWAT et militaires). Les crédits sont peu nombreux : pas d'images ni de vidéos avec, sauf demande.

**Garde-fou (AGENTS.md §7, argent) :** ne jamais provoquer de dépassement payant ; lire `account_get_usage` avant chaque lot ; préparer la liste des phrases dans un fichier avant de générer ; demander au créateur avant un lot qui prendrait plus du quart des crédits du mois. Les sons sont « en réserve » dans `TASKS/CONSIGNE.md` jusqu'à leur étape.

Voir aussi [[createur-parler-peu]], [[outils-graphify-patch]].

## 15/11/2026, 22 h : usage élargi par le créateur

Ses mots : « il faut toujours créer des écrans de chargement, un lanceur de chargement, des belles images en cinématique, des belles voix et musique. Tu peux utiliser par exemple ElevenLabs. » Et plus tôt à la session Maquettes : « tu peux les générer via ElevenLabs ».

Donc l'abonnement sert aussi aux **images** (maquettes, écrans de chargement, images de cinématique : modèle gpt-image-2, environ 185 crédits l'image, toujours le bloc de style de `Docs/Style/salon_maquette_1511/style_reference/PROMPT_STYLE.md`), à la **musique** et aux **voix**. Le garde-fou reste : lire l'usage avant chaque lot, jamais de dépassement, devis (`estimate_only`) avant toute vidéo ou tout lot, demander avant un lot de plus du quart du mois. Dépensé le 15/11 : environ 7 500 crédits (maquette du salon surtout).
