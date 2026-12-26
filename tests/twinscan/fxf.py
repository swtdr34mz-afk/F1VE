from dist import *
from scipy.optimize import minimize
import tempfile,sys
jobs={int(l.split()[0]):l for l in open('/tmp/w/jobs2.txt') if l.strip()}; P0=[float(x) for x in open('/tmp/w/tn.txt').read().split()]; P0+= [0]*(96-len(P0))
OFF=-10.33; OFF=10.33; FIX=2400
def ren(P,I,d):
  os.makedirs(d,exist_ok=True); open(d+'/tn','w').write(' '.join('%.5f'%v for v in P)); ps=[]
  for h in (0,1):
    open(d+'/j%d'%h,'w').writelines(jobs[i] for i in I[h::2]); ps.append(subprocess.Popen(['./r36',d+'/j%d'%h,d],env={**os.environ,'TNF':d+'/tn'},cwd='/tmp/w'))
  [q.wait() for q in ps]
def run(pref,idx,x0,ev=90,step=.25,nmax=14):
  I=[s['index'] for s in S if (s.get('knob') or '').startswith(pref)]; I=I[::max(1,-(-len(I)//nmax))]; R={i:rec(i) for i in I}; d='/tmp/w/fx_'+pref.replace(' ','_')
  def cost(z,show=0):
    P=list(P0); 
    for k,a,b in zip(idx,x0,z): P[k]=a*float(np.exp(np.clip(b,-3,3)))
    ren(P,I,d); v=[dist(R[i],load(d[7:],i),OFF,FIX) for i in I]
    if show: 
      for i,q in zip(I,v): print('  ',S[i]['name'],'%.1f(%+.1f)'%q)
    return float(np.mean([a for a,_ in v]))
  c0=cost([0]*len(idx)); sim=np.zeros((len(idx)+1,len(idx))); 
  for j in range(len(idx)): sim[j+1,j]=step
  r=minimize(cost,[0]*len(idx),method='Nelder-Mead',options=dict(maxfev=ev,initial_simplex=sim,xatol=.01,fatol=.01)); 
  for k,a,b in zip(idx,x0,r.x): P0[k]=a*float(np.exp(np.clip(b,-3,3)))
  print(pref,'%.2f -> %.2f'%(c0,r.fun),{k:round(P0[k],3) for k in idx},flush=True); cost(r.x,1); open('/tmp/w/tn.txt','w').write(' '.join('%.5f'%v for v in P0))
if __name__=='__main__':
  import time; t=time.time()
  for a in sys.argv[1:]:
    pf,ix=a.split(':'); ix=[int(q) for q in ix.split(',')]; run(pf,ix,[P0[k] for k in ix]); print(round(time.time()-t),flush=True)
