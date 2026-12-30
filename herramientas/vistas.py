#!/usr/bin/env python3
"""Arma la vista de un plugin para Firmament a partir de una grabacion de su ventana (cuadros c01.png, c02.png...).
  vistas.py CARPETA_CON_CUADROS familia/<id>
Deja ventana.png (el plugin completo) y vivo.jpg (su pantalla cuadro por cuadro), y anota en ficha.json donde va la pantalla."""
import json, pathlib, sys
import numpy as np
from PIL import Image
d, f = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]); N, F, COL = 48, 8, 6; im = [Image.open(p).convert('RGB') for p in sorted(d.glob('c*.png'))][-(N + F):]; assert len(im) == N + F, len(im)
a = np.asarray(im[0]).astype(int); m = (abs(a[..., 0] - 174) < 34) & (abs(a[..., 1] - 212) < 34) & (abs(a[..., 2] - 193) < 34) & (a[..., 1] - a[..., 0] > 18); filas = np.where(m.sum(1) > a.shape[1] * .12)[0]; y0, y1 = filas[0], filas[-1] + 1; cols = np.where(m[y0:y1].sum(0) > (y1 - y0) * .25)[0]; x0, x1 = cols[0], cols[-1] + 1
W, H = im[0].size; e = min(520 / H, 1040 / W); w, h = round(W * e), round(H * e); X0, Y0, X1, Y1 = [round(v * e) for v in (x0, y0, x1, y1)]; ch = [i.resize((w, h), Image.LANCZOS) for i in im]; ch[-1].save(f / 'ventana.png', optimize=True)
c = [i.crop((X0, Y0, X1, Y1)) for i in ch]; c = [Image.blend(c[N + i], c[i], (i + 1) / (F + 1)) if i < F else c[i] for i in range(N)]; cw, chh = X1 - X0, Y1 - Y0; s = Image.new('RGB', (cw * COL, chh * -(-N // COL)))
for i, q in enumerate(c): s.paste(q, (i % COL * cw, i // COL * chh))
if not (f / 'pantalla.png').exists():
    o = Image.new('RGB', (411 * COL, 274 * -(-N // COL)))                          # la pantalla sola, para versiones viejas del hub
    for i in range(N): q = im[F + i].crop((x0, y0, x1, y1)); g = round(q.height * 411 / 274); q = q.crop(((q.width - g) // 2, 0, (q.width + g) // 2, q.height)) if g < q.width else q; o.paste(q.resize((411, 274), Image.LANCZOS), (i % COL * 411, i // COL * 274))
    o.quantize(12, method=Image.MEDIANCUT, dither=Image.NONE).save(f / 'pantalla.png', optimize=True)
s.save(f / 'vivo.jpg', quality=84, subsampling=0); j = json.loads((f / 'ficha.json').read_text('utf8')); j['ventana'] = {'ancho': w, 'alto': h, 'x': X0, 'y': Y0, 'w': cw, 'h': chh, 'cuadros': N, 'columnas': COL, 'ms': 70}; (f / 'ficha.json').write_text(json.dumps(j, ensure_ascii=False, indent=1) + '\n', 'utf8'); print(f.name, w, h, (X0, Y0, cw, chh), (f / 'ventana.png').stat().st_size // 1024, 'KB', (f / 'vivo.jpg').stat().st_size // 1024, 'KB')
