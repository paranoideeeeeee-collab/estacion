import sys; sys.path.insert(0,'test')
from mide import *
for v,k in (('10',6),('14',11)):
    x=carga(f'/tmp/voz/vocadito_{v}.wav'); x.astype(np.float32).tofile('/tmp/mir/ti.f32'); esc=[(k+i)%12 for i in (0,2,4,5,7,9,11)]; mask=sum(1<<n for n in esc); print(v,subprocess.run(['/tmp/mir/mano','/tmp/mir/ti.f32',f'/tmp/mir/h{v}',str(mask)],capture_output=True,text=True).stdout.strip().replace('\n',' | ')); ref=tono(x)
    for nom in ('todas','planas','ambas'):
        y=np.fromfile(f'/tmp/mir/h{v}-{nom}.f32',np.float32).astype(float); m=informe('   '+nom,x,y,esc,ref); q=np.loadtxt(f'/tmp/mir/h{v}-{nom}.txt'); i=q[:,0].astype(int)-0; off=int(.03/.005); z=i-6; ok=(z>=0)&(z<len(m)); d=(m[z[ok]]-q[ok,2]); d=d[~np.isnan(d)]; d0=ref[0][z[ok]]-q[ok,1]; d0=d0[~np.isnan(d0)]
        print('      contra lo pedido: %.1f cents (mitad de los cuadros < %.1f, peor 5%% %.0f); el medidor solo ya tiene %.1f'%(100*np.mean(abs(d)),100*np.median(abs(d)),100*np.percentile(abs(d),95),100*np.mean(abs(d0))))
