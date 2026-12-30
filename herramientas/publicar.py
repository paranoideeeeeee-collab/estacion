#!/usr/bin/env python3
"""Arma los paquetes y el catalogo que lee Firmament, a partir de familia/*/ficha.json.
  publicar.py glitch-comet=Glitch-Comet-Windows.zip ...   publica esos zips (la version sale de su ficha.json)
  publicar.py --revisar                                   comprueba que todo lo publicado coincide
  publicar.py --familia SALIDA.zip                        junta todos los paquetes en uno, para mandarlo directo
  publicar.py --fuente https://.../ SALIDA.zip            paquete que le cambia a Firmament la direccion de descargas
  publicar.py --entregar https://gitlab.com/yo/estacion CARPETA   carpeta lista para subir, con su .bat, y el paquete de direccion
  --repo CARPETA                                          otra carpeta (para pruebas)
Cada descargas/<id>-<version>.zip es un paquete: sirve igual desde internet que soltado en Descargas. Nunca lleva .exe.
Conserva las huellas de versiones viejas, para reconocer lo que cada quien tiene instalado."""
import hashlib, io, json, pathlib, re, shutil, struct, sys, zipfile
sha = lambda b: hashlib.sha256(b).hexdigest(); args = sys.argv[1:]; repo = pathlib.Path(__file__).resolve().parent.parent
if '--repo' in args: i = args.index('--repo'); repo = pathlib.Path(args[i + 1]); del args[i:i + 2]
RETIRADOS = {'tape-twilight': 'Tape Twilight', 'glitch-moon': 'Glitch Moon', 'medano': 'Medano'}                                                    # ya no son de la familia: se borran del repositorio al subir
cat = repo / 'catalogo.json'; c = json.loads(cat.read_text('utf8')) if cat.exists() else {'formato': 1, 'estacion': {}, 'plugins': []}; antes = {p['id']: p for p in c['plugins']}
def dll(z, nombre):
    l = [n for n in z.namelist() if re.search(r'(^|/)' + re.escape(f'{nombre}.vst3/Contents/x86_64-win/{nombre}.vst3') + '$', n)]
    if len(l) != 1: sys.exit(f'El zip de {nombre} debe traer una sola carpeta "{nombre}.vst3" de Windows')
    return z.read(l[0])
