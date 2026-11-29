#!/usr/bin/env python
# sdr.py <folder with vocals/drums/bass/other.wav as they truly are> <folder of the separated ones>
import sys, numpy as np, soundfile as sf
for k in ['vocals', 'drums', 'bass', 'other']:
    t = sf.read(f'{sys.argv[1]}/{k}.wav', always_2d=True)[0]; e = sf.read(f'{sys.argv[2]}/{k}.wav', always_2d=True)[0]; n = min(len(t), len(e))
    print(f'{k:7s} {10 * np.log10(np.sum(t[:n] ** 2) / max(1e-12, np.sum((t[:n] - e[:n]) ** 2))):6.2f} dB')
