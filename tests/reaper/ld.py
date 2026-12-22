import numpy as np, os, glob
D='Resultats/'   # dossier des enregistrements
def load(n):
    b=np.fromfile(D+n+'.wav','u1'); i=bytes(b[:4000]).find(b'data'); L=int.from_bytes(bytes(b[i+4:i+8]),'little')
    d=b[i+8:i+8+L].reshape(-1,3); v=(d[:,0].astype('i4')<<8|d[:,1].astype('i4')<<16|d[:,2].astype('i4')<<24)>>8
    return (v/8388608.).reshape(-1,2)
names=sorted(os.path.basename(x)[:-4] for x in glob.glob(D+'*.wav'))
