import numpy as np,time
def lm(sv,T,W,P0,fr,sc,lo,hi,reg=.05,it=10,tmax=500,smooth=None):
  t0=time.time(); P0=np.array(P0,float); fr=list(fr); sc=np.array([sc[i] for i in fr]); lo=np.array([lo.get(i,-1e9) for i in fr]); hi=np.array([hi.get(i,1e9) for i in fr])
  def full(z): P=P0.copy(); P[fr]=np.clip(P0[fr]+z*sc,lo,hi); return P
  def res(P):
    d=np.clip(sv(P)-T,-40,40); r=np.sign(d)*np.where(abs(d)>6,6+.35*(abs(d)-6),abs(d))*W; return r if smooth is None else np.concatenate([r,smooth(P)])
  z=np.zeros(len(fr)); r=res(full(z)); c=(r**2).sum()+reg*(z**2).sum(); lam=.3; print('start',round(float(np.sqrt((r**2).sum()/(W**2).sum())),3))
  for k in range(it):
    A=np.zeros((len(r),len(fr)))
    for j in range(len(fr)): 
      q=z.copy(); q[j]+=.25; A[:,j]=(res(full(q))-r)/.25
    ok=False
    for _ in range(5):
      H=A.T@A+reg*np.eye(len(fr)); dz=np.linalg.solve(H+lam*np.diag(np.diag(H)),-(A.T@r+reg*z)); dz=np.clip(dz,-1.5,1.5); zn=z+dz; rn=res(full(zn)); cn=(rn**2).sum()+reg*(zn**2).sum()
      if cn<c: ok=True; g=(c-cn)/c; z,r,c=zn,rn,cn; lam*=.4; break
      lam*=3
    print(k,round(float(np.sqrt((r**2).sum()/(W**2).sum())),3),'lam %.2g'%lam,round(time.time()-t0)); 
    if not ok or g<.004 or time.time()-t0>tmax: break
  return full(z)
