import json,subprocess,sys,os,numpy as np
U='/mnt/user-data/uploads/Klone/The Noise - Noize/'
MP={0:0,1:1,2:2,3:3,4:4,5:5,9:6,10:7,11:8,12:9}
TOL=lambda u,r:{'Hz':max(.3,.08*r),'ms':max(25,.04*r),'cs':max(12,.13*r),'cents':max(10,.06*r),'dB':1.5,'':.06}[u]
UN=['dB','cents','cs','Hz','','Hz','cents','dB','dB','dB','ms','ms','dB']   # dBFS commence par dB
NM=['Niv','Haut','Inst','VitI','AM','VitAM','V2c','V2dB','THD','Gate','Mont','Ret','Dry']
def load(run):
    P=json.load(open(U+run+'/reference/plan.json'));return P,json.load(open(U+run+'/reference/paired.json'))['results'],json.load(open(U+run+'/cible/paired.json'))['results']
def replay(P,exe,args,sel=None):
    L=[]
    for t in P['tests']:
        q=[t['pos'][i] for i in (0,1,2,3,4,5,9,10,11,12)];c=t.get('ctx') or {};k=t['kind']=='smooth'
        rep=int(P.get('repeat',1)) ;x=int(bool(P.get('timeFx')));d=int(bool(P.get('dyn')))
        L.append(' '.join(map(str,[int(k),int(t.get('stair',0)),int(t.get('rise',0)),int(t.get('pitched',0)),MP.get(c.get('param'),-1),c.get('on',0),c.get('off',0),MP.get(t.get('param'),-1),t.get('to',0),int(t.get('pitchFeature',0)),rep,x,d]+q)))
    idx=[i for i,t in enumerate(P['tests']) if sel is None or sel(t)]
    N=int(os.environ.get('NP','2'));out=[None]*len(L)
    pr=[subprocess.Popen([exe]+args,stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) for _ in range(N)]
    import threading
    def go(j):
        o=pr[j].communicate('\n'.join(L[i] for i in idx[j::N])+'\n')[0].strip().split('\n')
        for i,l in zip(idx[j::N],o): out[i]=json.loads(l)
    T=[threading.Thread(target=go,args=(j,)) for j in range(N)];[t.start() for t in T];[t.join() for t in T];return out
f=lambda v:np.nan if v is None else float(v)
def score(P,A,B,verbose=True):
    T=P['tests'];tot=0;n=0;i=0;lines=[]
    while i<len(T):
        if T[i]['kind']!='sweep': i+=1;continue
        p=T[i]['param'];j=i
        while j<len(T) and T[j]['kind']=='sweep' and T[j]['param']==p: j+=1
        if B[i] is None: i=j;continue
        s=0;m=0;txt=[]
        def one(a,b,tl,rg,nm):
            nonlocal s,m
            e=np.abs(a-b);c=np.isfinite(e).sum();mean=np.nanmean(e) if c else 0
            sc=0 if not c else min(1,max(0,1-max(0,mean-.5*tl)/max(.3*rg,4*tl)));s+=sc;m+=1;txt.append(f'{nm} {100*sc:.0f}({mean:.1f})')
        for d in T[i]['dims']:
            a=np.array([f(A[k][f'd{d}']) for k in range(i,j)]);b=np.array([f(B[k][f'd{d}']) for k in range(i,j)]);rg=np.nanmax(a)-np.nanmin(a) if np.isfinite(a).any() else 0
            one(a,b,TOL(UN[d],rg),rg,NM[d])
        for x in T[i].get('xdims') or []:
            a=np.array([f(A[k].get('x_'+x)) for k in range(i,j)]);b=np.array([f(B[k].get('x_'+x)) for k in range(i,j)]);fa=np.isfinite(a).any();rg=np.nanmax(a)-np.nanmin(a) if fa else 0
            one(a,b,1.5 if x=='fb' else max(5,.06*max(rg,np.nanmax(a) if fa else 0)),rg,x)
        if any(d in (1,2,6,7) for d in T[i]['dims']) and A[j-1].get('nature')!=B[j-1].get('nature'): m+=1;txt.append('NATURE')
        if T[i]['eq']:
            w=np.mean([abs(max(-45,A[k]['bands'][b])-max(-45,B[k]['bands'][b])) for k in (i,(i+j-1)//2,j-1) for b in range(4,29)]);s+=max(0,1-w/8);m+=1;txt.append(f'eq {100*max(0,1-w/8):.0f}')
        lines.append(f"{P['names'][p]:12s} {100*s/m:5.1f}  "+' '.join(txt));tot+=s/m;n+=1;i=j
    rs=[]
    for t,a,b in zip(T,A,B):
        if t['kind']!='random' or b is None: continue
        s1=0;c=0
        for d in (0,1,2,3,4,5,8,10,11,12):
            x,y=f(a[f'd{d}']),f(b[f'd{d}'])
            if np.isfinite(x) and np.isfinite(y): s1+=max(0,1-abs(x-y)/(12*TOL(UN[d],0)));c+=1
        e=np.mean([abs(max(-45,a['bands'][k])-max(-45,b['bands'][k])) for k in range(4,29)]);s1+=max(0,1-e/8);c+=1;rs.append(s1/c)
    if rs: tot+=np.mean(rs);n+=1;lines.append(f'hasard {100*np.mean(rs):.1f}')
    if verbose: print('\n'.join(lines))
    return 100*tot/max(1,n)
if __name__=='__main__':
    run=os.environ.get('RUN','2026-12-22 01h09');P,A,C=load(run)
    if sys.argv[1]=='klone': print('Klone (cible mesuree)',score(P,A,C))
    else:
        s=os.environ.get('SEL');sel=(lambda t:t['kind']!='smooth' and (t['kind']!='sweep' or P['names'][t['param']] in s.split(','))) if s else None
        B=replay(P,sys.argv[1],sys.argv[2:],sel);json.dump(B,open('/tmp/v/b5_%s.json'%os.environ.get('TAG','x'),'w'));print('TOTAL',round(score(P,A,B),1))
        if not s: print('lissage',[(P['names'][t['param']],a['ms'],b['ms']) for t,a,b in zip(P['tests'],A,B) if t['kind']=='smooth'])
