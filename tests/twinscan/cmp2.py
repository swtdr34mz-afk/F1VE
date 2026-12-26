from dist import *
import re
A0=rec(3); V=('v3.6',); off={}
for v in V: B=load('o'+v,3); off[v]=20*np.log10(np.sqrt((B[14400:60000]**2).mean())/np.sqrt((A0[14400:60000]**2).mean()))
# Rauschteppich der Aufnahme je Band: stillste Bilder der Vorlaeufe
N=np.median([10*np.log10(tf(rec(s['index'])[:2400]).mean(0)+1e-12) for s in S[5:900:40]if s.get('file')],0)+4
def d(a,b,o):
  a=a[2780:]; n=min(len(a),len(b)); A=10*np.log10(tf(a[:n])+1e-12); D=10*np.log10(tf(b[:n])+1e-12)-o
  top=max(A.max(),D.max()); fl=np.maximum(top-55,N); A=np.maximum(A,fl); D=np.maximum(D,fl); w=10**((np.maximum(A,D)-top)/40); x=D-A
  return float((abs(x)*w).sum()/w.sum()),float((x*w).sum()/w.sum())
