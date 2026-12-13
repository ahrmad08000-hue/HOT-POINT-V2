// Tests de la lecture des documents du tableau de bord (T00d).
// Lancer : node --test "Tools/tableau/tests/*.test.js"
'use strict';
process.env.TZ = 'Europe/Paris';   // les jours sont ceux du calendrier local : à fixer avant tout calcul de date
const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const A = require(path.join(__dirname, '..', 'analyse.js'));

test('decoderBase64 rend le texte UTF-8 avec ses accents', () => {
  const b64 = Buffer.from('Tâche à faire — ✅', 'utf8').toString('base64');
  assert.equal(A.decoderBase64(b64), 'Tâche à faire — ✅');
  assert.equal(A.decoderBase64(null), '');
});

test('normaliser et nettoyer retirent les marques Markdown', () => {
  assert.equal(A.normaliser('  Terminée  **côté code** `x`  '), 'terminee cote code x');
  assert.equal(A.nettoyer('**Fusion** de `main` : [le lien](https://x.y/z) — fin'), 'Fusion de main : le lien — fin');
});

test('extraireIds trouve les numéros de tâche dans l\'ordre, sans doublon', () => {
  assert.deepEqual(A.extraireIds('T02e-r + T02f-r'), ['T02e-r', 'T02f-r']);
  assert.deepEqual(A.extraireIds('T01, T01b, T02'), ['T01', 'T01b', 'T02']);
  assert.deepEqual(A.extraireIds('agent/collab/T07b-policier'), ['T07b']);
  assert.deepEqual(A.extraireIds('TM1-fin'), ['TM1-fin']);
  assert.deepEqual(A.extraireIds('T02g1'), ['T02g1']);
  assert.deepEqual(A.extraireIds('coupée en **TM1a** et **TM1b**, puis TM1a'), ['TM1a', 'TM1b']);
  assert.deepEqual(A.extraireIds('rien ici, ni HTTP2 ni Tâche'), []);
});

test('lireTableau lit le premier tableau, sans couper le code entre accents graves', () => {
  const md = 'Texte\n\n| Champ | Valeur |\n| --- | --- |\n| Statut | **à faire** |\n| Commande | `a | b` |\n\nFin';
  assert.deepEqual(A.lireTableau(md), [
    { Champ: 'Statut', Valeur: '**à faire**' },
    { Champ: 'Commande', Valeur: '`a | b`' },
  ]);
  assert.deepEqual(A.lireTableau('pas de tableau'), []);
});

test('classerTexte garde le premier mot d\'état, et une tâche faite avec réserve est à valider', () => {
  assert.equal(A.classerTexte('**terminée côté code (19/10)** : `Build.bat` code 0, 4 tests T05a verts ; à relire par le QG à l\'ARRÊT J1'), 'a_valider');
  assert.equal(A.classerTexte('à faire (validée par le créateur le 19/10)'), 'a_faire');
  assert.equal(A.classerTexte('validée (QG, 18/10) ; **en pause (18/10)** : la copie du pack'), 'a_faire');
  assert.equal(A.classerTexte('en cours depuis le 19/10'), 'en_cours');
  assert.equal(A.classerTexte('terminée (19/10)'), 'fait');
  assert.equal(A.classerTexte('bloquée : compilation'), 'pause');
  assert.equal(A.classerTexte('à relire'), 'a_valider');
  assert.equal(A.classerTexte('rien'), null);
  assert.equal(A.classerTexte('parfaite'), null);
});

test('aDesReserves repère ce qui reste à valider', () => {
  assert.equal(A.aDesReserves('À pied (essai à la main du créateur en attente, non bloquant)'), true);
  assert.equal(A.aDesReserves('terminée sauf ressenti'), true);
  assert.equal(A.aDesReserves('Carte grise, voiture Chaos'), false);
});

