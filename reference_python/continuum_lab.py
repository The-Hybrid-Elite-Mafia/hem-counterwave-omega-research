"""Deterministic development signals, independent precision and residual checks."""
import numpy as np, scipy, sys, pathlib, json, hashlib, platform, subprocess, time, resource
from scipy.io import wavfile
def fixture(seconds,fs,seed):
    rng=np.random.default_rng(seed)
    t=np.arange(seconds*fs)/fs
    x=.18*np.sin(2*np.pi*220*t)+.09*np.sin(2*np.pi*330*t)+.03*np.sin(2*np.pi*551*t)
    x+=.08*np.sin(2*np.pi*61*t)*np.exp(-18*(t%.5))
    clean=np.stack([x,x*.92],axis=1).astype('f')
    bad=clean.copy()
    mask=np.zeros_like(bad,bool)
    for i in range(fs, len(t),fs*3):
        a=i+int(rng.integers(-64,64))
        bad[a,0]+=.6
        mask[a,0]=True
    for i in range(2*fs,len(t),fs*4):
        bad[i-6:i+6]=0
        mask[i-6:i+6]=True
    return clean,bad,mask
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def run(exe,root,duration):
    root.mkdir(parents=True,exist_ok=False)
    fs=44100
    clean,bad,mask=fixture(duration,fs,137)
    wavfile.write(root/'clean.wav',fs,clean)
    wavfile.write(root/'input.wav',fs,bad)
    np.save(root/'affected.npy',np.argwhere(mask))
    cmd=[exe,str(root/'input.wav'),str(root/'trial'),'24']
    start=time.monotonic()
    subprocess.run(cmd,check=True)
    elapsed=time.monotonic()-start
    def read(s):
        rate,a=wavfile.read(root/('trial'+s+'.wav'))
        assert rate==fs and a.shape==clean.shape and np.isfinite(a).all()
        return a.astype(float)
    y,d,c=map(read,['','_difference','_added'])
    err=np.max(abs(y+d-bad))
    assert err<2e-7 and np.array_equal(d,-c)
    clean=clean.astype(float)
    def mse(a,m):return float(np.mean((a[m]-clean[m])**2))
    rows=dict(seconds=duration,rate=fs,seed=137,command=cmd,elapsed=elapsed,
        peak_child_kib=resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss,
        numpy=np.__version__,scipy=scipy.__version__,platform=platform.platform(),commit=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip(),
        max_null_error=float(err),mse_in=mse(bad,mask),mse_out=mse(y,mask),
        mse_outside=mse(y,~mask),outside_changes=int(np.count_nonzero(y[~mask]!=clean[~mask])),
        hashes={p.name:sha(p) for p in root.iterdir() if p.is_file()})
    (root/'measurements.json').write_text(json.dumps(rows,indent=2))
    print(rows)
if __name__=='__main__':run(sys.argv[1],pathlib.Path(sys.argv[2]),int(sys.argv[3]))
