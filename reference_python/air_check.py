"""Independent 48 kHz float-WAV check of the quarter-second AIR map."""
from pathlib import Path
import sys, json, subprocess, hashlib
from scipy.io import wavfile
import numpy as np

def run(exe,path):
    rate,x=wavfile.read(path)
    assert rate==48000 and x.dtype==np.float32
    x=x.reshape(len(x),-1)
    scan=json.loads(subprocess.check_output([str(Path(exe).resolve()),str(path)]))
    assert scan['analysis']['source_sha256']==hashlib.sha256(Path(path).read_bytes()).hexdigest()
    hop=12000
    cells=len(x)//hop
    observations=[]
    window=np.hanning(1025)[:-1]
    freq=np.fft.rfftfreq(1024,1/rate)
    framed=np.lib.stride_tricks.sliding_window_view(x,1024,axis=0)
    for i in range(cells):
        block=framed[i*hop:(i+1)*hop:512]
        ps=abs(np.fft.rfft(block*window))**2
        bands=[]
        for lo in (6000,10000,14000):
            b=ps[:,:,(freq>=lo)&(freq<lo+4000)]
            level=10*np.log10(np.maximum(1e-20,2*b.sum(-1)/(1024*np.sum(window**2))))
            flat=np.exp(np.log(b.clip(1e-30)).mean(-1))/b.mean(-1).clip(1e-30)
            flat[b.sum(-1)<=1e-18]=0.
            bands.append(np.stack([level.ravel(),flat.ravel()],axis=1))
        observations.append(np.stack(bands,axis=1))
    count=floors=0
    for i in range(cells if cells>=8 else 0):
        start=min(max(i-3,0),cells-8)
        raw=np.concatenate(observations[start:start+8])
        q10,q50,q90=np.quantile(raw,[.1,.5,.9],axis=0,method='lower')
        stats=np.stack([q10[:,0],q90[:,0]-q10[:,0],q50[:,1]],axis=1)
        seen=scan['cells'][i]
        assert seen['air_frames']==len(raw)
        np.testing.assert_allclose(stats,[[v[k] for k in ['p10_dbfs','spread_db','flatness']] for v in seen['air_bands']],rtol=1e-5,atol=1e-5)
        hit=sum(a>=-65 and b<=7 and f>=.35 for a,b,f in stats)>=2
        assert seen['steady_review']==hit
        floor=(not hit) and int(((q10[:,0]>=-65)&(q50[:,0]-q10[:,0]<=3)&(q50[:,1]>=.35)).sum())>=2
        assert seen['floor_review']==floor
        floors+=int(floor)
        count+=int(hit)
    assert count==scan['steady_review'] and floors==scan['floor_review']
    return scan
if __name__=='__main__':
    exe,root=sys.argv[1:3]
    out=Path(root);out.mkdir()
    t=np.arange(48000*8)/48000
    rng=np.random.default_rng(924)
    voice=.18*np.sin(2*np.pi*330*t)+.07*np.sin(2*np.pi*660*t)
    noise=.012*rng.standard_normal(len(t))
    hats=noise*6*np.exp(-np.remainder(t,.25)*32)
    tests={'tones':voice+.04*np.sin(2*np.pi*8000*t),'hats':voice+hats,
           'steady':voice+noise,'intermittent':voice+noise*((t>=2)&(t<6)),
           'slow_rise':voice+noise*(.25+.75*t/8),'hats_and_hiss':voice+hats+noise,
           'intentional_texture':voice+noise}
    # Extra seed and unrelated hat/noise waveforms for secondary development checks.
    other=np.random.default_rng(22517)
    attacks=.055*other.normal(size=len(t))*np.exp(-np.remainder(t,.19)*44)
    tests.update(independent_bursts=voice+attacks,independent_mix=voice+attacks+.009*other.normal(size=len(t)))
    rows=[]
    for name,v in tests.items():
        path=out/(name+'.wav')
        wavfile.write(path,48000,v.astype('float32'))
        j=run(exe,path)
        row=dict(case=name,assessed=j['air_assessed'],steady=j['steady_review'],floor_only=j['floor_review'],broad=sum(bool(c['bits']&1) for c in j['cells']),sha256=j['analysis']['source_sha256'])
        rows.append(row);print(row,flush=True)
    (out/'results.json').write_text(json.dumps(rows,indent=2)+'\n')
    if len(sys.argv)>3:
        j=run(exe,sys.argv[3])
        (out/'song.json').write_text(json.dumps(j,indent=2))
        print(j['air_assessed'],j['steady_review'])
