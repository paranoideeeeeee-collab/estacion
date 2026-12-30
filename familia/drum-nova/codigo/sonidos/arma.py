# Arma los golpes acusticos de Drum Nova a partir de bibliotecas CC0 (dominio publico):
#   V virtuosity_drums (Versilian), B big-rusty-drums y S swirly-drums (Karoryfer), C VCSL (Versilian)
# Uso: python3 arma.py carpeta_con_repos salida
import subprocess,sys,io,os,fnmatch,numpy as np,soundfile as sf
from scipy.signal import resample_poly,butter,sosfiltfilt
from math import gcd
REP={'V':'virtuosity_drums','B':'karoryfer.big-rusty-drums','S':'karoryfer.swirly-drums','C':'VCSL'}; base,out=sys.argv[1:3]; SR=44100; os.makedirs(out,exist_ok=True); LST={}
def lista(r):
    if r not in LST: LST[r]=subprocess.run(['git','-c','core.quotepath=off','ls-tree','-r','--name-only','HEAD'],cwd=f'{base}/{REP[r]}',capture_output=True,text=True).stdout.split('\n')
    return LST[r]
def lee(r,pat):
    l=[f for f in lista(r) if fnmatch.fnmatch(f,pat)]; assert l,(r,pat); f=sorted(l)[-1]; b=subprocess.run(['git','show','HEAD:'+f],cwd=f'{base}/{REP[r]}',capture_output=True).stdout; x,sr=sf.read(io.BytesIO(b),always_2d=True)
    if sr!=SR: g=gcd(sr,SR); x=resample_poly(x,SR//g,sr//g,axis=0)
    return (x if x.shape[1]==2 else np.repeat(x[:,:1],2,1)),f
# nombre: [(repo, patron, ganancia)...], segundos maximos, estereo
V=lambda d,n,a=1,b=.6,m='mid':[('V',f'Samples/{m}/{d}/{m}_{n}.flac',a),('V',f'Samples/oh/{d}/oh_{n}.flac',b)]
D={
'vkick':([('V','Samples/kickmic/kick/kickmic_kick_snoff_vl4_rr1.flac',1),('V','Samples/mid/kick/mid_kick_snoff_vl4_rr1.flac',.5),('V','Samples/oh/kick/oh_kick_snoff_vl4_rr1.flac',.3)],.7,0),
'vsn':(V('snare','snare_center_vl9'),.7,1),'vsnm':(V('snare','snare_muted_vl8'),.4,1),'vflam':(V('snare','snare_flam_vl8'),.7,1),'vsoff':(V('snareoff','snareoff_center_vl8'),.6,1),'vrim':(V('snare','snare_crossstick_vl8'),.35,0),'vshot':(V('snare','snare_rimshot_vl8'),.7,1),'vbuzz':(V('snare','snare_buzz_vl7'),.6,1),
'vhc':(V('hh','hh_closed_vl3_rr1',1,.5),.25,1),'vhp':(V('hh','hh_pedal_vl2_rr1',1,.5),.25,1),'vhh':(V('hh','hh_half_vl3_rr1',1,.5),.7,1),'vho':(V('hh','hh_open_vl2_rr1',1,.5),1.3,1),'vrd':(V('ride','ride_ride_vl3_rr1',.8,.8),1.8,1),'vbell':(V('ride','ride_bell_vl3_rr1',.8,.8),1.8,1),'vcr':(V('crash','crash_crash_vl3_rr1',.6,1),2.4,1),
'vlt':(V('ltom','ltom_center_vl13'),1.0,1),'vht':(V('htom','htom_center_vl13'),.9,1),
'lkick':([('V','Samples/lofi/kick/*kick_snoff_vl4_rr2.flac',1)],.6,0),'lsn':([('V','Samples/lofi/snare/*snare_center_vl7.flac',1)],.6,0),'lhc':([('V','Samples/lofi/hh/*hh_closed_vl3_rr2.flac',1)],.22,0),'lho':([('V','Samples/lofi/hh/*hh_open_vl2_rr2.flac',1)],.9,0),'lrim':([('V','Samples/lofi/snare/*snare_crossstick_vl7.flac',1)],.3,0),'lrd':([('V','Samples/lofi/ride/*ride_ride_vl2_rr1.flac',1)],1.4,0),
'bkick':([('B','Samples/kick_24/kick/kick/k_vl12_rr1.flac',1),('B','Samples/kick_24/kick/oh/k_vl12_rr1.flac',.5)],.6,0),'bkick2':([('B','Samples/kick_24_nodamp/kick/kick/*vl6_rr1.flac',1),('B','Samples/kick_24_nodamp/kick/oh/*vl6_rr1.flac',.8)],.9,1),
'bsn':([('B','Samples/snare_14/center/top/*_rr1.flac',1),('B','Samples/snare_14/center/btm/*_rr1.flac',.6),('B','Samples/snare_14/center/oh/*_rr1.flac',.8)],.7,1),'bshot':([('B','Samples/snare_14/rimshot/top/*_rr1.flac',1),('B','Samples/snare_14/rimshot/btm/*_rr1.flac',.5),('B','Samples/snare_14/rimshot/oh/*_rr1.flac',.9)],.8,1),'bside':([('B','Samples/snare_14/sidestick/top/*_rr1.flac',1),('B','Samples/snare_14/sidestick/oh/*_rr1.flac',.7)],.35,1),
'bhc':([('B','Samples/hihat_14/tc/cl/*_rr1.flac',1),('B','Samples/hihat_14/tc/oh/*_rr1.flac',.5)],.25,1),'bho':([('B','Samples/hihat_14/open/cl/*_rr1.flac',1),('B','Samples/hihat_14/open/oh/*_rr1.flac',.6)],1.4,1),'bhq':([('B','Samples/hihat_14/qo/cl/*_rr1.flac',1),('B','Samples/hihat_14/qo/oh/*_rr1.flac',.5)],.7,1),
'bcr':([('B','Samples/crash_17/cr/cl/*_rr1.flac',.6),('B','Samples/crash_17/cr/oh/*_rr1.flac',1)],2.6,1),'brd':([('B','Samples/ride_22/rd/cl/*_rr1.flac',1),('B','Samples/ride_22/rd/oh/*_rr1.flac',.7)],1.8,1),'bchi':([('B','Samples/china_18/cn/cl/*_rr1.flac',.6),('B','Samples/china_18/cn/oh/*_rr1.flac',1)],1.8,1),'bstk':([('B','Samples/stack_3_layer/ed/cl/*_rr1.flac',1),('B','Samples/stack_3_layer/ed/oh/*_rr1.flac',.6)],.6,1),
'bt1':([('B','Samples/tom_14/center/cl/*_rr1.flac',1),('B','Samples/tom_14/center/oh/*_rr1.flac',.5)],1.0,1),'bt2':([('B','Samples/tom_18/center/cl/*_rr1.flac',1),('B','Samples/tom_18/center/oh/*_rr1.flac',.5)],1.2,1),'bt3':([('B','Samples/tom_22/center/cl/*_rr1.flac',1),('B','Samples/tom_22/center/oh/*_rr1.flac',.5)],1.3,1),
'skick':([('S','Samples/kick_buzz/*vl9_rr2.wav',1)],.7,0),'smar':([('S','Samples/marching_kick/*vl18_rr2_beater.wav',1),('S','Samples/marching_kick/*vl18_rr2_reso.wav',.8)],1.0,0),'ssn':([('S','Samples/snare_main/*vl11_rr2_top.wav',1),('S','Samples/snare_main/*vl11_rr2_btm.wav',.7)],.6,0),'ssw':([('S','Samples/wet/snare_main/*vl11_rr2*',1)],.9,1),
'sht':([('S','Samples/hat_tight/*vl9_rr2.wav',1)],.18,0),'shc':([('S','Samples/hat_closed/*vl9_rr2.wav',1)],.25,0),'shh':([('S','Samples/hat_half/*vl7_rr2.wav',1)],.6,0),'sho':([('S','Samples/hat_open/*vl10_rr2.wav',1)],1.2,0),'srd':([('S','Samples/ride/*vl10_rr2.wav',1)],1.6,0),'scr':([('S','Samples/crash/*vl10_rr2.wav',1)],2.2,1),'sspl':([('S','Samples/splash/*vl10_rr2.wav',1)],1.0,0),
'stf':([('S','Samples/tom_floor/*vl10_rr2.wav',1)],1.0,0),'stm':([('S','Samples/tom_mhi/*vl8_rr2.wav',1)],.8,0),'sth':([('S','Samples/tom_vhi/*vl8_rr2.wav',1)],.7,0),'sdj':([('S','Samples/djembe/*vl10_rr2.wav',1)],.6,0),'sdar':([('S','Samples/darbouka/*vl10_rr2.wav',1)],.5,0),'scaj':([('S','Samples/cajon_kick/*vl10_rr2_front.wav',1),('S','Samples/cajon_kick/*vl10_rr2_rear.wav',.8)],.5,0),'slb':([('S','Samples/lbongo/*vl8_rr2.wav',1)],.4,0),'shb':([('S','Samples/hbongo/*vl8_rr2.wav',1)],.35,0),'scow':([('S','Samples/cowbell/*vl7_rr2.wav',1)],.4,0),
'cclap':([('C','*/Claps/Clap_rr3.wav',1)],.45,1),'cclap2':([('C','*/Claps/Clap_rr5.wav',1)],.45,1),'csolo':([('C','*/Claps/SoloClap_vl3.wav',1)],.35,0),'ctam':([('C','*/Tambourine 1/Tamb1_Hit_v2_rr1_Mid.wav',1)],.5,1),'ctsh':([('C','*/Tambourine 1/Tamb1_Shake_rr1_Mid.wav',1)],.3,1),'cshd':([('C','*/Shaker, Small/Mid_ShakerHighFaster_Down_rr1.wav',1)],.22,0),'cshu':([('C','*/Shaker, Small/Mid_ShakerLowFaster_Down_rr1.wav',1)],.25,0),'cshl':([('C','*/Shaker, Large/LShaker_Hit_rr1_Mid.wav',1)],.3,0),
'cwood':([('C','*/Woodblock/wood_click_ff.wav',1)],.25,0),'cwod2':([('C','*/Woodblock/wood_click3_vl2.wav',1)],.25,0),'ctri':([('C','*/Triangles/Legacy/*/triangle3_hit_mf.wav',1)],1.4,0),'ctrm':([('C','*/Triangles/Legacy/*/triangle1_hit_mp_muted2.wav',1)],.25,0),'cclv':([('C','*/Claves/Claves1_Hit_v3_rr1_Mid.wav',1)],.25,0),'cgui':([('C','*/Guiro/Guiro_Med_rr1_Mid.wav',1)],.45,0),'cgus':([('C','*/Guiro/Legacy/guiro_short3.wav',1)],.25,0),'cfin':([('C','*/Finger Cymbals/Fing_Cymb.wav',1)],1.4,0),'cglo':([('C','*/Glockenspiel/glock_medium_G5_01.wav',1)],1.0,0),'ckal':([('C','*Mbira6_Normal_MainSpirit_B3_k12_vl3_rr2.wav',1)],.9,0),'cag1':([('C','*/Agogo Bells/Agogo_High_v3_rr1_Mid.wav',1)],.6,0),'cag2':([('C','*/Agogo Bells/Agogo_Low_v2_rr1_Mid.wav',1)],.7,0),'cslap':([('C','*/Cajon/Cajon_hit3_f_rr1.wav',1)],.35,0),
'pcon':([('V','Samples/perc/close/*Conga_22_HitN_101_127_rr1_Close.wav',1)],.5,0),'pcom':([('V','Samples/perc/close/*Conga_17_HitHM1_71_127_rr1_Close.wav',1)],.25,0),'ptum':([('V','Samples/perc/close/*Tumba_24_HitN_101_127_rr1_Close.wav',1)],.6,0),'pcab':([('V','Samples/perc/close/*Cabasa1_Rub_v2_rr1_Close.wav',1)],.25,0),'pwhi':([('V','Samples/perc/close/whistle/Close_BallWhistle_Short-003.wav',1)],.4,0),'pvib':([('V','Samples/perc/close/*Vibraslap1_1_Hit_71_127_rr1_Close.wav',1)],.9,0),'pbel':([('V','Samples/perc/close/*BellTree_Stroke_rr1_Close.wav',1)],1.6,0),'psle':([('V','Samples/perc/close/*Sleighbells_Hit_rr1_Close.wav',1)],.5,0)}
tot=0
for n,(l,seg,st) in D.items():
    try: xs=[(lee(r,p),g) for r,p,g in l]
    except AssertionError as e: print('FALTA',n,e); continue
    m=max(len(x[0]) for x,_ in xs); y=np.zeros((m,2))
    ref=max(abs(xs[0][0][0]).max(),1e-9)
    for (x,f),g in xs: y[:len(x)]+=x*g/max(abs(x).max(),1e-9)
    y=sosfiltfilt(butter(2,28,'hp',fs=SR,output='sos'),y,axis=0); e=abs(y).max(1); pk=e.max(); a=max(0,int(np.argmax(e>pk*.03))-60); y=y[a:]; fin=int(seg*SR); y=y[:fin]
    env=np.sqrt(np.convolve((y**2).mean(1),np.ones(441)/441,'same')); v=np.nonzero(env>env.max()*.0025)[0]; y=y[:min(len(y),v[-1]+400)]; k=min(len(y)//3,int(.25*seg*SR)); y[-k:]*=(np.cos(np.linspace(0,np.pi,k))*.5+.5)[:,None]; y[:24]*=np.linspace(0,1,24)[:,None]
    if not st: y=y.mean(1,keepdims=True)
    y*=.97/abs(y).max(); sf.write(f'{out}/{n}.flac',y,SR,subtype='PCM_16'); s=os.path.getsize(f'{out}/{n}.flac'); tot+=s; print(f'{n:7s} {len(y)/SR:.2f}s {y.shape[1]}c {s//1024:4d}K  {xs[0][0][1]}')
print('total',tot//1024,'K',len(D))
