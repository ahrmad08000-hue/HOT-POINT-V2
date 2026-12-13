// Outil d'essai du tableau de bord (T00d), pas lancé par « node --test » : il faut Playwright et Chromium.
// Ouvre la page avec Chromium, attend le dessin, échoue à la moindre erreur de la page et enregistre une image.
//
//   node Tools/tableau/tests/capture_page.js --donnees <donnees.js | aucun> --sortie <image.png>
//        [--sombre] [--largeur <px>] [--contient <texte>]... [--remplacer-par <autre donnees.js>]
//
// La page et ses scripts sont recopiés avec les données dans un dossier temporaire (même arborescence),
// pour ne rien toucher dans Saved/Tableau. --largeur : la largeur de la fenêtre (1280 sinon) ; l'outil échoue
// si la page y déborde à droite de plus d'un pixel. --remplacer-par : une fois la page dessinée, remplace le
// fichier de données et attend que la page se redessine seule (sans rechargement), en gardant sa position.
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
  const o = { donnees: null, sortie: null, sombre: false, largeur: null, contient: [], remplacer: null };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--donnees') o.donnees = argv[++i];
    else if (a === '--sortie') o.sortie = argv[++i];
    else if (a === '--sombre') o.sombre = true;
    else if (a === '--largeur') o.largeur = Number(argv[++i]);
    else if (a === '--contient') o.contient.push(argv[++i]);
    else if (a === '--remplacer-par') o.remplacer = argv[++i];
    else throw new Error('Option inconnue : ' + a);
  }
  if (!o.donnees || !o.sortie) throw new Error('Il faut --donnees et --sortie');
  if (o.largeur !== null && !(Number.isInteger(o.largeur) && o.largeur > 0)) throw new Error('--largeur : un nombre entier de pixels');
  return o;
}

async function principal() {
  const o = lireOptions(process.argv.slice(2));
  const source = path.join(__dirname, '..');
  const dossier = fs.mkdtempSync(path.join(os.tmpdir(), 'tableau page-'));
  const page = path.join(dossier, 'Tools', 'tableau');
  const donnees = path.join(dossier, 'Saved', 'Tableau', 'donnees.js');
  fs.mkdirSync(page, { recursive: true });
  fs.mkdirSync(path.dirname(donnees), { recursive: true });
  for (const f of ['tableau.html', 'analyse.js', 'graphiques.js', 'affichage.js']) fs.copyFileSync(path.join(source, f), path.join(page, f));
  if (o.donnees !== 'aucun') fs.copyFileSync(o.donnees, donnees);

  const { chromium } = playwright();
  const navigateur = await chromium.launch();
  const erreurs = [];
  try {
    const contexte = await navigateur.newContext({ viewport: { width: o.largeur || 1280, height: 900 }, colorScheme: o.sombre ? 'dark' : 'light' });
    const onglet = await contexte.newPage();
    onglet.on('pageerror', (e) => erreurs.push('erreur de la page : ' + e.message));
    onglet.on('console', (m) => { if (m.type() === 'error' && !(o.donnees === 'aucun' && /ERR_FILE_NOT_FOUND|Failed to load/.test(m.text()))) erreurs.push('console : ' + m.text()); });
    let navigations = 0;
    onglet.on('framenavigated', (f) => { if (f === onglet.mainFrame()) navigations++; });
    await onglet.goto('file://' + path.join(page, 'tableau.html'));
    await onglet.waitForSelector('#contenu section', { timeout: 10000 });
    // Après chaque dessin, les barres, l'anneau et leurs chiffres glissent pendant 0,8 s : on attend qu'ils soient
    // arrivés. Puis deux images d'attente : la courbe est retracée à sa largeur réelle juste avant la première.
    await onglet.waitForTimeout(1000);
    await onglet.evaluate(() => new Promise((fini) => requestAnimationFrame(() => requestAnimationFrame(fini))));
    const texte = await onglet.evaluate(() => document.body.innerText);
    for (const attendu of o.contient) if (!texte.includes(attendu)) erreurs.push('texte absent de la page : ' + attendu);
    if (/\[object \w+\]/.test(texte)) erreurs.push('un objet affiché comme du texte (« [object … ] ») dans la page');
    if (await onglet.evaluate(() => typeof window.__pirate !== 'undefined')) erreurs.push('un script venu des données a tourné');
    if (o.largeur) {
      // Ce qui dépasse à droite de la fenêtre, hors des tableaux qui défilent seuls : de quoi savoir quoi corriger.
      const debord = await onglet.evaluate(() => {
        const largeur = document.documentElement.clientWidth;
        const fautifs = [...document.querySelectorAll('body *')]
          .filter((e) => e.getBoundingClientRect().right > largeur + 1 && !e.closest('.defile'))
          .slice(0, 5).map((e) => e.tagName.toLowerCase() + (typeof e.className === 'string' && e.className ? '.' + e.className.trim().split(/\s+/).join('.') : ''));
        return { exces: document.documentElement.scrollWidth - largeur, fautifs };
      });
      console.log('à ' + o.largeur + ' px : ' + (debord.exces > 1 ? 'déborde de ' + debord.exces + ' px' : 'aucun débordement'));
      if (debord.exces > 1) erreurs.push('la page déborde à droite de ' + debord.exces + ' px à ' + o.largeur + ' px de large : ' + debord.fautifs.join(', '));
    }

    if (o.remplacer) {
      await onglet.evaluate(() => window.scrollTo(0, 700));
      const avant = await onglet.evaluate(() => ({ y: window.scrollY, sous: document.getElementById('sous-titre').textContent }));
      fs.copyFileSync(o.remplacer, donnees);
      const debut = Date.now();
      await onglet.waitForFunction((s) => document.getElementById('sous-titre').textContent !== s, avant.sous, { timeout: 70000, polling: 500 });
      await onglet.waitForTimeout(1000);   // la fin des glissements
      const apres = await onglet.evaluate(() => ({ y: window.scrollY, sous: document.getElementById('sous-titre').textContent }));
      console.log('redessinée en ' + Math.round((Date.now() - debut) / 1000) + ' s, position ' + avant.y + ' → ' + apres.y + ', rechargements : ' + (navigations - 1));
      if (navigations !== 1) erreurs.push('la page s\'est rechargée');
      if (Math.abs(apres.y - avant.y) > 2) erreurs.push('la position dans la page a changé');
    }
    await onglet.screenshot({ path: o.sortie, fullPage: true });
    console.log('image : ' + o.sortie);
  } finally {
    await navigateur.close();
    fs.rmSync(dossier, { recursive: true, force: true });
  }
  if (erreurs.length) {
    console.error(erreurs.join('\n'));
    process.exit(1);
  }
}

principal().catch((e) => { console.error(e); process.exit(1); });
