/* POINT CHAUD — maquette du salon (15/11) : briques communes dessinées en SVG (aucune image extérieure). */
(function(){
const W = window;

/* ---------- pictogrammes (24 x 24, trait ou plein) ---------- */
const P = {
  flamme:'<path d="M12 1.5c1.2 4.2 5.8 6.3 5.8 11.6A5.8 5.8 0 0 1 6.2 13c0-3.2 2-4.4 2.3-7.4 1.9 1.2 2.9 3.2 2.9 5.4 1.3-2.4 1.6-5.6.6-9.5z" fill="currentColor"/><path d="M12 22c-2 0-3.3-1.4-3.3-3.2 0-1.9 1.6-2.6 2.2-4.4 1.6 1 2.7 2.3 2.7 4 .6-.6.8-1.4.8-2.2 1 .8 1 1.6 1 2.6 0 1.8-1.4 3.2-3.4 3.2z" fill="#FFE2B0" opacity=".9"/>',
  billet:'<rect x="2" y="6" width="20" height="12" rx="2" fill="none" stroke="currentColor" stroke-width="2"/><circle cx="12" cy="12" r="3" fill="none" stroke="currentColor" stroke-width="2"/><path d="M5 9v6M19 9v6" stroke="currentColor" stroke-width="2"/>',
  sale:'<rect x="2" y="6" width="20" height="12" rx="2" fill="none" stroke="currentColor" stroke-width="2"/><circle cx="12" cy="12" r="3" fill="none" stroke="currentColor" stroke-width="2"/><path d="M15 15c2-1 4 .5 5 2.5-2 .5-4 .5-5.5-.5z" fill="currentColor"/><circle cx="6" cy="9" r="1.6" fill="currentColor"/>',
  cadenas:'<rect x="5" y="11" width="14" height="10" rx="2" fill="currentColor"/><path d="M8 11V8a4 4 0 0 1 8 0v3" fill="none" stroke="currentColor" stroke-width="2.4"/>',
  check:'<path d="M4 12.5l5 5L20 6.5" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>',
  plus:'<path d="M12 4v16M4 12h16" stroke="currentColor" stroke-width="3" stroke-linecap="round"/>',
  etoile:'<path d="M12 2.5l2.9 6 6.6.8-4.9 4.5 1.3 6.5L12 17l-5.9 3.3 1.3-6.5L2.5 9.3l6.6-.8z" fill="currentColor"/>',
  reglages:'<circle cx="12" cy="12" r="3.2" fill="none" stroke="currentColor" stroke-width="2.2"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M4.9 4.9l2.1 2.1M17 17l2.1 2.1M4.9 19.1L7 17M17 7l2.1-2.1" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"/>',
  sac:'<rect x="4.5" y="4" width="15" height="17.5" rx="5" fill="currentColor"/><path d="M4.5 10.5h15" stroke="#0B0F1A" stroke-width="1.6" opacity=".5"/><rect x="7.5" y="13.5" width="9" height="5.5" rx="1.5" fill="#0B0F1A" opacity=".45"/><rect x="1.8" y="12" width="2.7" height="7.5" rx="1.3" fill="currentColor"/><rect x="19.5" y="12" width="2.7" height="7.5" rx="1.3" fill="currentColor"/>',
  gilet:'<path d="M7 3l2.5 3h5L17 3l4 3v13l-3 2H6l-3-2V6z" fill="currentColor"/><path d="M12 7v13" stroke="#0B0F1A" stroke-width="1.6" opacity=".5"/><rect x="5.5" y="11" width="4" height="3" fill="#0B0F1A" opacity=".45"/><rect x="14.5" y="11" width="4" height="3" fill="#0B0F1A" opacity=".45"/>',
  soin:'<rect x="2.5" y="7" width="19" height="14" rx="2.5" fill="none" stroke="currentColor" stroke-width="2.2"/><path d="M9 7V4h6v3M12 10.5v7M8.5 14h7" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"/>',
  pansement:'<rect x="1.8" y="8" width="20.4" height="8" rx="4" transform="rotate(-35 12 12)" fill="currentColor"/><rect x="8.5" y="9.5" width="7" height="5" rx="1" transform="rotate(-35 12 12)" fill="#0B0F1A" opacity=".4"/>',
  seringue:'<path d="M4 20l3-3M6 18l9-9 3 3-9 9H6zM14 5l5 5M16.5 2.5l5 5" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round"/>',
  crochet:'<path d="M3 19L14 8M14 8l2-2 2 1 1 2-2 2M7 15l-1.5 1.5" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"/><path d="M17 3l4 4" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"/>',
  pdb:'<path d="M5 21L17 5c1-1.4 3-1.2 3.6.4M17 5l-2-.6" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>',
  disqueuse:'<circle cx="8" cy="15" r="6" fill="none" stroke="currentColor" stroke-width="2.2"/><circle cx="8" cy="15" r="1.6" fill="currentColor"/><path d="M11 12l8-8 2 2-8 8" fill="currentColor"/>',
  fumi:'<rect x="8" y="9" width="8" height="13" rx="2" fill="currentColor"/><rect x="9.5" y="5.5" width="5" height="3.5" fill="currentColor"/><path d="M16 5c2-2 4-1 5 1M17 9c2 0 3 1 3 2" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" opacity=".7"/>',
  plaque:'<path d="M5 3h14v12l-7 6-7-6z" fill="currentColor"/><path d="M8 7h8M8 11h8" stroke="#0B0F1A" stroke-width="1.6" opacity=".5"/>',
  poche:'<path d="M5 4h14v9a7 7 0 0 1-14 0z" fill="none" stroke="currentColor" stroke-width="2.2"/><rect x="9" y="9" width="6" height="5" rx="1" fill="currentColor"/><path d="M10.2 9V7.8a1.8 1.8 0 0 1 3.6 0V9" fill="none" stroke="currentColor" stroke-width="1.6"/>',
  voiture:'<path d="M3 15l2-5c.4-1 1.3-1.6 2.3-1.6h9.4c1 0 1.9.6 2.3 1.6l2 5v4h-3v-2H6v2H3z" fill="currentColor"/><circle cx="7" cy="15" r="1.6" fill="#0B0F1A"/><circle cx="17" cy="15" r="1.6" fill="#0B0F1A"/><path d="M6.5 11.5h11" stroke="#0B0F1A" stroke-width="1.4" opacity=".5"/>',
  menottes:'<circle cx="7" cy="14" r="4.5" fill="none" stroke="currentColor" stroke-width="2.4"/><circle cx="17" cy="14" r="4.5" fill="none" stroke="currentColor" stroke-width="2.4"/><path d="M11 9.5c.6-2 1.4-2 2 0" fill="none" stroke="currentColor" stroke-width="2.2"/>',
  insigne:'<path d="M12 2l8 3v6c0 5-3.5 9-8 11-4.5-2-8-6-8-11V5z" fill="currentColor"/><path d="M12 7l1.4 2.9 3.1.4-2.3 2.2.6 3.1L12 14l-2.8 1.6.6-3.1-2.3-2.2 3.1-.4z" fill="#0B0F1A" opacity=".55"/>',
  radio:'<rect x="6" y="6" width="12" height="16" rx="2" fill="currentColor"/><path d="M9 6V2" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"/><rect x="8.5" y="9" width="7" height="4" rx="1" fill="#0B0F1A" opacity=".55"/><circle cx="12" cy="17.5" r="1.6" fill="#0B0F1A" opacity=".55"/>',
  herse:'<path d="M2 17h20" stroke="currentColor" stroke-width="2.4"/><path d="M4 17l2-6 2 6M10 17l2-6 2 6M16 17l2-6 2 6" fill="currentColor"/>',
  barrage:'<rect x="2" y="9" width="20" height="5" rx="1" fill="currentColor"/><path d="M5 9l4 5M11 9l4 5M17 9l4 5" stroke="#0B0F1A" stroke-width="2" opacity=".55"/><path d="M5 14v6M19 14v6" stroke="currentColor" stroke-width="2.4"/>',
  oeil:'<path d="M1.5 12S5.5 5 12 5s10.5 7 10.5 7-4 7-10.5 7S1.5 12 1.5 12z" fill="none" stroke="currentColor" stroke-width="2.2"/><circle cx="12" cy="12" r="3.3" fill="currentColor"/>',
  horloge:'<circle cx="12" cy="13" r="8" fill="none" stroke="currentColor" stroke-width="2.2"/><path d="M12 9v4l3 2M9.5 2h5" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"/>',
  groupe:'<circle cx="9" cy="8" r="3.5" fill="currentColor"/><path d="M2 20c0-4 3-6.5 7-6.5s7 2.5 7 6.5z" fill="currentColor"/><circle cx="17" cy="9" r="2.8" fill="currentColor" opacity=".7"/><path d="M16 13.5c3.5 0 6 2 6 5.5h-4.5" fill="currentColor" opacity=".7"/>',
  personne:'<circle cx="12" cy="8" r="4" fill="currentColor"/><path d="M4 21c0-4.5 3.5-7.5 8-7.5s8 3 8 7.5z" fill="currentColor"/>',
  info:'<circle cx="12" cy="12" r="9.5" fill="none" stroke="currentColor" stroke-width="2.2"/><path d="M12 11v6M12 7.2v.2" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"/>',
  alerte:'<path d="M12 3l10 17H2z" fill="currentColor"/><path d="M12 9.5v5M12 17.3v.2" stroke="#0B0F1A" stroke-width="2.4" stroke-linecap="round"/>',
  fleche:'<path d="M5 12h14M13 6l6 6-6 6" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>',
  haut:'<path d="M12 19V5M6 11l6-6 6 6" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>',
  bas:'<path d="M12 5v14M6 13l6 6 6-6" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>',
  coffre:'<rect x="3" y="5" width="18" height="15" rx="2" fill="none" stroke="currentColor" stroke-width="2.2"/><circle cx="12" cy="12.5" r="3.5" fill="none" stroke="currentColor" stroke-width="2"/><path d="M12 9v1M12 15v1M8.5 12.5h1M14.5 12.5h1M6 20v2M18 20v2" stroke="currentColor" stroke-width="2"/>',
  bijou:'<path d="M6 3h12l4 6-10 12L2 9z" fill="currentColor"/><path d="M2 9h20M9 3l3 18M15 3l-3 18" stroke="#0B0F1A" stroke-width="1.2" opacity=".45"/>',
  tableau:'<rect x="2" y="4" width="20" height="16" rx="1.5" fill="none" stroke="currentColor" stroke-width="2.2"/><path d="M5 17l5-6 4 4 2-2 3 4" fill="none" stroke="currentColor" stroke-width="2" stroke-linejoin="round"/><circle cx="16" cy="8.5" r="1.8" fill="currentColor"/>',
  lingot:'<path d="M2 18l3-8h14l3 8z" fill="currentColor"/><path d="M7 10l1.5-4h7L17 10" fill="currentColor" opacity=".7"/>',
  montre:'<rect x="7" y="2" width="10" height="5" rx="1" fill="currentColor"/><rect x="7" y="17" width="10" height="5" rx="1" fill="currentColor"/><circle cx="12" cy="12" r="6" fill="none" stroke="currentColor" stroke-width="2.4"/><path d="M12 9v3l2 1.5" stroke="currentColor" stroke-width="2" stroke-linecap="round"/>',
  telephone:'<rect x="6" y="2" width="12" height="20" rx="2.5" fill="none" stroke="currentColor" stroke-width="2.2"/><path d="M10 18.5h4" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"/>',
  tatouage:'<path d="M12 3c3 3 6 4 6 9a6 6 0 0 1-12 0c0-5 3-6 6-9z" fill="none" stroke="currentColor" stroke-width="2.2"/><path d="M12 8v8M9 12h6" stroke="currentColor" stroke-width="2" stroke-linecap="round"/>',
  brassard:'<path d="M4 7h16v10H4z" fill="currentColor"/><path d="M4 7c-1.5 0-1.5 10 0 10M20 7c1.5 0 1.5 10 0 10" fill="none" stroke="currentColor" stroke-width="2"/><path d="M12 9.2l1 2.1 2.3.3-1.7 1.6.4 2.3-2-1.1-2 1.1.4-2.3-1.7-1.6 2.3-.3z" fill="#0B0F1A" opacity=".55"/>',
  plaqueauto:'<rect x="1.5" y="7" width="21" height="10" rx="1.6" fill="none" stroke="currentColor" stroke-width="2.2"/><rect x="2.8" y="8.3" width="2.6" height="7.4" fill="currentColor"/><path d="M8 12h11" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"/>',
  tete:'<path d="M5 12a7 7 0 0 1 14 0v1H5z" fill="currentColor"/><path d="M3 13h18v2H3z" fill="currentColor"/>',
  haut_v:'<path d="M8 3l4 2 4-2 5 4-2.5 4L17 10v11H7V10l-1.5 1L3 7z" fill="currentColor"/>',
  bas_v:'<path d="M6 3h12l1 18h-5l-2-11-2 11H5z" fill="currentColor"/>',
  chaussure:'<path d="M3 9c3 0 5 2 7 2l3-3c2 3 5 4 8 5v5H3z" fill="currentColor"/><rect x="3" y="18" width="18" height="2.5" fill="currentColor" opacity=".6"/>',
  masque:'<path d="M4 6c5-3 11-3 16 0v6c0 5-3.5 9-8 9s-8-4-8-9z" fill="currentColor"/><rect x="6.5" y="9.5" width="11" height="3.5" rx="1.7" fill="#0B0F1A" opacity=".75"/>',
  route:'<path d="M8 21L10 3M16 21L14 3" stroke="currentColor" stroke-width="2.2"/><path d="M12 6v2.5M12 11v2.5M12 16v2.5" stroke="currentColor" stroke-width="2" stroke-linecap="round"/>',
  poing:'<path d="M6 10V7a1.5 1.5 0 0 1 3 0V6a1.5 1.5 0 0 1 3 0 1.5 1.5 0 0 1 3 0 1.5 1.5 0 0 1 3 0v7c0 4-2.5 8-6.5 8S6 18 6 14.5c0-1.3.8-2 2-2" fill="currentColor"/>',
  loupe:'<circle cx="10" cy="10" r="6.5" fill="none" stroke="currentColor" stroke-width="2.6"/><path d="M15 15l6 6" stroke="currentColor" stroke-width="3" stroke-linecap="round"/>',
  cle:'<circle cx="8" cy="12" r="4.5" fill="none" stroke="currentColor" stroke-width="2.4"/><path d="M12.5 12H21M18 12v3M21 12v2.5" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"/>',
  carte:'<path d="M3 6l6-2 6 2 6-2v14l-6 2-6-2-6 2z" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linejoin="round"/><path d="M9 4v14M15 6v14" stroke="currentColor" stroke-width="2"/>',
  epingle:'<path d="M12 22c-4-6-7-9-7-13a7 7 0 0 1 14 0c0 4-3 7-7 13z" fill="currentColor"/><circle cx="12" cy="9" r="2.6" fill="#0B0F1A" opacity=".6"/>',
  trophee:'<path d="M7 3h10v5a5 5 0 0 1-10 0z" fill="currentColor"/><path d="M7 5H3c0 4 2 5 4 5M17 5h4c0 4-2 5-4 5" fill="none" stroke="currentColor" stroke-width="2"/><path d="M10 13h4v4h3v3H7v-3h3z" fill="currentColor"/>',
  croix:'<path d="M6 6l12 12M18 6L6 18" stroke="currentColor" stroke-width="3" stroke-linecap="round"/>',
  croixvie:'<path d="M12 3v18M3 12h18" stroke="currentColor" stroke-width="5" stroke-linecap="round"/>',
  bouclier:'<path d="M12 2l9 3v7c0 5-4 9-9 10-5-1-9-5-9-10V5z" fill="currentColor"/>',
  courir:'<circle cx="15" cy="4" r="2.2" fill="currentColor"/><path d="M6 10l5-3 4 3 3 1M11 7l-2 6 4 3-1 6M9 13l-3 3H2" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"/>',
  cible:'<circle cx="12" cy="12" r="9" fill="none" stroke="currentColor" stroke-width="2.2"/><circle cx="12" cy="12" r="4.5" fill="none" stroke="currentColor" stroke-width="2.2"/><circle cx="12" cy="12" r="1.5" fill="currentColor"/>'
};
function ic(nom, t, coul, extra){ t=t||24; return `<svg width="${t}" height="${t}" viewBox="0 0 24 24" style="color:${coul||'currentColor'};flex:none${extra?';'+extra:''}" aria-hidden="true">${P[nom]||''}</svg>`; }

/* armes en silhouette (rapport 92 x 36 du dessin officiel) */
const ARMES = {
  couteau:{vb:'0 0 92 36', d:'M4 20 h34 l4 -4 h8 v12 h-8 l-4 -4 H4 Z M50 17 L88 14 Q90 18 88 22 L50 22 Z'},
  pistolet:{vb:'0 0 60 40', d:'M3 6 h50 v11 H30 v4 h-7 l3 15 H11 L8 17 H3 Z'},
  pistolet_lourd:{vb:'0 0 70 40', d:'M2 6 h40 l4 -3 h10 v3 h12 v10 H34 v4 h-7 l3 16 H14 L10 16 H2 Z'},
  mitraillette:{vb:'0 0 92 40', d:'M2 12 h14 v-4 h46 v4 h20 v6 H64 v4 h-8 l3 14 h-9 l-3 -14 H38 v12 h-8 V22 H16 v6 H2 Z'},
  pompe:{vb:'0 0 110 36', d:'M2 14 h22 l6 -4 h70 v6 H54 v4 h18 v5 H52 v-5 h-6 l-4 12 h-9 l3 -12 H24 l-8 6 H2 Z'},
  assaut:{vb:'0 0 110 40', d:'M2 14 h18 l4 -4 h44 v-3 h8 v3 h32 v5 H70 v5 h-8 l5 16 h-10 l-4 -16 H44 v14 h-8 V20 H24 l-8 6 H2 Z'},
  precision:{vb:'0 0 120 40', d:'M2 16 h20 l6 -4 h86 v5 H64 v4 h-8 l4 14 h-9 l-4 -14 H30 l-10 6 H2 Z M40 4 h26 v6 H40 Z'},
  mitrailleuse:{vb:'0 0 120 44', d:'M2 14 h20 l4 -4 h60 v4 h30 v6 H80 v6 h-6 l4 14 h-9 l-4 -14 H54 v-2 a10 10 0 0 1 -14 0 v2 H26 l-8 6 H2 Z'}
};
function arme(nom, larg, coul){ const a=ARMES[nom]; const [,, w,h]=a.vb.split(' ').map(Number); const H=Math.round(larg*h/w); return `<svg width="${larg}" height="${H}" viewBox="${a.vb}" style="flex:none" aria-hidden="true"><path d="${a.d}" fill="${coul||'#FFFFFF'}"/></svg>`; }

/* ---------- personnages stylisés (dessin animé, 400 x 820) ---------- */
const TEINTES = {
  voleur:  {peau:'#C98B62',ombrePeau:'#A86E4B',cheveux:'#2A1E1A',veste:'#3A4152',ombreVeste:'#2A2F3D',dessous:'#ECE6DA',ombreDessous:'#C8C0B1',pantalon:'#3B4C63',ombrePantalon:'#2B394C',chaussure:'#F4F4F2',semelle:'#FF7A3D',accent:'#FF7A3D',sac:'#6A4630',coiffe:'cheveux',masque:false},
  voleuse: {peau:'#E2B08A',ombrePeau:'#C38E68',cheveux:'#4A2A1A',veste:'#7A2E2E',ombreVeste:'#5C2020',dessous:'#232733',ombreDessous:'#171A23',pantalon:'#2C2F3A',ombrePantalon:'#1F222B',chaussure:'#2B2F3A',semelle:'#FFB020',accent:'#FFB020',sac:'#3A3F4D',coiffe:'chignon',masque:false},
  cagoule: {peau:'#8A5A3C',ombrePeau:'#6E452D',cheveux:'#111',veste:'#3E4A2F',ombreVeste:'#2D3622',dessous:'#2A2D33',ombreDessous:'#1C1E23',pantalon:'#2A2D33',ombrePantalon:'#1C1E23',chaussure:'#1C1E23',semelle:'#FF7A3D',accent:'#FF7A3D',sac:'#2A2D33',coiffe:'cheveux',masque:true},
  survet:  {peau:'#F0C3A0',ombrePeau:'#D4A07C',cheveux:'#C9A05A',veste:'#2F6FD6',ombreVeste:'#2456A8',dessous:'#FFFFFF',ombreDessous:'#D6D6D6',pantalon:'#2F6FD6',ombrePantalon:'#2456A8',chaussure:'#FFFFFF',semelle:'#2F9BFF',accent:'#FFFFFF',sac:'#222',coiffe:'casquette',masque:false},
  policier:{peau:'#D9A07A',ombrePeau:'#B9805C',cheveux:'#2A1E1A',veste:'#22406F',ombreVeste:'#18305A',dessous:'#2F5597',ombreDessous:'#244579',pantalon:'#1C2A44',ombrePantalon:'#141F33',chaussure:'#15181F',semelle:'#15181F',accent:'#2F9BFF',sac:'#15181F',coiffe:'kepi',masque:false,police:true},
  policiere:{peau:'#8C5B3E',ombrePeau:'#704630',cheveux:'#1A1210',veste:'#22406F',ombreVeste:'#18305A',dessous:'#2F5597',ombreDessous:'#244579',pantalon:'#1C2A44',ombrePantalon:'#141F33',chaussure:'#15181F',semelle:'#15181F',accent:'#2F9BFF',sac:'#15181F',coiffe:'chignon',masque:false,police:true}
};
function perso(type, haut, opt){
  opt=opt||{}; const c=Object.assign({},TEINTES[type]||TEINTES.voleur,opt.teintes||{}); haut=haut||700;
  const larg=Math.round(haut*400/820); const lum=opt.lumiere||'#FFC46B';
  let s=`<svg width="${larg}" height="${haut}" viewBox="0 0 400 820" style="flex:none;overflow:visible" aria-hidden="true">`;
  s+=`<ellipse cx="200" cy="782" rx="138" ry="22" fill="rgba(0,0,0,.42)"/>`;
  // sac à dos (derrière)
  if(!c.police) s+=`<path d="M138 200 Q200 168 262 200 L270 330 L130 330 Z" fill="${c.sac}"/>`;
  // jambes
  s+=`<path d="M138 428 L199 428 L195 560 L190 750 L146 750 L139 590 Z" fill="${c.pantalon}"/>`;
  s+=`<path d="M201 428 L262 428 L261 590 L254 750 L210 750 L205 560 Z" fill="${c.ombrePantalon}"/>`;
  s+=`<path d="M199 440 L201 440 L199 600" stroke="rgba(0,0,0,.25)" stroke-width="3"/>`;
  if(!c.police){ s+=`<rect x="144" y="560" width="32" height="46" rx="6" fill="${c.ombrePantalon}"/><rect x="226" y="566" width="30" height="46" rx="6" fill="rgba(0,0,0,.18)"/>`; }
  else { s+=`<path d="M143 470 L148 748" stroke="${c.accent}" stroke-width="4" opacity=".6"/><path d="M257 470 L252 748" stroke="${c.accent}" stroke-width="4" opacity=".45"/>`; }
  // chaussures
  s+=`<path d="M138 748 Q138 738 150 738 L190 738 Q194 752 196 766 L196 778 L124 778 Q118 776 121 766 Q126 755 138 748 Z" fill="${c.chaussure}"/><rect x="121" y="772" width="75" height="8" rx="3" fill="${c.semelle}"/>`;
  s+=`<path d="M262 748 Q262 738 250 738 L210 738 Q206 752 204 766 L204 778 L276 778 Q282 776 279 766 Q274 755 262 748 Z" fill="${c.chaussure}"/><rect x="204" y="772" width="75" height="8" rx="3" fill="${c.semelle}"/>`;
  s+=`<path d="M204 778 L279 778 L279 766 Q274 755 262 748 L262 740 L250 738 L210 738 Q206 752 204 766 Z" fill="rgba(0,0,0,.12)"/>`;
  // ceinture
  s+=`<rect x="134" y="414" width="132" height="22" rx="6" fill="#1B1E25"/><rect x="190" y="417" width="20" height="16" rx="3" fill="${c.police?'#C9D1E0':'#8E99B0'}"/>`;
  if(c.police) s+=`<rect x="236" y="410" width="28" height="46" rx="6" fill="#111"/>`;
  // bras
  s+=`<path d="M130 220 Q104 230 100 270 L88 400 Q86 428 95 448 L125 448 Q124 420 128 400 L142 290 Z" fill="${c.veste}"/>`;
  s+=`<path d="M270 220 Q296 230 300 270 L312 400 Q314 428 305 448 L275 448 Q276 420 272 400 L258 290 Z" fill="${c.ombreVeste}"/>`;
  s+=`<rect x="92" y="436" width="35" height="16" rx="5" fill="${c.dessous}"/><rect x="273" y="436" width="35" height="16" rx="5" fill="${c.ombreDessous}"/>`;
  s+=`<ellipse cx="110" cy="472" rx="17" ry="21" fill="${c.peau}"/><ellipse cx="290" cy="472" rx="17" ry="21" fill="${c.ombrePeau}"/>`;
  // torse
  s+=`<path d="M128 222 Q140 196 176 192 L224 192 Q260 196 272 222 L282 300 L268 430 L132 430 L118 300 Z" fill="${c.veste}"/>`;
  s+=`<path d="M200 192 L224 192 Q260 196 272 222 L282 300 L268 430 L200 430 Z" fill="rgba(0,0,0,.16)"/>`;
  if(c.police){
    s+=`<path d="M176 192 L224 192 L222 250 L178 250 Z" fill="${c.dessous}"/>`;
    s+=`<path d="M138 214 Q150 204 178 206 L200 236 L222 206 Q250 204 262 214 L266 404 L134 404 Z" fill="#1A2233"/>`;
    s+=`<path d="M200 236 L222 206 Q250 204 262 214 L266 404 L200 404 Z" fill="rgba(0,0,0,.18)"/>`;
    s+=`<rect x="146" y="286" width="108" height="34" rx="4" fill="#FFFFFF"/><text x="200" y="313" text-anchor="middle" font-family="Bahnschrift Condensed, sans-serif" font-weight="700" font-size="30" fill="#1A2233" letter-spacing="2">POLICE</text>`;
    s+=`<path d="M160 244 l8 -4 8 4 v9 c0 5 -4 8 -8 9 c-4 -1 -8 -4 -8 -9 z" fill="#E7C55A"/>`;
    s+=`<rect x="224" y="236" width="18" height="34" rx="4" fill="#111"/><rect x="230" y="226" width="4" height="12" fill="#111"/>`;
    s+=`<rect x="146" y="340" width="30" height="40" rx="4" fill="#232C40"/><rect x="186" y="340" width="30" height="40" rx="4" fill="#232C40"/><rect x="226" y="340" width="30" height="40" rx="4" fill="rgba(0,0,0,.25)"/>`;
    s+=`<rect x="120" y="226" width="22" height="10" rx="3" fill="${c.accent}"/><rect x="258" y="226" width="22" height="10" rx="3" fill="${c.accent}" opacity=".8"/>`;
  } else {
    s+=`<path d="M176 192 L224 192 L215 430 L185 430 Z" fill="${c.dessous}"/>`;
    s+=`<path d="M200 192 L224 192 L215 430 L200 430 Z" fill="${c.ombreDessous}"/>`;
    s+=`<path d="M192 214 L190 262 M208 214 L210 262" stroke="${c.ombreDessous}" stroke-width="4" stroke-linecap="round"/>`;
    s+=`<path d="M176 192 L186 430 L170 430 L160 232 Z" fill="rgba(0,0,0,.12)"/>`;
    s+=`<path d="M148 200 Q144 262 150 332 L164 332 Q160 262 166 204 Z" fill="${c.sac}"/><path d="M252 200 Q256 262 250 332 L236 332 Q240 262 234 204 Z" fill="${c.sac}"/>`;
    s+=`<rect x="146" y="300" width="22" height="10" rx="3" fill="#C9D1E0" opacity=".85"/><rect x="232" y="300" width="22" height="10" rx="3" fill="#C9D1E0" opacity=".6"/>`;
    s+=`<rect x="140" y="368" width="34" height="8" rx="3" fill="rgba(0,0,0,.25)"/><rect x="228" y="368" width="34" height="8" rx="3" fill="rgba(0,0,0,.25)"/>`;
  }
  // cou, foulard
  s+=`<rect x="184" y="158" width="32" height="40" rx="9" fill="${c.ombrePeau}"/>`;
  if(!c.police) s+=`<path d="M164 186 Q200 216 236 186 L240 202 Q200 236 160 202 Z" fill="${c.accent}"/><path d="M200 208 L214 236 L196 232 Z" fill="${c.accent}"/>`;
  else s+=`<path d="M170 186 L200 210 L230 186 L234 198 L200 222 L166 198 Z" fill="${c.dessous}"/>`;
  // tête
  s+=`<ellipse cx="150" cy="124" rx="10" ry="15" fill="${c.peau}"/><ellipse cx="250" cy="124" rx="10" ry="15" fill="${c.ombrePeau}"/>`;
  s+=`<ellipse cx="200" cy="118" rx="51" ry="59" fill="${c.peau}"/>`;
  s+=`<path d="M220 66 Q252 84 251 122 Q250 160 214 176 Q236 150 238 120 Q238 88 220 66 Z" fill="${c.ombrePeau}" opacity=".9"/>`;
  if(c.masque){
    s+=`<path d="M147 120 Q146 54 200 54 Q254 54 253 120 Q254 172 200 180 Q146 172 147 120 Z" fill="#23262E"/>`;
    s+=`<rect x="160" y="104" width="80" height="30" rx="14" fill="${c.peau}"/>`;
    s+=`<path d="M200 54 Q254 54 253 120 Q254 172 200 180 Z" fill="rgba(0,0,0,.25)"/>`;
  }
  // visage
  if(!c.masque) {
    s+=`<path d="M167 104 Q180 96 193 102" stroke="${c.cheveux}" stroke-width="6" fill="none" stroke-linecap="round"/><path d="M207 102 Q220 96 233 104" stroke="${c.cheveux}" stroke-width="6" fill="none" stroke-linecap="round"/>`;
  }
  s+=`<ellipse cx="180" cy="120" rx="6.5" ry="8" fill="#1A1410"/><ellipse cx="220" cy="120" rx="6.5" ry="8" fill="#1A1410"/><circle cx="182" cy="117" r="2.2" fill="#fff"/><circle cx="222" cy="117" r="2.2" fill="#fff"/>`;
  if(!c.masque){
    s+=`<path d="M200 124 Q207 138 198 142" stroke="${c.ombrePeau}" stroke-width="3.5" fill="none" stroke-linecap="round"/>`;
    s+=`<path d="M184 154 Q200 162 216 151" stroke="#6B3A2A" stroke-width="3.5" fill="none" stroke-linecap="round"/>`;
  }
  // coiffe
  if(c.coiffe==='cheveux' && !c.masque){
    s+=`<path d="M149 110 Q144 56 196 50 Q240 46 253 86 Q258 102 252 114 Q244 92 224 88 Q204 98 178 90 Q160 96 156 114 Z" fill="${c.cheveux}"/><path d="M176 58 Q206 30 240 52 Q216 46 200 60 Z" fill="${c.cheveux}"/>`;
  } else if(c.coiffe==='chignon'){
    s+=`<circle cx="236" cy="56" r="22" fill="${c.cheveux}"/><path d="M149 116 Q142 56 198 52 Q250 50 254 104 Q246 84 226 80 Q200 92 172 86 Q158 96 156 118 Z" fill="${c.cheveux}"/>`;
    if(c.police) s+=`<path d="M146 80 Q150 44 200 42 Q250 44 254 80 Z" fill="#16243F"/><path d="M140 80 Q200 94 262 80 L262 90 Q200 106 138 90 Z" fill="#0E1729"/><circle cx="200" cy="62" r="7" fill="#E7C55A"/>`;
  } else if(c.coiffe==='casquette'){
    s+=`<path d="M147 96 Q150 52 200 50 Q250 52 253 96 Z" fill="${c.veste}"/><path d="M146 92 Q200 104 270 88 L276 100 Q200 116 144 102 Z" fill="${c.ombreVeste}"/>`;
  } else if(c.coiffe==='kepi'){
    s+=`<path d="M146 82 Q150 42 200 40 Q250 42 254 82 Z" fill="#16243F"/><path d="M140 82 Q200 96 262 82 L262 92 Q200 108 138 92 Z" fill="#0E1729"/><circle cx="200" cy="62" r="8" fill="#E7C55A"/><path d="M150 96 Q150 112 154 116 L158 98 Z M250 96 Q250 112 246 116 L242 98 Z" fill="${c.cheveux}"/>`;
  }
  // lumière dorée sur le contour gauche
  s+=`<path d="M128 222 Q104 232 100 270 L88 400" stroke="${lum}" stroke-width="4" fill="none" opacity=".75" stroke-linecap="round"/>`;
  s+=`<path d="M152 92 Q150 130 162 158" stroke="${lum}" stroke-width="4" fill="none" opacity=".6" stroke-linecap="round"/>`;
  s+=`<path d="M139 450 L141 590 L146 746" stroke="${lum}" stroke-width="3" fill="none" opacity=".5" stroke-linecap="round"/>`;
  s+='</svg>';
  return s;
}

/* ---------- voiture stylisée, de profil (640 x 260) ---------- */
function voiture(coul, larg, opt){
  opt=opt||{}; larg=larg||640; const h=Math.round(larg*260/640);
  const police=opt.police;
  let s=`<svg width="${larg}" height="${h}" viewBox="0 0 640 260" style="flex:none;overflow:visible" aria-hidden="true">`;
  s+=`<ellipse cx="330" cy="244" rx="300" ry="14" fill="rgba(0,0,0,.45)"/>`;
  s+=`<circle cx="150" cy="198" r="52" fill="#0B0F1A"/><circle cx="510" cy="198" r="52" fill="#0B0F1A"/>`;
  s+=`<path d="M40 172 Q38 142 72 134 L176 118 Q224 72 302 64 L420 64 Q472 68 514 112 L592 126 Q622 132 624 160 L622 188 Q620 198 606 200 L560 200 A52 52 0 0 0 460 200 L200 200 A52 52 0 0 0 100 200 L44 200 Q32 198 34 188 Z" fill="${coul}"/>`;
  s+=`<path d="M36 182 L624 176 L622 188 Q620 198 606 200 L560 200 A52 52 0 0 0 460 200 L200 200 A52 52 0 0 0 100 200 L44 200 Q32 198 34 188 Z" fill="rgba(0,0,0,.28)"/>`;
  s+=`<path d="M192 118 Q234 80 302 74 L352 74 L348 120 Z" fill="#1B2740"/><path d="M364 74 L420 74 Q458 78 490 116 L360 120 Z" fill="#1B2740"/>`;
  s+=`<path d="M214 112 Q240 90 280 82 L270 112 Z" fill="#fff" opacity=".18"/><path d="M380 80 L410 80 L398 114 L372 114 Z" fill="#fff" opacity=".14"/>`;
  s+=`<path d="M78 146 L586 132" stroke="#fff" stroke-width="3" opacity=".35"/>`;
  s+=`<path d="M352 120 L356 196" stroke="rgba(0,0,0,.35)" stroke-width="3"/><rect x="300" y="132" width="26" height="6" rx="3" fill="rgba(0,0,0,.4)"/>`;
  s+=`<path d="M600 140 L622 146 L620 158 L598 154 Z" fill="#FFE8A3"/><path d="M36 148 L58 143 L58 156 L37 160 Z" fill="#FF6B6B"/>`;
  if(police){
    s+=`<path d="M120 160 L560 152 L560 168 L120 176 Z" fill="#fff"/><path d="M120 168 L560 160" stroke="#2F9BFF" stroke-width="6"/>`;
    s+=`<rect x="300" y="52" width="70" height="12" rx="4" fill="#0E1729"/><rect x="302" y="50" width="32" height="10" rx="3" fill="#2F9BFF"/><rect x="336" y="50" width="32" height="10" rx="3" fill="#FF6B6B"/>`;
    s+=`<text x="380" y="190" font-family="Bahnschrift Condensed, sans-serif" font-weight="700" font-size="22" fill="#fff" letter-spacing="2">POLICE</text>`;
  } else if(opt.bande){ s+=`<path d="M70 152 L590 140 L590 150 L70 162 Z" fill="${opt.bande}" opacity=".9"/>`; }
  for(const x of [150,510]){
    s+=`<circle cx="${x}" cy="198" r="44" fill="#15181F"/><circle cx="${x}" cy="198" r="28" fill="#C9D1E0"/><circle cx="${x}" cy="198" r="9" fill="#5A6378"/>`;
    for(let a=0;a<5;a++){ const r=a*72*Math.PI/180; s+=`<path d="M${x} 198 L${(x+26*Math.cos(r)).toFixed(1)} ${(198+26*Math.sin(r)).toFixed(1)}" stroke="#5A6378" stroke-width="7" stroke-linecap="round"/>`; }
  }
  s+='</svg>'; return s;
}

/* ---------- décor : la ville dorée vue de la planque (1920 x 1080) ---------- */
function alea(graine){ return function(){ graine|=0; graine=graine+0x6D2B79F5|0; let t=Math.imul(graine^graine>>>15,1|graine); t=t+Math.imul(t^t>>>7,61|t)^t; return ((t^t>>>14)>>>0)/4294967296; }; }
function decor(camp, opt){
  opt=opt||{}; const r=alea(opt.graine||7); const police=camp==='police';
  let s=`<svg class="decor${opt.flou?' flou':''}" width="1920" height="1080" viewBox="0 0 1920 1080" preserveAspectRatio="xMidYMid slice" aria-hidden="true"><defs>`;
  s+=`<linearGradient id="ciel" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${police?'#2E5DA8':'#3A6CB5'}"/><stop offset=".45" stop-color="${police?'#9DB7E0':'#F2B66E'}"/><stop offset=".7" stop-color="${police?'#F3D3A0':'#FFD58A'}"/></linearGradient>`;
  s+=`<radialGradient id="soleil" cx=".5" cy=".5" r=".5"><stop offset="0" stop-color="#FFF4D0"/><stop offset=".35" stop-color="#FFE0A0" stop-opacity=".9"/><stop offset="1" stop-color="#FFD58A" stop-opacity="0"/></radialGradient>`;
  s+=`<radialGradient id="sol" cx=".5" cy=".2" r=".7"><stop offset="0" stop-color="${police?'#2F9BFF':'#FF9A4D'}" stop-opacity=".55"/><stop offset="1" stop-color="#0B0F1A" stop-opacity="0"/></radialGradient>`;
  s+=`<radialGradient id="vign" cx=".5" cy=".5" r=".75"><stop offset=".55" stop-color="#0B0F1A" stop-opacity="0"/><stop offset="1" stop-color="#0B0F1A" stop-opacity=".85"/></radialGradient>`;
  s+=`<linearGradient id="parquet" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${police?'#2A3550':'#3A2E2A'}"/><stop offset="1" stop-color="#11141D"/></linearGradient></defs>`;
  s+=`<rect width="1920" height="1080" fill="url(#ciel)"/>`;
  s+=`<circle cx="1380" cy="560" r="260" fill="url(#soleil)"/>`;
  // colline et grand édifice
  s+=`<path d="M0 640 Q260 540 620 580 Q900 470 1220 540 Q1560 500 1920 600 V1080 H0 Z" fill="#9AA6C8"/>`;
  s+=`<g fill="#B4BEDA"><rect x="870" y="440" width="160" height="70"/><rect x="900" y="400" width="100" height="44"/><ellipse cx="950" cy="400" rx="46" ry="40"/><rect x="947" y="340" width="6" height="26"/><rect x="852" y="410" width="24" height="100"/><rect x="1024" y="410" width="24" height="100"/><ellipse cx="864" cy="410" rx="14" ry="16"/><ellipse cx="1036" cy="410" rx="14" ry="16"/></g>`;
  // deux rangées de toits à la française
  const coulMurs=police?['#D8D3C8','#E1D6C2','#CFC8BC','#E8DCC4','#D2C4AE']:['#F0D2A8','#EBC39A','#F4DDB8','#E6B898','#F1CFA0','#E9D3B4'];
  for(const [base,hmin,hmax,voile] of [[690,90,170,.45],[770,130,250,0]]){
    let x=-40;
    while(x<1960){
      const w=70+Math.floor(r()*110), h=hmin+Math.floor(r()*(hmax-hmin)); const y=base-h; const m=coulMurs[Math.floor(r()*coulMurs.length)];
      s+=`<rect x="${x}" y="${y}" width="${w}" height="${h+300}" fill="${m}"/>`;
      s+=`<path d="M${x-4} ${y} L${x+10} ${y-34} L${x+w-10} ${y-34} L${x+w+4} ${y} Z" fill="${police?'#5A6788':'#5E6A8A'}"/>`;
      if(r()>.4) s+=`<rect x="${x+w*0.25}" y="${y-56}" width="14" height="26" fill="#8C6A5A"/>`;
      for(let fy=y+18; fy<base-14; fy+=36) for(let fx=x+12; fx<x+w-18; fx+=26){ const allume=r()>.78; s+=`<rect x="${fx}" y="${fy}" width="12" height="20" rx="1" fill="${allume?'#FFD27A':'#3B4C78'}" opacity="${allume?1:.75}"/>`; }
      if(voile) s+=`<rect x="${x}" y="${y-60}" width="${w}" height="${h+360}" fill="#B9C3DE" opacity="${voile}"/>`;
      x+=w+2;
    }
  }
  // intérieur : murs, grande verrière, sol
  const mur=police?'#16223A':'#1B1A24';
  s+=`<path d="M0 0 H300 V900 H0 Z" fill="${mur}"/><path d="M1620 0 H1920 V900 H1620 Z" fill="${mur}"/><rect x="0" y="0" width="1920" height="130" fill="${mur}"/>`;
  if(!police){ for(let y=150;y<880;y+=34){ const d=(y/34)%2?0:40; for(let x=-d;x<300;x+=80) s+=`<rect x="${x+2}" y="${y}" width="76" height="30" fill="#2A2530" opacity=".55"/>`; for(let x=1620-d;x<1920;x+=80) s+=`<rect x="${x+2}" y="${y}" width="76" height="30" fill="#2A2530" opacity=".55"/>`; } }
  else { for(let x=1640;x<1920;x+=60) s+=`<rect x="${x}" y="150" width="4" height="740" fill="#22314F"/>`; for(let x=20;x<300;x+=60) s+=`<rect x="${x}" y="150" width="4" height="740" fill="#22314F"/>`; }
  for(const x of [300,630,960,1290,1616]) s+=`<rect x="${x-6}" y="130" width="14" height="770" fill="#0E1018"/>`;
  s+=`<rect x="300" y="430" width="1320" height="12" fill="#0E1018"/><rect x="300" y="126" width="1320" height="12" fill="#0E1018"/>`;
  s+=`<rect x="0" y="880" width="1920" height="200" fill="url(#parquet)"/><rect x="0" y="876" width="1920" height="8" fill="#0E1018"/>`;
  s+=`<ellipse cx="${opt.podium||960}" cy="905" rx="420" ry="90" fill="url(#sol)"/>`;
  if(!police){
    s+=`<g transform="translate(1680 640)"><rect x="-10" y="-10" width="220" height="90" rx="10" fill="#140F14"/><text x="100" y="52" text-anchor="middle" font-family="Bahnschrift Condensed, sans-serif" font-weight="700" font-size="46" fill="none" stroke="#FF7A3D" stroke-width="3" letter-spacing="3" opacity=".95">PLANQUE</text></g>`;
    if(!opt.sansMeubles) s+=`<g opacity=".9"><rect x="60" y="760" width="220" height="16" fill="#3A2A22"/><rect x="70" y="776" width="12" height="104" fill="#2A1E19"/><rect x="258" y="776" width="12" height="104" fill="#2A1E19"/><rect x="90" y="724" width="60" height="36" rx="3" fill="#4A3A30"/><rect x="170" y="736" width="80" height="24" rx="3" fill="#5A3B26"/></g>`;
  } else {
    s+=`<g transform="translate(1660 260)"><rect width="230" height="96" rx="6" fill="#0E1729"/><rect y="0" width="76" height="96" fill="#2F55A8"/><rect x="76" width="78" height="96" fill="#EDEDED"/><rect x="154" width="76" height="96" fill="#D9443F"/></g>`;
    s+=`<g transform="translate(60 330)"><rect width="220" height="300" rx="6" fill="#0E1729"/><text x="110" y="40" text-anchor="middle" font-family="Bahnschrift Condensed, sans-serif" font-weight="700" font-size="26" fill="#2F9BFF" letter-spacing="2">RECHERCHÉS</text>${[0,1,2].map(i=>`<rect x="20" y="${62+i*78}" width="56" height="64" fill="#2A3552"/><rect x="88" y="${70+i*78}" width="110" height="10" fill="#3A4766"/><rect x="88" y="${90+i*78}" width="70" height="10" fill="#FF7A3D"/>`).join('')}</g>`;
  }
  s+=`<rect width="1920" height="1080" fill="url(#vign)"/></svg>`;
  return s;
}

/* ---------- barres du salon ---------- */
const ONGLETS=['ACCUEIL','ÉQUIPEMENT','RÉSERVE','MARCHÉ','GARAGE','COMPÉTENCES','PERSONNAGE'];
const ONGLETS_POLICE=['COMMISSARIAT','ARMOIRE','RÉSERVE','BOUTIQUE','GARAGE','COMPÉTENCES','PERSONNAGE'];
function barreHaut(o){
  o=Object.assign({camp:'voleur',onglet:'ACCUEIL',policeOuverte:false,niveau:9,xp:'2 140 / 2 800 XP',xpPct:76,propre:'3 240',sale:'7 850',grade:null},o||{});
  const pol=o.camp==='police'; const liste=pol?ONGLETS_POLICE:ONGLETS;
  let s=`<div class="haut"><div class="logo">${ic('flamme',30,'#FF7A3D')}POINT CHAUD</div>`;
  s+=`<div class="bascule"><span class="pastille-camp ${pol?'':'actif'}">${ic('masque',20)} VOLEUR</span>`;
  if(o.policeOuverte) s+=`<span class="pastille-camp ${pol?'actif':''}">${ic('insigne',20)} POLICIER</span>`;
  else s+=`<span class="pastille-camp ferme">${ic('cadenas',18)} POLICIER</span>`;
  s+=`</div><div class="onglets">`; if(o.sansOnglets) { s+=`<span class="onglet t3" style="font:600 18px var(--corps);letter-spacing:0">${o.sansOnglets}</span>`; } else
  for(const n of liste) s+=`<span class="onglet${n===o.onglet?' actif':''}">${n}</span>`;
  s+=`</div>`;
  s+=`<div class="droite-haut"><div class="niveau"><div class="hexa">${o.niveau}</div><div class="niv-txt"><b>${pol?(o.grade||'POLICIER'):'VOLEUR'} · NIV. ${o.niveau}</b><div class="barre"><i style="width:${o.xpPct}%"></i></div><span class="t3" style="font-size:14px">${o.xp}</span></div></div>`;
  s+=`<div class="argent">${ic('billet',28,'#3DDC5A')}<div class="col"><small>PROPRE</small>${o.propre} $</div></div>`;
  if(!pol) s+=`<div class="argent">${ic('sale',28,'#D9A441')}<div class="col"><small>SALE</small><span class="sale">${o.sale} $</span></div></div>`;
  s+=`${ic('reglages',28,'#C9D1E0')}</div></div>`;
  return s;
}
function barreBas(o){
  o=Object.assign({camp:'voleur',equipe:true,aides:[['A','E','Onglets'],['Échap','','Retour'],['Entrée','','Choisir'],['T','','Inviter']],jouer:'JOUER',sous:'Ville · 40 min + 5 · file 0:42'},o||{});
  const pol=o.camp==='police';
  let s=`<div class="bas">`;
  if(o.equipe){ s+=`<div class="equipe-bas">`+(o.membres||[['1','Toi','var(--camp)'],['2','Ibra_51','#2F9BFF'],['3','Nox','#FFB020']]).map(m=>`<span class="membre"><span class="num" style="background:${m[2]}">${m[0]}</span>${m[1]}${m[3]?`<span style="color:var(--vert)">${ic('check',18)}</span>`:''}</span>`).join('')+`<span class="membre vide">${ic('plus',18)} Inviter</span></div>`; }
  s+=`<div class="aides">${(o.camp==='police'?o.aides:o.aides).map(a=>`<span><span class="touche">${a[0]}</span>${a[1]?`<span class="touche">${a[1]}</span>`:''}${a[2]}</span>`).join('')}</div>`;
  s+=`<div class="jouer" style="${pol?'background:linear-gradient(180deg,#5FB4FF,#2F9BFF 55%,#1F7FDB)':''}"><div><b>${o.jouer}</b></div><div><small>${pol?'Prise de service':'Partie de ville'}</small><small>${o.sous}</small></div><span class="touche" style="background:#0B0F1A;color:#fff;height:34px;min-width:52px">Entrée</span></div></div>`;
  return s;
}
function coquille(o){
  o=o||{}; const pol=o.camp==='police'; if(pol) document.body.classList.add('police');
  const fond = o.fond===false ? '' : decor(pol?'police':'voleur',{flou:o.flou!==false,graine:o.graine||7,podium:o.podium,sansMeubles:o.sansMeubles});
  document.body.insertAdjacentHTML('afterbegin', fond + (o.voile===false?'':'<div class="voile"></div>') + barreHaut(o.haut?Object.assign({camp:o.camp},o.haut):{camp:o.camp}) + (o.bas===false?'':barreBas(Object.assign({camp:o.camp},o.basOpt||{}))));
}
function flammes(n, t){ t=t||18; let s='<span class="flammes">'; for(let i=0;i<4;i++) s+=ic('flamme',t,i<n?'#FF7A3D':'rgba(255,255,255,.22)'); return s+'</span>'; }
function chaleur(v){ const seg=[0,1,2,3].map(i=>{ const p=Math.max(0,Math.min(1,(v-i*25)/25)); return p>=1?'<i class="p"></i>':`<i><b style="display:block;height:100%;width:${p*100}%;background:var(--chaleur)"></b></i>`; }).join(''); return `<div class="segments">${seg}</div>`; }

Object.assign(W,{ic,arme,perso,voiture,decor,barreHaut,barreBas,coquille,flammes,chaleur,P});
})();
