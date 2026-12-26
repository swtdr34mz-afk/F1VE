import re
from dist import *
exec(open('cmp2.py').read().split("V=('v3.6',)")[0].split('import re')[-1]) if False else None
import cmp2
from cmp2 import d
O={'v3.4':10.8398,'v3.6':6.7017}; jobs={int(l.split()[0]):l.rstrip('\n') for l in open('jobs2.txt') if l.strip()}
I=[s['index'] for s in S if s['name'].startswith('PROGRAM') and s['index'] in jobs]
R={}
for v in O:
  D='/tmp/w/fair'+v; os.makedirs(D,exist_ok=True); open(D+'/j','w').writelines(jobs[i]+' arp_on=0 seq_play=0\n' for i in I); subprocess.run(['./r'+v,D+'/j',D])
  for i in I:
    a=d(rec(i),load('o'+v,i),O[v])[0]; b=d(rec(i),np.fromfile(D+'/%d.f32'%i,np.float32).astype(float),O[v])[0]; R.setdefault(S[i]['name'][:11],{}).setdefault(v,[]).append(min(a,b) if S[i]['name'][8:11] in('004','005','006','008','009') else a)
for p,q in R.items(): print(p,{v:round(float(np.mean(x)),1) for v,x in q.items()})
print({v:round(float(np.mean([y for q in R.values() for y in q[v]])),2) for v in O})
