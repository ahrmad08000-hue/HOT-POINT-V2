// Outil d'essai du tableau de bord (T00d), pas lancé par « node --test » : il faut Playwright et Chromium.
// Joue les animations de la partie « Avancement » dans Chromium, la page relisant ses données toutes les 2 s
// (au lieu de 60), avec trois versions des données fabriquées à partir de celles qu'on lui donne :
// - v1 : les mêmes, lues maintenant ;
// - v2 : v1, plus « 20/10 | T05b (essai) » dans les tâches terminées de _JOURNAL_COLLAB.md, et la première case vide
//   de la liste « Terminé quand » de T02e-conduite-gta5.md cochée ;
// - v3 : v2, lue une minute plus tard (rien d'autre ne change).
// Il suit la barre d'Ibrahim (la largeur de sa partie faite) et les étiquettes de différence, et vérifie :
// 1. à l'ouverture, elle se remplit depuis zéro : moins de 90 % de sa largeur finale après 150 ms, sa largeur finale
//    (à 1 px près) après 1,2 s, sans étiquette ;
// 2. avec v2, elle glisse : entre l'ancienne et la nouvelle largeur après 150 ms, la nouvelle après 1,2 s ;
//    « +1 case » (Conduite) et « +… % » (Ibrahim) sont là, puis partis après 10,5 s ;
// 3. avec v3, rien ne bouge : pas d'étiquette, largeur finale dès 50 ms ;
// 4. si v1 arrive onglet caché, l'animation se joue au retour : entre les deux largeurs après 150 ms, finale après 1,2 s ;
// 4 bis. un second dessin juste après un retour sur l'onglet : la barre ne revient pas en arrière et ne saute pas au bout ;
// 5. avec « réduire les animations », largeur finale dès 50 ms, à l'ouverture comme avec v2, et l'étiquette est là.
// Il échoue à la moindre erreur de la page.
//
//   node Tools/tableau/tests/essai_animations.js --donnees <donnees.js> [--sortie <image.png>] [--sombre] [--largeur <px>]
//
// --sortie : une image de la page avec les étiquettes de v2. La page et ses données sont recopiées dans un dossier
// temporaire : rien n'est touché dans Saved/Tableau.
'use strict';
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const vm = require('node:vm');
const { execSync } = require('node:child_process');
const A = require(path.join(__dirname, '..', 'analyse.js'));

const JOURNAL = 'TASKS/_JOURNAL_COLLAB.md';
const FICHE = 'TASKS/T02e-conduite-gta5.md';

function playwright() {
  try { return require('playwright'); } catch (e) {
    return require(path.join(execSync('npm root -g').toString().trim(), 'playwright'));
  }
}

function lireOptions(argv) {
  const o = { donnees: null, sortie: null, sombre: false, largeur: 1280 };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--donnees') o.donnees = argv[++i];
    else if (a === '--sortie') o.sortie = argv[++i];
    else if (a === '--sombre') o.sombre = true;
    else if (a === '--largeur') o.largeur = Number(argv[++i]);
    else throw new Error('Option inconnue : ' + a);
  }
  if (!o.donnees) throw new Error('Il faut --donnees');
  if (!(Number.isInteger(o.largeur) && o.largeur > 0)) throw new Error('--largeur : un nombre entier de pixels');
  return o;
}

// ---------- Les trois versions des données ----------

function lireDonnees(chemin) {
  const contexte = { window: {} };
  vm.runInNewContext(fs.readFileSync(chemin, 'utf8'), contexte);
  if (!contexte.window.TABLEAU_DONNEES) throw new Error(chemin + ' : pas de TABLEAU_DONNEES');
  // Copie en objets ordinaires : ceux du contexte de vm ont d'autres prototypes.
  return JSON.parse(JSON.stringify(contexte.window.TABLEAU_DONNEES));
}

