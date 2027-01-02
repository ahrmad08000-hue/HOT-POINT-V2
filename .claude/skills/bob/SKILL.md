---
name: bob
description: Model 3D parts and scenes with Bob, a headless modeler and path tracer. Use to make solid parts for printing, GLB models for three.js or Blender, or rendered product shots, from a short script.
---

Every call sends the whole conversation again, so put into one what goes together (MCP: the tools `spec` and `render`):

1. Read once, all you need: `bob spec; bob spec gear thread`. The names are operations, or the topics `materials`, `nature`,
   `scene`, `anim`, `physics`, `rig` (figures that move) and `game`.
2. Write the script, check it and look, in one command: `cat > s.pipe <<'E'` ... `E`, then
   `bob eval --preview --render s.png s.pipe`. Mend everything it says in one go: no warning left, the pieces and holes `g`
   you meant (a mug has 1), boxes that meet where parts touch. A script with an error costs no picture.
3. All files at the end: `bob eval -q --render f.png --out f.glb s.pipe`.

Only for game kits, water, trees of your own or realistic outdoor scenes: read `scenes.md`, in this folder.
Blender: `tools/blender/bob_import.py` imports a `--scene` GLB or a `.pipe` with Bob's shaders as node materials.

## Dans POINT CHAUD (décision du créateur, 02/01/2027 : tout nos modèles 3D passent par bob)

- Programme : `Tools/bob/bob.exe` (version 2.0, Windows), posé par `Tools/bob/installer.ps1` s'il manque. Pas de `bob` dans le PATH.
- Scripts des objets : `Tools/bob/modeles/<nom>.pipe` (enregistrés dans Git). Rendus et GLB : `Saved/Claude/Bob/`.
- Dimensions réelles en mètres, base sur z=0, une pièce par matière, pas de vraie marque ni logo (`STYLE.md`).
- Avant de créer un objet : 3 propositions notées sur 20 (règle du projet), puis la validation du créateur si elle change le visuel.
- Dans Unreal : importer le GLB par le MCP (port 18765), vérifier la taille dans la scène avant de poser.
- Ne pas lancer `examples/textures/fetch.sh` (textures prises sur internet) : utiliser les textures du projet.
- Les packs du créateur restent intégrés tels quels : bob sert à ce qui manque, pas à les refaire.
