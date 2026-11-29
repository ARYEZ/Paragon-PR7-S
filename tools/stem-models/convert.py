#!/usr/bin/env python
# Paragon PR7-S's stem models (0.277.0): each one's network between its STFT and its inverse, exported to
# ONNX and checked against PyTorch on the same input. The STFTs are done by the studio itself
# (source/engine/StemSeparator.cpp), as each model's own code does them.
#
#   convert.py <out folder> <demucs.onnx's demucs-for-onnx folder> <the MSS training repo> <ckpt folder>
#
# demucs.onnx (Sevag H, MIT) moves Demucs's STFT out of its network; the MSS training repo (ZFTurbo, MIT)
# has BS-RoFormer's and SCNet's code. Checkpoints in <ckpt folder>:
#   model_bs_roformer_ep_317_sdr_12.9755.ckpt + its yaml (viperx's BS-RoFormer, UVR's public model repo)
#   model_scnet_ep_36_sdr_10.0891.ckpt + config_musdb18_scnet_xl_more_wide_v5.yaml (ZFTurbo's SCNet XL)
# Demucs's htdemucs_ft is fetched by demucs itself (Meta, MIT).
import sys, math, yaml, torch, numpy as np, onnxruntime as ort
from pathlib import Path
from collections import deque
from torch.nn import functional as F

out, demucs_dir, mss_dir, ckpt = map(Path, sys.argv[1:5])
out.mkdir(parents=True, exist_ok=True)
sys.path.insert(0, str(demucs_dir)); sys.path.insert(0, str(mss_dir))
torch.backends.mha.set_fastpath_enabled(False)   # (its fused attention has no ONNX form)

def check(path, feeds, wanted, tolerance):
    s = ort.InferenceSession(str(path), providers=['CPUExecutionProvider'])
    names = [i.name for i in s.get_inputs()]
    got = s.run(None, dict(zip(names, [f.numpy() for f in feeds])))
    for g, w in zip(got, wanted):
        w = w.numpy(); rel = float(np.sqrt(np.mean((g - w) ** 2)) / np.sqrt(np.mean(w ** 2)))
        print(f'  {path.name}: {g.shape} rms error {rel:.2e} of the signal')
        assert rel < tolerance, f'{path.name} differs from PyTorch'

# ---- Demucs v4 fine-tuned: its drums specialist (model 0) and bass specialist (model 1)
from demucs.pretrained import get_model
from demucs.htdemucs import standalone_spec, standalone_magnitude
bag = get_model('htdemucs_ft')
assert bag.sources == ['drums', 'bass', 'other', 'vocals']
for index, name in [(0, 'htdemucs_ft_drums'), (1, 'htdemucs_ft_bass')]:
    m = bag.models[index].eval()
    L = int(m.segment * m.samplerate); assert L == 343980
    wav = F.pad(torch.randn(1, 2, 343980) * 0.1, (0, L - 343980)); mag = standalone_magnitude(standalone_spec(wav))
    path = out / f'{name}.onnx'
    with torch.no_grad():
        torch.onnx.export(m, (wav, mag), str(path), export_params=True, opset_version=17, do_constant_folding=True,
                          input_names=['input', 'x'], output_names=['output', 'add_67'], dynamo=False)
        wanted = m(wav, mag)
    check(path, (wav, mag), wanted, 1e-3)

# ---- BS-RoFormer (vocals): the band split, transformers and mask estimator; [1, bins x channels, frames, 2] in
from models.bs_roformer.bs_roformer import BSRoformer
from einops import rearrange, pack, unpack
cfg = yaml.load(open(ckpt / 'model_bs_roformer_ep_317_sdr_12.9755.yaml'), Loader=yaml.FullLoader)
m = BSRoformer(**cfg['model'])
m.load_state_dict(torch.load(ckpt / 'model_bs_roformer_ep_317_sdr_12.9755.ckpt', map_location='cpu', weights_only=True))
m.eval()
class RoformerCore(torch.nn.Module):
    def __init__(s, m): super().__init__(); s.m = m
    def forward(s, stft_repr):
        m = s.m
        x = m.band_split(rearrange(stft_repr, 'b f t c -> b t (f c)'))
        for blk in m.layers:
            time_t, freq_t = blk[-2], blk[-1]
            x = rearrange(x, 'b t f d -> b f t d'); x, ps = pack([x], '* t d'); x = time_t(x); x, = unpack(x, ps, '* t d')
            x = rearrange(x, 'b f t d -> b t f d'); x, ps = pack([x], '* f d'); x = freq_t(x); x, = unpack(x, ps, '* f d')
        x = m.final_norm(x)
        mask = torch.stack([fn(x) for fn in m.mask_estimators], dim=1)
        return rearrange(mask, 'b n t (f c) -> b n f t c', c=2)
