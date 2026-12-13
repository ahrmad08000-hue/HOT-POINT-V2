// Tests des états des tâches, des points et du modèle du tableau de bord (T00d).
// Lancer : node --test "Tools/tableau/tests/*.test.js"
'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const A = require(path.join(__dirname, '..', 'analyse.js'));

const b64 = (texte) => Buffer.from(texte, 'utf8').toString('base64');
const parCle = (taches) => Object.fromEntries(taches.map((t) => [t.cle, t]));

const PLAN = `## 5. Les tâches

### Déjà faits

| N° | Tâche |
| --- | --- |
| T02 | ✅ Voiture en réseau |
| TS1 | ❌ Style refusé |

### J0 — Mise en route (semaine 1)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T05a | **Santé** | I | — | M |
| TM1 | **Carte**, coupée en **TM1a** et **TM1b** | A | — | M + M |
| T07b | **Policier qui poursuit** | I | T07a | M |
| T02g1 | **Voitures dans le quartier** | A | — | M |
`;

const JOURNAL_IBRAHIM = `## Tâche en cours

- Prochaine tâche de cet ordinateur : **T07b — policier IA : poursuit et arrête**.

## Tâches terminées

| Date | Tâche |
| --- | --- |
| 19/10 | T05a (santé) |
`;

const JOURNAL_CARTE = `## Tâche en cours

- **19/10 : TM1a — Paris devient la carte du jeu. Faite côté carte, à essayer par le créateur.**
`;

function etats(branches = []) {
  const plan = A.lirePlan(PLAN);
  const journaux = [
    A.lireJournal(JOURNAL_IBRAHIM, 'TASKS/_JOURNAL_COLLAB.md'),
    A.lireJournal(JOURNAL_CARTE, 'TASKS/_JOURNAL_CARTE.md'),
  ];
  const fiches = [
    A.lireFiche('| Statut | à relire |', 'TASKS/T02-voiture-reseau.md'),
    A.lireFiche('| Statut | **terminée côté code (19/10)** ; à relire par le QG |', 'TASKS/T05a-sante.md'),
    A.lireFiche('| Statut | à faire, après l\'ARRÊT 1A |', 'TASKS/T02g-dix-voitures.md'),
  ];
  return parCle(A.etatsDesTaches(plan, journaux, fiches, branches));
}

test('le ✅ du plan fait foi, même si la fiche dit « à relire »', () => {
  const t = etats().T02;
  assert.equal(t.etat, 'fait');
  assert.match(t.source, /plan/);
});

test('une tâche terminée au journal dont la fiche dit « côté code » est à valider', () => {
  const t = etats().T05a;
  assert.equal(t.etat, 'a_valider');
  assert.match(t.phrase, /côté code/);
});

test('« Prochaine tâche » dans un journal : à faire, avec le drapeau prochaine', () => {
  const t = etats().T07b;
  assert.equal(t.etat, 'a_faire');
  assert.equal(t.prochaine, true);
});

test('une branche qui porte le numéro met la tâche en cours', () => {
  const t = etats([{ nom: 'agent/collab/T07b-x', avance: 2, date: 100 }]).T07b;
  assert.equal(t.etat, 'en_cours');
  assert.equal(t.prochaine, false);
  assert.match(t.source, /agent\/collab\/T07b-x/);
});

test('la fiche T02g vaut pour T02g1', () => {
  const t = etats().T02g1;
  assert.equal(t.etat, 'a_faire');
  assert.match(t.source, /T02g-dix-voitures/);
});

test('❌ : abandonnée, hors des comptes', () => {
  const taches = Object.values(etats());
  assert.equal(taches.find((t) => t.cle === 'TS1').etat, 'abandonnee');
  // T02 1 + T05a 2 + TM1 4 + T07b 2 + T02g1 2 = 11 ; TS1 n'y est pas
  assert.equal(A.calculerAvancement(taches).global.total, 11);
});

test('morceaux : TM1a à valider et TM1b sans signe mettent TM1 en cours, 2 points chacun', () => {
  const t = etats().TM1;
  assert.equal(t.etat, 'en_cours');
  assert.deepEqual(t.parts, [
    { id: 'TM1a', etat: 'a_valider', points: 2 },
    { id: 'TM1b', etat: 'a_faire', points: 2 },
  ]);
  assert.match(t.phrase, /TM1a/);
});

