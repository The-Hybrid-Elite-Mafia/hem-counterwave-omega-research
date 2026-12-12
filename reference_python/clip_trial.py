"""Development fixtures only. Run with cw_trial and a new output directory."""
import hashlib,json,sys,subprocess,time
from pathlib import Path
import numpy as np
from scipy.io import wavfile
exe,root=map(Path,sys.argv[1:3])
bits="224" if sys.argv[3:]==["--sparse"] else "96" if sys.argv[3:]==["--extended"] else "32"
root.mkdir()
sr=48000
t=np.arange(sr)/sr
rows=[]
for name,hz,gain in [('clean',1000,.91),('mild',1000,1.03),('medium',660,1.06),
                     ('severe',440,1.3),('high',5000,1.04),('square',500,1.),('mixture',1800,1.06)]:
    clean=gain*np.sin(2*np.pi*t[:,None]*hz+np.array([0.,.27]))
    if name=='square':clean=np.sign(clean)
    if name=='mixture':clean+=.08*np.cos(2*np.pi*t[:,None]*350)
    clean=clean.astype('float32')
    x=clean.clip(-1,1)
    base=root/name
    source=root/(name+'-input.wav')
    wavfile.write(source,sr,x)
    wavfile.write(root/(name+'-reference.wav'),sr,clean)
    start=time.perf_counter()
    with (root/(name+'.log')).open('w') as f:
        subprocess.run([exe.resolve(),source,base,bits],stdout=f,check=True)
    elapsed=time.perf_counter()-start
    rate,y=wavfile.read(base.with_suffix('.wav'))
    assert rate==sr and np.isfinite(y).all() and x.shape==y.shape
    changed=x!=y
    damaged=x!=clean
    def mse(z):return float(np.mean((clean.astype(float)-z)**2))
    scan=json.loads((root/(name+'_scan.json')).read_text())
    row=dict(bits=bits,worsened=int((abs(y.astype(float)-clean)>abs(x.astype(float)-clean)).sum()),name=name,hz=hz,gain=gain,damaged=int(damaged.sum()),changed=int(changed.sum()),
        outside=int((changed&~damaged).sum()),initial_mse=mse(x),final_mse=mse(y),
        candidates=sum(len(scan.get(k,[])) for k in ("clip_candidate_channel_start_length","extended_channel_start_length","sparse_channel_start_length")),elapsed_s=elapsed,
        source_sha256=hashlib.sha256(source.read_bytes()).hexdigest())
    rows.append(row)
    print(name,row['changed'],row['outside'],mse(x),mse(y),flush=True)
    if changed.any():
        delta=np.zeros_like(x,dtype=float)
        for stage in ('CLIP','EXTENDED','SPARSE'):
            path=root/(name+'_'+stage+'.wav')
            if path.exists():delta+=wavfile.read(path)[1]
        assert np.max(np.abs(delta-(y.astype(float)-x)))<1.5e-7
(root/'results.json').write_text(json.dumps(rows,indent=2)+'\n')
assert all(r['outside']==0 for r in rows)
assert rows[1]['final_mse']<rows[1]['initial_mse']
