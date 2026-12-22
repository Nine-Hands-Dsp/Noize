import klone_score as run,sys,json,os,numpy as np
f=run.f
R16=os.environ.get('RUN','2026-12-22 11h53')
def load2(r=R16):
    U=run.U+r;P=json.load(open(U+'/reference/plan.json'));j=json.load(open(U+'/reference/paired.json'));return P,j['results'],j['results2'],json.load(open(U+'/cible/paired.json'))['results']
def dist(d,a,b):
    if d in (3,5): return abs(np.log2(max(a,.05)/max(b,.05)))
    if d in (10,11): return None
    return abs(a-b)
UN=run.UN;TB={'Hz':(.3,.08),'ms':(25,.04),'cs':(12,.13),'cents':(10,.06),'dB':(1.5,0),'':(.06,0)}
def tol(u,r): a,b=TB[u];return max(a,b*r)
def dist(d,a,b):
    if d==8: a=max(a,-60);b=max(b,-60)
    if d==12: a=max(a,-50);b=max(b,-50)
    return abs(np.log2(a/b)) if d in (3,5) else abs(a-b)
def pw(a1,a2,tl,ds):
    if np.isnan(a1) and np.isnan(a2): return None
    if np.isnan(a1) or np.isnan(a2): return 0,0
    s=ds(a1,a2);return (1. if s<=tl else max(0,1-(s-tl)/tl)),(a1+a2)/2
def ed(x,y): return np.mean([abs(max(-45,x['bands'][q])-max(-45,y['bands'][q])) for q in range(4,29)])
def score(P,A,A2,B,verbose=True):
    T=P['tests'];al=[0,0];out={};i=0;txt=[]
    while i<len(T):
        if T[i]['kind']!='sweep': i+=1;continue
        p=T[i]['param'];j=i
        while j<len(T) and T[j]['kind']=='sweep' and T[j]['param']==p: j+=1
        if B[i] is None: i=j;continue
        kn=[0,0];ks=0;nk=0;tt=[]
        def dim(key,ds,tf,nm):
            nonlocal ks,nk
            a=[f(A[k].get(key)) for k in range(i,j)];b=[f(A2[k].get(key)) for k in range(i,j)];c=[f(B[k].get(key)) for k in range(i,j)]
            z=[x for x in a+b if not np.isnan(x)]
            if not z: return
            r=max(z)-min(z);tl=tf(r,max(z));s=w=n=0
            for x,y,q in zip(a,b,c):
                o=pw(x,y,tl,ds)
                if o is None: continue
                n+=1
                if o[0]>0: s+=o[0]*(0 if np.isnan(q) else min(1,max(0,1-max(0,ds(o[1],q)-.5*tl)/max(.3*r,4*tl))));w+=o[0]
            kept=w/n if n else 0;ks+=kept;nk+=1
            if w: kn[0]+=s/w*kept;kn[1]+=kept;tt.append(f'{nm} {100*s/w:.0f}x{kept:.2f}')
        for d in T[i]['dims']: dim(f'd{d}',lambda x,y,d=d:dist(d,x,y),lambda r,h,d=d:tol(UN[d],r),run.NM[d])
        for x in T[i].get('xdims') or []: dim('x_'+x,lambda x,y:abs(x-y),(lambda r,h:1.5) if x=='fb' else (lambda r,h:max(5,.06*max(r,h))),x)
        if T[i]['eq']:
            e=[ed(A[k],B[k]) for k in (i,(i+j-1)//2,j-1)];s=max(0,1-np.mean(e)/8);kn[0]+=s;kn[1]+=1;ks+=1;nk+=1;tt.append(f'eq {100*s:.0f}')
        s=kn[0]/kn[1];w=ks/nk;out[P['names'][p]]=s;al[0]+=s*w;al[1]+=w;txt.append(f"{P['names'][p]:12s} {100*s:5.1f} p{w:.2f} "+' '.join(tt));i=j
    rs=[]
    for t,a,b,c in zip(T,A,A2,B):
        if t['kind']!='random' or c is None: continue
        s=w=0;tt=[]
        for d in (0,1,2,3,4,5,8,10,11,12):
            x,y,z=f(a[f'd{d}']),f(b[f'd{d}']),f(c[f'd{d}']);tl=3*tol(UN[d],0);o=pw(x,y,tl,lambda u,v:dist(d,u,v))
            if o is None or o[0]==0: continue
            q=0 if np.isnan(z) else max(0,1-dist(d,o[1],z)/tl);s+=q*o[0];w+=o[0]
            if q<.8: tt.append(f'{run.NM[d]} {100*q:.0f}')
        q=max(0,1-ed(a,c)/8);s+=q;w+=1;rs.append(s/w);txt.append(f"  hasard {t['label'][-2:]} {100*s/w:.0f}  "+' '.join(tt))
    if rs: al[0]+=np.mean(rs);al[1]+=1;out['R']=np.mean(rs)
    if verbose: print('\n'.join(txt));print('HASARD',round(100*out.get('R',0),1),'TOTAL',round(100*al[0]/al[1],2))
    return 100*al[0]/al[1],100*out.get('R',0)
if __name__=='__main__':
    P,A,A2,C=load2()
    if sys.argv[1]=='klone': score(P,A,A2,C)
    else:
        s=os.environ.get('SEL');sel=(lambda t:t['kind']!='smooth' and (t['kind']=='random' if s=='R' else True)) if s else None
        B=run.replay(P,sys.argv[1],sys.argv[2:],sel);score(P,A,A2,B)
        if not s: print('lissage',[(P['names'][t['param']],a['ms'],b['ms']) for t,a,b in zip(P['tests'],A,B) if t['kind']=='smooth'])
