import numpy as np, wave, sys
fs=48000; n=30*fs; x=np.zeros((n,2)); rng=np.random.default_rng(7)
def sine(ch,f,a,b,db):
    i=np.arange(int(a*fs),int(b*fs)); s=10**(db/20)*np.sin(2*np.pi*f*(i-i[0])/fs)
    k=480; e=np.ones(len(i)); e[:k]=np.sin(np.linspace(0,np.pi/2,k))**2; e[-k:]=e[:k][::-1]; x[i,ch]+=s*e
sine(0,440,2,12,-15); sine(1,1500,2,12,-15)
sine(0,110,12.5,18.5,-15); sine(1,4000,12.5,18.5,-15)
for k in range(12): x[int((19+.5*k)*fs)]=.5
i=slice(int(25*fs),int(27.5*fs)); x[i]=.1*rng.standard_normal((int(2.5*fs),2))
sine(0,440,28,28.3,-9); sine(1,440,28,28.3,-9)
d=np.round(np.clip(x,-1,1)*8388607).astype('<i4').reshape(-1,1).view('u1').reshape(-1,4)[:,:3].tobytes()
w=wave.open(sys.argv[1],'wb'); w.setnchannels(2); w.setsampwidth(3); w.setframerate(fs); w.writeframes(d); w.close()