def zipear(destino, archivos):                                                     # siempre igual byte por byte con el mismo contenido
    with zipfile.ZipFile(destino, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for n, b in archivos:
            i = zipfile.ZipInfo(n, (2026, 1, 1, 0, 0, 0)); i.compress_type = zipfile.ZIP_STORED if n.endswith(('.zip', '.png', '.jpg')) else zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16; z.writestr(i, b)
ficha = lambda d: ('estacion.json', json.dumps({'formato': 1, **d}, ensure_ascii=False, indent=1).encode())
def empacar(p, orden, z, png, vista):                                                     # el .vst3, su ficha y su pantalla; sin programas .exe
    d = {'tipo': 'plugin', 'plugin': {'orden': orden, **{k: v for k, v in p.items() if k not in ('archivo', 'sha256', 'peso', 'pantalla')}}}; l = [ficha(d), ('pantalla.png', png)] + vista
    for n in sorted(z.namelist()):
        q = n.split('/', 1)[1] if '/' in n and not n.startswith(p['nombre'] + '.vst3/') else n
        if n.endswith('/') or q.lower().endswith('.exe') or q in ('estacion.json', 'pantalla.png', 'ventana.png', 'vivo.jpg'): continue
        if q.startswith(p['nombre'] + '.vst3/') or q in ('LICENSE', 'LEEME.txt'): l.append((q, z.read(n)))
    b = io.BytesIO(); zipear(b, l); return b.getvalue()
if '--fuente' in args: zipear(args[args.index('--fuente') + 2], [ficha({'tipo': 'fuente', 'direccion': args[args.index('--fuente') + 1]})]); sys.exit()
if '--familia' in args: zipear(args[args.index('--familia') + 1], [ficha({'tipo': 'familia'})] + [(pathlib.Path(p['archivo']).name, (repo / p['archivo']).read_bytes()) for p in c['plugins']]); sys.exit()
if '--entregar' in args:                                                           # carpeta lista para subir a GitLab con doble clic, y el paquete que le da a Firmament esa direccion
    i = args.index('--entregar'); u, d = args[i + 1].rstrip('/'), pathlib.Path(args[i + 2]); assert re.fullmatch(r'https://gitlab\.com/[\w.-]+(/[\w.-]+)+', u), u
    shutil.rmtree(d, ignore_errors=True); e = d / 'estacion'; e.mkdir(parents=True)
    for f in ('familia', 'hub', 'herramientas', 'descargas', 'pantallas'): shutil.copytree(repo / f, e / f, ignore=shutil.ignore_patterns('__pycache__', '*.exe'))
    for f in ('README.md', 'AGREGAR.md', 'LICENSE', 'catalogo.json'): shutil.copy(repo / f, e / f)
    (e / '.gitignore').write_text('*.exe\n__pycache__/\n', 'utf8'); (e / '.gitattributes').write_text('* -text\n', 'utf8'); (e / 'Subir a GitLab.bat').write_bytes((repo / 'herramientas/subir.bat').read_text('ascii').replace('@DIRECCION@', u + '.git').replace('@LIMPIEZA@', '\n'.join('if exist "{1}" for %%f in ({0}-*.zip) do if /i not "%%~nxf"=="{2}" del "%%f"'.format('descargas\\' + p['id'], p['archivo'].replace('/', '\\'), pathlib.Path(p['archivo']).name) for p in c['plugins']) + ''.join(f'\nif exist "familia\\{q}" rmdir /s /q "familia\\{q}"\nif exist "descargas\\{q}-*.zip" del "descargas\\{q}-*.zip"\nif exist "pantallas\\{q}*" del "pantallas\\{q}*"' for q in RETIRADOS)).replace('\r', '').replace('\n', '\r\n').encode('ascii'))
    zipear(d / 'Direccion.zip', [ficha({'tipo': 'fuente', 'direccion': u + '/-/raw/main/'})]); sys.exit()
if '--revisar' in args:
    for p in c['plugins']:
        b = (repo / p['archivo']).read_bytes(); z = zipfile.ZipFile(repo / p['archivo']); assert sha(b) == p['sha256'] and len(b) == p['peso'], p['nombre']; assert sha(dll(z, p['nombre'])) == p['huellas'][p['version']], p['nombre']; assert (repo / p['pantalla']).exists()
        if (v := p.get('ventana')): assert sha((repo / v['imagen']).read_bytes()) == v['sha256'] and sha((repo / v['vivo']).read_bytes()) == v['sha256vivo'], p['nombre']
        assert not [n for n in z.namelist() if n.lower().endswith('.exe')], p['nombre'] + ' trae un .exe'; assert json.loads(z.read('estacion.json'))['plugin']['version'] == p['version'], p['nombre']
    assert not list((repo / 'descargas').glob('*.exe')), 'hay un .exe en descargas'; print('todo coincide:', ', '.join(f"{p['nombre']} {p['version']}" for p in c['plugins'])); sys.exit()
zips = dict(a.split('=', 1) for a in args); fichas = sorted((json.loads(f.read_text('utf8')) | {'_': f.parent} for f in (repo / 'familia').glob('*/ficha.json')), key=lambda f: f.get('orden', 999)); plugins = []
if (m := set(zips) - {f['id'] for f in fichas}): sys.exit(f'Falta familia/{m.pop()}/ficha.json')
for f in fichas:
    i = f['id']; assert f['_'].name == i and re.fullmatch('[a-z0-9-]+', i), i; assert re.fullmatch(r'[\w -]+', f['nombre']) and re.fullmatch(r'\d+(\.\d+)*', f['version']), i
    png = (f['_'] / 'pantalla.png').read_bytes(); w, h = struct.unpack('>II', png[16:24]); filas = -(-f['cuadros'] // f['columnas']); assert w % f['columnas'] == 0 and h % filas == 0, f'{i}: la pantalla no se divide parejo'
    viejo = antes.get(i); p = {k: f[k] for k in ('id', 'nombre', 'titulo', 'funcion', 'categoria', 'tamano', 'frase', 'version', 'nuevo', 'cuadros', 'columnas', 'ms', 'ventana') if k in f}; vista = [(n, (f['_'] / n).read_bytes()) for n in ('ventana.png', 'vivo.jpg')] if 'ventana' in f else []
    if i in zips:
        z = zipfile.ZipFile(io.BytesIO(pathlib.Path(zips[i]).read_bytes())); assert z.testzip() is None; n = sha(dll(z, f['nombre'])); huellas = dict(viejo['huellas']) if viejo else {}
        if huellas.get(f['version'], n) != n: sys.exit(f"{f['nombre']} {f['version']} ya se publico con otro contenido: sube la version en su ficha.json")
        huellas[f['version']] = n; p['huellas'] = huellas; b = empacar(p, f.get('orden', 999), z, png, vista); (repo / 'descargas').mkdir(exist_ok=True); archivo = f"descargas/{i}-{f['version']}.zip"; (repo / archivo).write_bytes(b); p |= {'archivo': archivo, 'sha256': sha(b), 'peso': len(b)}
        for v in (repo / 'descargas').glob(f'{i}-*.zip'):
            if re.fullmatch(re.escape(i) + r'-[\d.]+\.zip', v.name) and v.name != pathlib.Path(archivo).name: v.unlink()
    elif not viejo: print(f"{f['nombre']}: todavia sin zip, no se publica"); continue
    elif viejo['version'] != f['version']: sys.exit(f"{f['nombre']}: la ficha dice {f['version']} pero falta su zip")
    else: p |= {k: viejo[k] for k in ('archivo', 'sha256', 'peso', 'huellas')}
    (repo / 'pantallas').mkdir(exist_ok=True); s = f'pantallas/{i}.png'; shutil.copy(f['_'] / 'pantalla.png', repo / s); p['pantalla'] = s
    if vista:
        p['ventana'] = dict(p['ventana'])
        for (n, b), (k, h) in zip(vista, (('imagen', 'sha256'), ('vivo', 'sha256vivo'))): s = f'pantallas/{i}-{n}'; (repo / s).write_bytes(b); p['ventana'] |= {k: s, h: sha(b)}
    plugins.append(p)
c['plugins'] = plugins; c['retirados'] = [{'id': i, 'nombre': n, 'titulo': n} for i, n in RETIRADOS.items()]; c['estacion'] = {}; cat.write_text(json.dumps(c, ensure_ascii=False, indent=1) + '\n', 'utf8'); print('catalogo:', ', '.join(f"{p['nombre']} {p['version']}" for p in plugins))
