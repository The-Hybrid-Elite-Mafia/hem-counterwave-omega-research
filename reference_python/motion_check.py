"""Analytic frequency trajectories as a reference independent of FFT estimation."""
from pathlib import Path
import json, sys, subprocess, hashlib
import numpy as np
from scipy.io import wavfile

exe = str(Path(sys.argv[1]).resolve())
out = Path(sys.argv[2])
out.mkdir()
rows = []
for rate in (44100,48000,88200,96000,176400,192000):
    t = np.arange(rate*3)/rate
    def osc(freq):
        return np.sin((2*np.pi/rate)*np.cumsum(freq+np.zeros_like(t)))
    def base(freq):
        return .2*osc(freq)+.09*osc(2*freq)
    v = np.sin(2*np.pi*5*t)
    f = 500+8*v
    fixed = base(500)
    flutter = .045*osc(8000+190*v)
    rng = np.random.default_rng(3198)
    hats = .07*rng.normal(size=len(t))*np.exp(-(t%.125)*45)
    for name,x in {
        'steady':fixed+.045*osc(8000),
        'shared_vibrato':base(f)+.045*osc(16*f),
        'hats':fixed+hats,
        'independent':fixed+flutter,
        'right_only':np.stack([fixed,fixed+flutter],axis=1),
        'unpaired':flutter,
        'intentional_synth':fixed+flutter,
        'diffuse_fizz':fixed+hats*(1+.8*v),
        'two_notes':fixed+.045*osc(7900)+.045*osc(8100),
        'quiet':fixed+flutter*.001
    }.items():
        path = out/f'{rate}-{name}.wav'
        wavfile.write(path,rate,x.astype('float32'))
        j = json.loads(subprocess.check_output([exe,str(path)]))
        ms = [c['motion'] for c in j['cells']]
        row = dict(rate=rate,case=name,windows=len(ms),moving=sum(m['moving'] for m in ms),
                   drift=sum(m['drift'] for m in ms),right=sum(m['channel']==1 for m in ms),
                   mean_hz=np.mean([m['highHz'] for m in ms]),
                   median_span=np.median([m['excursionHz'] for m in ms]),
                   sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        rows.append(row)
        print(rate,name,row['moving'],row['drift'],round(row['median_span'],2),flush=True)
(out/'results.json').write_text(json.dumps(rows,indent=2)+'\n')
for r in rows:
    assert r['windows']==12
    if r['case']=='steady':
        assert abs(r['mean_hz']-8000)<2 and r['median_span']<2
    if r['case'] in ('steady','shared_vibrato','hats','quiet'):
        assert r['moving']==r['drift']==0
    if r['case'] in ('independent','right_only'):
        assert r['moving']==r['drift']==12
        assert 290<r['median_span']<=380
    if r['case']=='right_only':
        assert r['right']==12