// Change un document de main (textes en base64, comme les écrit collecter.sh).
function modifier(donnees, chemin, changer) {
  const avant = donnees.fichiers && donnees.fichiers.main && donnees.fichiers.main[chemin];
  if (!avant) throw new Error('données : ' + chemin + ' absent de main');
  donnees.fichiers.main[chemin] = Buffer.from(changer(Buffer.from(avant, 'base64').toString('utf8').split('\n')).join('\n'), 'utf8').toString('base64');
}

// v2 : T05b finie dans le journal d'Ibrahim, et une case de plus cochée dans la fiche de la conduite.
// « essai » nomme la version : la page ne le lit pas, l'essai s'en sert pour reconnaître le dessin qui l'a lue.
function versionDeux(v1) {
  const v2 = Object.assign(JSON.parse(JSON.stringify(v1)), { essai: 'v2' });
  modifier(v2, JOURNAL, (lignes) => {
    const titre = lignes.findIndex((l) => /^##\s+Tâches terminées/.test(l));
    const separation = lignes.findIndex((l, i) => titre >= 0 && i > titre && /^\|\s*:?-/.test(l));
    if (separation < 0) throw new Error(JOURNAL + ' : tableau « Tâches terminées » introuvable');
    const colonnes = lignes[separation].split('|').length - 2;
    lignes.splice(separation + 1, 0, '| ' + ['20/10', 'T05b (essai)'].concat(Array(Math.max(0, colonnes - 2)).fill('—')).join(' | ') + ' |');
    return lignes;
  });
  modifier(v2, FICHE, (lignes) => {
    const titre = lignes.findIndex((l) => /^##\s+Terminé quand/.test(l));
    const fin = lignes.findIndex((l, i) => i > titre && /^##\s/.test(l));
    const caseVide = lignes.findIndex((l, i) => titre >= 0 && i > titre && (fin < 0 || i < fin) && /^\s*[-*]\s+\[ \]/.test(l));
    if (caseVide < 0) throw new Error(FICHE + ' : pas de case vide dans « Terminé quand »');
    lignes[caseVide] = lignes[caseVide].replace('[ ]', '[x]');
    return lignes;
  });
  return v2;
}

// Ce que la page doit montrer pour une version : le pourcentage d'Ibrahim et les cases de la ligne « Conduite ».
function chiffres(donnees) {
  const m = A.analyser(donnees, donnees.collecte);
  if (m.erreurs.length) throw new Error('données illisibles : ' + m.erreurs.map((e) => e.message).join(' · '));
  const ibrahim = m.avancement.personnes.find((p) => p.nom === 'Ibrahim');
  const conduite = m.tachesEnCours.flatMap((p) => p.lignes).find((l) => l.libelle === 'Conduite');
  if (!ibrahim || !conduite) throw new Error('données : pas de ligne Ibrahim ou « Conduite » dans la partie Avancement');
  return { ibrahim: ibrahim.compte.pourcentage, cases: conduite.coches };
}

// ---------- Outils posés dans la page avant ses scripts ----------

// Chaque dessin (remplacement de #contenu) est noté avec son instant et la version des données lue. __suivre(version,
// instants) attend le prochain dessin (de cette version si elle est donnée), 15 s au plus, et mesure la barre d'Ibrahim
// à ces instants (ms après lui) : sa partie faite à l'écran, et celle d'un double tout neuf, qui n'a pas de transition
// et donne donc la largeur finale ; puis les étiquettes de différence.
function outilsDeLaPage() {
  const dessins = [];
  const attentes = [];
  const attendre = (t) => new Promise((fini) => setTimeout(fini, Math.max(0, t - performance.now())));
  const faite = (barre) => [...barre.querySelectorAll('.seg-fait, .seg-a_valider')].reduce((s, e) => s + e.getBoundingClientRect().width, 0);
  const etiquette = (chiffre) => {
    const d = chiffre && chiffre.querySelector('.delta');
    return d ? d.textContent : null;
  };
  function mesurer(t0) {
    const barre = document.querySelector('.barre[aria-label^="Ibrahim :"]');
    if (!barre) return { erreur: 'barre d\'Ibrahim introuvable' };
    const cadre = document.createElement('div');
    cadre.style.cssText = 'position: fixed; left: 0; top: 0; visibility: hidden; width: ' + barre.getBoundingClientRect().width + 'px';
    cadre.append(barre.cloneNode(true));
    document.body.append(cadre);
    const finale = faite(cadre.firstChild);
    cadre.remove();
    const conduite = document.querySelector('.petite-barre[aria-label^="Conduite"]');
    return {
      apres: Math.round(performance.now() - t0),
      actuelle: faite(barre),
      finale,
      ibrahim: etiquette(barre.nextElementSibling),
      conduite: etiquette(conduite && conduite.nextElementSibling),
      etiquettes: [...document.querySelectorAll('.delta')].map((d) => d.textContent),
    };
  }
  new MutationObserver((changements) => {
    if (!changements.some((c) => c.target.id === 'contenu')) return;
    const dessin = { t: performance.now(), version: (window.TABLEAU_DONNEES || {}).essai };
    dessins.push(dessin);
    for (const a of attentes.filter((x) => !x.version || x.version === dessin.version)) {
      attentes.splice(attentes.indexOf(a), 1);
      Promise.all(a.instants.map((d) => attendre(dessin.t + d).then(() => mesurer(dessin.t))))
        .then((mesures) => a.fini({ t0: dessin.t, mesures }));
    }
  }).observe(document, { childList: true, subtree: true });
  window.__suivre = (version, instants) => new Promise((fini) => {
    const a = { version, instants, fini };
    attentes.push(a);
    setTimeout(() => {
      if (!attentes.includes(a)) return;
      attentes.splice(attentes.indexOf(a), 1);
      fini({ erreur: 'aucun dessin ' + (version ? 'de ' + version + ' ' : '') + 'en 15 s' });
    }, 15000);
  });
  window.__mesurerA = (t0, apres) => attendre(t0 + apres).then(() => mesurer(t0));
  window.__ouverture = window.__suivre(null, [50, 150, 1200]);
}

// ---------- L'essai ----------

async function principal() {
  const o = lireOptions(process.argv.slice(2));
  const v1 = Object.assign(lireDonnees(o.donnees), { collecte: Math.floor(Date.now() / 1000), essai: 'v1' });
  const v2 = versionDeux(v1);
  const v3 = Object.assign(JSON.parse(JSON.stringify(v2)), { collecte: v2.collecte + 60, essai: 'v3' });
  const c1 = chiffres(v1);
  const c2 = chiffres(v2);
  if (c2.cases !== c1.cases + 1 || !(c2.ibrahim > c1.ibrahim)) {
    throw new Error('données : v2 devrait cocher une case de plus et faire monter Ibrahim (' + JSON.stringify([c1, c2]) + ')');
  }
  const hausse = '+' + (c2.ibrahim - c1.ibrahim) + ' %';
  const baisse = '\u2212' + (c2.ibrahim - c1.ibrahim) + ' %';
  console.log('Ibrahim : ' + c1.ibrahim + ' % (v1) → ' + c2.ibrahim + ' % (v2) ; Conduite : ' + c1.cases + ' → ' + c2.cases + ' cases');

  const source = path.join(__dirname, '..');
  const dossier = fs.mkdtempSync(path.join(os.tmpdir(), 'tableau animations-'));
  const page = path.join(dossier, 'Tools', 'tableau');
  const donnees = path.join(dossier, 'Saved', 'Tableau', 'donnees.js');
  fs.mkdirSync(page, { recursive: true });
  fs.mkdirSync(path.dirname(donnees), { recursive: true });
  for (const f of ['analyse.js', 'graphiques.js', 'affichage.js']) fs.copyFileSync(path.join(source, f), path.join(page, f));
  const html = fs.readFileSync(path.join(source, 'tableau.html'), 'utf8');
  if (!html.includes('intervalleS: 60')) throw new Error('tableau.html : « intervalleS: 60 » introuvable');
  fs.writeFileSync(path.join(page, 'tableau.html'), html.replace('intervalleS: 60', 'intervalleS: 2'));
  // Écrit puis renomme : la page, qui relit toutes les 2 s, ne lit jamais un fichier à moitié écrit.
  const ecrire = (d) => {
    fs.writeFileSync(donnees + '.tmp', 'window.TABLEAU_DONNEES = ' + JSON.stringify(d) + ';\n');
    fs.renameSync(donnees + '.tmp', donnees);
  };

  const { chromium } = playwright();
  const navigateur = await chromium.launch();
  const erreurs = [];
  const verifier = (vrai, message) => { if (!vrai) erreurs.push(message); };
  const px = (x) => Math.round(x * 10) / 10 + ' px';
  const entre = (x, a, b) => x > Math.min(a, b) + 1 && x < Math.max(a, b) - 1;
  const aUnPixel = (m) => Math.abs(m.actuelle - m.finale) <= 1;
  try {
    const ouvrir = async (options) => {
      const ctx = await navigateur.newContext(Object.assign({ viewport: { width: o.largeur, height: 900 }, colorScheme: o.sombre ? 'dark' : 'light' }, options));
      await ctx.addInitScript(outilsDeLaPage);
      const onglet = await ctx.newPage();
      onglet.on('pageerror', (e) => erreurs.push('erreur de la page : ' + e.message));
      onglet.on('console', (m) => { if (m.type() === 'error') erreurs.push('console : ' + m.text()); });
      await onglet.goto('file://' + path.join(page, 'tableau.html'));
      return onglet;
    };
    // Chromium sans écran ne cache jamais un onglet : on simule le départ et le retour.
    const cacher = (onglet) => onglet.evaluate(() => {
      Object.defineProperty(document, 'visibilityState', { value: 'hidden', configurable: true });
      Object.defineProperty(document, 'hidden', { value: true, configurable: true });
      document.dispatchEvent(new Event('visibilitychange'));
    });
    // Retour sur l'onglet (il redessine la page) ; « encore » ms plus tard, un second retour, donc un second dessin.
    const revenir = (onglet, instants, encore) => onglet.evaluate(({ instants, encore }) => {
      const suivi = window.__suivre(null, instants);
      const montrer = () => {
        Object.defineProperty(document, 'visibilityState', { value: 'visible', configurable: true });
        Object.defineProperty(document, 'hidden', { value: false, configurable: true });
        document.dispatchEvent(new Event('visibilitychange'));
      };
      montrer();
      if (encore) setTimeout(montrer, encore);
      return suivi;
    }, { instants, encore });
    // Un suivi sans dessin, ou une barre d'Ibrahim introuvable, arrête l'essai avec la raison.
    const verifie = (suivi) => {
      const erreur = suivi.erreur || (suivi.mesures || [suivi]).map((m) => m.erreur).find(Boolean);
      if (erreur) throw new Error(erreur);
      return suivi;
    };
    // Les données passent à la version donnée ; rend les mesures du dessin qui la lit (inscrit avant l'écriture).
    const passerA = async (onglet, d, instants) => {
      await onglet.evaluate(({ version, instants }) => { window.__attente = window.__suivre(version, instants); }, { version: d.essai, instants });
      ecrire(d);
      return verifie(await onglet.evaluate(() => window.__attente));
    };
    const maintenant = async (onglet) => verifie(await onglet.evaluate(() => window.__mesurerA(performance.now(), 0)));

    // 1. Ouverture : la barre se remplit depuis zéro, sans étiquette.
    ecrire(v1);
    const onglet = await ouvrir({});
    const [o50, o150, o1200] = verifie(await onglet.evaluate(() => window.__ouverture)).mesures;
    console.log('1. ouverture : 150 ms → ' + px(o150.actuelle) + ' sur ' + px(o150.finale) + ', 1,2 s → ' + px(o1200.actuelle) + ' ; étiquettes : ' + (o1200.etiquettes.join(', ') || 'aucune'));
    verifier(o150.actuelle < 0.9 * o150.finale, '1. à l\'ouverture, la barre d\'Ibrahim est déjà à ' + px(o150.actuelle) + ' sur ' + px(o150.finale) + ' après 150 ms (moins de 90 % attendu)');
    verifier(aUnPixel(o1200), '1. à l\'ouverture, la barre d\'Ibrahim est à ' + px(o1200.actuelle) + ' après 1,2 s, pas à sa largeur finale ' + px(o1200.finale));
    verifier(![o50, o150, o1200].some((m) => m.etiquettes.length), '1. des étiquettes à l\'ouverture : ' + o1200.etiquettes.join(', '));

    // 2. v2 : la barre glisse de l'ancienne largeur à la nouvelle ; étiquettes pendant 10 s.
    const avant2 = (await maintenant(onglet)).actuelle;
    const deux = await passerA(onglet, v2, [150, 1200]);
    const [d150, d1200] = deux.mesures;
    console.log('2. v2 : ' + px(avant2) + ' → 150 ms : ' + px(d150.actuelle) + ' → 1,2 s : ' + px(d1200.actuelle) + ' (finale ' + px(d1200.finale) + ') ; étiquettes : ' + (d1200.etiquettes.join(', ') || 'aucune'));
    verifier(entre(d150.actuelle, avant2, d150.finale), '2. avec v2, la barre d\'Ibrahim est à ' + px(d150.actuelle) + ' après 150 ms, pas entre ' + px(avant2) + ' et ' + px(d150.finale));
    verifier(aUnPixel(d1200), '2. avec v2, la barre d\'Ibrahim est à ' + px(d1200.actuelle) + ' après 1,2 s, pas à la nouvelle largeur ' + px(d1200.finale));
    verifier(d1200.conduite === '+1 case', '2. étiquette de la ligne Conduite : ' + d1200.conduite + ' (« +1 case » attendu)');
    verifier(d1200.ibrahim === hausse, '2. étiquette d\'Ibrahim : ' + d1200.ibrahim + ' (« ' + hausse + ' » attendu)');
    if (o.sortie) {
      await onglet.screenshot({ path: o.sortie });
      console.log('image : ' + o.sortie);
    }
    const d10 = verifie(await onglet.evaluate((t0) => window.__mesurerA(t0, 10500), deux.t0));
    console.log('   après 10,5 s : ' + (d10.etiquettes.join(', ') || 'plus d\'étiquette'));
    verifier(!d10.etiquettes.length, '2. étiquettes encore là après 10,5 s : ' + d10.etiquettes.join(', '));

    // 3. v3 : rien ne change, rien ne bouge.
    const avant3 = (await maintenant(onglet)).actuelle;
    const [t50, t1000] = (await passerA(onglet, v3, [50, 1000])).mesures;
    console.log('3. v3 : ' + px(avant3) + ' → 50 ms : ' + px(t50.actuelle) + ' (finale ' + px(t50.finale) + ') ; étiquettes : ' + (t1000.etiquettes.join(', ') || 'aucune'));
    verifier(aUnPixel(t50) && Math.abs(t50.actuelle - avant3) <= 1, '3. avec v3, la barre d\'Ibrahim bouge : ' + px(avant3) + ' avant, ' + px(t50.actuelle) + ' après 50 ms, finale ' + px(t50.finale));
    verifier(!t50.etiquettes.length && !t1000.etiquettes.length, '3. des étiquettes sans changement : ' + t50.etiquettes.concat(t1000.etiquettes).join(', '));

    // 4. v1 arrive onglet caché : rien ne se joue avant le retour, puis l'animation part de ce qui a été vu.
    const avant4 = (await maintenant(onglet)).actuelle;
    await cacher(onglet);
    await passerA(onglet, v1, [0]);
    const [q150, q1200] = verifie(await revenir(onglet, [150, 1200], 0)).mesures;
    console.log('4. retour après v1 onglet caché : ' + px(avant4) + ' → 150 ms : ' + px(q150.actuelle) + ' → 1,2 s : ' + px(q1200.actuelle) + ' (finale ' + px(q1200.finale) + ') ; étiquettes : ' + (q1200.etiquettes.join(', ') || 'aucune'));
    verifier(entre(q150.actuelle, avant4, q150.finale), '4. au retour, la barre d\'Ibrahim est à ' + px(q150.actuelle) + ' après 150 ms, pas entre ' + px(avant4) + ' et ' + px(q150.finale));
    verifier(aUnPixel(q1200), '4. au retour, la barre d\'Ibrahim est à ' + px(q1200.actuelle) + ' après 1,2 s, pas à sa largeur finale ' + px(q1200.finale));
    verifier(q1200.conduite === '\u22121 case' && q1200.ibrahim === baisse, '4. étiquettes au retour : ' + q1200.conduite + ' et ' + q1200.ibrahim + ' (« −1 case » et « ' + baisse + ' » attendues)');

    // 4 bis. Un second dessin 60 ms après le retour : la barre continue son chemin, sans revenir ni sauter au bout.
    const avantBis = (await maintenant(onglet)).actuelle;
    await cacher(onglet);
    await passerA(onglet, v2, [0]);
    const suite = verifie(await revenir(onglet, [40, 80, 150, 300, 600, 1200], 60)).mesures;
    const finaleBis = suite[suite.length - 1].finale;
    const sens = Math.sign(finaleBis - avantBis);
    console.log('4 bis. retour puis second dessin à 60 ms : ' + px(avantBis) + ' → ' + suite.map((m) => m.apres + ' ms : ' + px(m.actuelle)).join(' → ') + ' (finale ' + px(finaleBis) + ')');
    verifier(sens !== 0, '4 bis. v2 ne change pas la barre d\'Ibrahim');
    verifier(suite.every((m, i) => i === 0 || (m.actuelle - suite[i - 1].actuelle) * sens >= -0.5), '4 bis. la barre revient en arrière après le second dessin');
    verifier((suite[1].actuelle - avantBis) / (finaleBis - avantBis) < 0.7, '4 bis. la barre saute au bout au second dessin (' + px(suite[1].actuelle) + ' après 80 ms)');
    verifier(entre(suite[2].actuelle, avantBis, finaleBis), '4 bis. la barre n\'est pas entre ' + px(avantBis) + ' et ' + px(finaleBis) + ' après 150 ms : ' + px(suite[2].actuelle));
    verifier(aUnPixel(suite[suite.length - 1]), '4 bis. la barre n\'est pas à sa largeur finale après 1,2 s');

    // 5. « Réduire les animations » : tout est à sa place dès le dessin, l'étiquette reste.
    ecrire(v1);
    const calme = await ouvrir({ reducedMotion: 'reduce' });
    const r50 = verifie(await calme.evaluate(() => window.__ouverture)).mesures[0];
    const [s50] = (await passerA(calme, v2, [50])).mesures;
    console.log('5. réduire les animations : ouverture 50 ms → ' + px(r50.actuelle) + ' (finale ' + px(r50.finale) + ') ; v2 50 ms → ' + px(s50.actuelle) + ' (finale ' + px(s50.finale) + ') ; étiquettes : ' + (s50.etiquettes.join(', ') || 'aucune'));
    verifier(aUnPixel(r50), '5. réduire les animations : à l\'ouverture, la barre d\'Ibrahim glisse (' + px(r50.actuelle) + ' après 50 ms, finale ' + px(r50.finale) + ')');
    verifier(aUnPixel(s50), '5. réduire les animations : avec v2, la barre d\'Ibrahim glisse (' + px(s50.actuelle) + ' après 50 ms, finale ' + px(s50.finale) + ')');
    verifier(!r50.etiquettes.length, '5. réduire les animations : des étiquettes à l\'ouverture');
    verifier(s50.conduite === '+1 case' && s50.ibrahim === hausse, '5. réduire les animations : étiquettes ' + s50.conduite + ' et ' + s50.ibrahim + ' (« +1 case » et « ' + hausse + ' » attendues)');
  } finally {
    await navigateur.close();
    fs.rmSync(dossier, { recursive: true, force: true });
  }
  if (erreurs.length) {
    console.error(erreurs.join('\n'));
    process.exit(1);
  }
  console.log('essai réussi');
}

principal().catch((e) => { console.error(e); process.exit(1); });
