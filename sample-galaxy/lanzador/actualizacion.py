#!/usr/bin/env python3
"""Arma la actualizacion: actualizacion.py galaxia.dll VERSION "que cambio" CARPETA
Deja version.json y sample-galaxy-VERSION.zip. El zip solo lleva el motor; nunca un .exe."""
import sys,json,hashlib,zipfile,pathlib
prueba='--prueba' in sys.argv; dll,ver,nuevo,d=pathlib.Path(sys.argv[1]),sys.argv[2],sys.argv[3],pathlib.Path(sys.argv[4]); d.mkdir(parents=True,exist_ok=True); b=dll.read_bytes()
assert b[:2]==b'MZ' and ver.encode() in b,'ese motor no es de la version '+ver
assert prueba or (b'127.0.0.1:' not in b and b'/main/sample-galaxy/actualizacion/' in b),'este motor es de prueba: busca en otra direccion'
for v in d.glob('sample-galaxy-*.zip'): v.unlink()
z=d/f'sample-galaxy-{ver}.zip'; i=zipfile.ZipInfo('galaxia.dll',(2026,12,31,0,0,0)); i.compress_type=zipfile.ZIP_DEFLATED
with zipfile.ZipFile(z,'w') as q: q.writestr(i,b,zipfile.ZIP_DEFLATED,9)
s=lambda x:hashlib.sha256(x).hexdigest(); t=z.read_bytes()
(d/'version.json').write_text(json.dumps(dict(version=ver,archivo=z.name,peso=len(t),sha256=s(t),motor_sha256=s(b),nuevo=nuevo),ensure_ascii=False,indent=1)+'\n',encoding='utf-8'); print(z,len(t))
