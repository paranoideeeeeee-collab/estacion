# Arma tres catalogos de prueba y los sirve en el puerto 8099
import hashlib,json,os,pathlib,shutil,subprocess,sys,zipfile,http.server,functools
B=pathlib.Path(sys.argv[1] if len(sys.argv)>1 else '/tmp/es-web'); REPO=pathlib.Path(__file__).resolve().parents[2]; shutil.rmtree(B,ignore_errors=True); B.mkdir(parents=True)
pub=lambda d,*z: subprocess.run([sys.executable,REPO/'herramientas/publicar.py','--repo',B/d,*z],check=True)
# a: lo publicado, tal cual (tres primeros). b: Glitch Comet sube a 2.0.1 y llegan dos plugins nuevos
c=json.loads((REPO/'catalogo.json').read_text('utf8')); (B/'a').mkdir(); [shutil.copytree(REPO/k,B/'a'/k) for k in ('descargas','pantallas')]; c['plugins']=[p for p in c['plugins'] if p['id'] in ('granular-cloud','vocal-aurora','glitch-comet')]; (B/'a/catalogo.json').write_text(json.dumps(c),'utf8')
shutil.copytree(B/'a',B/'b'); [ (B/'b/familia'/p['id']).mkdir(parents=True) or [shutil.copy(REPO/'familia'/p['id']/n,B/'b/familia'/p['id']/n) for n in ('ficha.json','pantalla.png','ventana.png','vivo.jpg')] for p in c['plugins']]
actual=next(p for p in c['plugins'] if p['id']=='glitch-comet'); L=[None,None,{'zip':str(B/'a'/actual['archivo'])}]
z=zipfile.ZipFile(L[2]['zip']); o=zipfile.ZipFile(B/'c201.zip','w',zipfile.ZIP_DEFLATED)
for i in z.infolist(): o.writestr(i,z.read(i)+(b'nuevo' if i.filename.endswith('x86_64-win/Glitch Comet.vst3') else b''))
o.close(); f=B/'b/familia/glitch-comet/ficha.json'; j=json.loads(f.read_text('utf8')); j['version']='99.0.1'; j['nuevo']='Presets para voz'; f.write_text(json.dumps(j),'utf8'); extra=[]
for k,(i,n) in enumerate([('solar-bass','Solar Bass'),('lunar-delay','Lunar Delay')]):
    d=B/'b/familia'/i; d.mkdir(); shutil.copy(REPO/'familia/vocal-aurora/pantalla.png',d/'pantalla.png'); (d/'ficha.json').write_text(json.dumps({**{k:v for k,v in json.loads((REPO/'familia/vocal-aurora/ficha.json').read_text('utf8')).items() if k not in ('ventana','titulo')},'orden':900+k,'id':i,'nombre':n,'version':'1.0.0','frase':'Plugin de prueba'}),'utf8')
    x=zipfile.ZipFile(B/(i+'.zip'),'w'); x.writestr(f'{n}.vst3/Contents/x86_64-win/{n}.vst3',i*50); x.writestr(f'{n}.exe','x'); x.close(); extra.append(f'{i}={B}/{i}.zip')
pub('b',f"glitch-comet={B/'c201.zip'}",*extra); pub('b'); subprocess.run([sys.executable,REPO/'herramientas/publicar.py','--repo',B/'b','--revisar'],check=True)
pub('b','--familia',B/'familia.zip'); pub('b','--fuente','https://gitlab.com/prueba/estacion/-/raw/main/',B/'fuente.zip'); pub('b','--fuente','https://malo.example/',B/'fuente-mala.zip'); (B/'cortado.zip').write_bytes((B/'familia.zip').read_bytes()[:90000]); o=zipfile.ZipFile(B/'fotos.zip','w'); o.writestr('foto.txt','hola'); o.close()
M=B/'malo'; shutil.copytree(B/'a',M); c=json.loads((M/'catalogo.json').read_text('utf8')); p=[None,None,next(q for q in c['plugins'] if q['id']=='glitch-comet')]; g=(M/p[2]['archivo']).read_bytes()
bad=bytearray(g); bad[len(bad)//2]^=255; (M/'descargas/danado.zip').write_bytes(bad); (M/'descargas/cortado.zip').write_bytes(g[:len(g)//2])
e=zipfile.ZipFile(M/'descargas/escapa.zip','w'); e.writestr('../../../fuera.txt','x'); e.writestr('Glitch Comet.vst3/Contents/x86_64-win/Glitch Comet.vst3','x'); e.close(); q=(M/'descargas/escapa.zip').read_bytes()
c['plugins']=[{**p[2],'id':'danado','archivo':'descargas/danado.zip'},{**p[2],'id':'cortado','archivo':'descargas/cortado.zip'},{**p[2],'id':'escapa','archivo':'descargas/escapa.zip','sha256':hashlib.sha256(q).hexdigest(),'peso':len(q)}]; (M/'catalogo.json').write_text(json.dumps(c),'utf8')
os.chdir(B); class_=type('S',(http.server.SimpleHTTPRequestHandler,),{'log_message':lambda *a:None}); print('sirviendo',flush=True); http.server.ThreadingHTTPServer(('127.0.0.1',8099),class_).serve_forever()
