// Juges indépendants de la carte (fiche TASKS/TM3-ville-neuve.md, « Boucle noter-corriger »).
// Grille du 06/11 (direction artistique du créateur) : non plus « réaliste comme une photo » mais « graphiquement très
// beau, semi-réaliste stylisé, qui se marie avec les personnages joueurs et les voitures ». Cible de style : l'image du
// menu (vision_jeu_3_menu.webp) ; images d'ambiance = contenu et composition attendus, pas un rendu photo à copier.
// Lancé par l'outil Workflow, args = { photos: "<dossier figé d'un tour>" } ; 8 juges + 1 bilan.
export const meta = {
  name: 'noter-carte-stylisee',
  description: 'Independent judges score the stylized city map out of 20 (beauty, stylized coherence, fit with characters and cars) and rank what is missing',
  phases: [
    { title: 'Noter', detail: 'one judge per ambiance image, two style-fit judges, two overall-beauty judges' },
    { title: 'Bilan', detail: 'average score and ranked missing items' },
  ],
}

const R = 'D:/Hot Point/HotPoint/Saved/Claude/TM3'
const PH = (args && args.photos) || `${R}/photos`
const STYLE = `${R}/croquis/references/vision_jeu_3_menu.webp`
const BASE = `
Read-only task (do NOT edit, write or run anything). You are a demanding art director for stylized open-world games.
Game: POINT CHAUD, an open-world cops-and-robbers driving game set in an invented French Mediterranean city, built by code in Unreal Engine 5.8.
ART DIRECTION chosen by the game's creator: NOT photorealism. The goal is a world that is "graphically very beautiful, semi-realistic and stylized, and that matches the player characters and the cars". The style target is the game's own menu image ${STYLE}: semi-realistic stylized look, clean simplified shapes, soft painterly materials, saturated but harmonious colors, warm late-afternoon light, readable silhouettes, French Mediterranean city (beige housing blocks with balconies, palm and plane trees, supermarket, police station with flag and POLICE sign, white hatchbacks). Its characters (hoodies, tracksuits, traditional robes) and cars (clean white hatchback, French police car) must look at home in the map.
Look at the images with the Read tool. Game photos (editor, golden hour 19:54 unless noted): ${PH}/01_dessus.png, 02_ensemble.png, 03_centre.png, 04_ile_et_ponts.png, 05_cite_nord.png, 06_port.png, 07_corniche.png, 08_lac_et_barrage.png, 09_avenue_voiture.png, 10_cite_voiture.png, 11_quai_voiture.png, 12_voie_rapide_voiture.png, 13_entree_tunnel.png, 14_sous_un_pont.png, 15_comme_image_1.png, 16_vers_le_large.png, 17_comme_image_4.png, 18_centre_rue.png, 19_comme_image_3.png, 20_face_au_soleil.png, 21_coucher_sur_la_ville.png, 22_rue_de_cite.png, 23_yacht_a_quai.png (billionaire's yacht moored at the lighthouse jetty: a heist location), 24_jetee_a_pied.png (walking onto that jetty), 25_commissariat.png (police station), 26_concession.png (car dealership); in-game weather/time sheet: ${PH}/meteo_planche.png (18:30, 13:00, fog 8:00, rain 16:00, storm 19:30, night 23:00).
Fixed decisions, do NOT lower the score for them: very wide roads (the creator wants roads wide like GTA V for 300 km/h driving); no moving traffic and no pedestrians yet (made in other tasks); parked cars are temporary placeholder boxes (real car models come from another team) — judge only their colors and scale.
Scale: 19-20 = a released stylized AAA open world, beautiful in every shot, perfectly coherent with the menu image's characters and cars; 14 = polished commercial game with a few weak spots; 10 = clean, coherent indie game but plain; 6 = programmer-art prototype. Score honestly. Answer in French, simple words.`