const PLAN = `# POINT CHAUD — Plan de construction

## 1. Les étapes du projet (estimations)

| Étape | Contenu | Quand |
| --- | --- | --- |
| **Prototype** (jalons J0 à J4, §5) | 500 m, 3 bâtiments | Mois 1 à 6 |
| **Version 1, test public** | Centre-ville | Vers 9 mois |

## 2. Où on en est (19/10)

- **Faits** : T01, T02.
- **Carte** : le pack doit encore être ajouté.

## 5. Les tâches

Chaque tâche a sa **fiche**.

### Déjà faits

| N° | Tâche |
| --- | --- |
| T01, T01b, T02 | ✅ Carte grise, voiture Chaos |
| T02c | ✅ À pied (essai à la main du créateur en attente, non bloquant) |
| T02b, T02d, TS1 | ❌ Échecs au ressenti |

### J0 — Mise en route (semaine 1)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T00b | **Le projet tourne chez Ibrahim** : \`git lfs pull\` | I | — | S |
| TM1 | **Carte du jeu depuis le pack City Core - Paris** (fiche du QG), coupée en **TM1a** (mesurer) et **TM1b** (cité) | A | pack Fab dans le projet | M + M |

### J1 — La boucle grise à 2 (semaines 2 à 5)

Sur \`L_Quartier_Proto\`, en gris.

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T07a | **Policier IA : arrive, cherche, repère** : machine à états | I | T07n, T04 | M |

**ARRÊT J1 (bloquant)** : les deux frères jouent 30 minutes.

### J2 — La boucle complète : voitures et armes (semaines 6 à 12)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T02i | **Sirène, klaxon** (fiche du QG) | I (code), A (essai) | T02g1 | M |
| T10a | **Mesures de partie** | A | T09a | S |

### J3 — Style, contenu, sensations (chez Ahrmad, jusqu'à la semaine 24 environ)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| TM2 | **Circulation civile et piétons** (fiche du QG) | A | TM1 | L → à couper |
| T02e-r + T02f-r | **Reprise de la conduite et du son** | A | ARRÊT J1, TM1a | séances |

### J4 — Test entre amis (semaines 24 à 28)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T10 | **Test complet entre amis** : liste de contrôle, mesures de T10a | les deux | J2, J3 | M |

### J5 — Vers Steam (version 1)

Découpé seulement après J4.

## 6. Points d'attention

- Rien.
`;

test('lirePlan lit les étapes et « où on en est »', () => {
  const plan = A.lirePlan(PLAN);
  assert.deepEqual(plan.etapes, [
    { etape: 'Prototype (jalons J0 à J4, §5)', contenu: '500 m, 3 bâtiments', quand: 'Mois 1 à 6' },
    { etape: 'Version 1, test public', contenu: 'Centre-ville', quand: 'Vers 9 mois' },
  ]);
  assert.deepEqual(plan.ouEnEst, ['Faits : T01, T02.', 'Carte : le pack doit encore être ajouté.']);
});

test('lirePlan lit « Déjà faits » : un point par numéro, ✅ ou ❌', () => {
  const [a, b, c] = A.lirePlan(PLAN).dejaFaits;
  assert.deepEqual(a.ids, ['T01', 'T01b', 'T02']);
  assert.equal(a.points, 3);
  assert.equal(a.marque, '✅');
  assert.equal(a.titre, 'Carte grise, voiture Chaos');
  assert.equal(b.titre, 'À pied');
  assert.equal(b.description, 'À pied (essai à la main du créateur en attente, non bloquant)');
  assert.equal(c.marque, '❌');
  assert.equal(c.jalon, 'avant');
});

test('lirePlan lit les jalons, leurs tâches, leurs points et leurs arrêts', () => {
  const plan = A.lirePlan(PLAN);
  assert.deepEqual(plan.jalons.map((j) => j.code), ['J0', 'J1', 'J2', 'J3', 'J4']);
  const [j0, j1, j2, j3, j4] = plan.jalons;
  assert.equal(j0.titre, 'Mise en route');
  assert.equal(j0.periode, 'semaine 1');
  const [t00b, tm1] = j0.taches;
  assert.equal(t00b.points, 1);
  assert.deepEqual(t00b.personnes, ['Ibrahim']);
  assert.equal(tm1.titre, 'Carte du jeu depuis le pack City Core - Paris');
  assert.equal(tm1.points, 4);
  assert.deepEqual(tm1.morceaux, ['TM1a', 'TM1b']);
  assert.deepEqual(tm1.personnes, ['Ahrmad']);
  assert.equal(tm1.dependDe, 'pack Fab dans le projet');
  assert.equal(tm1.jalon, 'J0');
  assert.equal(j1.periode, 'semaines 2 à 5');
  assert.deepEqual(j1.arrets, ['ARRÊT J1 (bloquant) : les deux frères jouent 30 minutes.']);
  assert.equal(j1.taches[0].points, 2);
  assert.deepEqual(j2.taches[0].personnes, ['Ibrahim']);
  assert.equal(j3.titre, 'Style, contenu, sensations');
  assert.equal(j3.periode, 'chez Ahrmad, jusqu\'à la semaine 24 environ');
  const [tm2, reprise] = j3.taches;
  assert.equal(tm2.points, 3);
  assert.deepEqual(tm2.morceaux, []);
  assert.equal(reprise.cle, 'T02e-r + T02f-r');
  assert.deepEqual(reprise.ids, ['T02e-r', 'T02f-r']);
  assert.equal(reprise.points, 2);
  assert.deepEqual(j4.taches[0].personnes, ['Ahrmad', 'Ibrahim']);
});

