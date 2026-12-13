// Essai sur l'état réel du projet au 19/10 (commit 73bf319) : collecter.sh --figer, puis analyser.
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
const COMMIT = '73bf319';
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

test('état du projet au 19/10 (commit 73bf319)', { skip: commitPresent ? false : 'commit 73bf319 absent de cette copie' }, () => {
  const donnees = collecterFige();
  assert.equal(donnees.source, 'fige');
  assert.deepEqual(donnees.branches, []);
  // --figer date les données de l'heure où l'essai tourne ; la courbe s'arrête au jour des données, donc on les date
  // du commit lui-même (19/10 à 22 h 02), sinon elle compterait un point de plus à chaque jour qui passe.
  donnees.collecte = Number(execFileSync('git', ['-C', RACINE, 'log', '-1', '--format=%ct', COMMIT], { encoding: 'utf8' }));
  const m = A.analyser(donnees, donnees.collecte);
  assert.deepEqual(m.erreurs, []);

  const t = Object.fromEntries(m.taches.map((x) => [x.cle, x]));
  for (const cle of ['T00b', 'T07n', 'T01, T01b, T02']) assert.equal(t[cle].etat, 'fait', cle);
  for (const cle of ['T05a', 'T07a', 'T02c']) assert.equal(t[cle].etat, 'a_valider', cle);
  assert.equal(t.TM1.etat, 'en_cours');
  assert.deepEqual(t.TM1.parts.map((p) => [p.id, p.etat]), [['TM1a', 'a_valider'], ['TM1b', 'a_faire']]);
  assert.equal(t.T07b.etat, 'a_faire');
  assert.equal(t.T07b.prochaine, true);
  for (const cle of ['T02h', 'T00c']) assert.equal(t[cle].etat, 'a_faire', cle);
  assert.equal(t['T02b, T02d, TS1'].etat, 'abandonnee');

  const av = m.avancement;
  assert.equal(av.global.pourcentage, 22);
  assert.equal(av.global.points.fait + av.global.points.a_valider, 15);
  assert.equal(av.global.total, 67);
  const jalon = (code) => av.jalons.find((j) => j.code === code).compte.pourcentage;
  assert.equal(jalon('J0'), 50);
  assert.equal(jalon('J1'), 38);
  const personne = (nom) => av.personnes.find((p) => p.nom === nom).compte.pourcentage;
  assert.equal(personne('Ahrmad'), 7);
  assert.equal(personne('Ibrahim'), 24);

  assert.deepEqual(m.attentes.map((a) => a.poste), ['Ahrmad — conduite', 'Ibrahim', 'Ibrahim', 'Ibrahim']);
  assert.equal(m.maintenant.length, 3);
  ['T02e + T02f', 'TM1a', 'T07b'].forEach((morceau, i) => assert.ok(m.maintenant[i].titre.includes(morceau), m.maintenant[i].titre));
  assert.equal(m.modifications[0].sha.slice(0, 7), COMMIT);
  assert.equal(m.modifications[0].personne, 'Ibrahim');

  // Prêtes ou bloquées : ce qui peut démarrer, et le chemin vers l'ARRÊT J1.
  const p = m.prochaine;
  assert.equal(p.cible.code, 'J1');
  assert.equal(p.cible.arret, 'ARRÊT J1 (bloquant)');
  assert.deepEqual(p.restent.map((x) => x.cle), ['T00c', 'T06a', 'T08a', 'T07b', 'T09a']);
  assert.deepEqual(p.chaine.map((x) => x.cle), ['T00c', 'T06a', 'T08a', 'T07b', 'T09a']);
  assert.deepEqual(p.pretes.map((g) => [g.personne, g.taches.map((x) => x.cle)]), [['Ahrmad', ['T00c', 'TS2']], ['Ibrahim', ['T05b']]]);
  assert.deepEqual(t.TS2.demarrage.conditions, ['images d\'Ahrmad']);
  assert.deepEqual(t.T07b.demarrage.attend, ['T08a']);

  // La courbe d'avancement : un point par jour, du 14/10 au jour des données ; les arrêts en objectifs.
  assert.deepEqual(m.courbe.jours.map((j) => [j.etiquette, j.valeur]),
    [['14/10', 1.5], ['15/10', 4.5], ['16/10', 9], ['17/10', 9], ['18/10', 11.9], ['19/10', 22.4]]);
  assert.deepEqual(m.courbe.jours[5].finies, ['TM1a', 'T05a', 'T07n', 'T07a']);   // la bulle de la conception, dans l'ordre du plan
  assert.deepEqual(m.courbe.objectifs.map((o) => [o.nom, o.valeur]), [['ARRÊT J1', 38.8], ['ARRÊT J2', 59.7]]);

  // Les tâches en cours de chacun : libellé, cases cochées et cases en tout, d'après les fiches.
  assert.deepEqual(m.tachesEnCours.map((p) => [p.personne, p.lignes.map((l) => [l.libelle, l.coches, l.total])]),
    [['Ahrmad', [['Conduite', 7, 11], ['Carte', 0, 8]]], ['Ibrahim', [['Prochaine', 0, 0]]]]);
});
