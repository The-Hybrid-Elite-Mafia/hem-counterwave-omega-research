"""Recreate controlled 10 s trials on an authorized stereo PCM16 source."""
import sys,hashlib,subprocess,json
import numpy as np
from pathlib import Path
from scipy.io import wavfile
from oracle_clip import evaluate
exe,source,root=map(Path,sys.argv[1:])
root.mkdir()
sr,a=wavfile.read(source)
assert a.dtype==np.int16 and a.ndim==2 and a.shape[1]==2 and len(a)>=130*sr
out=dict(source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),rate=sr,runs={})
for start in (60,120):
    for gain in (2.5,3.5,5.):
        key=f'{start}-{gain}'
        b=root/key
        y=(gain*a[start*sr:(start+10)*sr].astype(float)/32768).astype(np.float32)
        wavfile.write(str(b)+'-reference.wav',sr,y)
        src=str(b)+'-in.wav'
        wavfile.write(src,sr,y.clip(-1,1))
        with (root/(key+'.log')).open('w') as f:
            subprocess.run([exe.resolve(),src,b,'96'],check=True,stdout=f)
        out['runs'][key]=evaluate(b)
(root/'results.json').write_text(json.dumps(out,indent=2))