test('calculerAvancement : S fait, M à valider, M en cours, L à faire → 8 points, 38 %', () => {
  const plan = A.lirePlan(`## 5. Les tâches

### J0 — Essai (semaine 1)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T20 | **Petite** | A | — | S |
| T21 | **Moyenne** | I | — | M |
| T22 | **Moyenne aussi** | A | — | M |
| T23 | **Grosse** | les deux | — | L |
`);
  const journal = A.lireJournal('## Tâches terminées\n\n| Date | Tâche |\n| --- | --- |\n| 19/10 | T20 (petite) |\n', 'TASKS/_JOURNAL.md');
  const fiche = A.lireFiche('| Statut | terminée côté code |', 'TASKS/T21-moyenne.md');
  const taches = A.etatsDesTaches(plan, [journal], [fiche], [{ nom: 'agent/claude/T22-x', avance: 1, date: 1 }]);
  const av = A.calculerAvancement(taches);
  assert.deepEqual(av.global, {
    points: { fait: 1, a_valider: 2, en_cours: 2, pause: 0, a_faire: 3 },
    total: 8,
    pourcentage: 38,
    taches: { fait: 1, a_valider: 1, en_cours: 1, pause: 0, a_faire: 1 },
  });
  const personnes = Object.fromEntries(av.personnes.map((p) => [p.nom, p.compte]));
  assert.equal(personnes.Ahrmad.total, 6);       // T20 1 + T22 2 + T23 3
  assert.equal(personnes.Ahrmad.pourcentage, 17); // 1 sur 6
  assert.equal(personnes.Ibrahim.total, 5);      // T21 2 + T23 3
  assert.equal(personnes.Ibrahim.pourcentage, 40);
  assert.deepEqual(av.jalons.map((j) => [j.code, j.compte.total]), [['J0', 8]]);
});

test('choisirDocuments : la version la plus récente gagne ; null retire le fichier', () => {
  const docs = A.choisirDocuments({
    principale: { nom: 'main' },
    branches: [{ nom: 'X', date: 200 }, { nom: 'Y', date: 50 }],
    fichiers: {
      main: { 'TASKS/A.md': b64('main A'), 'TASKS/B.md': b64('main B'), 'TASKS/C.md': b64('main C') },
      X: { 'TASKS/A.md': b64('X A'), 'TASKS/C.md': null },
      Y: { 'TASKS/B.md': b64('Y B') },
    },
    dates: {
      main: b64('@100\n\nTASKS/A.md\nTASKS/B.md\nTASKS/C.md\n'),
      X: b64('@200\n\nTASKS/A.md\nTASKS/C.md\n'),
      Y: b64('@50\n\nTASKS/B.md\n'),
    },
  });
  assert.deepEqual(docs, {
    'TASKS/A.md': { texte: 'X A', ref: 'X', date: 200 },
    'TASKS/B.md': { texte: 'main B', ref: 'main', date: 100 },
  });
});

test('idDeBranche lit le numéro au début du dernier segment', () => {
  assert.equal(A.idDeBranche('agent/collab/T07b-policier'), 'T07b');
  assert.equal(A.idDeBranche('agent/claude/T02e-r-reprise'), 'T02e-r');
  assert.equal(A.idDeBranche('claude/vibrant-curie-duc044'), null);
  assert.equal(A.idDeBranche('main'), null);
});

test('personneDeAuteur et personneDeBranche', () => {
  assert.equal(A.personneDeAuteur('IbrahimTO'), 'Ibrahim');
  assert.equal(A.personneDeAuteur('Ahrmad08'), 'Ahrmad');
  assert.equal(A.personneDeAuteur('QG (Claude)'), 'QG / Claude');
  assert.equal(A.personneDeAuteur('Claude'), 'QG / Claude');
  assert.equal(A.personneDeAuteur('Zoé'), 'QG / Claude');
  assert.equal(A.personneDeAuteur('zoe@exemple.fr'), 'QG / Claude');
  assert.equal(A.personneDeBranche('agent/collab/T07b-x'), 'Ibrahim');
  assert.equal(A.personneDeBranche('agent/claude/T06a-lieux'), 'Ahrmad');
  assert.equal(A.personneDeBranche('claude/vibrant-curie-duc044'), 'QG / Claude');
});

