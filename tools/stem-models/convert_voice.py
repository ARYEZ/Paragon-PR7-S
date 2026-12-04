"""(0.316.0) The AI voice engine for ORACLE: OpenVPI's PC-NSF-HiFiGAN (the DiffSinger Community Vocoder, release
pc-nsf-hifigan-44.1k-hop512-128bin-2025.02; its weights CC BY-NC-SA 4.0: non-commercial use only, so it's
downloaded on request and never in the studio's zips) as ONNX. The network is exported as DiffSinger's own
deployment exporter does (deployment/exporters/nsf_hifigan_exporter.py, Apache 2.0): weight norm removed, inputs
`mel` [1, frames, 128] (natural-log mel of 44.1 kHz sound, 2048 window, hop 512, 40 Hz-16 kHz, Slaney) and `f0`
[1, frames] (Hz), output `waveform` [1, frames x 512]; checked against PyTorch. The weights aren't changed: only
their file format. Its NOTICE goes beside it.

    python convert_voice.py <out folder> <DiffSinger checkout> <the release's unzipped folder>
"""
import sys
import types
import pathlib
import json
import shutil

import numpy as np
import torch

out = pathlib.Path(sys.argv[1])
repo = pathlib.Path(sys.argv[2])
release = pathlib.Path(sys.argv[3])
sys.path.insert(0, str(repo))
# models.py imports Lightning only to print; it isn't needed here.
for name in ["lightning", "lightning.pytorch", "lightning.pytorch.utilities", "lightning.pytorch.utilities.rank_zero"]:
    sys.modules.setdefault(name, types.ModuleType(name))
sys.modules["lightning.pytorch.utilities.rank_zero"].rank_zero_info = print
# utils.py imports matplotlib only to plot; not needed either.
sys.modules.setdefault("matplotlib", types.ModuleType("matplotlib")).use = lambda *a, **k: None
from deployment.modules.nsf_hifigan import NSFHiFiGANONNX  # noqa: E402

out.mkdir(parents=True, exist_ok=True)
config = json.loads((release / "config.json").read_text())
model = NSFHiFiGANONNX(config).eval()
checkpoint = torch.load(release / "model.ckpt", map_location="cpu")
model.generator.load_state_dict(checkpoint["generator"], strict=True)
model.generator.remove_weight_norm()

target = out / "pc_nsf_hifigan.onnx"
frames = 40
mel = torch.from_numpy(np.random.default_rng(1).normal(-4.0, 1.5, (1, frames, 128)).astype(np.float32))
f0 = torch.full((1, frames), 220.0)
with torch.no_grad():
    torch.onnx.export(model, (mel, f0), str(target), input_names=["mel", "f0"], output_names=["waveform"],
                      dynamic_axes={"mel": {1: "n_frames"}, "f0": {1: "n_frames"}, "waveform": {1: "n_samples"}},
                      opset_version=17, dynamo=False)

import onnxruntime as ort  # noqa: E402

session = ort.InferenceSession(str(target), providers=["CPUExecutionProvider"])
for n, hz in ((frames, 220.0), (173, 330.0)):
    m = torch.from_numpy(np.random.default_rng(n).normal(-4.0, 1.5, (1, n, 128)).astype(np.float32))
    f = torch.full((1, n), hz)
    with torch.no_grad():
        want = model(m, f).numpy()
    got = session.run(None, {"mel": m.numpy(), "f0": f.numpy()})[0]
    worst = float(np.abs(got - want).max())
    print(f"pc_nsf_hifigan.onnx: {n} frames, output {got.shape}, largest difference from PyTorch {worst:.2e}")
    assert got.shape == want.shape == (1, n * 512) and worst < 1e-3
for notice in ("NOTICE.txt", "NOTICE.zh-CN.txt"):
    shutil.copy(release / notice, out / ("pc_nsf_hifigan_" + notice))
print(f"wrote {target} ({target.stat().st_size} bytes)")
