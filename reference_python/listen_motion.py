"""Build a local, private listening sheet with sample-identical float WAV cuts."""
import base64, io, csv, sys, hashlib
from pathlib import Path
from scipy.io import wavfile
import numpy as np
from modulation import measures, control
control()
path = Path(sys.argv[1])
rate, x = wavfile.read(path)
assert rate == 48000 and x.dtype == np.float32 and len(x)>=rate*6
out = Path(sys.argv[2])
out.mkdir()
rows = list(measures(x))
selected=[]
for col in (3,2,3,3):
    for row in sorted(rows,key=lambda r:-r[col]):
        if all(abs(row[0]-a[0])>=6 for a in selected):
            selected.append(row)
            break
doc = """<!doctype html><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>HEM • Motion review</title>
<style>body{margin:5vh auto;width:90%;max-width:760px;background:#0a1014;color:#d8e3ea;font:16px/1.5 system-ui}h1,b{color:#65ecfc}article{border:1px solid #465461;background:linear-gradient(135deg,#222d34,#10191e);padding:18px;border-radius:12px;margin:15px 0}strong{color:#ffae64}audio{width:100%}small{overflow-wrap:anywhere}</style>
<b>HEM / OMEGA CONTINUUM</b><h1>High-frequency motion</h1>
<p>Start at low volume. Each clip includes an original two-second passage with context. Listen for whether the brightness follows the beat, the voice or a separate flutter. These are listening suggestions. Percussion and changes of arrangement can produce the same readings.</p>
<p>High measures changes in the 6–18 kHz level. Contrast measures changes relative to 300 Hz–4 kHz. Both are modulation amplitudes at the listed rate. Each passage uses its strongest contrast rate between 4 and 15 Hz.</p>"""
for i,(a,hz,contrast,high,low,*_) in enumerate(selected):
    start=max(0,int(rate*(a-2)))
    v=x[start:int(rate*(a+4))]
    buf=io.BytesIO()
    wavfile.write(buf,rate,v)
    raw=buf.getvalue()
    assert wavfile.read(io.BytesIO(raw))[1].tobytes()==v.tobytes()
    (out/f'passage-{i+1}.wav').write_bytes(raw)
    label='contrast' if i==1 else 'high band'
    doc+=f"""<article><b>{int(a//60)}:{a%60:04.1f}</b> · selected by {label} · target starts {a-start/rate:g} s into clip
    <p><strong>{hz:.1f} cycles/sec</strong> · High {high:.2f} dB · Contrast {contrast:.2f} dB</p>
    <audio controls preload="none" src="data:audio/wav;base64,{base64.b64encode(raw).decode()}"></audio></article>"""
doc+=f'<small>Private audio included · SHA-256 of original {hashlib.sha256(path.read_bytes()).hexdigest()}</small>'
(out/'Listen.html').write_text(doc,encoding='utf-8')
print([r[0] for r in selected])
