"""TRELLIS.2 : une image (PNG à transparence) -> un objet 3D texturé (GLB) pour la ville neuve (fiche TM3, TM3g « objets uniques »).

Copie de D:/Maestro/_outils/trellis2/scripts/generer2.py (session voitures : on ne le modifie pas) avec deux options de plus,
--image et --sortie. Lancement (Git Bash), une seule tâche sur la carte graphique à la fois (regarder nvidia-smi avant) :

  source /d/Maestro/_outils/trellis2/scripts/env.sh
  HF_HUB_OFFLINE=1 /d/Maestro/_outils/trellis2/venv/Scripts/python.exe Tools/ville_neuve/trellis2_objet.py \
      --image Saved/Claude/TM3/trellis2/citadine/rgba.png --sortie Saved/Claude/TM3/trellis2/citadine [--type 1024_cascade]

Écrit <sortie>/objet.glb et objet.json (réglages, temps, mémoire de la carte graphique).
"""
import argparse
import json
import os
import sys
import time

os.environ.setdefault('PYTORCH_CUDA_ALLOC_CONF', 'expandable_segments:True')
os.environ.setdefault('XFORMERS_FORCE_DISABLE_TRITON', '1')
SCRIPTS = r'D:\Maestro\_outils\trellis2\scripts'
sys.path.insert(0, r'D:\Maestro\_outils\trellis2\src')
sys.path.insert(0, SCRIPTS)

import numpy as np  # noqa: E402
import torch  # noqa: E402
from PIL import Image  # noqa: E402

import nvdiffrast_uv  # noqa: E402  (rastériseur UV en torch, à la place de nvdiffrast : non commercial)
_nv = type(sys)('nvdiffrast')
_nv.torch = nvdiffrast_uv
sys.modules.setdefault('nvdiffrast', _nv)
sys.modules.setdefault('nvdiffrast.torch', nvdiffrast_uv)

from trellis2.pipelines import rembg as _rembg  # noqa: E402


class _PasDeFond:
    """Remplace RMBG-2.0 (non commercial) : l'image d'entrée porte déjà sa transparence."""
    def __init__(self, *a, **k): pass
    def to(self, *a, **k): return self
    def cuda(self): return self
    def cpu(self): return self
    def __call__(self, image):
        raise RuntimeError('image sans transparence : la découper avant (rembg, u2net)')


_rembg.BiRefNet = _PasDeFond
from trellis2.pipelines import Trellis2ImageTo3DPipeline  # noqa: E402
import o_voxel  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument('--image', required=True)
ap.add_argument('--sortie', required=True)
ap.add_argument('--type', default='1024_cascade', choices=['512', '1024', '1024_cascade', '1536_cascade'])
ap.add_argument('--graine', type=int, default=42)
ap.add_argument('--faces', type=int, default=120000, help='faces du maillage final (objet de décor : peu)')
ap.add_argument('--texture', type=int, default=2048)
ap.add_argument('--jetons', type=int, default=100000)
args = ap.parse_args()

t0 = time.time()
pipe = Trellis2ImageTo3DPipeline.from_pretrained('microsoft/TRELLIS.2-4B')
pipe.low_vram = True
pipe.cuda()
t_charge = time.time() - t0
print('chargement %.0f s' % t_charge, flush=True)

t0 = time.time()
torch.cuda.reset_peak_memory_stats()
os.makedirs(args.sortie, exist_ok=True)
image = Image.open(args.image).convert('RGBA')
meshes, (_, _, res) = pipe.run(image, seed=args.graine, pipeline_type=args.type, max_num_tokens=args.jetons, return_latent=True)
mesh = meshes[0]
t_gen = time.time() - t0
mesh.simplify(16777216)
glb = o_voxel.postprocess.to_glb(
    vertices=mesh.vertices, faces=mesh.faces, attr_volume=mesh.attrs, coords=mesh.coords,
    attr_layout=mesh.layout, voxel_size=mesh.voxel_size, aabb=[[-0.5] * 3, [0.5] * 3],
    decimation_target=args.faces, texture_size=args.texture,
    remesh=True, remesh_band=1, remesh_project=0, verbose=True)
glb.export(os.path.join(args.sortie, 'objet.glb'), extension_webp=False)
sv = np.asarray(glb.vertices)
info = {'image': os.path.abspath(args.image), 'type': args.type, 'resolution': int(res), 'graine': args.graine,
        'sommets': len(sv), 'faces': len(glb.faces), 'texture': args.texture,
        'boite': [sv.min(0).round(4).tolist(), sv.max(0).round(4).tolist()],
        'secondes_chargement': round(t_charge), 'secondes_generation': round(t_gen), 'secondes_total': round(time.time() - t0),
        'vram_pic_go': round(torch.cuda.max_memory_allocated() / 2**30, 1)}
json.dump(info, open(os.path.join(args.sortie, 'objet.json'), 'w', encoding='utf-8'), indent=1)
print(json.dumps(info), flush=True)