test('lirePlan : un numéro qui a sa propre ligne dans le plan n\'est pas un morceau', () => {
  const t10 = A.lirePlan(PLAN).jalons[4].taches[0];
  assert.equal(t10.cle, 'T10');
  assert.deepEqual(t10.morceaux, []);
});

test('lirePlan refuse un plan sans section des tâches', () => {
  assert.throws(() => A.lirePlan('# Rien\n\n## 1. Autre chose\n'), /5\. Les tâches/);
});

const JOURNAL_IBRAHIM = `# Journal de l'ordinateur d'Ibrahim — POINT CHAUD

## Tâche en cours

- Prochaine tâche de cet ordinateur : **T07b — policier IA : poursuit et arrête** (\`_ENCHAINEMENT.md\` §2). Elle dépend de **T08a**.
- T05a et T07a terminées côté code le 19/10.

## En attente du créateur ou du QG

| Date | Bloquant ? | Question | Réponse |
| --- | --- | --- | --- |
| 19/10 (T00b) | non | Faut-il verrouiller \`DT_Joueur\` ? | |
| 19/10 (T05a) | **oui** | Hypothèses 1 à 8 | **Répondu le 20/10** : oui |

## Tâches terminées

| Date | Tâche | Commit(s) | Preuves | Durée | Modèle | Écarts / hypothèses |
| --- | --- | --- | --- | --- | --- | --- |
| 19/10 | T07a (policier IA : arrive, cherche, repère) | branche | tests verts | ≈ 2 h 30 | Fable 5.1 | rien |
| 16/10 | T02c (code ; essai à la main à faire) | voir \`git log\` | 57 tests | ≈ 3 h | Sonnet | — |

## Comptes rendus d'arrêt

\`\`\`
## Ceci n'est pas un titre
\`\`\`
`;

test('lireJournal : la prochaine tâche, les tâches terminées, les questions ouvertes', () => {
  const j = A.lireJournal(JOURNAL_IBRAHIM, 'TASKS/_JOURNAL_COLLAB.md');
  assert.equal(j.poste, 'Ibrahim');
  assert.equal(j.enCours.etat, 'prochaine');
  assert.deepEqual(j.enCours.ids, ['T07b']);
  assert.equal(j.enCours.titre, 'T07b — policier IA : poursuit et arrête');
  assert.deepEqual(j.terminees.map((t) => [t.ids, t.date, t.reserves]), [
    [['T07a'], '19/10', false],
    [['T02c'], '16/10', true],
  ]);
  assert.deepEqual(j.attentes.map((a) => [a.quand, a.bloquant, a.question, a.ouverte]), [
    ['19/10 (T00b)', false, 'Faut-il verrouiller DT_Joueur ?', true],
    ['19/10 (T05a)', true, 'Hypothèses 1 à 8', false],
  ]);
});

test('lireJournal : une tâche faite à essayer est à valider ; une réponse entre parenthèses reste ouverte', () => {
  const md = `## Tâche en cours

- **19/10 (soir, 19 h 30) : TM1a — Paris devient la carte du jeu (\`L_Ville\`). Faite côté carte, à essayer par le créateur.** \`ParisCity_Editable\` **déplacée**.
- (ancien) Tâche : **TM1 — carte**. Statut : ARRÊT BLOQUANT.

## En attente du créateur

| Arrêt | Bloquant ? | Question | Réponse |
| --- | --- | --- | --- |
| Essai à la main de T02c (16/10) | non | À pied : les chiffres te conviennent ? | (à essayer avec \`Tools\\Jouer_solo.bat\` ; réponse attendue sans bloquer) |
`;
  const j = A.lireJournal(md, 'TASKS/_JOURNAL_CARTE.md');
  assert.equal(j.poste, 'Ahrmad — carte');
  assert.equal(j.enCours.etat, 'a_valider');
  assert.deepEqual(j.enCours.ids, ['TM1a']);
  assert.equal(j.attentes[0].ouverte, true);
  assert.deepEqual(j.terminees, []);
});

