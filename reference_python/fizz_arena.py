"""Compare two offline estimators against exact synthetic stems. No input music."""
import sys,json,hashlib,subprocess,time,platform
import numpy as np
import scipy
from scipy import signal
from scipy.io import wavfile
from pathlib import Path

exe=Path(sys.argv[1]).resolve()
out=Path(sys.argv[2])
out.mkdir()
rate=48000
t=np.arange(4*rate)/rate
rows=[]
def ms(x):
    return np.mean(x*x)
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
for seed in [401,402,403,404,405]:
    rng=np.random.default_rng(seed)
    def band():
        return signal.sosfilt(signal.butter(8,[6000,18000],fs=rate,btype='band',output='sos'),rng.standard_normal(len(t)))
    phase=np.cumsum(2*np.pi*np.repeat([220,330,275,440],rate)/rate)
    chord=.11*np.sin(phase)+.07*np.sin(1.5*phase)+.02*np.sin(3*phase)+.011*np.sin(32*phase)
    hats=.09*band()*np.exp(-45*(t%.25))
    wash=.018*band()*(.75+.25*np.cos(2*np.pi*3*t))
    mix=chord+hats
    noise=.022*band()*(.65+.35*np.sin(2*np.pi*5*t))
    for name,clean,error in [('tones',chord,0),('hats',mix,0),('wash',mix+wash,0),
            ('low',mix,.25*noise),('high',mix,noise),('texture',mix+noise,0),('overlap',mix+wash,noise)]:
        x=(clean+error).astype('float32')
        path=out/f'{seed}-{name}.wav'
        wavfile.write(path,rate,x)
        folder=path.with_suffix('')
        start=time.perf_counter()
        subprocess.run([str(exe),'--render-fixture',str(path),str(folder)],check=True)
        elapsed=time.perf_counter()-start
        ref=clean.astype('float32').astype(float)
        x=x.astype(float)
        base=ms(x-ref)
        for method in ('power','local'):
            p=folder/(method+'.wav')
            sr,y=wavfile.read(p)
            assert sr==rate and y.shape==x.shape and np.isfinite(y).all()
            delta=y.astype(float)-x
            loss=ms(y-ref)
            attack=(t%.25)<.025
            rows.append(dict(seed=seed,case=name,method=method,source_sha=digest(path),result_sha=digest(p),
                changed=int(np.count_nonzero(delta)),input_mse=base,mse=loss,
                improvement_db=float(10*np.log10(base/loss)) if base and loss else None,
                attack_delta_rms=float(np.sqrt(ms(delta[attack]))),delta_rms=float(np.sqrt(ms(delta))),
                pair_seconds=elapsed))
            if seed==401 and name=='high':
                wavfile.write(folder/'clean.wav',rate,ref.astype('float32'))
                wavfile.write(folder/(method+'-removed.wav'),rate,(-delta).astype('float32'))
data=dict(numpy=np.__version__,scipy=scipy.__version__,platform=platform.platform(),exe_sha=digest(exe),rows=rows)
(out/'results.json').write_text(json.dumps(data,indent=2)+'\n')
lines=['# Synthetic development results','',
       'Five seeds per condition. Positive improvement means lower mean squared error against the known reference. Clean cases show changes only.','',
       '|Condition|Method|Changed files|Median improvement dB|Worst dB|Median RMS change|Median attack RMS change|',
       '|---|---|---:|---:|---:|---:|---:|']
for name in dict.fromkeys(r['case'] for r in rows):
    for method in ('power','local'):
        rr=[r for r in rows if r['case']==name and r['method']==method]
        scores=[r['improvement_db'] for r in rr if r['improvement_db'] is not None]
        gain=f'{np.median(scores):.3f}|{min(scores):.3f}' if scores else '—|—'
        lines.append(f"|{name}|{method}|{sum(r['changed']>0 for r in rr)}/5|{gain}|{np.median([r['delta_rms'] for r in rr]):.6g}|{np.median([r['attack_delta_rms'] for r in rr]):.6g}|")
(out/'results.md').write_text('\n'.join(lines)+'\n')
print('\n'.join(lines))
