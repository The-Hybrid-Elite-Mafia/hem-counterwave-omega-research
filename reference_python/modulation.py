"""Exploratory 48 kHz high-band envelope analysis. No repair or defect verdict."""
import csv, sys
from scipy.io import wavfile
import numpy as np

def measures(x):
    total = len(x)
    x = np.asarray(x).reshape(total,-1)
    for a in range(0,total-95999,24000):
        block = x[a:a+96000].astype(float)
        w = np.hanning(960)
        frames = np.lib.stride_tricks.sliding_window_view(block,960,axis=0)[::480]
        power = (abs(np.fft.rfft(frames*w))**2).mean(axis=1)*2/(960*(w@w))
        def level(lo,hi):
            return 10*np.log10(np.maximum(1.e-15,power[:,lo//50:hi//50].sum(axis=1)))
        high = level(6000,18000)
        low = level(300,4000)
        contrast = high-low
        taper = np.hanning(len(high))
        freq = np.fft.rfftfreq(200,.01)
        def spec(v):
            return 2*abs(np.fft.rfft((v-np.average(v,weights=taper))*taper,200))/taper.sum()
        k = np.argmax(spec(contrast)[8:31])+8
        yield (a/48000,freq[k],spec(contrast)[k],spec(high)[k],spec(low)[k],np.median(high),np.median(low))

def control():
    t = np.arange(144000)/48000
    voice = np.sin(2*np.pi*500*t)
    bright = .04*np.sin(2*np.pi*8500*t)
    envelope = 10**(6*np.sin(2*np.pi*7*t)/20)
    for x,target in ((voice+bright*envelope,6),((voice+bright)*envelope,0)):
        for r in measures(x):
            assert abs(r[2]-target)<.05 and (target==0 or r[1]==7)
if __name__=='__main__':
    control()
    rate,data = wavfile.read(sys.argv[1])
    assert rate==48000 and data.dtype==np.float32
    with open(sys.argv[2],'x') as f:
        writer=csv.writer(f)
        writer.writerow('start_s,modulation_Hz,contrast_dB,high_dB,low_dB,median_high_dBFS,median_low_dBFS'.split(','))
        writer.writerows(measures(data))
