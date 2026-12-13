#!/usr/bin/env python
# (0.335.0) Demucs v4's six-source model (htdemucs_6s: drums, bass, other, vocals, guitar, piano; Meta, MIT) exported
# as convert.py exports htdemucs_ft's: the network between its STFT and its inverse (demucs.onnx's demucs-for-onnx),
# checked against PyTorch on the same input. The studio uses its guitar and piano.
#
#   convert_6s.py <out folder> <demucs.onnx's demucs-for-onnx folder>
import sys, torch, numpy as np, onnxruntime as ort
from pathlib import Path
from torch.nn import functional as F

out, demucs_dir = map(Path, sys.argv[1:3])
out.mkdir(parents=True, exist_ok=True)
sys.path.insert(0, str(demucs_dir))
torch.backends.mha.set_fastpath_enabled(False)

from demucs.pretrained import get_model
from demucs.htdemucs import standalone_spec, standalone_magnitude
bag = get_model('htdemucs_6s')
m = bag.models[0].eval() if hasattr(bag, 'models') else bag.eval()
assert list(m.sources) == ['drums', 'bass', 'other', 'vocals', 'guitar', 'piano'], m.sources
L = int(m.segment * m.samplerate); assert L == 343980, L
wav = torch.randn(1, 2, L) * 0.1
mag = standalone_magnitude(standalone_spec(wav))
path = out / 'htdemucs_6s.onnx'
with torch.no_grad():
    torch.onnx.export(m, (wav, mag), str(path), export_params=True, opset_version=17, do_constant_folding=True,
                      input_names=['input', 'x'], output_names=['output', 'time'], dynamo=False)
    wanted = m(wav, mag)
s = ort.InferenceSession(str(path), providers=['CPUExecutionProvider'])
got = s.run(None, {'input': wav.numpy(), 'x': mag.numpy()})
for g, w in zip(got, wanted):
    w = w.numpy(); rel = float(np.sqrt(np.mean((g - w) ** 2)) / np.sqrt(np.mean(w ** 2)))
    print(f'  {path.name}: {g.shape} rms error {rel:.2e} of the signal')
    assert rel < 1e-3
