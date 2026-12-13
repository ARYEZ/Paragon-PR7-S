# Paragon PR7-S

**Paragon PR7-S** is the Paragon PR7 family's studio: a standalone DAW for recording and producing music, with a workflow inspired by Cubase and the look of the PR7 family. It's built with [JUCE](https://juce.com).

The other members of the family are PR7-G (guitar), PR7-B (bass), PR7-V (vocals) and PR7-C (channel strip).

It's built in stages, a release at a time. The first stage was MIDI recording with VST3 instruments; the second, the piano roll (key editor); the third, the mixer with VST3 effects; the fourth, audio tracks; the fifth, exporting the mix to WAV; the sixth, automation; the seventh, sends with FX and group channels.

## License

GNU AGPLv3 (see [LICENSE.md](LICENSE.md)), as required by JUCE's open-source license.

On Windows the studio supports ASIO, built with Steinberg's ASIO SDK under its GPLv3 licence (the build downloads the SDK; it isn't in this repository). ASIO is a trademark and software of Steinberg Media Technologies GmbH.

### Code from others, fetched by the build

- [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) (MIT licence), with signalsmith-linear (MIT): time-stretching and pitch-shifting (the MediaBay's previews, clip stretching, VariAudio).
- [Rubber Band Library](https://github.com/breakfastquay/rubberband) by Particular Programs Ltd. (GPL v2 or later, used here under GPL v3 with the studio's AGPLv3): the RUBBER BAND time-stretch algorithm for audio clips.
- [LAME](https://lame.sourceforge.io) 3.100 (LGPL v2 or later): the MP3 encoder for EXPORT's MP3 files (built in; the MP3 patents have expired).
- [ONNX Runtime](https://github.com/microsoft/onnxruntime) 1.24.4 (MIT), on Windows its DirectML build with Microsoft's DirectML.dll: runs the trained models of Separate Stems and Notes to MIDI, shipped beside the app.
- Separate Stems' models (downloaded the first time from this repository's `stem-models-1` release, converted by `tools/stem-models`): [Demucs v4](https://github.com/facebookresearch/demucs) fine-tuned (MIT), BS-RoFormer (viperx's weights) and SCNet XL trained with [Music-Source-Separation-Training](https://github.com/ZFTurbo/Music-Source-Separation-Training) (MIT); their licences in `tools/stem-models/README.md`.
- [ADTOF](https://github.com/MZehren/ADTOF) by M. Zehren, M. Alunno and P. Bientinesi, through [ADTOF-pytorch](https://github.com/xavriley/ADTOF-pytorch): the drum model for Notes to MIDI: Drums. **Its licence is CC BY-NC-SA 4.0 (non-commercial use only)**; it isn't in the app's zips but downloaded separately with the stem models (`tools/stem-models/README.md`).
- [Basic Pitch](https://github.com/spotify/basic-pitch) by Spotify (Apache 2.0): its note model (`basic_pitch.onnx`, shipped beside the app) and its note-making step ported to C++, for Notes to MIDI with several notes at once.
- [dettato](https://huggingface.co/kobimusic/dettato) by KobiMusic (Apache 2.0): its transcriber (downloaded with the stem models as `dettato.onnx`), run as its own code does, for Notes to MIDI with several notes at once.
- [Demucs](https://github.com/facebookresearch/demucs) v4's six-source model by Meta (MIT): the guitar and piano stems (downloaded as `htdemucs_6s.onnx`).
- [SnapTune](https://github.com/NicoFerni/snaptune) by NicoFerni (AGPL-3.0): its pitch-correction engine 2.4.0 (`source/engine/snaptune`), PR7 TUNE and ORACLE's PR7 TUNE sound engine.
- [ML Studio](https://michaellanemusic.de/ml-studio/) by Michael Lane (GPL-3): the idea of dettato for audio to MIDI and of six stems came from reading its code.
- [SwiftF0](https://github.com/lars76/swift-f0) by Lars Nieradzik (MIT): its pitch model (`swift_f0.onnx`, shipped beside the app), for ORACLE's pitch.
- [PC-NSF-HiFiGAN](https://github.com/openvpi/vocoders) by the OpenVPI Team (weights CC BY-NC-SA 4.0: non-commercial use only; downloaded on request, never in the studio's zips, with its notice), converted to ONNX with [DiffSinger](https://github.com/openvpi/DiffSinger)'s export (Apache 2.0): ORACLE's AI voice engine. Breath and "s" detection ported from [PitchNet](https://github.com/SessionLoops/PitchNet) (AGPLv3).
- [Catch2](https://github.com/catchorg/Catch2) (Boost Software Licence): the tests only.