test('lireJournal : une tâche nommée sans mot d\'état est en cours', () => {
  const md = '## Tâche en cours\n\n- Tâche : **T02e + T02f — voiture de référence (conduite + son) façon GTA V** (fiches du QG). **Statut : REPRISE (18/10)**.\n';
  const j = A.lireJournal(md, 'TASKS/_JOURNAL.md');
  assert.equal(j.poste, 'Ahrmad — conduite');
  assert.equal(j.enCours.etat, 'en_cours');
  assert.deepEqual(j.enCours.ids, ['T02e', 'T02f']);
});

test('lireJournal : un titre qui dit « en cours » reste en cours, même avec « faits » avant', () => {
  const md = '## Tâche en cours\n\n- Tâche : **T05b — pistolet : tir et recul faits, munitions en cours**. Plan dans la fiche.\n';
  assert.equal(A.lireJournal(md, 'TASKS/_JOURNAL_COLLAB.md').enCours.etat, 'en_cours');
});

test('lireJournal : un journal inconnu et vide', () => {
  const j = A.lireJournal('# Rien\n', 'TASKS/_JOURNAL_SON.md');
  assert.equal(j.poste, 'Journal SON');
  assert.equal(j.enCours, null);
  assert.deepEqual(j.terminees, []);
  assert.deepEqual(j.attentes, []);
  assert.deepEqual(j.manque, ['Tâche en cours', 'Tâches terminées']);
  assert.deepEqual(A.lireJournal(JOURNAL_IBRAHIM, 'TASKS/_JOURNAL_COLLAB.md').manque, []);
});

test('lireFiche lit le statut, en tableau ou en citation', () => {
  const t02g = A.lireFiche('# T02g — Dix voitures\n\n| Champ | Valeur |\n| --- | --- |\n| Statut | à faire, après l\'ARRÊT 1A |\n', 'TASKS/T02g-dix-voitures.md');
  assert.deepEqual(t02g, { chemin: 'TASKS/T02g-dix-voitures.md', id: 'T02g', statut: 'à faire, après l\'ARRÊT 1A', etat: 'a_faire', criteres: null, titre: 'Dix voitures', agent: null });
  const t02 = A.lireFiche('# T02 — Voiture en réseau\n\n> Statut : **terminée** (15/10/2026) : verdict continuer.\n', 'TASKS/T02-voiture-reseau.md');
  assert.equal(t02.id, 'T02');
  assert.equal(t02.statut, 'terminée (15/10/2026) : verdict continuer.');
  assert.equal(t02.etat, 'fait');
  const vide = A.lireFiche('# Modèle\n', 'TASKS/_MODELE_TACHE.md');
  assert.equal(vide.id, null);
  assert.equal(vide.statut, null);
  assert.equal(vide.etat, null);
});

test('lireFiche lit les numéros terminés par -r ou -fin', () => {
  assert.equal(A.lireFiche('| Statut | terminée |', 'TASKS/TM1-fin-ville.md').id, 'TM1-fin');
  assert.equal(A.lireFiche('| Statut | en cours |', 'TASKS/T02e-r-reprise.md').id, 'T02e-r');
  assert.equal(A.lireFiche('| Statut | à faire |', 'TASKS/T02g-dix-voitures.md').id, 'T02g');
});

test('lireFiche trouve « Statut : » au milieu d\'une ligne de citation', () => {
  const f = A.lireFiche('# T02d — Conduite\n\n> Fiche écrite par le QG le 16/10/2026. Statut : **à relire — conduite REFUSÉE** ; code complet.\n', 'TASKS/T02d-conduite.md');
  assert.equal(f.statut, 'à relire — conduite REFUSÉE ; code complet.');
  assert.equal(f.etat, 'a_valider');
});

test('lireCriteres compte les cases de « Terminé quand » ou « Critères de fin », pas les autres', () => {
  const md = '## Plan\n\n- [x] étape hors liste\n\n## Terminé quand\n\n- [x] Build\n- [X] Tests\n- [ ] Essai du créateur\n  - [ ] sous-case\n\n## Rapport\n\n- [ ] autre\n';
  assert.deepEqual(A.lireCriteres(md), { coches: 2, total: 4 });
  assert.deepEqual(A.lireCriteres('## Critères de fin (tous obligatoires)\n\n- [ ] a\n- [x] b\n'), { coches: 1, total: 2 });
  assert.equal(A.lireCriteres('## Objectif\n\nRien.\n'), null);
  assert.equal(A.lireCriteres('## Terminé quand\n\nQuand c\'est fini.\n'), null);
});

