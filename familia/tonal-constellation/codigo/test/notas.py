import sys; sys.path.insert(0,'test')
from mide import *
from scipy.ndimage import median_filter
def nota(m,esc):  # trozos en una misma nota de la escala
    q=np.array([n for n in range(24,96) if n%12 in esc]); f=np.where(np.isnan(m),0,m); g=median_filter(f,9); l=[]; i=0; lab=np.array([0 if v==0 else q[np.argmin(abs(q-v))] for v in g])
    while i<len(lab):
        j=i
        while j<len(lab) and lab[j]==lab[i]: j+=1
        if lab[i]: l.append((i,j,lab[i],np.nanmedian(m[i:j]) if np.any(~np.isnan(m[i:j])) else np.nan))
        i=j
    return l
for v,k in (('10',6),('14',11)):
    x=carga(f'/tmp/voz/vocadito_{v}.wav'); esc=[(k+i)%12 for i in (0,2,4,5,7,9,11)]; mask=sum(1<<n for n in esc); m0,_,_=tono(x); a=nota(m0,esc)
    f=lambda l:(np.array([abs(c-n)*100 for i,j,n,c in l if j-i>=20]),sum(1 for i,j,_,_ in l if j-i<10))
    e,c=f(a); print(v,'original: centro de cada nota a %.0f cents (peor %.0f), brincos cortos %d'%(e.mean(),e.max(),c))
    for nom,o in (('duro',dict(speed=0,human=0,tol=0)),('20',dict(speed=20,human=.2,tol=0)),('40',dict(speed=40,human=.35,tol=10)),('40 calidad',dict(speed=40,human=.35,tol=10,q=1)),('40 sin tol',dict(speed=40,human=.35,tol=0)),('100',dict(speed=100,human=.35,tol=0))):
        y,_=corre(x,notes=mask,**o); m,_,_=tono(y); e,c=f(nota(m,esc)); print('   %-12s centro a %.0f cents (peor %.0f), brincos cortos %d'%(nom,e.mean(),e.max(),c))
        if nom in('duro','40'):
            ok=~np.isnan(m)&~np.isnan(m0); import json
            np.save(f'/tmp/mir/m{v}-{nom}.npy',np.vstack([m0,m]))
