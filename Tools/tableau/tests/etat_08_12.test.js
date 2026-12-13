// Essai sur l'état réel du projet au 08/12 (commit 2e3e09fa2, organisation TASKS/PRODUCTION-AAA/ depuis le 29/11) :
// collecter.sh --figer, puis analyser. Lancer : node --test "Tools/tableau/tests/*.test.js" (il faut bash et git ; sauté si le commit manque).
'use strict';
process.env.TZ = 'Europe/Paris';   // les jours de la courbe sont ceux du calendrier local : à fixer avant tout calcul de date
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const vm = require('node:vm');
const { execFileSync, spawnSync } = require('node:child_process');
const A = require(path.join(__dirname, '..', 'analyse.js'));

const RACINE = path.join(__dirname, '..', '..', '..');
const SCRIPT = path.join(__dirname, '..', 'collecter.sh');
const COMMIT = '2e3e09fa2';
const commitPresent = spawnSync('git', ['-C', RACINE, 'cat-file', '-e', COMMIT + '^{commit}']).status === 0;

function collecterFige() {
  const dossier = fs.mkdtempSync(path.join(os.tmpdir(), 'tableau-'));
  try {
    const sortie = path.join(dossier, 'donnees.js');
    execFileSync('bash', [SCRIPT, '--figer', COMMIT, '--sortie', sortie], { stdio: 'pipe' });
    const contexte = { window: {} };
    vm.runInNewContext(fs.readFileSync(sortie, 'utf8'), contexte);
    return JSON.parse(JSON.stringify(contexte.window.TABLEAU_DONNEES));
  } finally {
    fs.rmSync(dossier, { recursive: true, force: true });
  }
}

test('état du projet au 08/12 (commit 2e3e09fa2) : jalons et lots de TASKS/PRODUCTION-AAA, journal d\'une page', { skip: commitPresent ? false : 'commit 2e3e09fa2 absent de cette copie' }, () => {
  const donnees = collecterFige();
  donnees.collecte = Number(execFileSync('git', ['-C', RACINE, 'log', '-1', '--format=%ct', COMMIT], { encoding: 'utf8' }));
  const m = A.analyser(donnees, donnees.collecte);
  assert.deepEqual(m.erreurs, []);
  assert.equal(m.planSource, 'production');

  // 201 choses des 8 lots, pesées en heures : 230 h faites, 23 h en cours, 14 %.
  const g = m.avancement.global;
  assert.deepEqual([g.total, g.points.fait, g.points.a_valider, g.points.en_cours, g.points.pause, g.points.a_faire, g.pourcentage],
    [1661.5, 230, 0, 23, 0, 1408.5, 14]);
  assert.equal(m.taches.length, 201);
  assert.deepEqual(m.avancement.jalons.map((j) => [j.code, j.compte.total, j.compte.pourcentage]), [
    ['J1', 210.5, 90], ['J2', 339, 12], ['J3', 300, 0], ['J4', 297, 0], ['J5', 274, 0], ['Après', 20, 0], ['Autres', 221, 0]]);

  // Le journal : « 02.12 à 02.14 … FAITES » (suite), « 08.2 (1re partie) et 01.4 FAITS » (08.2 en cours),
  // « 08.19 banc PAS FINI » ; le lot 02 : « 12,5 → 5 » en cours compte 7,5 h faites.
  const etat = (cle) => m.taches.find((t) => t.cle === cle).etat;
  assert.deepEqual(['02.11', '02.13', '01.4', '08.2', '08.19'].map(etat), ['fait', 'fait', 'fait', 'en_cours', 'en_cours']);
  assert.deepEqual(m.taches.find((t) => t.cle === '02.3').parts.map((p) => [p.etat, p.points]), [['fait', 7.5], ['en_cours', 5]]);

  // Prochaine étape : finir J1 ; la vision le montre ; deux attentes bloquantes, deux non bloquantes.
  assert.deepEqual([m.prochaine.cible.code, m.prochaine.restent.map((t) => t.cle)], ['J1', ['02.1', '02.3', '08.19', '07.4']]);
  assert.deepEqual(m.vision.etapes.filter((e) => e.ici).map((e) => e.etape), ['J1']);
  assert.deepEqual(m.attentes.map((a) => a.bloquant), [true, true, false, false]);

  // Courbe : du 30/11 au 08/12 ; objectifs des deux prochains jalons.
  assert.equal(m.courbe.jours[0].etiquette, '30/11');
  assert.deepEqual(m.courbe.jours.slice(-1).map((j) => [j.etiquette, j.valeur]), [['08/12', 13.8]]);
  assert.deepEqual(m.courbe.objectifs.map((o) => [o.nom, o.valeur]), [['J1 fini', 12.7], ['J2 fini', 33.1]]);
});

test('numéros de choses d\'un texte : suites « à » et « – », « bis », lettres', () => {
  const connus = ['02.6', '02.7', '02.8', '02.9', '02.9 bis', '07.8', '07.9', '07.10', '08.15a', '08.15b', '08.15c'];
  assert.deepEqual(A.chosesDuTexte('`02.6` à `02.9` puis 02.9 bis', connus), ['02.6', '02.7', '02.8', '02.9', '02.9 bis']);
  assert.deepEqual(A.chosesDuTexte('écrans 07.8–07.10', connus), ['07.8', '07.9', '07.10']);
  assert.deepEqual(A.chosesDuTexte('`08.15a` à `08.15c`', connus), ['08.15a', '08.15b', '08.15c']);
  assert.deepEqual(A.lireHeures('12,5 → 5'), { avant: 12.5, reste: 5 });
  assert.deepEqual(A.lireHeures('**faite par lot 07 n° 7, 0 h**'), { avant: 0, reste: null });
  assert.deepEqual(A.lireHeures('10'), { avant: 10, reste: null });
});
