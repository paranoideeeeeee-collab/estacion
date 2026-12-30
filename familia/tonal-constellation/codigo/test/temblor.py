import sys; sys.path.insert(0,'test')
from mide import *
from scipy.signal import butter, sosfiltfilt
S=butter(2,[3.0,25],'bp',fs=200,output='sos')
def temblor(m,seg):  # movimiento de 3 a 25 Hz dentro de cada nota larga, en cents
    v=[]
    for a,b in seg:
        z=m[a:b]
        if np.isnan(z).mean()>.1 or b-a<30: continue
        z=np.interp(np.arange(len(z)),np.nonzero(~np.isnan(z))[0],z[~np.isnan(z)]); v.append(100*np.std(sosfiltfilt(S,z-z.mean())[4:-4]))
    return np.array(v)
def cambios(m,esc):  # notas que duran menos de 70 ms: brincos que nadie canto
    q=np.array([n for n in range(24,96) if n%12 in esc]); l=np.array([0 if np.isnan(v) else q[np.argmin(abs(q-v))] for v in m]); i=0; c=0; 
    while i<len(l):
        j=i
        while j<len(l) and l[j]==l[i]: j+=1
        if l[i] and j-i<14 and i>0 and j<len(l) and l[i-1] and l[j]: c+=1
        i=j
    return c
if __name__=='__main__':
    for v,k in (('10',6),('14',11)):
        x=carga(f'/tmp/voz/vocadito_{v}.wav'); x.astype(np.float32).tofile('/tmp/mir/ti.f32'); esc=[(k+i)%12 for i in (0,2,4,5,7,9,11)]; mask=sum(1<<n for n in esc); m0,_,_=tono(x); seg=[]
        for l in subprocess.run(['/tmp/mir/toma','/tmp/mir/ti.f32'],capture_output=True,text=True).stdout.split('\n'):
            if l and l[0]!='#': a=l.split(); seg.append((max(0,int(a[0])-6+2),int(a[1])-6-2))
        t0=temblor(m0,seg); print(v,'original: temblor %.1f cents, brincos %d'%(t0.mean(),cambios(m0,esc)))
        for nom,o in (('duro',dict(speed=0,human=0,tol=0)),('20',dict(speed=20,human=.2,tol=5)),('natural 40',dict(speed=40,human=.35,tol=10)),('lento 120',dict(speed=120,human=.5,tol=10))):
            for q in (1,0):
                y,e=corre(x,notes=mask,q=q,**o); m,_,_=tono(y); t=temblor(m,seg); c=[abs(np.nanmedian(m[a:b])-min((abs(np.nanmedian(m[a:b])-n),n) for n in range(30,90) if n%12 in esc)[1])*100 for a,b in seg if b-a>24 and np.any(~np.isnan(m[a:b]))]; print('   %-11s %-7s temblor %.1f, brincos %d, centro a %.0f cents | %s'%(nom,'calidad' if q else 'vivo',t.mean(),cambios(m,esc),np.mean(c),e))
