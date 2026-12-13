#!/usr/bin/env python
# (0.335.0) The tests' stand-ins for dettato.onnx and htdemucs_6s.onnx (into tests/data/stems), and the notes
# dettato's own code (Transcriber.run + Transcriber.notes, dettato 2.0.1) makes with the same stand-in from
# dettato_test.wav: the studio's windows, averaging and decode must give the same notes.
#
#   pip install dettato==2.0.1 onnx soundfile; make_dettato_stub.py <tests/data/stems>
# dettato stand-in: each 20 ms frame's energy (the mean square of its 320 samples) x 400 x a ramp over the keys,
# less 4, plus a different offset per map (so the six maps and both voices differ).
import sys, numpy as np, onnx, torch, soundfile as sf
from onnx import helper as h, TensorProto as T
out = sys.argv[1]
f = T.FLOAT
def save(graph, name):
    m = h.make_model(graph, opset_imports=[h.make_opsetid('', 17)]); m.ir_version = 8
    onnx.checker.check_model(m); onnx.save(m, f'{out}/{name}')

ramp = (np.linspace(0.5, 1.5, 88)).astype(np.float32)
offsets = np.array([0.0, 1.0, -0.5, -0.8, 0.6, -0.3], np.float32)
g = h.make_graph([
    h.make_node('Reshape', ['audio', 'shape'], ['frames']),            # [400, 320]
    h.make_node('Mul', ['frames', 'frames'], ['sq']),
    h.make_node('ReduceMean', ['sq'], ['e'], axes=[1], keepdims=1),     # [400, 1]
    h.make_node('Mul', ['e', 'ramp'], ['er']),                          # [400, 88]
    h.make_node('Mul', ['er', 'gain'], ['eg']),
    h.make_node('Sub', ['eg', 'four'], ['base']),
    h.make_node('Unsqueeze', ['base', 'ax01'], ['b4']),                 # [1, 1, 400, 88]
    h.make_node('Add', ['b4', 'offsets'], ['logits'])], 'dettato',     # [1, 6, 400, 88]
    [h.make_tensor_value_info('audio', f, [1, 128000])],
    [h.make_tensor_value_info('logits', f, [1, 6, 400, 88])],
    [h.make_tensor('shape', T.INT64, [2], [400, 320]), h.make_tensor('ramp', f, [1, 88], ramp.tolist()),
     h.make_tensor('gain', f, [], [400.0]), h.make_tensor('four', f, [], [4.0]), h.make_tensor('ax01', T.INT64, [2], [0, 1]),
     h.make_tensor('offsets', f, [1, 6, 1, 1], offsets.tolist())])
save(g, 'dettato.onnx')

# htdemucs_6s: as make_stubs.py's Demucs, six sources of a sixth each
g = h.make_graph([
    h.make_node('Mul', ['x', 'sixth'], ['q']),
    h.make_node('Unsqueeze', ['q', 'ax1'], ['q1']),
    h.make_node('Concat', ['q1'] * 6, ['output'], axis=1),
    h.make_node('Mul', ['input', 'zero'], ['z']),
    h.make_node('Unsqueeze', ['z', 'ax1'], ['z1']),
    h.make_node('Concat', ['z1'] * 6, ['time'], axis=1)], 'demucs6',
    [h.make_tensor_value_info('input', f, [1, 2, 'l']), h.make_tensor_value_info('x', f, [1, 4, 'f', 't'])],
    [h.make_tensor_value_info('output', f, [1, 6, 4, 'f', 't']), h.make_tensor_value_info('time', f, [1, 6, 2, 'l'])],
    [h.make_tensor('zero', f, [], [0.0]), h.make_tensor('sixth', f, [], [1.0 / 6.0]), h.make_tensor('ax1', T.INT64, [1], [1])])
save(g, 'htdemucs_6s.onnx')

# The test sound: 16 kHz mono, 23.7 s, bursts of noise whose loudness rises and falls (each burst a peak in every map).
rng = np.random.default_rng(7)
n = int(16000 * 23.7)
t = np.arange(n) / 16000
env = np.zeros(n)
for k, start in enumerate(np.arange(0.3, 23.0, 0.77)):
    env += np.exp(-((t - start) / (0.06 + 0.01 * (k % 5))) ** 2) * (0.5 + 0.4 * np.sin(k))
x = (rng.standard_normal(n) * env * 0.12).astype(np.float32)
sf.write(f'{out}/dettato_test.wav', x, 16000, subtype='FLOAT')

# The same stand-in as a torch module, run by dettato's own Transcriber.
from dettato.transcriber.core import Transcriber, HEADS
class Stub(torch.nn.Module):
    hop_out = 0.02
    def __init__(self):
        super().__init__(); self.head = torch.nn.Conv2d(1, 1, 1)
    def forward(self, audio, taps=None):
        e = (audio.reshape(audio.shape[0], 400, 320) ** 2).mean(-1, keepdim=True)
        base = e * torch.from_numpy(ramp)[None, None] * 400.0 - 4.0
        return {k: base + float(offsets[i]) for i, k in enumerate(HEADS)}
th = {'on_th': 0.25, 'off_th': 0.3, 'fr_th': 0.4, 'fr_low_frames': 2, 'on_nms': 3, 'v2_th': 0.3}
tr = Transcriber(Stub(), th, 'cpu')
with open(f'{out}/dettato_test.txt', 'w') as fh:
    for frac, name in ((0.25, 'best'), (0.5, 'faster')):
        maps, _ = tr.run(x, hop_frac=frac, batch=1)
        notes = tr.notes(maps)
        fh.write(f'# {name} {len(notes["onset"])}\n')
        for a, b, p, c in zip(notes['onset'], notes['offset'], notes['pitch'], notes['conf']):
            fh.write(f'{a:.6f} {b:.6f} {int(p)} {c:.6f}\n')
        print(name, len(notes['onset']))
