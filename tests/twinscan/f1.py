from fit import *
from lm import lm
J,T,W,N=build(['INIT','preset','FILTER CUTOFF','FILTER RESONANCE, HALF OPEN','FILTER RESONANCE, NEARLY CLOSED','FILTER CUTOFF, RESONANCE 75 %','FILTER KEY AMOUNT','OSC 1 OCTAVE','OSC 1 SHAPE'])
sv=Srv(len(T)); P0=np.array([float(x) for x in open('tn.txt').read().split()])
fr=list(range(3,17))+list(range(18,30))+[36,37,38,39,41,42]; sc={i:.2 for i in range(64)}; sc.update({26:.4,27:.5,28:.2,29:1,36:.1,37:.1,38:.1,39:.05,41:.03,42:.1})
lo={i:0 for i in range(17,30)}; hi={i:1.4 for i in range(17,26)}; lo.update({41:.01,42:.08,36:.6,37:.5,38:.2}); hi.update({41:.4,42:1,36:2.4,37:1.1,38:1.5})
def sm(P): return .6*np.diff(P[3:17],2)*3
P=lm(sv,T,W,P0,fr,sc,lo,hi,smooth=sm,tmax=430); open('tn.txt','w').write(' '.join('%.5f'%v for v in P)); y=sv(P); print(P.round(3).tolist())
i=0
for j,n in zip(J,N):
  k=int(j.split()[0]); d=(y-T)[i:i+n]; ww=W[i:i+n]
  if 'RESON' in S[k]['name'] or i<100: print(S[k]['name'][:44],S[k]['note'],'e%.1f'%np.sqrt((d**2*ww**2).sum()/((ww**2).sum()+1e-9)),d[:12].round(0).astype(int).tolist())
  i+=n
