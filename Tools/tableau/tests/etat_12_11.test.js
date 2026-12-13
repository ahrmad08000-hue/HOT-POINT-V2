// Essai sur l'état réel du projet au 12/11 (commit 4f164e5a, organisation PROCEDURE.md et TASKS/_INDEX.md) : collecter.sh --figer, puis analyser.
// Lancer : node --test "Tools/tableau/tests/*.test.js" (il faut bash et git ; sauté si le commit manque).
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
const COMMIT = '4f164e5a';
const commitPresent = spawnSync('git', ['-C', RACINE, 'cat-file', '-e', COMMIT + '^{commit}']).status === 0;

function collecterFige() {
  const dossier = fs.mkdtempSync(path.join(os.tmpdir(), 'tableau-'));
  try {
    const sortie = path.join(dossier, 'donnees.js');
    execFileSync('bash', [SCRIPT, '--figer', COMMIT, '--sortie', sortie], { stdio: 'pipe' });
    const contexte = { window: {} };
    vm.runInNewContext(fs.readFileSync(sortie, 'utf8'), contexte);
    // Copie en objets ordinaires : ceux du contexte de vm ont d'autres prototypes.
    return JSON.parse(JSON.stringify(contexte.window.TABLEAU_DONNEES));
  } finally {
    fs.rmSync(dossier, { recursive: true, force: true });
  }
}

test('état du projet au 12/11 (commit 4f164e5a) : étapes de PROCEDURE.md, fiches de l\'index', { skip: commitPresent ? false : 'commit 4f164e5a absent de cette copie' }, () => {
  const donnees = collecterFige();
  assert.equal(donnees.source, 'fige');
  // Daté du commit lui-même (12/11 à 22 h 22), sinon la courbe compterait un point de plus à chaque jour qui passe.
  donnees.collecte = Number(execFileSync('git', ['-C', RACINE, 'log', '-1', '--format=%ct', COMMIT], { encoding: 'utf8' }));
  const m = A.analyser(donnees, donnees.collecte);
  assert.deepEqual(m.erreurs, []);
  assert.equal(m.planSource, 'procedure');

  // 31 fiches dans les groupes A à E de l'index : 2 faites, 7 à essayer, 7 en cours, 1 en pause, 14 à faire.
  const g = m.avancement.global;
  assert.deepEqual([g.total, g.points.fait, g.points.a_valider, g.points.en_cours, g.points.pause, g.points.a_faire, g.pourcentage],
    [31, 2, 7, 7, 1, 14, 29]);
  assert.deepEqual(m.avancement.personnes.map((p) => [p.nom, p.compte.total, p.compte.pourcentage]), [['Ahrmad', 28, 25], ['Ibrahim', 3, 67]]);
  assert.deepEqual(m.avancement.jalons.map((j) => [j.code, j.compte.total]), [
    ['avant', 2], ['Étape 0', 8], ['Étape 1', 1], ['Étape 2', 1], ['Étape 3', 2], ['Étape 4', 9], ['Étape 6', 4], ['Étape 7', 3], ['Étape 8', 1]]);
  assert.equal(new Set(m.taches.map((t) => t.cle)).size, 31);

  // Étape 0 : vider la file d'essais ; les 7 fiches à essayer, chacune avec son lanceur, et T02q en pause.
  assert.deepEqual([m.prochaine.cible.code, m.prochaine.cible.arret], ['Étape 0', 'Toi : jouer, noter sur 20.']);
  assert.deepEqual(m.prochaine.restent.map((t) => t.cle), ['T02u', 'T02t', 'T02p', 'T02s', 'T02z', 'T02', 'TM3e', 'T02q']);
  assert.equal(m.prochaine.restent[0].titre, 'à essayer : Turbo doublé (livraison 1) · Tools\\Essayer_poursuite.bat');

  // Courbe : du 15/10 (T02, journal) au 12/11 ; objectifs des étapes 0 et 1.
  assert.equal(m.courbe.jours[0].etiquette, '15/10');
  assert.deepEqual(m.courbe.jours.slice(-1).map((j) => [j.etiquette, j.valeur]), [['12/11', 29]]);
  assert.deepEqual(m.courbe.objectifs.map((o) => [o.nom, o.valeur]), [['Étape 0 finie', 32.3], ['Étape 1 finie', 35.5]]);
  assert.deepEqual(m.vision.etapes.filter((e) => e.ici).map((e) => e.etape), ['Étape 0']);
});