function donnees(fichiers, autres = {}) {
  const encodes = {};
  for (const [chemin, texte] of Object.entries(fichiers)) encodes[chemin] = b64(texte);
  return Object.assign({
    version: 1, collecte: 1000, source: 'github',
    github: { ok: true, message: '' },
    principale: { nom: 'main', sha: 'abc', date: 900 },
    branches: [], fichiers: { main: encodes }, dates: { main: '' }, commits: { main: '' }, non_envoyes: 0,
  }, autres);
}

test('analyser : un plan illisible ne cache pas le reste de la page', () => {
  const journal = `## Tâche en cours

- Tâche : **T02e + T02f — voiture de référence**.

## En attente du créateur

| Arrêt | Bloquant ? | Question | Réponse |
| --- | --- | --- | --- |
| 16/10 | non | Les chiffres te conviennent ? | |
| 15/10 | oui | Verdict ? | **Répondu** |
`;
  const m = A.analyser(donnees({ 'PROTOTYPE.md': '', 'TASKS/_JOURNAL.md': journal }), 1000);
  assert.ok(m.erreurs.some((e) => e.partie === 'plan'));
  assert.deepEqual(m.maintenant.map((c) => [c.poste, c.titre]), [['Ahrmad — conduite', 'T02e + T02f — voiture de référence']]);
  assert.deepEqual(m.attentes, [{ poste: 'Ahrmad — conduite', quand: '16/10', bloquant: false, question: 'Les chiffres te conviennent ?' }]);
});

test('analyser : voyant vert, orange (GitHub injoignable) ou rouge (données de plus de 5 minutes)', () => {
  assert.equal(A.analyser(donnees({}), 1010).fraicheur.niveau, 'vert');
  assert.equal(A.analyser(donnees({}), 1200).fraicheur.niveau, 'vert');   // 200 s : lecture lente, boucle vivante
  assert.equal(A.analyser(donnees({}), 1400).fraicheur.niveau, 'rouge');
  const injoignable = donnees({}, { github: { ok: false, message: b64('Could not resolve host'), derniere: 900 } });
  const f = A.analyser(injoignable, 1010).fraicheur;
  assert.equal(f.niveau, 'orange');
  assert.equal(f.message, 'Could not resolve host');
  assert.equal(f.derniere, 900);
  assert.equal(A.analyser(donnees({}, { non_envoyes: 2 }), 1010).fraicheur.nonEnvoyes, 2);
});

test('analyser : modifications de main et des branches, la plus récente d\'abord, sans doublon', () => {
  const d = donnees({}, {
    branches: [{ nom: 'agent/collab/T07b-x', sha: 'c3', date: 200, auteur: b64('IbrahimTO'), avance: 1 }],
    commits: {
      main: b64('a1\t100\tAhrmad08\tUn\nb2\t300\tIbrahimTO\tDeux : avec\ttabulation\n'),
      'agent/collab/T07b-x': b64('c3\t200\tIbrahimTO\tTrois\nb2\t300\tIbrahimTO\tDeux : avec\ttabulation\n'),
    },
  });
  const m = A.analyser(d, 1000);
  assert.deepEqual(m.modifications, [
    { sha: 'b2', date: 300, personne: 'Ibrahim', message: 'Deux : avec\ttabulation', branche: null },
    { sha: 'c3', date: 200, personne: 'Ibrahim', message: 'Trois', branche: 'agent/collab/T07b-x' },
    { sha: 'a1', date: 100, personne: 'Ahrmad', message: 'Un', branche: null },
  ]);
  assert.deepEqual(m.branches, [{ nom: 'agent/collab/T07b-x', personne: 'Ibrahim', avance: 1, date: 200 }]);
});

test('analyser : la vision (le jeu en une phrase, les étapes, « vous êtes ici » sur la première)', () => {
  const plan = PLAN.replace('## 5. Les tâches', `## 1. Les étapes du projet

| Étape | Contenu | Quand |
| --- | --- | --- |
| **Prototype** | 500 m | Mois 1 à 6 |
| **Version 1** | Centre-ville | Vers 9 mois |

## 5. Les tâches`);
  const jeu = '# Règles\n\n> Titre de travail.\n\n## 1. Le jeu en une phrase\n\nUn jeu **de gendarmes et voleurs**.\n\nAutre paragraphe.\n\n## 2. Cadre\n';
  const m = A.analyser(donnees({ 'PROTOTYPE.md': plan, 'GAME_DESIGN.md': jeu }), 1000);
  assert.equal(m.vision.phrase, 'Un jeu de gendarmes et voleurs.');
  assert.deepEqual(m.vision.etapes.map((e) => [e.etape, e.ici]), [['Prototype', true], ['Version 1', false]]);
  assert.deepEqual(m.avancement.jalons.map((j) => [j.code, j.titre]), [['avant', 'Déjà faits'], ['J0', 'Mise en route']]);
  assert.deepEqual(m.erreurs, []);
});

