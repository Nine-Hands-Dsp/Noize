from ld import *
from scipy import signal
fs=48000
def demod(x,f0,bw=700):
    t=np.arange(len(x))/fs; z=x*np.exp(-2j*np.pi*f0*t); h=signal.firwin(1201,bw,fs=fs); z=signal.fftconvolve(z,h,'same'); return z
def dev(x,f0,bw=700,a=2.2,b=11.8):
    z=demod(x[int(a*fs):int(b*fs)],f0,bw)[1200:-1200]; ph=np.unwrap(np.angle(z)); return np.diff(ph)*fs/2/np.pi/f0, z
