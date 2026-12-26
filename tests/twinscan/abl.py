from cmp2 import *
import sys
from concurrent.futures import ThreadPoolExecutor
jobs={int(l.split()[0]):l.rstrip('\n') for l in open('jobs2.txt') if l.strip()}; O=off['v3.6']; BIN=os.environ.get('BIN','./rv3.6')
def pr(i):
  t=subprocess.run(['./pd36','raw2/2','raw2/%d'%i],capture_output=True,text=True).stdout.split(':',1)[1].split(); o={}
  for q in t: k,v=q.split('='); a,b=v[:-1].split('('); o[k]=(int(a),int(b))
  return o
n=[0]
def run(vars,I):   # vars: Liste (name, 'k=v k=v'); gibt mittleren Abstand je Variante
  n[0]+=1; D='/tmp/w/ab/%d'%n[0]; os.makedirs(D,exist_ok=True)
  def one(q):
    k,(nm,kv)=q; d_=D+'/%d'%k; os.makedirs(d_,exist_ok=True); open(d_+'/j','w').writelines(jobs[i]+' '+kv+'\n' for i in I); subprocess.run([BIN,d_+'/j',d_]); r=[d(REC[i],np.fromfile(d_+'/%d.f32'%i,np.float32).astype(float),O) for i in I]
    return nm,np.mean([a for a,_ in r]),np.mean([b for _,b in r])
  with ThreadPoolExecutor(2) as ex: return list(ex.map(one,enumerate(vars)))
P0={0:969,1:977,2:985,3:993,4:1001,5:1009,6:1017,7:1025,8:1033,9:1041}; REC={}
if __name__=='__main__':
  for p in ([int(x) for x in sys.argv[1:]] or range(10)):
    I=[P0[p],P0[p]+1,P0[p]+2,P0[p]+5]; 
    for i in I: REC[i]=rec(i)
    c=pr(I[0]); V_=[('BASIS','')]
    for k,(a,b) in c.items():
      if k.startswith('mod') or k in('fx_time','fx_mix','fx_misc','fx_type','fx_sync') or k.startswith('rev_') and k!='rev_on': continue
      V_.append((k+' %d->%d'%(a,b),'%s=%d'%(k,b)))
    for m in range(1,17):
      if ('mod%d_src'%m in c or 'mod%d_amt'%m in c or 'mod%d_dst'%m in c): V_.append(('MOD%d %s'%(m,[c.get('mod%d_%s'%(m,q),('=',))[0] for q in('src','amt','dst')]),'mod%d_src=0 mod%d_amt=0'%(m,m)))
    r=run(V_,I); b=r[0]; r=sorted(r[1:],key=lambda x:x[1]); print('PROG',p,'Basis %.1f (%+.1f)'%b[1:],'| besser ohne:',', '.join('%s %.1f(%+.1f)'%x for x in r[:7] if x[1]<b[1]-.25),'| wichtig:',', '.join('%s %.1f'%x[:2] for x in r[-3:]),flush=True)
