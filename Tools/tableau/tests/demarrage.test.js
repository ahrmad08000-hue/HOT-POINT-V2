// Tests de « prêtes ou bloquées » : la colonne « Dépend de », qui peut démarrer, et la prochaine étape (T00d).
// Lancer : node --test "Tools/tableau/tests/*.test.js"
'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const A = require(path.join(__dirname, '..', 'analyse.js'));

const PLAN = `## 5. Les tâches

### Déjà faits

| N° | Tâche |
| --- | --- |
| T03, T04 | ✅ Fondations |

### J0 — Mise en route (semaine 1)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T00b | **Lancer** | I | — | S |
| T00c | **Outils** | A | — | S |
| TM1 | **Carte**, coupée en **TM1a** et **TM1b** | A | pack Fab dans le projet | M + M |

### J1 — La boucle (semaines 2 à 5)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T05a | **Santé** | I | T00b | M |
| T06a | **Voiture** | A | T00c | M |
| T07a | **Policier** | I | T05a, T04 | M |
| T08a | **Plaquage** | A | T05a, T06a | M |
| T09a | **Jouer à 2** | I | T07a, T08a | M |

**ARRÊT J1 (bloquant)** : on joue 30 minutes.

### J2 — La suite (semaines 6 à 12)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| TS2 | **Style** | A | images d'Ahrmad | M |
| T02e-r + T02f-r | **Conduite** | A | ARRÊT J1, TM1a | séances |
| T02j | **Voiture dans la rue** | A | T02e-r, TM1 | M |
| T10 | **Test** | les deux | J1 | M |
`;

const JOURNAL = `## Tâche en cours

- **TM1a — la carte. Faite côté carte, à essayer par le créateur.**

## Tâches terminées

| Date | Tâche |
| --- | --- |
| 19/10 | T00b (lancer) |
| 19/10 | T05a (santé) |
`;

function modele(journal = JOURNAL) {
  const plan = A.lirePlan(PLAN);
  const taches = A.etatsDesTaches(plan, [A.lireJournal(journal, 'TASKS/_JOURNAL_CARTE.md')], [], []);
  return { plan, taches, t: Object.fromEntries(taches.map((x) => [x.cle, x])) };
}

test('« Dépend de » : numéros, jalons, arrêts et conditions', () => {
  const types = (texte) => A.lireDependances(texte).map((l) => [l.type, l.texte]);
  assert.deepEqual(types('—'), []);
  assert.deepEqual(types(''), []);
  assert.deepEqual(types('T07n, T04'), [['tache', 'T07n'], ['tache', 'T04']]);
  assert.deepEqual(types('ARRÊT J1, TM1a'), [['jalon', 'ARRÊT J1'], ['tache', 'TM1a']]);
  assert.deepEqual(types('J2, J3'), [['jalon', 'J2'], ['jalon', 'J3']]);
  assert.deepEqual(types('T02e-r, TM1'), [['tache', 'T02e-r'], ['tache', 'TM1']]);
  assert.deepEqual(types('images d\'Ahrmad'), [['condition', 'images d\'Ahrmad']]);
  assert.deepEqual(types('pack Fab dans le projet'), [['condition', 'pack Fab dans le projet']]);
});

test('chaque tâche à faire est prête, prête si une condition, ou attend des numéros', () => {
  const { t } = modele();
  const vu = (cle) => t[cle].demarrage && [t[cle].demarrage.statut, t[cle].demarrage.attend, t[cle].demarrage.conditions];
  assert.deepEqual(vu('T00c'), ['prete', [], []]);
  assert.deepEqual(vu('T07a'), ['prete', [], []], 'T05a terminée et T04 cochée ✅ dans « Déjà faits »');
  assert.deepEqual(vu('T06a'), ['attend', ['T00c'], []]);
  assert.deepEqual(vu('T08a'), ['attend', ['T06a'], []]);
  assert.deepEqual(vu('T09a'), ['attend', ['T07a', 'T08a'], []]);
  assert.deepEqual(vu('TS2'), ['prete_si', [], ['images d\'Ahrmad']]);
  assert.deepEqual(vu('T02e-r + T02f-r'), ['attend', ['ARRÊT J1'], []], 'le morceau TM1a, à valider, compte comme fait');
  assert.deepEqual(vu('T02j'), ['attend', ['T02e-r', 'TM1'], []]);
  assert.deepEqual(vu('T10'), ['attend', ['J1'], []]);
  for (const cle of ['T00b', 'T05a', 'T03, T04', 'TM1']) assert.equal(t[cle].demarrage, null, cle + ' : faite ou en cours');
});

