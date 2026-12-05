"""Gera as imagens sintéticas e seus gabaritos (requer Pillow)."""
from pathlib import Path
import random
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1] / 'dados'
for pasta in ('imagens', 'gabaritos'):
    (ROOT / pasta).mkdir(parents=True, exist_ok=True)

# Gabarito binário: 0 = fundo, 1 = formas; ruído não altera a classe.
mask = Image.new('L', (96, 96), 0)
draw = ImageDraw.Draw(mask)
draw.rectangle((12, 15, 39, 72), fill=1)
draw.ellipse((52, 20, 83, 68), fill=1)
rng = random.Random(2026)
img = Image.new('RGB', mask.size)
for y in range(96):
    for x in range(96):
        base = (190, 65, 50) if mask.getpixel((x, y)) else (45, 105, 160)
        ruido = [rng.randint(-18, 18) for _ in range(3)]
        img.putpixel((x, y), tuple(max(0, min(255, c+n)) for c, n in zip(base, ruido)))
img.save(ROOT / 'imagens/formas_ruido.png')
mask.save(ROOT / 'gabaritos/formas_ruido.png')

# 0,299*255 = 76,245; 0,587*130 = 76,31: ambos arredondam para 76.
mask = Image.new('L', (96, 96), 0)
ImageDraw.Draw(mask).rectangle((48, 0, 95, 95), fill=1)
img = Image.new('RGB', mask.size)
for y in range(96):
    for x in range(96):
        img.putpixel((x, y), (0, 130, 0) if x >= 48 else (255, 0, 0))
img.save(ROOT / 'imagens/isoluminante.png')
mask.save(ROOT / 'gabaritos/isoluminante.png')
