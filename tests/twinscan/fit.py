from dist import *
import subprocess,sys
from scipy.optimize import least_squares
OFF=10.9
def build(pats,maxf=15000):
  J=[];T=[];W=[]
  for s in S:
    k=s.get('knob') or s['test']; i=s['index']
    if not any(k==q for q in pats) or load('o36',i) is None or s['note']<0: continue
    if k=='preset' and i>=23: continue
    if i<23 and not(i<8 and len(s.get('notes') or [1])==1 and s['velocity']==100): continue
    g=440*2**((s['note']-69)/12); x=rec(i); kk=2400; seg=x[kk+10000:kk+24000]
    if len(seg)<14000 or s['holdS']<.55: continue
    f=f0of(rec([q for q in S if q.get('knob')=='FILTER CUTOFF' and q['note']==s['note'] and q['panel'].get('29')==1023][0]['index'])[kk+10000:kk+24000],g) if s['note'] in(36,60) else f0of(seg,g)
    n=min(60,int(maxf/g)); h=harm(seg,f,n)+OFF; 
    pk=h.max(); w=np.clip(10**((h-pk)/50),.08,1); w[h<-62]=0; w=w/max(np.sqrt((w**2).sum())/2,.3)
    J.append('%d /tmp/w/raw2/%d %d %d %d'%(i,i,s['note'],s['velocity'],n)); T.append(h); W.append(w)
  open('/tmp/w/fj.txt','w').write('\n'.join(J)+'\n'); return J,np.concatenate(T),np.concatenate(W),[len(t) for t in T]
class Srv:
  def __init__(s,n): s.p=subprocess.Popen(['/tmp/w/srv36','/tmp/w/fj.txt'],stdin=subprocess.PIPE,stdout=subprocess.PIPE); s.n=n
  def __call__(s,P): s.p.stdin.write((' '.join('%.6f'%q for q in P)+'\n').encode()); s.p.stdin.flush(); return np.frombuffer(s.p.stdout.read(4*s.n),np.float32).astype(float)
