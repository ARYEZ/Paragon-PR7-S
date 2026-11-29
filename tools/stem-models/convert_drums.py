"""(0.280.0) ADTOF's drum model (Zehren, Alunno, Bientinesi; CC BY-NC-SA 4.0: non-commercial use only) as ONNX
for Notes to MIDI: Drums. The weights are ADTOF-pytorch's (xavriley/ADTOF-pytorch, converted from the official
Keras ones); the network (a CNN and three bidirectional GRUs, 100 frames a second, five drums: kick 35, snare 38,
toms 47, hi-hat 42, cymbals 49) is exported whole with any number of frames, and checked against PyTorch.

    python convert_drums.py <out folder> <ADTOF-pytorch checkout>

The front end (a log-frequency spectrogram) and the peak picking are done in the studio (StemSeparator.cpp), as
ADTOF-pytorch's audio.py and post_processing.py do them.
"""
import sys
import pathlib

import numpy as np
import torch

out = pathlib.Path(sys.argv[1])
repo = pathlib.Path(sys.argv[2])
sys.path.insert(0, str(repo / "src"))
from adtof_pytorch.model import create_frame_rnn_model, calculate_n_bins, load_pytorch_weights  # noqa: E402

out.mkdir(parents=True, exist_ok=True)
bins = calculate_n_bins()
model = create_frame_rnn_model(bins)
model = load_pytorch_weights(model, str(repo / "src/adtof_pytorch/data/adtof_frame_rnn_pytorch_weights.pth"), strict=True)
model.eval()

frames = 400
x = torch.from_numpy(np.random.default_rng(3).random((1, frames, bins, 1), dtype=np.float32) * 2.0)
target = out / "adtof_drums.onnx"
with torch.no_grad():
    expected = model(x).numpy()
    torch.onnx.export(model, (x,), str(target), input_names=["spectrogram"], output_names=["activations"],
                      dynamic_axes={"spectrogram": {1: "frames"}, "activations": {1: "frames"}},
                      opset_version=17, dynamo=False)

import onnxruntime as ort  # noqa: E402

session = ort.InferenceSession(str(target), providers=["CPUExecutionProvider"])
for n in (frames, 1234):
    y = torch.from_numpy(np.random.default_rng(n).random((1, n, bins, 1), dtype=np.float32) * 2.0)
    with torch.no_grad():
        want = model(y).numpy()
    got = session.run(None, {"spectrogram": y.numpy()})[0]
    worst = float(np.abs(got - want).max())
    print(f"adtof_drums.onnx: {n} frames, {bins} bins, largest difference from PyTorch {worst:.2e}")
    assert got.shape == want.shape and worst < 1e-4
print(f"wrote {target} ({target.stat().st_size} bytes)")