const NOTE = {
  type: 'object',
  properties: {
    note: { type: 'number', description: 'score out of 20, one decimal' },
    justification: { type: 'string' },
    points_forts: { type: 'array', items: { type: 'string' }, description: 'what already works and must be kept (max 5)' },
    manques: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          titre: { type: 'string' },
          detail: { type: 'string', description: 'what exactly is wrong or missing, which photo, what the target style shows instead' },
          gain: { type: 'number', description: 'points out of 20 this would add if fixed' },
        },
        required: ['titre', 'detail', 'gain'],
      },
    },
  },
  required: ['note', 'justification', 'points_forts', 'manques'],
}

const JUGES = [
  { cle: 'image1', ref: `${R}/croquis/ambiance/1_vue_du_ciel.png`, quoi: 'the whole city seen from the sky (mainly photos 15, 21, 02, 01, 03, 06, 07, 16, 20)', angle: 'composition, beauty of the whole, colors and light' },
  { cle: 'image2', ref: `${R}/croquis/ambiance/2_cite_nord.png`, quoi: 'the housing estate "Cité Nord" (mainly photos 22, 10, 05)', angle: 'shapes, density, details and life of the street' },
  { cle: 'image3', ref: `${R}/croquis/ambiance/3_zone_commerciale.png`, quoi: 'the retail park (mainly photos 19, 06, 03, 02)', angle: 'shapes, density, details and life of the street' },
  { cle: 'image4', ref: `${R}/croquis/ambiance/4_corniche.png`, quoi: 'the seafront boulevard (mainly photos 17, 07, 18, 20)', angle: 'composition, beauty, colors and light' },
  { cle: 'style', ref: STYLE, quoi: 'how well the whole map matches the menu image style and would host its characters and cars (all photos)', angle: 'materials, stylization coherence (no mix of photo textures and toy shapes), color palette' },
  { cle: 'style', ref: STYLE, quoi: 'how well the whole map matches the menu image style and would host its characters and cars (all photos)', angle: 'light, sky, atmosphere and the weather sheet' },
  { cle: 'beaute', ref: `${STYLE}, ${R}/croquis/references/vision_jeu_1.webp and ${R}/croquis/references/vision_jeu_2.webp`, quoi: 'overall beauty of the map as a stylized game world (all photos and the weather sheet)', angle: 'shapes, density, composition, variety between districts' },
  { cle: 'beaute', ref: `${STYLE}, ${R}/croquis/references/vision_jeu_1.webp and ${R}/croquis/references/vision_jeu_2.webp`, quoi: 'overall beauty of the map as a stylized game world (all photos and the weather sheet)', angle: 'small details, materials, ground wear, vegetation, water' },
]

phase('Noter')
const notes = await parallel(JUGES.map((j, k) => () => agent(`${BASE}

Reference(s): ${j.ref}. Judge ${j.quoi}. Be especially severe about: ${j.angle}.
Give a score out of 20 (beauty AND fit with the target style; the ambiance images give the expected content and mood, not a photo look to copy), a short justification, what already works (to keep), and the most important missing or wrong things (up to 10), each with the points it would add.`,
  { label: `juge:${j.cle}:${k + 1}`, phase: 'Noter', schema: NOTE }).then(r => r ? { ...r, juge: j.cle } : null)))

const bons = notes.filter(Boolean)
const moyenne = bons.reduce((s, n) => s + n.note, 0) / Math.max(1, bons.length)
log(`note moyenne : ${moyenne.toFixed(1)} / 20 (${bons.length} juges)`)

phase('Bilan')
const bilan = await agent(`${BASE}

Here are the judges' scores, strengths and missing items (JSON): ${JSON.stringify(bons, null, 1)}
Merge duplicates and rank the missing items by total points gained (sum of gains across judges, divided by the number of judges who could see it). Output French Markdown under 650 words: the average score, the score per judge type (image1-4, style, beaute), the strengths to keep (max 6), then the ranked list (max 20) with for each: what to do, estimated gain, which part of the map.`,
  { label: 'bilan', phase: 'Bilan' })

return { moyenne: Math.round(moyenne * 10) / 10, notes: bons.map(n => ({ juge: n.juge, note: n.note })), bilan }
