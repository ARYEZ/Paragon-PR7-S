#!/usr/bin/env python
# The chain StemSeparator.cpp runs, in Python through the same ONNX models (to check the C++ against, and to
# score a song with known stems): reference_chain.py <demucs-for-onnx> <models> <mix.wav (44.1 kHz)> <out> [best]
#   vocals: BS-RoFormer on the mix; the rest = mix - vocals;
#   Demucs fine-tuned drums and bass on the rest (best: pieces half overlapping, two passes 0.25 s apart);
#   SCNet XL drums and bass on the rest; drums 0.7 SCNet + 0.3 Demucs, bass half each; other what's left.
import sys, os, numpy as np, onnxruntime as ort, soundfile as sf, torch
from torch.nn import functional as F
sys.path.insert(0, sys.argv[1])
from demucs.htdemucs import standalone_spec, standalone_magnitude, standalone_ispec, standalone_mask
models, best = sys.argv[2], len(sys.argv) > 5 and sys.argv[5] == 'best'
mix, sr = sf.read(sys.argv[3], dtype='float32', always_2d=True); assert sr == 44100
mix = torch.from_numpy(mix.T.copy())
if mix.shape[0] == 1: mix = mix.repeat(2, 1)
def session(name):
    o = ort.SessionOptions(); o.enable_cpu_mem_arena = False
    return ort.InferenceSession(f'{models}/{name}', o, providers=['CPUExecutionProvider'])

def half_pieces(x, C, sources, piece):
    step = C // 2; fade = C - step
    w = torch.ones(C); w[:fade] = torch.linspace(0, 1, fade); w[-fade:] = torch.linspace(1, 0, fade)
    xp = F.pad(x, (fade, fade + C)); out = torch.zeros(sources, 2, xp.shape[-1]); cnt = torch.zeros(xp.shape[-1])
    for o in range(0, xp.shape[-1] - C + 1, step):
        out[..., o:o + C] += piece(xp[:, o:o + C]) * w; cnt[o:o + C] += w
    return (out / cnt.clamp(min=1e-8))[..., fade:fade + x.shape[-1]]

def roformer(x):
    s = session('bs_roformer_vocals.onnx'); win = torch.hann_window(2048)
    def piece(a):
        st = torch.view_as_real(torch.stft(a, 2048, 441, 2048, window=win, return_complex=True))
        st = st.permute(1, 0, 2, 3).reshape(1, -1, st.shape[2], 2)
        m = torch.from_numpy(s.run(None, {'stft': st.numpy()})[0])
        spec = torch.view_as_complex(st.unsqueeze(1).contiguous()) * torch.view_as_complex(m.contiguous())
        spec = spec.reshape(-1, 2, spec.shape[-1]).permute(1, 0, 2); spec[:, 0] = 0
        return torch.istft(spec, 2048, 441, 2048, window=win, length=a.shape[-1]).unsqueeze(0)
    return half_pieces(x, 352800, 1, piece)[0]

def scnet(x):
    s = session('scnet_xl.onnx'); C = 485100; hop = 1024; win = torch.ones(4096)   # (its stft_config has no window)
    pad = hop - C % hop
    if (C + pad) // hop % 2 == 0: pad += hop
    def piece(a):
        a = F.pad(a, (0, pad))
        z = torch.view_as_real(torch.stft(a, 4096, hop, 4096, window=win, normalized=True, return_complex=True))
        spec = z.permute(0, 3, 1, 2).reshape(1, 4, z.shape[1], z.shape[2])
        y = torch.from_numpy(s.run(None, {'spec': spec.numpy()})[0])[0, :2]          # drums, bass
        y = torch.view_as_complex(y.reshape(2, 2, 2, y.shape[-2], y.shape[-1]).permute(0, 1, 3, 4, 2).contiguous())
        return torch.istft(y.reshape(4, y.shape[-2], y.shape[-1]), 4096, hop, 4096, window=win, normalized=True, length=C).reshape(2, 2, C)
    return half_pieces(x, C, 2, piece)

def demucs(x, i, overlap, shifts):
    s = session(['htdemucs_ft_drums.onnx', 'htdemucs_ft_bass.onnx'][i])
    ref = x.mean(0); mean, std = ref.mean(), ref.std(); x = (x - mean) / std
    seg = 343980; stride = int((1 - overlap) * seg)
    wt = torch.cat([torch.arange(1, seg // 2 + 1), torch.arange(seg - seg // 2, 0, -1)]).float(); wt = wt / wt.max()
    acc = 0
    for k in range(shifts):
        d = int(k * 0.5 * 44100 / shifts); xs = F.pad(x, (d, 0)); n = xs.shape[-1]
        out = torch.zeros(2, n); sw = torch.zeros(n)
        for o in range(0, n, stride):
            chunk = xs[:, o:o + seg]; cl = chunk.shape[-1]; p = F.pad(chunk, (0, seg - cl)).unsqueeze(0)
            mag = standalone_magnitude(standalone_spec(p))
            ox, oxt = s.run(None, {'input': p.numpy(), 'x': mag.numpy()})
            y = standalone_ispec(standalone_mask(mag, torch.from_numpy(ox)), seg) + torch.from_numpy(oxt)
            out[:, o:o + cl] += wt[:cl] * y[0, i, :, :cl]; sw[o:o + cl] += wt[:cl]
        acc = acc + (out / sw)[:, d:]
    return acc / shifts * std + mean

vocals = roformer(mix); rest = mix - vocals
ov, sh = (0.5, 2) if best else (0.25, 1)
dd, db = demucs(rest, 0, ov, sh), demucs(rest, 1, ov, sh)
sd, sb = scnet(rest)
drums = 0.7 * sd + 0.3 * dd; bass = 0.5 * sb + 0.5 * db; other = rest - drums - bass
os.makedirs(sys.argv[4], exist_ok=True)
for name, a in [('vocals', vocals), ('drums', drums), ('bass', bass), ('other', other)]:
    sf.write(f'{sys.argv[4]}/{name}.wav', a.T.numpy(), 44100, subtype='FLOAT')
print('written', sys.argv[4])
