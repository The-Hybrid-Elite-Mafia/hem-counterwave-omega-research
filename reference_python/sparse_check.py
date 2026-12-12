"""Independent batched NumPy implementation. Uses the exported sparse mask.
Usage: python sparse_check.py prefix [prefix ...] after music_trial.py --sparse.
Checks reconstruction given the mask, independently from detection quality.
"""
from pathlib import Path
import sys,json
import numpy as np
from scipy.io import wavfile

def check(prefix):
    scan=json.loads(Path(prefix+'_scan.json').read_text())
    fs,x=wavfile.read(prefix+'-in.wav')
    sr,actual=wavfile.read(prefix+'_SPARSE.wav')
    assert fs==sr and x.shape==actual.shape
    active=np.zeros_like(x,dtype=bool)
    for ch,start,n in scan['sparse_channel_start_length']:
        active[start:start+n,ch]=True
    n=256
    h=n//2
    w=np.sin(np.pi*(np.arange(n)+.5)/n)
    estimate=np.zeros_like(x,dtype=float)
    for c in range(x.shape[1]):
        def padded(v):return np.pad(v,(h,n))
        def blocks(v):return np.lib.stride_tricks.sliding_window_view(padded(v),n)[::h]
        mask=blocks(active[:,c])
        frames=blocks(x[:,c])
        delta=padded(estimate[:,c])
        take=np.flatnonzero(mask.any(axis=1))
        for i in range(0,len(take),128):
            rows=take[i:i+128]
            data=frames[rows]*w
            adjust=.25*np.sign(data)*w*mask[rows]
            lo=np.minimum(data,data+adjust)
            hi=np.maximum(data,data+adjust)
            signal=data.copy()
            dual=np.zeros_like(np.fft.rfft(data))
            finished=np.zeros(len(rows),bool)
            for iteration in range(24):
                z=np.fft.rfft(signal)+dual
                k=4*(1+iteration//3)
                drop=np.argsort(-np.abs(z),axis=1,kind='stable')[:,k:]
                np.put_along_axis(z,drop,0,axis=1)
                proposal=np.clip(np.fft.irfft(z-dual),lo,hi)
                signal[~finished]=proposal[~finished]
                residual=np.fft.rfft(signal)-z
                dual+=residual
                finished|=(np.sum(np.fft.irfft(residual)**2,axis=1)<=1e-12)
                if finished.all():break
            np.add.at(delta,rows[:,None]*h+np.arange(n),(signal-data)*w)
        estimate[:,c]=delta[h:h+len(x)]
    err=np.abs(estimate-actual)
    diff=wavfile.read(prefix+'.wav')[1].astype(float)-x
    ledger=actual.astype(float)
    for tag in ('CLIP','EXTENDED'):
        path=Path(prefix+'_'+tag+'.wav')
        if path.exists():ledger+=wavfile.read(path)[1]
    print(Path(prefix).name,int(active.sum()),float(err.max()),float(abs(ledger-diff).max()),flush=True)
    assert not np.any(actual[~active])
    assert err.max()<2e-7 and abs(ledger-diff).max()<2e-7

if __name__=='__main__':
    for arg in sys.argv[1:]:check(arg)
