// Le plan actuel (TASKS/AVANCEMENT.md), depuis le 02/01/2027. Lancer : node --test "Tools/tableau/tests/*.test.js"
'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const A = require(path.join(__dirname, '..', 'analyse.js'));

const COLLECTE = new Date(2027, 0, 2, 18, 0).getTime() / 1000;
const b64 = (t) => Buffer.from(t, 'utf8').toString('base64');
const analyser = (md) => A.analyser({
  version: 1, collecte: COLLECTE, source: 'github', branches: [],
  fichiers: { main: { 'TASKS/AVANCEMENT.md': b64(md), 'TASKS/PRODUCTION-AAA/90_ORDRE-DE-CONSTRUCTION.md': b64('# ancien plan') } },
  dates: { main: '' }, commits: { main: '' },
}, COLLECTE);
const ENTETE = '| N° | Chose | État | Le | Preuve ou reste |\n| --- | --- | --- | --- | --- |\n';

test('actuel : les états écrits donnent les comptes, sans compter les abandonnées', () => {
  const m = analyser('## J1 · Étapes\n\n' + ENTETE + '| E1 | Tir | à essayer | 01/01 | |\n| E2 | Cellule | en cours | | reste |\n'
    + '\n## J2 · Suite\n\n' + ENTETE + '| T12 | Données | fait | 20/12 | |\n| T119 | Danger | à faire | | |\n| T78 | Ancien | abandonné | | |\n');
  assert.equal(m.planSource, 'actuel');
  assert.equal(m.avancement.global.total, 4);
  assert.equal(m.avancement.global.pourcentage, 50);
  assert.deepEqual(m.avancement.jalons.map((j) => j.code), ['J1', 'J2']);
  assert.equal(m.prochaine.cible.code, 'J1');
  assert.deepEqual(m.erreurs, []);
});

test('actuel : un état mal écrit ou une ligne en double se voit au lieu de fausser le compte', () => {
  for (const lignes of ['| E1 | Tir | presque | | |\n', '| E1 | Tir | fait | | |\n| E1 | Tir | fait | | |\n']) {
    const m = analyser('## J1 · Étapes\n\n' + ENTETE + lignes);
    assert.equal(m.avancement, null);
    assert.ok(m.erreurs.some((e) => e.partie === 'plan'));
  }
});

test('actuel : le vrai fichier du projet se lit', () => {
  const md = fs.readFileSync(path.join(__dirname, '..', '..', '..', 'TASKS', 'AVANCEMENT.md'), 'utf8');
  const plan = A.lirePlanActuel(md, COLLECTE);
  assert.equal(plan.jalons.length, 7);
});
