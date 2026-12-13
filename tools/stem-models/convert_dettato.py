"""Exports dettato's transcriber (kobimusic/dettato, Apache-2.0) to ONNX for PR7-S.

One 8-second window of 16 kHz mono audio in ("audio" [1, 128000]), the six maps' logits out ("logits" [1, 6, 400, 88]:
onset, frame, offset, onset2, frame2, offset2 at 20 ms). torch.stft is written as matrix products (as convert.py does for
SCNet) so the graph needs no STFT operator; everything else is the published network unchanged.

    pip install dettato==2.0.1 onnx onnxruntime
    python convert_dettato.py out/dettato.onnx
"""
import math, sys
import numpy as np
import torch
import torch.nn.functional as F
from dettato import hub
from dettato.transcriber.frontend import HCQT, HOP
from dettato.transcriber.model import LaneNet

WINDOW = 128000


def matrix_power(self, audio, n_fft, win):
    """torch.stft (centred, zero padded, hann) power, as framing + DFT matrices."""
    pad = n_fft // 2
    x = F.pad(audio, (pad, pad))
    n_frames = 1 + (x.shape[-1] - n_fft) // HOP
    idx = (torch.arange(n_frames)[:, None] * HOP + torch.arange(n_fft)[None, :])
    frames = x[:, idx] * win                                   # (B, frames, n_fft)
    k = torch.arange(n_fft // 2 + 1, dtype=torch.float64)
    n = torch.arange(n_fft, dtype=torch.float64)
    ang = 2 * math.pi * n[:, None] * k[None, :] / n_fft
    re = frames @ torch.cos(ang).float()
    im = frames @ torch.sin(ang).float()
    return (re * re + im * im).transpose(1, 2)                 # (B, bins, frames)


class Window(torch.nn.Module):
    def __init__(self, model):
        super().__init__()
        self.model = model

    def forward(self, audio):
        res = self.model(audio)
        return torch.stack([res[k] for k in self.model.head_names], 1)


def main(out):
    cfg = hub.load_config("transcriber")
    cfg["model"]["gru_bf16"] = False
    model = LaneNet(**cfg["model"])
    model.load_state_dict(hub.load_state("transcriber"))
    model.eval()
    reference = Window(model)
    x = torch.from_numpy(np.random.default_rng(1).standard_normal((1, WINDOW)).astype(np.float32) * 0.1)
    with torch.no_grad():
        want = reference(x).numpy()
        HCQT._pow = matrix_power
        got = reference(x).numpy()
        print("matrix stft vs torch.stft: max logit difference", float(np.abs(want - got).max()))
        torch.onnx.export(reference, (x,), out, input_names=["audio"], output_names=["logits"], opset_version=17,
                          dynamo=False, do_constant_folding=True)
    import onnxruntime as ort
    s = ort.InferenceSession(out, providers=["CPUExecutionProvider"])
    o = s.run(None, {"audio": x.numpy()})[0]
    print("onnx vs torch: max logit difference", float(np.abs(o - want).max()), o.shape)


if __name__ == "__main__":
    main(sys.argv[1])
