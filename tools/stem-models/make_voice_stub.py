import sys, numpy as np, torch, librosa, onnx
from onnx import helper, TensorProto
out = sys.argv[1]
sr = 44100
n = 22050
t = np.arange(n) / sr
y = (0.3*np.sin(2*np.pi*220*t) + 0.1*np.sin(2*np.pi*660*t) + 0.05*np.sin(2*np.pi*3000*t)).astype(np.float32)
# DiffSinger's nvSTFT.get_mel, keyshift 0
basis = torch.from_numpy(librosa.filters.mel(sr=sr, n_fft=2048, n_mels=128, fmin=40, fmax=16000)).float()
yy = torch.from_numpy(y)[None]
yy = torch.nn.functional.pad(yy.unsqueeze(1), ((2048-512)//2, (2048-512+1)//2), mode='reflect').squeeze(1)
spec = torch.stft(yy, 2048, hop_length=512, win_length=2048, window=torch.hann_window(2048), center=False,
                  pad_mode='reflect', normalized=False, onesided=True, return_complex=True).abs()
mel = torch.log(torch.clamp(torch.matmul(basis, spec), min=1e-5))[0].numpy()  # 128 x T
with open(out + '/mel_ref.txt', 'w') as f:
    f.write(f"{mel.shape[1]} 128\n")
    for frame in range(mel.shape[1]):
        f.write(' '.join(f'{v:.6f}' for v in mel[:, frame]) + '\n')
print('frames', mel.shape)
# A stand-in model: waveform[t*512 + k] = f0[t] / 1000 + mean(mel[t]) / 1000
mel_in = helper.make_tensor_value_info('mel', TensorProto.FLOAT, [1, 'n_frames', 128])
f0_in = helper.make_tensor_value_info('f0', TensorProto.FLOAT, [1, 'n_frames'])
wav = helper.make_tensor_value_info('waveform', TensorProto.FLOAT, [1, 'n_samples'])
nodes = [
    helper.make_node('ReduceMean', ['mel'], ['m'], axes=[2], keepdims=0),          # [1, T]
    helper.make_node('Add', ['f0', 'm'], ['s']),
    helper.make_node('Mul', ['s', 'k'], ['v']),
    helper.make_node('Unsqueeze', ['v', 'ax2'], ['v3']),                          # [1, T, 1]
    helper.make_node('Expand', ['v3', 'shape'], ['e']),                            # [1, T, 512]
    helper.make_node('Reshape', ['e', 'flat'], ['waveform']),
]
inits = [
         helper.make_tensor('k', TensorProto.FLOAT, [], [0.001]),
         helper.make_tensor('ax2', TensorProto.INT64, [1], [2]),
         helper.make_tensor('shape', TensorProto.INT64, [3], [1, 1, 512]),
         helper.make_tensor('flat', TensorProto.INT64, [2], [1, -1])]
g = helper.make_graph(nodes, 'voice_stub', [mel_in, f0_in], [wav], inits)
m = helper.make_model(g, opset_imports=[helper.make_opsetid('', 17)])
m.ir_version = 8
onnx.checker.check_model(m)
onnx.save(m, out + '/pc_nsf_hifigan.onnx')
import onnxruntime as ort
s = ort.InferenceSession(out + '/pc_nsf_hifigan.onnx', providers=['CPUExecutionProvider'])
w = s.run(None, {'mel': np.zeros((1, 3, 128), np.float32), 'f0': np.array([[100, 200, 0]], np.float32)})[0]
print(w.shape, w[0, ::512])
