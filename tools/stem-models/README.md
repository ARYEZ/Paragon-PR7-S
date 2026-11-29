# The stem models (0.277.0)

Separate Stems (the clip menu) runs four trained models through ONNX Runtime. They're too big for the repo or the app's zip (about 1.2 GB), so the studio downloads them the first time, from this repo's `stem-models-1` release, into `Documents/Paragon PR7-S/Stem Models`. The **Stem models** workflow (`.github/workflows/stem-models.yml`, run by hand) makes that release with `convert.py`.

| File | Model | Where it's from | Licence of the code |
|---|---|---|---|
| `bs_roformer_vocals.onnx` | BS-RoFormer (viperx's, "ep_317_sdr_12.9755") | UVR's public model repo (TRvlvr/model_repo) | the network: lucidrains / ZFTurbo, MIT |
| `htdemucs_ft_drums.onnx`, `htdemucs_ft_bass.onnx` | Demucs v4 hybrid transformer, fine-tuned (its drums and bass specialists) | Meta (facebookresearch/demucs) | MIT |
| `scnet_xl.onnx` | SCNet XL ("ep_36_sdr_10.0891") | ZFTurbo's Music-Source-Separation-Training | MIT |

The models were trained on research datasets (MUSDB18 and others). The owner uses them for their own songs only.

## The drum model (0.280.0)

`adtof_drums.onnx` is **ADTOF** (M. Zehren, M. Alunno, P. Bientinesi: "ADTOF: A large dataset of non-synthetic music for automatic drum transcription", ISMIR 2021, and "High-Quality and Reproducible Automatic Drum Transcription from Crowdsourced Data", Signals 2023), through [ADTOF-pytorch](https://github.com/xavriley/ADTOF-pytorch)'s conversion of the official weights. **Its licence is CC BY-NC-SA 4.0: non-commercial use only** (the owner chose it for that reason: it's the most accurate, and their use is personal). It isn't in the app's zips; Separate Stems' DOWNLOAD THE MODELS fetches it (1.8 MB) with the others. The **Drum model** workflow (`.github/workflows/drum-model.yml`) converts it with `convert_drums.py` (the whole network, any length, checked against PyTorch: about 6e-7) and adds it to the `stem-models-1` release. The front end and the peak picking are in `StemSeparator.cpp`, as ADTOF-pytorch's `audio.py` and `post_processing.py`; the velocities are ours.

## How each is converted

Each model's own code does the STFT inside the network, and ONNX can't take that. So `convert.py` exports only what lies between the STFT and its inverse, and the studio does the STFTs itself (`source/engine/StemSeparator.cpp`, the same conventions as torch.stft and torch.istft; tested against a written-out DFT). Every export is checked against PyTorch on the same input:

- **Demucs:** demucs.onnx's copy of Demucs (Sevag H, MIT), which already moves the STFT out. The difference is about 1e-5.
- **BS-RoFormer:** the band split, the transformers and the mask estimator. The split network times the STFT gives exactly what the whole model gives (7e-10).
- **SCNet:** its rfft and irfft are written as matrix products. Its LSTMs come out about 1% different in ONNX Runtime, roughly 40 dB below the music.

## Why this chain

The chain was measured on 24 seconds (from 1:00) of two songs from the MUSDB18 test set, scored by SDR against their true stems (higher is cleaner):

| | Vocals | Drums | Bass | Other |
|---|---|---|---|---|
| Song 1, Demucs alone on the vocal-free rest | 14.65 | 8.32 | 10.70 | 10.05 |
| Song 1, the chain (best) | 14.65 | 10.37 | 11.03 | 11.31 |
| Song 2, the chain (best) | 15.58 | 12.80 | 16.74 | 10.80 |

What the measurements showed:
- Taking the vocals out first and separating the rest beats separating the mix: drums 8.32 against 7.73 on song 1.
- SCNet is the better drum model; for bass, Demucs and SCNet are best averaged.
- Overlapping Demucs's pieces by half instead of a quarter helps a little: drums 8.3 to 8.7.

The weights (drums 0.7 SCNet, bass half each) are a compromise across the two songs, not fitted to either.

## Running it yourself

```
python convert.py <out> <demucs.onnx>/demucs-for-onnx <Music-Source-Separation-Training> <ckpt folder>
python reference_chain.py <demucs.onnx>/demucs-for-onnx <out> mix.wav <stems folder> best
python sdr.py <true stems folder> <stems folder>
```

The C++ chain against the Python one: `PARAGON_STEM_MODELS=<out> PARAGON_STEM_SONG=mix.wav PARAGON_STEM_REF=<stems folder> ParagonPR7STests "[.stemsreal]"`.
