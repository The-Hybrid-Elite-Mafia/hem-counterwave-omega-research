"""Development-only oracle. A reference is never passed to cw_trial."""
from pathlib import Path
import numpy as np
import json,sys,functools
from scipy.io import wavfile
@functools.lru_cache(None)
def operator(n):
    d=np.diff(np.eye(n+4),n=2,axis=0)
    return -np.linalg.pinv(d[:,2:-2])@d[:,[0,1,-2,-1]]

def evaluate(base):
    def read(tail):
        rate,a=wavfile.read(str(base)+tail+'.wav')
        return rate,a.reshape(len(a),-1).astype(float)
    sr,ref=read('-reference')
    rx,x=read('-in')
    ry,y=read('')
    assert sr==rx==ry and ref.shape==x.shape==y.shape
    mask=ref!=x
    assert np.array_equal(x,ref.clip(-1,1))
    scan=json.loads(Path(str(base)+'_scan.json').read_text())
    oracle=x.copy()
    best=x.copy()
    extended=np.zeros_like(mask)
    errors=[]
    for ch,i,n in scan['extended_channel_start_length']:
        extended[i:i+n,ch]=True
        z=operator(n)@x[[i-2,i-1,i+n,i+n+1],ch]
        errors.append(float(np.max(abs(z-y[i:i+n,ch]))))
    for c in range(x.shape[1]):
        for sign in (1,-1):
            edges=np.flatnonzero(np.diff(np.r_[False,mask[:,c]&(sign*x[:,c]>0),False]))
            for i,j in edges.reshape(-1,2):
                seg=np.s_[i:j,c]
                if j-i<=24 and i>=2 and j+2<=len(x) and not mask[[i-2,i-1,j,j+1],c].any():
                    z=operator(j-i)@x[[i-2,i-1,j,j+1],c]
                    oracle[seg]=sign*np.clip(sign*z,1.,1.2)
                best[seg]=min([x[seg],y[seg],oracle[seg]],key=lambda v:np.sum((v-ref[seg])**2))
    before,after=abs(x-ref),abs(y-ref)
    def mse(z):return float(np.mean((z-ref)**2))
    result=dict(events_by_decision=scan['extension_counts'],damaged=int(mask.sum()),changed=int((x!=y).sum()),
                improved=int((after<before).sum()),worsened=int((after>before).sum()),
                outside=int(((x!=y)&~mask).sum()),extra_samples=int(extended.sum()),max_independent_error=max(errors,default=0),
                input_mse=mse(x),output_mse=mse(y),known_mask_projected_mse=mse(oracle),best_event_mse=mse(best))
    assert result['max_independent_error']<1.3e-7
    return result
if __name__=='__main__':print(json.dumps({Path(s).name:evaluate(Path(s)) for s in sys.argv[1:]},indent=2))
