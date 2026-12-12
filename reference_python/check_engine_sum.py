"""Independent check of exported mono/stereo float32 stage contributions.

Usage: python check_engine_sum.py ORIGINAL.wav OUTPUT_PREFIX
Accepts the Linux trial and Studio naming conventions. Run on fresh exports.
"""
from pathlib import Path
import sys, json
import numpy as np
from scipy.io import wavfile

def verify(original, prefix):
    rate, x = wavfile.read(original)
    x = x.astype(np.float64) / 2**(np.iinfo(x.dtype).bits-1) if x.dtype.kind=='i' else x.astype(np.float64)
    def read(suffix):
        sr,v=wavfile.read(prefix+suffix+'.wav',mmap=True)
        if sr!=rate or x.shape!=v.shape or v.dtype!=np.float32:
            raise ValueError('Mismatched sample representation, dimensions or rate: '+suffix)
        return v
    y=read('')
    studio=any(Path(prefix+'_ENGINE_'+k+'.wav').exists() for k in ['GAP','CLICK','HAZE','ESS','RING'])
    added=read('_ADDED' if studio else '_added')
    stems={}
    for key in ['GAP','CLICK','HAZE','ESS','RING']:
        suffix=('_ENGINE_' if studio else '_')+key
        if Path(prefix+suffix+'.wav').exists(): stems[key]=read(suffix)
    if not stems: raise ValueError('No individual corrections found')
    maximum=0.
    mismatch=0.
    levels={k:0. for k in stems}
    for start in range(0,len(x),rate):
        sl=slice(start,start+rate)
        delta=y[sl].astype(float)-x[sl]
        total=np.zeros_like(delta)
        for name,track in stems.items():
            block=track[sl].astype(float)
            total+=block
            levels[name]+=float(np.sum(block*block))
        if not all(np.isfinite(v).all() for v in (total,delta,added[sl])):
            raise ValueError('Nonfinite data')
        maximum=max(maximum,float(np.max(np.abs(total-delta))))
        mismatch=max(mismatch,float(np.max(np.abs(total-added[sl]))))
    report={'frames':len(x),'rate':rate,'stage_peak_error':maximum,'vs_added_peak_error':mismatch,
            'stage_rms':{k:(v/x.size)**.5 for k,v in levels.items()}}
    print(json.dumps(report,indent=2))
    if max(maximum,mismatch)>5e-7:raise ValueError('Sum exceeded absolute tolerance for normal-level material')

if __name__=='__main__':verify(*sys.argv[1:])
