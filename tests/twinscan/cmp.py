from dist import *
import re
A0=rec(3); V=('v3.4','v3.6'); off={}
for v in V: B=load('o'+v,3); off[v]=20*np.log10(np.sqrt((B[14400:60000]**2).mean())/np.sqrt((A0[14400:60000]**2).mean()))
# Rauschteppich der Aufnahme je Band: stillste Bilder der Vorlaeufe
N=np.median([10*np.log10(tf(rec(s['index'])[:2400]).mean(0)+1e-12) for s in S[5:900:40]if s.get('file')],0)+4
def d(a,b,o):
  a=a[2780:]; n=min(len(a),len(b)); A=10*np.log10(tf(a[:n])+1e-12); D=10*np.log10(tf(b[:n])+1e-12)-o
  top=max(A.max(),D.max()); fl=np.maximum(top-55,N); A=np.maximum(A,fl); D=np.maximum(D,fl); w=10**((np.maximum(A,D)-top)/40); x=D-A
  return float((abs(x)*w).sum()/w.sum()),float((x*w).sum()/w.sum())
def grp(s):
  k=s.get('knob') or ''
  if s['name'].startswith('PROGRAM'): return 'Z '+s['name'][:11]
  if k.startswith('FX TYPE'): m=re.search(r'\d+',k); return 'FX %02d'%int(m[0]) if m else 'FX TYPE'
  if k: return k
  return 'INIT/Einzeltoene' if s['name'].startswith(('INIT','ONE VOICE')) else 'sonst '+s['test']
G={};al={v:[] for v in V};W=[0,0,0]
for s in S:
  i=s['index']; b=[load('o'+v,i) for v in V]
  if any(q is None for q in b): continue
  a=rec(i); r=[d(a,q,off[v]) for q,v in zip(b,V)]; G.setdefault(grp(s),[]).append(r)
  z=r[1][0]-r[0][0]; W[0 if z<-.3 else 2 if z>.3 else 1]+=1
print('Offset',off,'Schritte',sum(W),'besser/gleich/schlechter',W)
for t,f in(('alles',lambda k:1),('ohne Programme',lambda k:not k.startswith('Z ')),('nur Programme',lambda k:k.startswith('Z '))):
  q=np.array([r for k,v in G.items() if f(k) for r in v]); print(t,len(q),'3.4 %.2f  3.6 %.2f'%tuple(q[:,:,0].mean(0)),'Median %.2f %.2f'%tuple(np.median(q[:,:,0],0)))
for k,v in G.items(): q=np.array(v); print('%-42s n%3d  3.4 %5.2f (%+.1f)  3.6 %5.2f (%+.1f)'%(k,len(q),q[:,0,0].mean(),q[:,0,1].mean(),q[:,1,0].mean(),q[:,1,1].mean()))
