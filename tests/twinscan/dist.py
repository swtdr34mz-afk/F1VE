from c import *
import sys
from collections import OrderedDict
B=np.array([50*2**(k/3) for k in range(26)])
def tf(x):  # Terzbaender x Zeit (50 ms)
  n=2400; m=len(x)//n; X=abs(np.fft.rfft(x[:m*n].reshape(m,n)*np.hanning(n),axis=1))**2; f=np.fft.rfftfreq(n,1/sr)
  return np.stack([X[:,(f>=c/1.122)&(f<c*1.122)].sum(1) if ((f>=c/1.122)&(f<c*1.122)).any() else X[:,abs(f-c).argmin()] for c in B],1)
def dist(a,b,off=0,fix=None):
  if fix is not None: a=a[fix:]
  else: k=on(a,.03); j=on(b,.03); a=a[max(0,k-480):]; b=b[max(0,j-480):]
  n=min(len(a),len(b)); A=10*np.log10(tf(a[:n])+1e-9); D=10*np.log10(tf(b[:n])+1e-9)-off
  top=max(A.max(),D.max()); fl=top-55; A=np.maximum(A,fl); D=np.maximum(D,fl); w=10**((np.maximum(A,D)-top)/40)
  d=D-A; lvl=(d*w).sum()/w.sum(); return float((abs(d)*w).sum()/w.sum()),lvl
def load(d,i):
  f='/tmp/w/%s/%d.f32'%(d,i); return np.fromfile(f,np.float32).astype(float) if os.path.exists(f) else None
if __name__=='__main__':
  G=OrderedDict()
  for s in S:
    i=s['index']
    if load('o34',i) is None: continue
    k=s.get('knob') or (s['test']+'' if s['group']!='presets' else ('INIT' if i<23 else s['name'][:11]))
    G.setdefault(k,[]).append(i)
  dirs=sys.argv[1:]; off={}
  for d in dirs: 
    A=rec(3);Bb=load(d.replace('q','o'),3); off[d]=20*np.log10(np.sqrt((Bb[14400:60000]**2).mean())/np.sqrt((A[14400:60000]**2).mean()))
  print('off',off); al={d:[] for d in dirs}
  for k,I in G.items():
    r=[]
    for d in dirs:
      v=[dist(rec(i),load(d,i),off[d]) for i in I if load(d,i) is not None]
      if v: m=np.mean([a for a,_ in v]); r.append('%5.2f(%+5.1f)'%(m,np.mean([b for _,b in v])));
      else: r.append('   -       ')
      if v and d[0]=='o': al[d].append(m)
    print('%-42s'%k,*r)
  print({d:round(float(np.mean(v)),2) for d,v in al.items() if v})