test('lireCriteres : fins de ligne Windows, code et faux amis ne comptent pas, lireFiche range le résultat', () => {
  assert.deepEqual(A.lireCriteres('## Terminé quand\r\n\r\n- [x] a\r\n- [ ] b\r\n'), { coches: 1, total: 2 });
  // un exemple entre ``` n'est pas une liste ; « [x](lien) », « [] » ou « [x]texte » ne sont pas des cases
  const md = '## Terminé quand\n\n```\n- [ ] exemple de case\n```\n- [x] vraie case\n- [x](https://exemple.fr) lien\n- [] vide\n- [x]collé\n';
  assert.deepEqual(A.lireCriteres(md), { coches: 1, total: 1 });
  assert.deepEqual(A.lireFiche('| Statut | en cours |\n\n## Terminé quand\n\n- [x] a\n- [ ] b\n', 'TASKS/T05a-sante.md').criteres, { coches: 1, total: 2 });
});

test('lireJournal : seuls les numéros avant le tiret du titre comptent, pas une dépendance', () => {
  const dependance = '## Tâche en cours\n\n- Tâche : **T09a — jouer à 2 (attend T08a)**.\n';
  assert.deepEqual(A.lireJournal(dependance, 'TASKS/_JOURNAL_COLLAB.md').enCours.ids, ['T09a']);
  const sansTiret = '## Tâche en cours\n\n- **Tâche T05b en cours, après T05a**.\n';
  assert.deepEqual(A.lireJournal(sansTiret, 'TASKS/_JOURNAL_COLLAB.md').enCours.ids, ['T05b']);
});

test('lireDateJour : jj/mm au jour local, année des données ou la précédente', () => {
  const ref = Date.parse('2026-10-20T08:00:00+02:00') / 1000;
  assert.equal(A.lireDateJour('19/10', ref), Date.parse('2026-10-19T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('18/10 (soir)', ref), Date.parse('2026-10-18T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('21/10', ref), Date.parse('2026-10-21T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('28/12', ref), Date.parse('2025-12-28T00:00:00+01:00') / 1000);
  assert.equal(A.lireDateJour('Arrêt 1', ref), null);
});

test('lireDateJour : la première date du texte, jusqu\'à 31 jours après les données elle est de cette année, au-delà de l\'an dernier, une date impossible n\'en est pas une', () => {
  const ref = Date.parse('2026-10-20T08:00:00+02:00') / 1000;
  assert.equal(A.lireDateJour('19/10 (soir, 19 h 30) puis 20/10', ref), Date.parse('2026-10-19T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('5/1', ref), Date.parse('2026-01-05T00:00:00+01:00') / 1000);
  // Une faute de frappe un peu dans l'avenir reste de cette année (la courbe la compte au jour des données)
  assert.equal(A.lireDateJour('22/10', ref), Date.parse('2026-10-22T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('20/11', ref), Date.parse('2026-11-20T00:00:00+01:00') / 1000);   // 31 jours après
  assert.equal(A.lireDateJour('21/11', ref), Date.parse('2025-11-21T00:00:00+01:00') / 1000);   // 32 jours après
  assert.equal(A.lireDateJour('15/10/2026', ref), Date.parse('2026-10-15T00:00:00+02:00') / 1000);
  assert.equal(A.lireDateJour('31/02', ref), null);
  assert.equal(A.lireDateJour('12/13', ref), null);
  assert.equal(A.lireDateJour('', ref), null);
  assert.equal(A.lireDateJour(undefined, ref), null);
  // Les données du 03/01/2027 : le 28/12 est de 2026, le 02/01 de 2027.
  const nouvelAn = Date.parse('2027-01-03T10:00:00+01:00') / 1000;
  assert.equal(A.lireDateJour('28/12', nouvelAn), Date.parse('2026-12-28T00:00:00+01:00') / 1000);
  assert.equal(A.lireDateJour('02/01', nouvelAn), Date.parse('2027-01-02T00:00:00+01:00') / 1000);
  // Les données du 30/12/2026 : « 02/01 » (faute de frappe) est le 02/01 qui vient, pas celui de janvier 2026.
  const finDAnnee = Date.parse('2026-12-30T10:00:00+01:00') / 1000;
  assert.equal(A.lireDateJour('02/01', finDAnnee), Date.parse('2027-01-02T00:00:00+01:00') / 1000);
  assert.equal(A.lireDateJour('29/12', finDAnnee), Date.parse('2026-12-29T00:00:00+01:00') / 1000);
});
