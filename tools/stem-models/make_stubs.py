#!/usr/bin/env python
# The tests' stand-in models (tests/data/stems): make_stubs.py <folder>; then drop the "stub_" from the names.
# Tiny stand-ins with the real models' input and output names (any sizes), for the tests:
# vocals: a mask of 0.5 (so the vocals are half the mix); Demucs: each of 4 sources a quarter of the
# spectrogram and nothing from the time branch; SCNet: each of 4 sources a quarter.
import onnx, sys
from onnx import helper as h, TensorProto as T
out = sys.argv[1]
def save(graph, name):
    m = h.make_model(graph, opset_imports=[h.make_opsetid('', 17)]); m.ir_version = 8
    onnx.checker.check_model(m); onnx.save(m, f'{out}/{name}')
f = T.FLOAT
# vocals: stft [1,F,T,2] -> mask [1,1,F,T,2] = (0.5, 0)
g = h.make_graph([
    h.make_node('Mul', ['stft', 'zero'], ['z']),
    h.make_node('Add', ['z', 'half'], ['m']),
    h.make_node('Unsqueeze', ['m', 'ax1'], ['mask'])], 'vocals',
    [h.make_tensor_value_info('stft', f, ['b', 'f', 't', 2])],
    [h.make_tensor_value_info('mask', f, ['b', 1, 'f', 't', 2])],
    [h.make_tensor('zero', f, [], [0.0]), h.make_tensor('half', f, [2], [0.5, 0.0]), h.make_tensor('ax1', T.INT64, [1], [1])])
save(g, 'stub_bs_roformer_vocals.onnx')
# demucs: input [1,2,L], x [1,4,F,T] -> output [1,4,4,F,T] (x/4 per source), add_67 [1,4,2,L] zeros
g = h.make_graph([
    h.make_node('Mul', ['x', 'quarter'], ['q']),
    h.make_node('Unsqueeze', ['q', 'ax1'], ['q1']),
    h.make_node('Concat', ['q1', 'q1', 'q1', 'q1'], ['output'], axis=1),
    h.make_node('Mul', ['input', 'zero'], ['z']),
    h.make_node('Unsqueeze', ['z', 'ax1'], ['z1']),
    h.make_node('Concat', ['z1', 'z1', 'z1', 'z1'], ['add_67'], axis=1)], 'demucs',
    [h.make_tensor_value_info('input', f, [1, 2, 'l']), h.make_tensor_value_info('x', f, [1, 4, 'f', 't'])],
    [h.make_tensor_value_info('output', f, [1, 4, 4, 'f', 't']), h.make_tensor_value_info('add_67', f, [1, 4, 2, 'l'])],
    [h.make_tensor('zero', f, [], [0.0]), h.make_tensor('quarter', f, [], [0.25]), h.make_tensor('ax1', T.INT64, [1], [1])])
save(g, 'stub_htdemucs_ft_drums.onnx'); save(g, 'stub_htdemucs_ft_bass.onnx')
# scnet: spec [1,4,F,T] -> out [1,4,4,F,T]
g = h.make_graph([
    h.make_node('Mul', ['spec', 'quarter'], ['q']),
    h.make_node('Unsqueeze', ['q', 'ax1'], ['q1']),
    h.make_node('Concat', ['q1', 'q1', 'q1', 'q1'], ['out'], axis=1)], 'scnet',
    [h.make_tensor_value_info('spec', f, [1, 4, 'f', 't'])],
    [h.make_tensor_value_info('out', f, [1, 4, 4, 'f', 't'])],
    [h.make_tensor('quarter', f, [], [0.25]), h.make_tensor('ax1', T.INT64, [1], [1])])
save(g, 'stub_scnet_xl.onnx')
# (0.280.0) adtof_drums: spectrogram [1,T,84,1] -> activations [1,T,5]: every drum = sigmoid (4 x band 2 - 6), band 2
# about 64 Hz (so the stand-in hears a kick wherever the low end comes in; the real model tells them apart)
g = h.make_graph([
    h.make_node('Gather', ['spectrogram', 'band'], ['b'], axis=2),
    h.make_node('Squeeze', ['b', 'ax3'], ['s']),
    h.make_node('Mul', ['s', 'four'], ['m']),
    h.make_node('Sub', ['m', 'six'], ['d']),
    h.make_node('Sigmoid', ['d'], ['activations'])], 'adtof',
    [h.make_tensor_value_info('spectrogram', f, [1, 't', 84, 1])],
    [h.make_tensor_value_info('activations', f, [1, 't', 5])],
    [h.make_tensor('band', T.INT64, [5], [2, 2, 2, 2, 2]), h.make_tensor('ax3', T.INT64, [1], [3]),
     h.make_tensor('four', f, [], [4.0]), h.make_tensor('six', f, [], [6.0])])
save(g, 'stub_adtof_drums.onnx')
