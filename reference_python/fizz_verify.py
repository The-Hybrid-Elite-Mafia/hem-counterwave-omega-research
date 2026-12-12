"""Recompute all 48 kHz diffuse counts independently from the original samples."""
import sys, json, hashlib, itertools
from pathlib import Path
import numpy as np
from scipy.io import wavfile
path=Path(sys.argv[1])
s=json.loads(Path(sys.argv[2]).read_text())
assert hashlib.sha256(path.read_bytes()).hexdigest()==s['analysis']['source_sha256']
rate,x=wavfile.read(path)
assert rate==48000 and x.dtype==np.float32
x=x.reshape(len(x),-1)
f=np.fft.rfftfreq(1024,1/rate)
frames=np.lib.stride_tricks.sliding_window_view(x,1024,axis=0)
w=np.hanning(1025)[:-1]
dense=[]
assert len(s['cells'])==(len(x)+11999)//12000
for i,c in enumerate(s['cells']):
    a=i*12000
    assert c['sample']==a
    power=abs(np.fft.rfft(frames[a:a+12000:512]*w))**2
    votes=[]
    for lo in (6000,10000,14000):
        band=power[:,:,(f>=lo)&(f<lo+4000)]
        level=2*band.sum(-1)/(1024*(w@w))
        flat=np.exp(np.log(band.clip(1e-30)).mean(-1))/band.mean(-1).clip(1e-30)
        votes.append((level>=10**(-5.8))&(flat>=.4))
    winners=np.sum(votes,axis=0)>=2
    assert c['high_frames']==winners.size and c['diffuse_frames']==winners.sum()
    if a+12000<=len(x):
        dense.append(winners.mean()>=.75)
runs=[]
for yes,g in itertools.groupby(range(len(dense)),lambda j:dense[j]):
    ids=list(g)
    if yes and len(ids)>=2:runs.append([ids[0]/4,(ids[-1]+1)/4])
print(json.dumps(dict(verified=len(s['cells']),complete=len(dense),dense=int(sum(dense)),
                      seconds=sum(b-a for a,b in runs),runs=runs),indent=2))
