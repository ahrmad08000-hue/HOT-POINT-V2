// Tests des « nouveautés » : ce qu'on a vu à son départ de la page, ce qui a changé depuis, le dernier envoi de chacun (T00d).
// Lancer : node --test "Tools/tableau/tests/*.test.js"
'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const A = require(path.join(__dirname, '..', 'analyse.js'));

const b64 = (texte) => Buffer.from(texte, 'utf8').toString('base64');

const PLAN = `## 5. Les tâches

### J1 — La boucle (semaines 2 à 5)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T05a | **Santé** | I | — | M |
| T07b | **Policier qui poursuit** | I | T05a | M |
`;

const journal = (enCours, attente = '') => `## Tâche en cours

- **${enCours}**

## Tâches terminées

| Date | Tâche |
| --- | --- |
| 19/10 | T05a (santé) |

## En attente du créateur ou du QG

| Date | Bloquant ? | Question | Réponse |
| --- | --- | --- | --- |
${attente}`;

function donnees({ texteJournal, commits, branches = [], plan = PLAN, autres = {} }) {
  const fichiers = Object.assign({ 'PROTOTYPE.md': b64(plan), 'TASKS/_JOURNAL_COLLAB.md': b64(texteJournal) }, autres);
  return {
    version: 1, collecte: 2000, source: 'github', github: { ok: true, message: '', derniere: 2000 },
    principale: { nom: 'main', sha: 'abc', date: 1000 }, branches,
    fichiers: { main: fichiers }, dates: {}, commits, non_envoyes: 0,
  };
}

const AVANT = donnees({
  texteJournal: journal('T05a — santé'),
  commits: { main: b64('sha1\t1000\tIbrahimTO\tT05a : santé\nsha0\t900\tahrmad41\tT00b : lancer\n') },
});

const APRES = donnees({
  texteJournal: journal('T07b — policier', '| 20/10 | oui | Faut-il un viseur ? | |\n'),
  commits: {
    main: b64('sha2\t1500\tIbrahimTO\tJournal : T07b commencée\nsha1\t1000\tIbrahimTO\tT05a : santé\nsha0\t900\tahrmad41\tT00b : lancer\n'),
    'agent/collab/T07b-poursuite': b64('sha3\t1600\tIbrahimTO\tT07b : début\n'),
  },
  branches: [{ nom: 'agent/collab/T07b-poursuite', sha: 'sha3', date: 1600, auteur: b64('IbrahimTO'), avance: 1 }],
});

test('première visite : rien n\'est marqué nouveau', () => {
  assert.equal(A.nouveautes(A.analyser(AVANT, 2000), null), null);
});

test('depuis le départ : envois pas vus, tâche qui a changé d\'état, carte changée, nouvelle question', () => {
  const vu = JSON.parse(JSON.stringify(A.instantane(A.analyser(AVANT, 2000), 2100)));   // comme dans la mémoire du navigateur
  const n = A.nouveautes(A.analyser(APRES, 3000), vu);
  assert.equal(n.depuis, 2100);
  assert.deepEqual(n.envois, ['sha3', 'sha2']);
  assert.deepEqual(n.taches, { T07b: 'a_faire' });
  assert.deepEqual(n.cartes, ['Ibrahim']);
  assert.equal(n.questions.length, 1);
  assert.equal(n.total, 5);
});

test('rien n\'a changé : aucune nouveauté', () => {
  const m = A.analyser(APRES, 3000);
  const n = A.nouveautes(m, A.instantane(m, 3000));
  assert.deepEqual([n.envois, n.taches, n.cartes, n.questions, n.total], [[], {}, [], [], 0]);
});

test('une partie illisible au départ garde ce qu\'on en avait vu avant', () => {
  const vu = A.instantane(A.analyser(AVANT, 2000), 2100);
  const illisible = A.analyser(donnees({ texteJournal: journal('T05a — santé'), commits: AVANT.commits, plan: 'plus de section 5' }), 2200);
  assert.ok(illisible.erreurs.some((e) => e.partie === 'plan'));
  const ensuite = A.instantane(illisible, 2200, vu);
  assert.deepEqual(ensuite.etats, vu.etats);
  assert.deepEqual(A.nouveautes(A.analyser(AVANT, 2300), ensuite).taches, {});
});

test('une mémoire d\'une autre version ou abîmée est ignorée', () => {
  const m = A.analyser(AVANT, 2000);
  assert.equal(A.nouveautes(m, { version: 999 }), null);
  assert.equal(A.nouveautes(m, { version: 1, envois: 'pas une liste' }), null);
});

test('le dernier envoi de chacun, branches comprises ; personne sans envoi : 0', () => {
  const m = A.analyser(APRES, 3000);
  assert.deepEqual(m.derniers.map((d) => [d.personne, d.date, d.branche]),
    [['Ahrmad', 900, null], ['Ibrahim', 1600, 'agent/collab/T07b-poursuite'], ['QG / Claude', 0, null]]);
});

test('une mémoire abîmée (un état qui n\'est pas un mot) ne fait rien marquer', () => {
  const m = A.analyser(APRES, 3000);
  const vu = A.instantane(m, 3000);
  vu.etats.T07b = 5;
  vu.etats.T05a = null;
  assert.deepEqual(A.nouveautes(m, vu).taches, {});
});

test('un journal illisible qui dure ne fait pas re-marquer à chaque visite ce qu\'on a déjà vu ailleurs', () => {
  const casse = { 'TASKS/_JOURNAL.md': b64('# Journal sans ses sections\n') };
  const visite1 = A.analyser(donnees({ texteJournal: journal('T05a — santé'), commits: AVANT.commits, autres: casse }), 2000);
  assert.ok(visite1.erreurs.some((e) => e.partie === 'journaux'));
  const vu1 = A.instantane(visite1, 2100);
  const visite2 = A.analyser(donnees({ texteJournal: journal('T07b — policier', '| 20/10 | oui | Faut-il un viseur ? | |\n'), commits: AVANT.commits, autres: casse }), 3000);
  const n2 = A.nouveautes(visite2, vu1);
  assert.equal(n2.questions.length, 1);
  assert.deepEqual(n2.cartes, ['Ibrahim']);
  const vu2 = A.instantane(visite2, 3100, vu1);
  const n3 = A.nouveautes(visite2, vu2);
  assert.deepEqual([n3.questions, n3.cartes], [[], []]);
});