test('un jalon est atteint quand toutes ses tâches sont faites ou à valider', () => {
  const tout = JOURNAL + ['T00c', 'T06a', 'T07a', 'T08a', 'T09a'].map((id) => '| 20/10 | ' + id + ' (fait) |\n').join('');
  const { t } = modele(tout);
  assert.deepEqual(t.T10.demarrage.statut, 'prete');
  assert.deepEqual(t['T02e-r + T02f-r'].demarrage.statut, 'prete');
});

test('prochaine étape : l\'arrêt à venir, ce qui reste, la plus longue chaîne et les tâches prêtes par personne', () => {
  const { plan, taches } = modele();
  const p = A.prochaineEtape(plan, taches);
  assert.equal(p.cible.code, 'J1');
  assert.equal(p.cible.arret, 'ARRÊT J1 (bloquant)');
  assert.equal(p.cible.detail, 'on joue 30 minutes.');
  assert.deepEqual(p.restent.map((x) => x.cle), ['T00c', 'T06a', 'T07a', 'T08a', 'T09a'], 'T00c (J0) mène à T06a');
  assert.deepEqual(p.chaine.map((x) => x.cle), ['T00c', 'T06a', 'T08a', 'T09a']);
  assert.deepEqual(p.pretes.map((g) => [g.personne, g.taches.map((x) => x.cle)]), [['Ahrmad', ['T00c', 'TS2']], ['Ibrahim', ['T07a']]]);
  assert.deepEqual(p.pretes[0].taches[1].conditions, ['images d\'Ahrmad']);
});

test('prochaine étape : sans arrêt à venir, la fin du premier jalon pas fini ; tout fini, rien', () => {
  const plan = A.lirePlan(PLAN.replace(/\*\*ARRÊT J1[^\n]*\n/, ''));
  const taches = A.etatsDesTaches(plan, [A.lireJournal(JOURNAL, 'TASKS/_JOURNAL_CARTE.md')], [], []);
  const p = A.prochaineEtape(plan, taches);
  assert.equal(p.cible.code, 'J0');
  assert.equal(p.cible.arret, null);
  assert.deepEqual(p.restent.map((x) => x.cle), ['T00c', 'TM1']);
  const finies = taches.map((x) => Object.assign({}, x, { etat: 'fait' }));
  assert.equal(A.prochaineEtape(plan, finies), null);
});

test('analyser donne la prochaine étape et le démarrage de chaque tâche', () => {
  const b = (texte) => Buffer.from(texte, 'utf8').toString('base64');
  const donnees = {
    version: 1, collecte: 1000, source: 'github', github: { ok: true, message: '', derniere: 1000 },
    principale: { nom: 'main', sha: 'abc', date: 900 }, branches: [],
    fichiers: { main: { 'PROTOTYPE.md': b(PLAN), 'TASKS/_JOURNAL_CARTE.md': b(JOURNAL) } },
    dates: {}, commits: {}, non_envoyes: 0,
  };
  const m = A.analyser(donnees, 1000);
  assert.deepEqual(m.erreurs, []);
  assert.equal(m.prochaine.cible.code, 'J1');
  assert.equal(m.taches.find((x) => x.cle === 'T06a').demarrage.statut, 'attend');
});

test('« Dépend de » mal écrit : soi-même, « aucune », un numéro absent du plan, une tâche abandonnée, une boucle', () => {
  const plan = A.lirePlan(`## 5. Les tâches

### Déjà faits

| N° | Tâche |
| --- | --- |
| T02d | ❌ Conduite abandonnée |

### J1 — Essai (semaine 1)

| N° | Tâche | Qui | Dépend de | Taille |
| --- | --- | --- | --- | --- |
| T20 | **Soi-même** | A | T20 | S |
| T21 | **Sans rien** | A | aucune | S |
| T22 | **Inconnu** | I | T99, J9 | S |
| T23 | **Après l'abandon** | I | T02d | S |
| T24 | **Boucle un** | A | T25 | S |
| T25 | **Boucle deux** | A | T24 | S |
`);
  const taches = A.etatsDesTaches(plan, [], [], []);
  const t = Object.fromEntries(taches.map((x) => [x.cle, x]));
  const vu = (cle) => [t[cle].demarrage.statut, t[cle].demarrage.attend, t[cle].demarrage.conditions];
  assert.deepEqual(vu('T20'), ['prete', [], []]);
  assert.deepEqual(vu('T21'), ['prete', [], []]);
  assert.deepEqual(vu('T22'), ['prete_si', [], ['T99 (absent du plan)', 'J9 (absent du plan)']]);
  assert.deepEqual(vu('T23'), ['prete', [], []]);
  assert.deepEqual(vu('T24'), ['attend', ['T25'], []]);
  const p = A.prochaineEtape(plan, taches);
  assert.equal(p.cible.code, 'J1');
  assert.equal(p.restent.length, 6);
  assert.ok(p.chaine.length >= 1 && p.chaine.length <= 2, 'une boucle ne fait pas une chaîne sans fin');
});
