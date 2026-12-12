"""Recreate controlled 10 s trials on an authorized stereo PCM16 source."""
import sys,hashlib,subprocess,json
import numpy as np
from pathlib import Path
from scipy.io import wavfile
from oracle_clip import evaluate
exe,source,root=map(Path,sys.argv[1:4])
bits='224' if "--sparse" in sys.argv[4:] else '96'
root.mkdir()
sr,a=wavfile.read(source)
starts=(180,) if "--fresh" in sys.argv[4:] else (60,120)
assert a.dtype==np.int16 and a.ndim==2 and a.shape[1]==2 and len(a)>=(max(starts)+10)*sr
out=dict(bits=bits,source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),rate=sr,runs={})
for start in starts:
    for gain in (2.5,3.5,5.):
        key=f'{start}-{gain}'
        b=root/key
        y=(gain*a[start*sr:(start+10)*sr].astype(float)/32768).astype(np.float32)
        wavfile.write(str(b)+'-reference.wav',sr,y)
        src=str(b)+'-in.wav'
        wavfile.write(src,sr,y.clip(-1,1))
        with (root/(key+'.log')).open('w') as f:
            subprocess.run([exe.resolve(),src,b,bits],check=True,stdout=f)
        out['runs'][key]=evaluate(b)
(root/'results.json').write_text(json.dumps(out,indent=2))
