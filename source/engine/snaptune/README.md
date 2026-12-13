# SnapTune's pitch correction (0.336.0)

These files are SnapTune 2.4.0's DSP, copied from https://github.com/NicoFerni/snaptune at commit
b38afaf0855668995b892d2f95573d4b2780ea68 (`Source/dsp`). SnapTune is by NicoFerni (github.com/NicoFerni) and is licensed under the
GNU Affero General Public License v3, the same licence as Paragon PR7-S (see the repository's LICENSE).

PR7 TUNE (`source/engine/TuneEffect.h/.cpp`) wraps them as one of the studio's own insert effects, with SnapTune's
parameters and factory presets. Copy them again (unchanged) when SnapTune's DSP changes.

One addition, marked "(PR7-S, 0.336.0)": `AutoTuneEngine::externalCorrection`, a correction given from outside (used
offline by ORACLE's PR7 TUNE sound engine, `pr7s::tuneShiftAlong`). With it empty the engine is SnapTune's own.
