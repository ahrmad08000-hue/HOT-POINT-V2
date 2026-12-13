// Outil d'essai du tableau de bord (T00d), pas lancé par « node --test » : il faut Playwright et Chromium.
// Joue les « nouveautés » dans Chromium, deux fois :
// 1. un onglet : 1re visite avec les données AVANT (aucune pastille), départ (onglet caché), arrivée des données APRÈS
//    pendant l'absence (le titre de l'onglet montre « (N) »), retour (bandeau et pastilles « nouveau ») ;
// 2. deux onglets : le 1er est quitté, les données APRÈS arrivent, un 2e double-clic ouvre un 2e onglet qui les montre ;
//    une fois le 2e lu et fermé, le 1er ne remontre pas ce qui y a été vu.
//
//   node Tools/tableau/tests/essai_nouveautes.js --avant <donnees.js> --apres <donnees.js> [--sortie <image.png>] [--sombre]
//
// Les deux fichiers de données doivent différer d'au moins un envoi. La page relit ses données toutes les 2 s
// (au lieu de 60) dans un dossier temporaire : rien n'est touché dans Saved/Tableau.
'use strict';
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { execSync } = require('node:child_process');

function playwright() {
  try { return require('playwright'); } catch (e) {
    return require(path.join(execSync('npm root -g').toString().trim(), 'playwright'));
  }
}

function lireOptions(argv) {
  const o = { avant: null, apres: null, sortie: null, sombre: false };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--avant') o.avant = argv[++i];
    else if (a === '--apres') o.apres = argv[++i];
    else if (a === '--sortie') o.sortie = argv[++i];
    else if (a === '--sombre') o.sombre = true;
    else throw new Error('Option inconnue : ' + a);
  }
  if (!o.avant || !o.apres) throw new Error('Il faut --avant et --apres');
  return o;
}

async function principal() {
  const o = lireOptions(process.argv.slice(2));
  const source = path.join(__dirname, '..');
  const dossier = fs.mkdtempSync(path.join(os.tmpdir(), 'tableau nouveautes-'));
  const page = path.join(dossier, 'Tools', 'tableau');
  const donnees = path.join(dossier, 'Saved', 'Tableau', 'donnees.js');
  fs.mkdirSync(page, { recursive: true });
  fs.mkdirSync(path.dirname(donnees), { recursive: true });
  for (const f of ['analyse.js', 'graphiques.js', 'affichage.js']) fs.copyFileSync(path.join(source, f), path.join(page, f));
  const html = fs.readFileSync(path.join(source, 'tableau.html'), 'utf8');
  if (!html.includes('intervalleS: 60')) throw new Error('tableau.html : « intervalleS: 60 » introuvable');
  fs.writeFileSync(path.join(page, 'tableau.html'), html.replace('intervalleS: 60', 'intervalleS: 2'));
  fs.copyFileSync(o.avant, donnees);

  const { chromium } = playwright();
  const navigateur = await chromium.launch();
  const erreurs = [];
  const verifier = (vrai, message) => { if (!vrai) erreurs.push(message); };
  try {
    const contexte = () => navigateur.newContext({ viewport: { width: 1280, height: 900 }, colorScheme: o.sombre ? 'dark' : 'light' });
    const ouvrir = async (ctx) => {
      const onglet = await ctx.newPage();
      onglet.on('pageerror', (e) => erreurs.push('erreur de la page : ' + e.message));
      onglet.on('console', (m) => { if (m.type() === 'error') erreurs.push('console : ' + m.text()); });
      await onglet.goto('file://' + path.join(page, 'tableau.html'));
      await onglet.waitForSelector('#contenu section');
      return onglet;
    };
    // Chromium sans écran ne cache jamais un onglet : on simule le départ et le retour.
    const visibilite = (onglet, cachee) => onglet.evaluate((c) => {
      Object.defineProperty(document, 'visibilityState', { value: c ? 'hidden' : 'visible', configurable: true });
      Object.defineProperty(document, 'hidden', { value: c, configurable: true });
      document.dispatchEvent(new Event('visibilitychange'));
    }, cachee);
    const pastilles = (onglet) => onglet.evaluate(() => document.querySelectorAll('.nouveau').length);
    const bandeau = (onglet) => onglet.evaluate(() => (document.querySelector('.alerte.nouveautes') || {}).textContent || '');
    // 1re visite avec AVANT, départ, puis APRÈS arrive pendant l'absence : « (N) » dans le titre de l'onglet.
    const visiterPuisPartir = async (ctx) => {
      fs.copyFileSync(o.avant, donnees);
      const onglet = await ouvrir(ctx);
      verifier(await pastilles(onglet) === 0, 'des pastilles « nouveau » à la première visite');
      await visibilite(onglet, true);
      verifier(await onglet.evaluate(() => !!localStorage.getItem('point-chaud.tableau.vu')), 'rien de gardé au départ de la page');
      fs.copyFileSync(o.apres, donnees);
      await onglet.waitForFunction(() => /^\(\d+\) /.test(document.title), null, { timeout: 15000 });
      return onglet;
    };

    // 1. Un onglet : retour après l'arrivée des envois.
    const seul = await visiterPuisPartir(await contexte());
    console.log('un onglet, pendant l\'absence, titre : ' + await seul.title());
    await visibilite(seul, false);
    await seul.waitForFunction(() => !/^\(\d+\) /.test(document.title), null, { timeout: 5000 });
    console.log('au retour : ' + await pastilles(seul) + ' pastilles · ' + (await bandeau(seul) || 'pas de bandeau'));
    verifier(await pastilles(seul) > 0 && await bandeau(seul), 'pas de pastille ni de bandeau au retour');
    if (o.sortie) {
      await seul.evaluate(() => document.querySelectorAll('details.jalon-taches').forEach((d) => { d.open = true; }));
      await seul.screenshot({ path: o.sortie, fullPage: true });
      console.log('image : ' + o.sortie);
    }

    // 2. Deux onglets (mémoire du navigateur neuve) : le 2e montre les nouveautés, puis le 1er ne les remontre pas.
    const ctx = await contexte();
    const premier = await visiterPuisPartir(ctx);
    const second = await ouvrir(ctx);
    console.log('deux onglets : le 2e montre ' + await pastilles(second) + ' pastilles');
    verifier(await pastilles(second) > 0, 'le 2e onglet ne montre pas les nouveautés');
    // Le 2e onglet écrit ce qu'il a vu dans la mémoire du navigateur en se fermant ; l'écriture arrive au 1er un peu
    // après (quelques dizaines de ms). Le 1er ne revient qu'une fois qu'il la voit : en vrai, on change d'onglet bien
    // plus lentement que ça.
    const vuAvant = await premier.evaluate(() => localStorage.getItem('point-chaud.tableau.vu'));
    await second.close({ runBeforeUnload: true });
    await premier.waitForFunction((a) => localStorage.getItem('point-chaud.tableau.vu') !== a, vuAvant, { timeout: 5000 });
    await visibilite(premier, false);
    await premier.waitForFunction(() => !/^\(\d+\) /.test(document.title), null, { timeout: 5000 });
    console.log('retour sur le 1er : ' + await pastilles(premier) + ' pastilles');
    verifier(await pastilles(premier) === 0, 'le 1er onglet remontre des nouveautés déjà vues dans le 2e');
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
