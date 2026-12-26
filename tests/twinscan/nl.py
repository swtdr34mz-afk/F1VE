import subprocess,numpy as np
P={'INIT':'','Filtersound':"cutoff=430 reso=70 e1_dec=70 e1_sus=30 e1_rel=60 e1_amt=45 keyamt=64 o2_level=110 o2_pitch=6 e2_rel=50",'Filter+Hall':"cutoff=430 reso=70 e1_dec=70 e1_sus=30 e1_rel=60 e1_amt=45 keyamt=64 o2_level=110 o2_pitch=6 e2_rel=50 rev_on=1 rev_mix=40 rev_decay=63 rev_damp=20 rev_tone=0"}
def R(b,p,v): subprocess.run(['./'+b,'zz']+p.split()+['pgm_vol=%d'%v]); return np.fromfile('zz',np.float32).reshape(-1,2).astype(float)[:,0]
for n,p in P.items():
  for b in('ex33','ex38'):
    a,q=R(b,p,100),R(b,p,10); o=[]
    for t0,t1 in((1.4,2.4),(2.8,4.4),(4.88,5.3),(5.5,6.6)):
      s=slice(int(t0*48000),int(t1*48000)); x,y=a[s],q[s]; m=len(x)//960; X=x[:m*960].reshape(m,960); Y=y[:m*960].reshape(m,960); g=((X*Y).sum(1)/(Y*Y).sum(1))[:,None]; o.append('%.0f dB'%(20*np.log10(np.sqrt(((X-g*Y)**2).sum()/(X**2).sum())+1e-6)))
    print('%-12s'%n,b,'Verzerrung der Endstufe: Ton, gebunden, Akkordanfang, Akkord',o,'peak %.2f'%abs(a).max())
