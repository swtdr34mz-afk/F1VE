import numpy as np,soundfile as sf,json,glob,subprocess,os
sr=48000; T='/tmp/w/n2/t/'; p=json.load(open(T+'profile.json')); S=p['steps']
def rec(i): x,_=sf.read(T+S[i]['file']); return (x if x.ndim==1 else x.mean(1))-0
def harm(x,f0,H=40):
  n=len(x); w=np.blackman(n); t=np.arange(n)/sr; out=[]
  for h in range(1,H+1):
    if h*f0>20000: break
    out.append(20*np.log10(2*abs((x*w*np.exp(-2j*np.pi*h*f0*t)).sum())/w.sum()+1e-9))
  return np.array(out)
def f0of(x,guess):
  # Phase ueber zwei Haelften: genau genug fuer den 60. Oberton
  f=guess; n=len(x)//2; w=np.hanning(n); t=np.arange(n)/sr
  N=2**18; X=abs(np.fft.rfft(x*np.hanning(len(x)),N)); ff=np.fft.rfftfreq(N,1/sr); m=(ff>guess*.97)&(ff<guess*1.03); f=ff[m][X[m].argmax()]
  for h in (1,4,12):
    if h*f>16000: break
    a=(x[:n]*w*np.exp(-2j*np.pi*h*f*t)).sum(); b=(x[n:2*n]*w*np.exp(-2j*np.pi*h*f*(t+n/sr))).sum(); f+=np.angle(b/a)/(2*np.pi*n/sr)/h
  return f
def on(x,th=.02):
  a=abs(x); return int(np.argmax(a>th*max(a.max(),1e-6)))
