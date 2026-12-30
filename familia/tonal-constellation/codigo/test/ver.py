import sys; sys.path.insert(0,'test')
from mide import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as p
ops=[('duro',dict(speed=0,human=0,tol=0),'r'),('natural',dict(speed=40,human=.35,tol=10),'b')]; fig,ax=p.subplots(3,1,figsize=(26,20)); z=[('10',6,0,1820),('14',11,0,1230),('14',11,1230,2440)]
for a,(v,k,i,j) in zip(ax,z):
    x=carga(f'/tmp/voz/vocadito_{v}.wav'); esc=[(k+i2)%12 for i2 in (0,2,4,5,7,9,11)]; mask=sum(1<<n for n in esc); m0=tono(x)[0]; a.plot(m0,'k',lw=1)
    for nom,o,c in ops: m=tono(corre(x,notes=mask,**o)[0])[0]; a.plot(m,c,lw=1.2)
    s=m0[i:j]; a.set_xlim(i,j); a.set_ylim(np.nanmin(s)-1,np.nanmax(s)+1); a.set_yticks([n for n in range(38,70) if n%12 in esc and np.nanmin(s)-1<n<np.nanmax(s)+1]); a.grid()
p.tight_layout(); p.savefig('/tmp/mir/curvas.png',dpi=58)
