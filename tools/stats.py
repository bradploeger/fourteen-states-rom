import subprocess,sys,collections
names='dir tag friends over hp en mo money pos walked day start food hikedays'.split()
u8={'dir','tag','friends','over','food','hikedays'}
def run(seed,frames=300000):
    open(f'ps{seed}.txt','w').write(f'F {seed}\nP {frames} 120\n')
    out=subprocess.run(['tools/run','fourteen_states.sfc',f'ps{seed}.txt','x_'],capture_output=True,text=True).stdout
    res=[];prev=None
    for ln in out.split('\n'):
        p=ln.split()
        if len(p)!=len(names)+1:continue
        v={n:int(x) for n,x in zip(names,p[1:])}
        for n in u8: v[n]&=255
        if prev and prev['over']==255 and v['over']!=255: res.append(v)
        prev=v
    return res
E=['done','closed','calendar','health','morale','fall','river']
allr=[]
from concurrent.futures import ThreadPoolExecutor
seeds=[s*53+7 for s in range(int(sys.argv[1]),int(sys.argv[2]))]
with ThreadPoolExecutor(8) as ex: R=list(ex.map(run,seeds))
for seed,r in zip(seeds,R):
    allr+=r
    for v in r: print(seed,'NOBO' if v['dir']==0 else 'SOBO',E[v['over']] if v['over']<7 else v['over'],'mi',v['walked']/10,'days',v['day']-v['start'],'tag',v['tag'],'money',v['money'],'hp',v['hp']//10,'mo',v['mo']//10,flush=True)
print(collections.Counter(E[v['over']] if v['over']<7 else v['over'] for v in allr))
