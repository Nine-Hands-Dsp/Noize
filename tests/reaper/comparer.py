# Compare des rendus du moteur (./ren : rendu.cpp compile avec -DNOIZE_H, ./ren19 : version precedente) aux enregistrements de The Noise.
from ld import *
from p import demod
import subprocess,re,sys
fs=48000
from concurrent.futures import ThreadPoolExecutor
SEG=((0,440,2.3,11.8),(1,1500,2.3,11.8),(0,110,12.8,18.3),(1,4000,12.8,18.3))
def feats(x,r=2,half=None):
    o=[]
    for c,f,a,b in SEG:
        if half is not None: m=(a+b)/2; a,b=(a,m) if half==0 else (m,b)
        s=x[int(a*fs):int(b*fs),c]; f0=f*r; bw=min(.75*f,1200) ; z=demod(s,f0,bw)[1200:-1200]
        lv=10*np.log10((s**2).mean()+1e-12)
        # spectre fin autour de la hauteur
        w=np.hanning(len(z)); P=abs(np.fft.fft(z*w))**2; q=np.fft.fftfreq(len(z),1/fs); e=np.r_[-np.geomspace(5,bw,14)[::-1],np.geomspace(5,bw,14)]; H=np.histogram(q,e,weights=P)[0]; sp=10*np.log10(H/H.sum()+1e-6)
        A=abs(z)[::48]; A=A/np.sqrt((A**2).mean()); hist=np.percentile(20*np.log10(A+.01),(5,20,50,80,95))
        E=abs(np.fft.rfft((A-A.mean())*np.hanning(len(A))))**2; fe=np.fft.rfftfreq(len(A),1e-3); H2=np.histogram(fe,[.3,1,2,4,8,16,32,64,128,256],weights=E)[0]; se=10*np.log10(H2/len(A)**2*8+1e-6)
        o.append((np.array([lv]),sp,hist,se))
    n=x[int(25.3*fs):int(27.4*fs)].mean(1) if 0 else x[int(25.3*fs):int(27.4*fs),0]; o.append((np.array([10*np.log10((n**2).mean())]),))
    return o
def dist(a,b):
    lv=np.mean([abs(u[0]-v[0]).mean() for u,v in zip(a,b)]); sp=np.mean([abs(np.maximum(u[1],-45)-np.maximum(v[1],-45)).mean() for u,v in zip(a[:4],b[:4])]); hi=np.mean([abs(u[2]-v[2]).mean() for u,v in zip(a[:4],b[:4])]); se=np.mean([abs(np.maximum(u[3],-40)-np.maximum(v[3],-40)).mean() for u,v in zip(a[:4],b[:4])]); return np.array([lv,sp,hi,se])
def par(n): m=re.findall(r'o(\d)_p(\d+)_c(\d+)_s(\d+)',n)[0]; return int(m[0]),int(m[1])/100,int(m[2])/100,int(m[3])/100
def rend(exe,n,extra=(),tag='t'):
    o,p,c,s=par(n); f='/tmp/%s_%s.f32'%(tag,n); subprocess.run([exe,'in.f32',f,str(o),str(p),str(c),str(s),*extra],check=True); x=np.fromfile(f,'f4').reshape(-1,2).astype(float); os.remove(f); return np.clip(x,-1,1)
REF={}
def ref(n):
    if n not in REF: REF[n]=feats(load(n),2 if par(n)[0]==1 else 4)
    return REF[n]
if __name__=='__main__':
    T=[]
    N=[n for n in names if n[0]=='N' and par(n)[0]>0]
    def one(n):
        r=2 if par(n)[0]==1 else 4; x=load(n); R=ref(n); d=[dist(R,feats(rend('./ren19',n,tag='a'),r)),dist(R,feats(rend('./ren',n,sys.argv[1:],tag='b'),r)),dist(feats(x,r,0),feats(x,r,1))]; return n,d
    with ThreadPoolExecutor(2) as ex: L=list(ex.map(one,N))
    print('%-22s %-26s %-26s %s'%('ecart moyen dB: niv spectre enveloppe ondul','1.9.0','nouveau','The Noise contre elle-meme'))
    for n,d in L: print('%-22s'%n,' | '.join(' '.join('%5.2f'%v for v in q) for q in d))
    M=np.mean([d for _,d in L],0); print('MOYENNE               ',' | '.join(' '.join('%5.2f'%v for v in q) for q in M))