test('une ligne à plusieurs numéros n\'est faite que si chacun l\'est', () => {
  const plan = A.lirePlan(`## 5. Les tâches

### J3 — Essai (semaine 1)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T30 + T31 | **Reprise de la conduite et du son** | A | — | M |
`);
  const journal = A.lireJournal('## Tâches terminées\n\n| Date | Tâche |\n| --- | --- |\n| 20/10 | T30 (reprise de la conduite) |\n', 'TASKS/_JOURNAL.md');
  const [t] = A.etatsDesTaches(plan, [journal], [], []);
  assert.equal(t.etat, 'en_cours');
  assert.deepEqual(t.parts, [{ id: 'T30', etat: 'fait', points: 1 }, { id: 'T31', etat: 'a_faire', points: 1 }]);
});

test('les totaux restent ronds quand une tâche est coupée en trois', () => {
  const plan = A.lirePlan(`## 5. Les tâches

### J0 — Essai (semaine 1)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T50 | **Petite** | A | — | S |
| T51 | **En trois**, coupée en T51a, T51b et T51c | A | — | M |
`);
  const av = A.calculerAvancement(A.etatsDesTaches(plan, [], [], []));
  assert.equal(av.global.total, 3);
  assert.equal(av.global.points.a_faire, 3);
});

test('analyser : un journal connu sans ses sections, ou une fiche sans statut, est signalé', () => {
  const m = A.analyser(donnees({
    'PROTOTYPE.md': PLAN,
    'TASKS/_JOURNAL_COLLAB.md': '# Journal\n\n## Tâche en cours\n\n- Prochaine tâche : **T07b — x**.\n\n## Ce qui est fini\n\n- T05a\n',
    'TASKS/T05a-sante.md': '# T05a — Santé\n\nPas de champ.\n',
  }), 1000);
  const messages = m.erreurs.map((e) => e.partie + ' : ' + e.message);
  assert.ok(messages.some((x) => x.startsWith('journaux') && x.includes('_JOURNAL_COLLAB.md') && x.includes('Tâches terminées')), messages.join(' | '));
  assert.ok(messages.some((x) => x.startsWith('fiches') && x.includes('T05a-sante.md')), messages.join(' | '));
});

test('analyser : chaque carte « En ce moment » montre la branche en cours de son poste', () => {
  const m = A.analyser(donnees({
    'TASKS/_JOURNAL.md': '## Tâche en cours\n\n- Tâche : **T02e + T02f — voiture**.\n\n## Tâches terminées\n',
    'TASKS/_JOURNAL_CARTE.md': '## Tâche en cours\n\n- **TM1a — Paris devient la carte du jeu**.\n\n## Tâches terminées\n',
    'TASKS/_JOURNAL_COLLAB.md': '## Tâche en cours\n\n- Prochaine tâche : **T07b — policier**.\n\n## Tâches terminées\n',
  }, {
    branches: [
      { nom: 'agent/collab/T05b-pistolet', sha: 'a', date: 900, auteur: b64('IbrahimTO'), avance: 2 },
      { nom: 'agent/claude/TM1a-paris', sha: 'b', date: 900, auteur: b64('Ahrmad08'), avance: 1 },
      { nom: 'agent/claude/T06a-lieux', sha: 'c', date: 900, auteur: b64('Ahrmad08'), avance: 3 },
    ],
  }), 1000);
  const parPoste = Object.fromEntries(m.maintenant.map((c) => [c.poste, [c.personne, c.branches.map((b) => b.nom)]]));
  assert.deepEqual(parPoste, {
    'Ahrmad — conduite': ['Ahrmad', []],
    'Ahrmad — carte': ['Ahrmad', ['agent/claude/TM1a-paris']],
    'Ibrahim': ['Ibrahim', ['agent/collab/T05b-pistolet']],
  });
});
