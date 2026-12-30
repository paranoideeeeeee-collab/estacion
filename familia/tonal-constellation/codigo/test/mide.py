# mide el automatico con voces reales: donde cae la nota, cuanto tiembla, cuanta suciedad mete y si hay clics
import numpy as np, soundfile as sf, subprocess, sys
from scipy.signal import resample_poly, butter, sosfiltfilt
SR=48000
def carga(p):
    x,sr=sf.read(p); x=x if x.ndim==1 else x.mean(1); from math import gcd; g=gcd(int(sr),SR); return resample_poly(x,SR//g,int(sr)//g) if sr!=SR else x
def corre(x,**k):
    np.asarray(x,np.float32).tofile('/tmp/mir/ti.f32'); r=subprocess.run(['/tmp/mir/tcorre','/tmp/mir/ti.f32','/tmp/mir/to.f32',str(SR)]+[f'{a}={b}' for a,b in k.items()],capture_output=True,text=True); return np.fromfile('/tmp/mir/to.f32',np.float32).astype(float),r.stderr.strip()
def tono(x,hop=240,fmin=70,fmax=1000):
    W=int(SR*.03); n=(len(x)-3*W)//hop; f=np.full(n,np.nan); per=np.ones(n); rms=np.zeros(n); lo,hi=SR//fmax,SR//fmin
    for i in range(n):
        c=i*hop+W; s=x[c-W//2-hi//2:c+W//2+hi//2+2]; a=s[:W]; N=4096; ac=np.fft.irfft(np.conj(np.fft.rfft(a,N))*np.fft.rfft(s,N),N)[:hi+1]; e=np.r_[0,np.cumsum(s**2)]; en=e[W:W+hi+1]-e[:hi+1]; q=1-2*ac/(en[0]+en+1e-9); rms[i]=np.sqrt((a**2).mean()); k=lo; th=min(.12,q[lo:hi].min()+.04)
        while k<hi and not(q[k]<=th and q[k]<=q[k+1]): k+=1
        if lo<k<hi: dd=(q[k-1]-q[k+1])/(2*(q[k-1]-2*q[k]+q[k+1])+1e-12); f[i]=SR/(k+dd); per[i]=q[k]
    v=(per<.12)&(rms>rms.max()*.03); return np.where(v,69+12*np.log2(f/440),np.nan),per,rms
def informe(nombre,x,y,notas,ref=None):
    m0,p0,r0=ref if ref else tono(x); m,p,r=tono(y); ok=~np.isnan(m)&~np.isnan(m0); q=np.array([n for n in range(24,96) if n%12 in notas]); d0=np.array([v-q[np.argmin(abs(q-v))] for v in m0[ok]]); d=np.array([v-q[np.argmin(abs(q-v))] for v in m[ok]])
    clic=0
    sos=butter(4,7000,'hp',fs=SR,output='sos'); h=lambda z: np.abs(sosfiltfilt(sos,z)); B=96; k=lambda z:(lambda e:(e.reshape(-1,B).max(1)))(h(z)[:len(z)//B*B]); a,b=k(x),k(y); base=np.maximum(np.convolve(a,np.ones(9)/9,'same'),1e-4); clic=int((b>6*base).sum()-(a>6*base).sum())
    print(f'{nombre:26s} fuera de nota {100*np.mean(abs(d0)):5.1f} -> {100*np.mean(abs(d)):5.1f} cents (peor 5%: {100*np.percentile(abs(d),95):4.0f}) | aspereza {10*np.log10(np.median(p0[ok])+1e-6):6.1f} -> {10*np.log10(np.median(p[ok])+1e-6):6.1f} dB | sin tono de mas {100*np.mean(np.isnan(m)&~np.isnan(m0)):4.1f} % | clics {clic:+d}',flush=True); return m
if __name__=='__main__':
    for v,k in (('10',6),('14',11)):
        x=carga(f'/tmp/voz/vocadito_{v}.wav'); esc=[(k+i)%12 for i in (0,2,4,5,7,9,11)]; mask=sum(1<<n for n in esc); ref=tono(x)
        for nom,o in (('duro 0 ms',dict(speed=0,human=0,tol=0)),('20 ms',dict(speed=20,human=.2,tol=0)),('natural 40 ms',dict(speed=40,human=.35,tol=10)),('natural calidad',dict(speed=40,human=.35,tol=10,q=1)),('duro calidad',dict(speed=0,human=0,tol=0,q=1))):
            y,e=corre(x,notes=mask,**o); m=informe(f'{v} {nom}',x,y,esc,ref); sf.write(f"/tmp/mir/t{v}-{nom.replace(' ','_')}.wav",y,SR)
        print('   ',e)