core = RoformerCore(m).eval()
C = cfg['audio']['chunk_size']; assert C == 352800
audio = torch.randn(1, 2, C) * 0.1; win = torch.hann_window(2048)
st = rearrange(torch.view_as_real(torch.stft(audio.reshape(2, C), 2048, 441, 2048, window=win, return_complex=True)), 's f t c -> 1 (f s) t c')
with torch.no_grad():
    whole = m(audio); mask = core(st)
    spec = torch.view_as_complex(st.unsqueeze(1).contiguous()) * torch.view_as_complex(mask.contiguous())
    spec = rearrange(spec, 'b n (f s) t -> (b n s) f t', s=2); spec[:, 0] = 0
    rec = torch.istft(spec, 2048, 441, 2048, window=win, length=C).reshape(1, 1, 2, C)
    assert float((rec - whole).abs().max()) < 1e-6, 'the split RoFormer differs from the whole'
    path = out / 'bs_roformer_vocals.onnx'
    torch.onnx.export(core, (st,), str(path), export_params=True, opset_version=17, do_constant_folding=True,
                      input_names=['stft'], output_names=['mask'], dynamo=False)
check(path, (st,), (mask,), 1e-3)

# ---- SCNet XL: its rfft / irfft (ortho) as matrix products (ONNX has no rfft the exporter takes)
from models.scnet.scnet import SCNet
from models.scnet import separation
import numpy
def dft(N, inverse):
    # (worked out here, in numpy, so they're constants in the file: ONNX Runtime 1.24 has no double Cos)
    if inverse:
        K = N; N = 2 * (K - 1)
        k = numpy.arange(K)[:, None]; n = numpy.arange(N)[None, :]; ang = 2 * math.pi * k * n / N
        w = numpy.full((K, 1), 2.0); w[0] = 1; w[-1] = 1
        return (torch.from_numpy((w * numpy.cos(ang) / math.sqrt(N)).astype(numpy.float32)),
                torch.from_numpy((-w * numpy.sin(ang) / math.sqrt(N)).astype(numpy.float32)))
    K = N // 2 + 1
    n = numpy.arange(N)[:, None]; k = numpy.arange(K)[None, :]; ang = 2 * math.pi * n * k / N
    return (torch.from_numpy((numpy.cos(ang) / math.sqrt(N)).astype(numpy.float32)),
            torch.from_numpy((-numpy.sin(ang) / math.sqrt(N)).astype(numpy.float32)))
def conversion(self, x):
    x = x.float()
    if self.inverse:
        xr, xi = x[:, :self.channels // 2], x[:, self.channels // 2:]
        c, si = dft(int(xr.shape[3]), True)
        return xr @ c + xi @ si
    c, si = dft(int(x.shape[3]), False)
    return torch.cat([x @ c, x @ si], dim=1)
cfg = yaml.load(open(ckpt / 'config_musdb18_scnet_xl_more_wide_v5.yaml'), Loader=yaml.FullLoader)
m = SCNet(**cfg['model'])
m.load_state_dict(torch.load(ckpt / 'model_scnet_ep_36_sdr_10.0891.ckpt', map_location='cpu', weights_only=True))
m.eval()
class ScnetCore(torch.nn.Module):
    def __init__(s, m): super().__init__(); s.m = m
    def forward(s, x):
        m = s.m; B, Cc, Fr, T = x.shape
        skips, lens, olens = deque(), deque(), deque()
        for sd in m.encoder:
            x, skip, l, ol = sd(x); skips.append(skip); lens.append(l); olens.append(ol)
        x = m.separation_net(x)
        for fusion, su in m.decoder:
            x = fusion(x, skips.pop()); x = su(x, lens.pop(), olens.pop())
        return x.view(B, m.dims[0], -1, Fr, T)
C = cfg['audio']['chunk_size']; assert C == 485100
pad = m.hop_length - C % m.hop_length
if (C + pad) // m.hop_length % 2 == 0: pad += m.hop_length
x = F.pad(torch.randn(1, 2, C) * 0.1, (0, pad)); L = x.shape[-1]
z = torch.view_as_real(torch.stft(x.reshape(-1, L), **m.stft_config, return_complex=True))
spec = z.permute(0, 3, 1, 2).reshape(1, 4, z.shape[1], z.shape[2])
core = ScnetCore(m).eval()
with torch.no_grad():
    before = core(spec)
    separation.FeatureConversion.forward = conversion
    after = core(spec)
    assert float((after - before).abs().max()) < 1e-4, 'the matrix DFT differs from rfft'
    path = out / 'scnet_xl.onnx'
    torch.onnx.export(core, (spec,), str(path), export_params=True, opset_version=17, do_constant_folding=True,
                      input_names=['spec'], output_names=['out'], dynamo=False)
check(path, (spec,), (after,), 3e-2)   # (its LSTMs: about 1 % in ONNX Runtime, 40 dB under the music)
print('all converted')
