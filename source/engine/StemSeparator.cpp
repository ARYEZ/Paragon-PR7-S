#include "StemSeparator.h"
#include "VoiceEngine.h"

#include "SessionLog.h"

#include <juce_dsp/juce_dsp.h>

#define ORT_API_MANUAL_INIT
#include <onnxruntime_cxx_api.h>

#include <atomic>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <numeric>
#include <mutex>
#include <queue>

namespace pr7s
{
    const char* stemName (Stem s)
    {
        switch (s)
        {
            case Stem::vocals: return "Vocals";
            case Stem::drums:  return "Drums";
            case Stem::bass:   return "Bass";
            case Stem::other:  return "Other";
            case Stem::guitar: return "Guitar";
            case Stem::piano:  return "Piano";
        }
        return "";
    }

    const std::vector<StemModelFile>& stemModelFiles()
    {
        static const std::vector<StemModelFile> files {
            { "bs_roformer_vocals.onnx", "vocals (BS-RoFormer, viperx's)", 645290799 },
            { "htdemucs_ft_drums.onnx",  "drums (Demucs v4 fine-tuned)",   174263437 },
            { "htdemucs_ft_bass.onnx",   "bass (Demucs v4 fine-tuned)",    174263437 },
            { "scnet_xl.onnx",           "drums and bass (SCNet XL)",      221658331 },
            { "adtof_drums.onnx",        "drums to MIDI (ADTOF, non-commercial)", 1822310 },   // (0.280.0)
            { "dettato.onnx",            "notes to MIDI (dettato)",         81905426 },        // (0.335.0)
            { "htdemucs_6s.onnx",        "guitar and piano (Demucs v4, six stems)", 114559038 },   // (0.335.0)
        };
        return files;
    }

    juce::File defaultStemModelFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Paragon PR7-S").getChildFile ("Stem Models");
    }

    std::vector<juce::String> missingStemModels (const juce::File& folder)
    {
        std::vector<juce::String> missing;
        for (const auto& f : stemModelFiles())
            if (! folder.getChildFile (f.file).existsAsFile())
                missing.push_back (f.file);
        return missing;
    }

    juce::String stemModelUrl (const juce::String& file)
    {
        return "https://github.com/ARYEZ/Paragon-PR7-S/releases/download/stem-models-1/" + file;
    }

    // ---- ONNX Runtime, loaded from beside the app ----------------------------------------------------------

    namespace
    {
        struct Runtime
        {
            std::mutex lock;
            bool tried = false;
            juce::DynamicLibrary library;
            const OrtApi* api = nullptr;
            juce::String version, why;
            using AppendDml = OrtStatus* (*) (OrtSessionOptions*, int);
            AppendDml appendDml = nullptr;
            juce::File forTests;

            juce::File libraryFile()
            {
                if (forTests != juce::File())
                    return forTests;
                const auto folder = juce::File::getSpecialLocation (juce::File::currentApplicationFile).getParentDirectory();
               #if JUCE_WINDOWS
                return folder.getChildFile ("onnxruntime.dll");
               #elif JUCE_MAC
                return folder.getChildFile ("libonnxruntime.dylib");
               #else
                return folder.getChildFile ("libonnxruntime.so");
               #endif
            }

            bool load()
            {
                const std::lock_guard<std::mutex> hold (lock);
                if (tried)
                    return api != nullptr;
                tried = true;
                const auto file = libraryFile();
                if (! file.existsAsFile())
                {
                    why = "ONNX Runtime isn't beside the studio (" + file.getFileName() + "): unzip the whole release folder.";
                    return false;
                }
                if (! library.open (file.getFullPathName()))
                {
                    why = "ONNX Runtime (" + file.getFullPathName() + ") couldn't be loaded.";
                    return false;
                }
                using GetBase = const OrtApiBase* (*)();
                const auto getBase = (GetBase) library.getFunction ("OrtGetApiBase");
                const auto* base = getBase != nullptr ? getBase() : nullptr;
                api = base != nullptr ? base->GetApi (ORT_API_VERSION) : nullptr;
                if (api == nullptr)
                {
                    why = "this ONNX Runtime is older than the studio needs (1.24).";
                    return false;
                }
                version = base->GetVersionString();
                Ort::InitApi (api);
                appendDml = (AppendDml) library.getFunction ("OrtSessionOptionsAppendExecutionProvider_DML");
                SessionLog::note ("Stem separation: ONNX Runtime " + version + " from " + file.getFullPathName()
                                  + (appendDml != nullptr ? " (DirectML: the graphics card)" : " (the processor)"));
                return true;
            }
        };

        Runtime& runtime()
        {
            static Runtime r;
            return r;
        }

        Ort::Env& ortEnv()
        {
            static Ort::Env env (ORT_LOGGING_LEVEL_WARNING, "PR7-S");
            return env;
        }
    }

    bool StemRuntime::isAvailable() { return runtime().load(); }

    juce::String StemRuntime::describe()
    {
        auto& r = runtime();
        if (! r.load())
            return r.why;
        return "ONNX Runtime " + r.version + (r.appendDml != nullptr ? " (graphics card: DirectML)" : " (the processor)");
    }

    bool StemRuntime::canUseGraphicsCard() { return runtime().load() && runtime().appendDml != nullptr; }

    void StemRuntime::setLibraryForTests (const juce::File& f)
    {
        auto& r = runtime();
        const std::lock_guard<std::mutex> hold (r.lock);
        if (! r.tried)
            r.forTests = f;
    }

    // ---- The STFTs ----------------------------------------------------------------------------------------

    namespace
    {
        int orderOf (int n)
        {
            int order = 0;
            while ((1 << order) < n)
                ++order;
            jassert ((1 << order) == n);
            return order;
        }

        std::vector<float> windowOf (int n, bool hann)
        {
            std::vector<float> w ((size_t) n, 1.0f);
            if (! hann)
                return w;
            for (int i = 0; i < n; ++i)
                w[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / n));   // periodic
            return w;
        }

        // torch's reflect padding (the edge sample not repeated).
        float reflected (const float* x, int length, int i) noexcept
        {
            while (i < 0 || i >= length)
                i = i < 0 ? -i : 2 * (length - 1) - i;
            return x[i];
        }
    }

    Spectrogram stft (const float* x, int length, int nfft, int hop, bool normalized, bool hann)
    {
        Spectrogram s;
        s.bins = nfft / 2 + 1;
        s.frames = 1 + length / hop;
        s.data.assign ((size_t) s.bins * (size_t) s.frames * 2, 0.0f);
        juce::dsp::FFT fft (orderOf (nfft));
        const auto window = windowOf (nfft, hann);
        std::vector<float> work ((size_t) nfft * 2);
        const auto scale = normalized ? 1.0f / std::sqrt ((float) nfft) : 1.0f;
        const auto half = nfft / 2;
        for (int t = 0; t < s.frames; ++t)
        {
            const auto start = t * hop - half;
            for (int i = 0; i < nfft; ++i)
            {
                const auto j = start + i;
                work[(size_t) i] = window[(size_t) i] * (j >= 0 && j < length ? x[j] : reflected (x, length, j));
            }
            std::fill (work.begin() + nfft, work.end(), 0.0f);
            fft.performRealOnlyForwardTransform (work.data(), true);
            auto* out = s.at (t, 0);
            for (int b = 0; b < s.bins; ++b)
            {
                out[b * 2] = work[(size_t) b * 2] * scale;
                out[b * 2 + 1] = work[(size_t) b * 2 + 1] * scale;
            }
        }
        return s;
    }

    std::vector<float> istft (const Spectrogram& s, int nfft, int hop, bool normalized, int length, bool hann)
    {
        juce::dsp::FFT fft (orderOf (nfft));
        const auto window = windowOf (nfft, hann);
        const auto total = nfft + hop * (s.frames - 1);
        std::vector<double> sum ((size_t) total, 0.0), envelope ((size_t) total, 0.0);
        std::vector<float> work ((size_t) nfft * 2);
        const auto scale = normalized ? std::sqrt ((float) nfft) : 1.0f;
        for (int t = 0; t < s.frames; ++t)
        {
            std::fill (work.begin(), work.end(), 0.0f);
            const auto* in = s.at (t, 0);
            for (int b = 0; b < s.bins; ++b)
            {
                work[(size_t) b * 2] = in[b * 2] * scale;
                work[(size_t) b * 2 + 1] = in[b * 2 + 1] * scale;
            }
            // (a real signal: the DC and Nyquist bins' imaginary parts are dropped, as irfft does)
            work[1] = 0.0f;
            work[(size_t) (nfft / 2) * 2 + 1] = 0.0f;
            fft.performRealOnlyInverseTransform (work.data());
            const auto at = t * hop;
            for (int i = 0; i < nfft; ++i)
            {
                sum[(size_t) (at + i)] += (double) work[(size_t) i] * window[(size_t) i];
                envelope[(size_t) (at + i)] += (double) window[(size_t) i] * window[(size_t) i];
            }
        }
        std::vector<float> y ((size_t) length, 0.0f);
        const auto offset = nfft / 2;
        for (int i = 0; i < length; ++i)
        {
            const auto j = (size_t) (i + offset);
            if (j < sum.size() && envelope[j] > 1.0e-11)
                y[(size_t) i] = (float) (sum[j] / envelope[j]);
        }
        return y;
    }

    // ---- The models ---------------------------------------------------------------------------------------

    namespace
    {
        struct Model
        {
            std::unique_ptr<Ort::Session> session;
            std::vector<std::string> inputs, outputs;
            juce::String device;
        };

        // (0.282.0) Set once the graphics card has stopped answering in a run (the owner's: DirectML's
        // 887A0006, Windows resetting a card whose one job ran too long): the processor for the rest of the session.
        std::atomic<bool>& cardStopped()
        {
            static std::atomic<bool> stopped { false };
            return stopped;
        }

        bool openModel (const juce::File& file, const StemOptions& options, Model& model, juce::String& error)
        {
            auto& r = runtime();
            const auto make = [&] (bool card)
            {
                Ort::SessionOptions o;
                o.SetGraphOptimizationLevel (GraphOptimizationLevel::ORT_ENABLE_ALL);
                o.DisableCpuMemArena();   // (the vocal model takes ~7 GB at its peak: given back after each piece)
                if (options.threads > 0)
                    o.SetIntraOpNumThreads (options.threads);
                if (card)
                {
                    o.DisableMemPattern();
                    o.SetExecutionMode (ExecutionMode::ORT_SEQUENTIAL);
                    Ort::ThrowOnError (r.appendDml (o, 0));
                }
               #if JUCE_WINDOWS
                return std::make_unique<Ort::Session> (ortEnv(), file.getFullPathName().toWideCharPointer(), o);
               #else
                return std::make_unique<Ort::Session> (ortEnv(), file.getFullPathName().toRawUTF8(), o);
               #endif
            };
            const auto useCard = options.graphicsCard && r.appendDml != nullptr && ! cardStopped().load();
            try
            {
                model.session = make (useCard);
                model.device = useCard ? "the graphics card (DirectML)" : "the processor";
            }
            catch (const Ort::Exception& e)
            {
                if (! useCard)
                {
                    error = file.getFileName() + " couldn't be opened: " + e.what();
                    return false;
                }
                SessionLog::note ("Stem separation: " + file.getFileName() + " couldn't use the graphics card (" + juce::String (e.what()) + "): the processor instead");
                try
                {
                    model.session = make (false);
                    model.device = "the processor (the graphics card refused it)";
                }
                catch (const Ort::Exception& again)
                {
                    error = file.getFileName() + " couldn't be opened: " + again.what();
                    return false;
                }
            }
            Ort::AllocatorWithDefaultOptions allocator;
            for (size_t i = 0; i < model.session->GetInputCount(); ++i)
                model.inputs.push_back (model.session->GetInputNameAllocated (i, allocator).get());
            for (size_t i = 0; i < model.session->GetOutputCount(); ++i)
                model.outputs.push_back (model.session->GetOutputNameAllocated (i, allocator).get());
            return true;
        }

        struct Tensor
        {
            std::vector<float> data;
            std::vector<int64_t> shape;
        };

        std::vector<Ort::Value> run (Model& model, std::vector<Tensor>& inputs)
        {
            const auto memory = Ort::MemoryInfo::CreateCpu (OrtArenaAllocator, OrtMemTypeDefault);
            std::vector<Ort::Value> values;
            for (auto& t : inputs)
                values.push_back (Ort::Value::CreateTensor<float> (memory, t.data.data(), t.data.size(), t.shape.data(), t.shape.size()));
            std::vector<const char*> in, out;
            for (const auto& n : model.inputs) in.push_back (n.c_str());
            for (const auto& n : model.outputs) out.push_back (n.c_str());
            return model.session->Run (Ort::RunOptions { nullptr }, in.data(), values.data(), values.size(), out.data(), out.size());
        }

        using Progress = std::function<bool (double)>;   // the share of this model's work done; false: stop
        using Stereo = std::array<std::vector<float>, 2>;

        Stereo stereoOf (const juce::AudioBuffer<float>& b)
        {
            Stereo s;
            for (int c = 0; c < 2; ++c)
            {
                const auto* p = b.getReadPointer (juce::jmin (c, b.getNumChannels() - 1));
                s[(size_t) c].assign (p, p + b.getNumSamples());
            }
            return s;
        }

        // RoFormer and SCNet's pieces (as ZFTurbo's own demix): pieces of `chunk` samples half a piece apart,
        // each faded in and out over half a piece, the mix padded with silence so its first and last samples
        // are in the middle of a piece; each output divided by the fades' sum.
        template <typename Piece>
        bool inHalfPieces (const Stereo& mix, int chunk, int sources, Piece&& piece, const Progress& progress,
                           std::vector<Stereo>& out)
        {
            const auto length = (int) mix[0].size();
            const auto step = chunk / 2, fade = chunk - step;
            const auto padded = fade + length + fade + chunk;
            Stereo x;
            for (int c = 0; c < 2; ++c)
            {
                x[(size_t) c].assign ((size_t) padded, 0.0f);
                std::copy (mix[(size_t) c].begin(), mix[(size_t) c].end(), x[(size_t) c].begin() + fade);
            }
            std::vector<float> w ((size_t) chunk, 1.0f);
            for (int i = 0; i < fade; ++i)
            {
                const auto v = fade > 1 ? (float) i / (float) (fade - 1) : 1.0f;
                w[(size_t) i] = v;
                w[(size_t) (chunk - 1 - i)] = v;
            }
            std::vector<Stereo> sum ((size_t) sources);
            for (auto& s : sum)
                for (auto& c : s)
                    c.assign ((size_t) padded, 0.0f);
            std::vector<float> count ((size_t) padded, 0.0f);
            const auto pieces = (padded - chunk) / step + 1;
            for (int k = 0; k < pieces; ++k)
            {
                const auto o = k * step;
                Stereo in;
                for (int c = 0; c < 2; ++c)
                    in[(size_t) c].assign (x[(size_t) c].begin() + o, x[(size_t) c].begin() + o + chunk);
                std::vector<Stereo> got;
                if (! piece (in, got))
                    return false;
                for (int s = 0; s < sources; ++s)
                    for (int c = 0; c < 2; ++c)
                        for (int i = 0; i < chunk; ++i)
                            sum[(size_t) s][(size_t) c][(size_t) (o + i)] += got[(size_t) s][(size_t) c][(size_t) i] * w[(size_t) i];
                for (int i = 0; i < chunk; ++i)
                    count[(size_t) (o + i)] += w[(size_t) i];
                if (! progress ((double) (k + 1) / pieces))
                    return false;
            }
            out.assign ((size_t) sources, {});
            for (int s = 0; s < sources; ++s)
                for (int c = 0; c < 2; ++c)
                {
                    auto& o = out[(size_t) s][(size_t) c];
                    o.resize ((size_t) length);
                    for (int i = 0; i < length; ++i)
                    {
                        const auto n = juce::jmax (1.0e-8f, count[(size_t) (fade + i)]);
                        o[(size_t) i] = sum[(size_t) s][(size_t) c][(size_t) (fade + i)] / n;
                    }
                }
            return true;
        }

        // BS-RoFormer: STFT 2048 / 441, not normalized; the model takes [1, bins x channels (bin major), frames, re/im]
        // and gives the mask the same way; the sound times the mask, DC to zero, iSTFT.
        bool roformerVocals (Model& model, const Stereo& mix, const Progress& progress, Stereo& vocals)
        {
            constexpr int chunk = 352800, nfft = 2048, hop = 441;
            std::vector<Stereo> out;
            const auto ok = inHalfPieces (mix, chunk, 1, [&] (const Stereo& in, std::vector<Stereo>& got)
            {
                std::array<Spectrogram, 2> spec { stft (in[0].data(), chunk, nfft, hop, false), stft (in[1].data(), chunk, nfft, hop, false) };
                const auto bins = spec[0].bins, frames = spec[0].frames;
                Tensor t;
                t.shape = { 1, (int64_t) bins * 2, frames, 2 };
                t.data.resize ((size_t) bins * 2 * (size_t) frames * 2);
                for (int f = 0; f < bins; ++f)
                    for (int c = 0; c < 2; ++c)
                        for (int k = 0; k < frames; ++k)
                        {
                            const auto* v = spec[(size_t) c].at (k, f);
                            auto* d = t.data.data() + (((size_t) (f * 2 + c) * (size_t) frames + (size_t) k) * 2);
                            d[0] = v[0];
                            d[1] = v[1];
                        }
                std::vector<Tensor> inputs { std::move (t) };
                auto outputs = run (model, inputs);
                const auto* mask = outputs[0].GetTensorData<float>();
                got.assign (1, {});
                for (int c = 0; c < 2; ++c)
                {
                    auto& s = spec[(size_t) c];
                    for (int f = 0; f < bins; ++f)
                        for (int k = 0; k < frames; ++k)
                        {
                            const auto* m = mask + (((size_t) (f * 2 + c) * (size_t) frames + (size_t) k) * 2);
                            auto* v = s.at (k, f);
                            const auto re = v[0] * m[0] - v[1] * m[1], im = v[0] * m[1] + v[1] * m[0];
                            v[0] = f == 0 ? 0.0f : re;
                            v[1] = f == 0 ? 0.0f : im;
                        }
                    got[0][(size_t) c] = istft (s, nfft, hop, false, chunk);
                }
                return true;
            }, progress, out);
            if (ok)
                vocals = std::move (out[0]);
            return ok;
        }

        // SCNet XL: pieces of 485100 padded on the right to 486400 (an even number of frames), STFT 4096 / 1024
        // normalized with no window (all ones: its stft_config gives none); [1, channel x re/im, bins, frames] in, [1, 4 sources, channel x re/im, bins, frames] out
        // (drums, bass, other, vocals); iSTFT back to the piece's length.
        bool scnetDrumsBass (Model& model, const Stereo& mix, const Progress& progress, Stereo& drums, Stereo& bass)
        {
            constexpr int chunk = 485100, nfft = 4096, hop = 1024;
            auto pad = hop - chunk % hop;
            if ((chunk + pad) / hop % 2 == 0)
                pad += hop;
            const auto len = chunk + pad;
            std::vector<Stereo> out;
            const auto ok = inHalfPieces (mix, chunk, 2, [&] (const Stereo& in, std::vector<Stereo>& got)
            {
                std::array<Spectrogram, 2> spec;
                for (int c = 0; c < 2; ++c)
                {
                    std::vector<float> x ((size_t) len, 0.0f);
                    std::copy (in[(size_t) c].begin(), in[(size_t) c].end(), x.begin());
                    spec[(size_t) c] = stft (x.data(), len, nfft, hop, true, false);   // (no window: as SCNet's torch.stft)
                }
                const auto bins = spec[0].bins, frames = spec[0].frames;
                const auto plane = (size_t) bins * (size_t) frames;
                Tensor t;
                t.shape = { 1, 4, bins, frames };
                t.data.resize (plane * 4);
                for (int c = 0; c < 2; ++c)
                    for (int f = 0; f < bins; ++f)
                        for (int k = 0; k < frames; ++k)
                        {
                            const auto* v = spec[(size_t) c].at (k, f);
                            const auto at = (size_t) f * (size_t) frames + (size_t) k;
                            t.data[(size_t) (c * 2) * plane + at] = v[0];
                            t.data[(size_t) (c * 2 + 1) * plane + at] = v[1];
                        }
                std::vector<Tensor> inputs { std::move (t) };
                auto outputs = run (model, inputs);
                const auto* y = outputs[0].GetTensorData<float>();
                got.assign (2, {});
                for (int s = 0; s < 2; ++s)   // drums, bass
                    for (int c = 0; c < 2; ++c)
                    {
                        Spectrogram z;
                        z.bins = bins;
                        z.frames = frames;
                        z.data.resize (plane * 2);
                        const auto* re = y + ((size_t) (s * 4 + c * 2)) * plane;
                        const auto* im = y + ((size_t) (s * 4 + c * 2 + 1)) * plane;
                        for (int f = 0; f < bins; ++f)
                            for (int k = 0; k < frames; ++k)
                            {
                                const auto at = (size_t) f * (size_t) frames + (size_t) k;
                                auto* d = z.at (k, f);
                                d[0] = re[at];
                                d[1] = im[at];
                            }
                        got[(size_t) s][(size_t) c] = istft (z, nfft, hop, true, chunk, false);
                    }
                return true;
            }, progress, out);
            if (ok)
            {
                drums = std::move (out[0]);
                bass = std::move (out[1]);
            }
            return ok;
        }

        // Demucs v4 (its own apply_model, the STFT taken out of the network as demucs.onnx does), on the sound
        // already normalised (demucsShifted): pieces of 7.8 s, `overlap` apart, weighted by a
        // triangle; each piece's spectrogram (STFT 4096 / 1024 normalized, reflect-padded so frames line up
        // with the time branch, the top bin and two frames each side dropped) and the piece itself in; the
        // source's spectrogram back through the iSTFT plus the time branch's sound out.
        // (0.335.0) Several sources from one run (the six-stem model's guitar and piano).
        bool demucsSources (Model& model, const Stereo& x, const std::vector<int>& sources, double overlap, const Progress& progress,
                            std::vector<Stereo>& results)
        {
            constexpr int segment = 343980, nfft = 4096, hop = 1024;
            const auto length = (int) x[0].size();
            const auto stride = (int) ((1.0 - overlap) * segment);
            std::vector<float> weight ((size_t) segment);
            for (int i = 0; i < segment / 2; ++i)
                weight[(size_t) i] = (float) (i + 1);
            for (int i = segment / 2; i < segment; ++i)
                weight[(size_t) i] = (float) (segment - i);
            const auto top = *std::max_element (weight.begin(), weight.end());
            for (auto& v : weight)
                v /= top;
            std::vector<Stereo> sums (sources.size());
            for (auto& sum : sums)
                for (auto& c : sum)
                    c.assign ((size_t) length, 0.0f);
            std::vector<float> sumWeight ((size_t) length, 0.0f);
            const auto le = (int) std::ceil ((double) segment / hop);
            const auto pad = hop / 2 * 3;
            const auto paddedLength = segment + pad + (pad + le * hop - segment);
            const auto pieces = (length + stride - 1) / stride;
            for (int k = 0; k < pieces; ++k)
            {
                const auto o = k * stride;
                const auto cl = juce::jmin (segment, length - o);
                Tensor wave, mag;
                wave.shape = { 1, 2, segment };
                wave.data.assign ((size_t) segment * 2, 0.0f);
                for (int c = 0; c < 2; ++c)
                    std::copy (x[(size_t) c].begin() + o, x[(size_t) c].begin() + o + cl, wave.data.begin() + c * segment);
                const auto bins = nfft / 2;   // (the top bin dropped)
                const auto plane = (size_t) bins * (size_t) le;
                mag.shape = { 1, 4, bins, le };
                mag.data.resize (plane * 4);
                for (int c = 0; c < 2; ++c)
                {
                    const auto* p = wave.data.data() + c * segment;
                    std::vector<float> padded ((size_t) paddedLength);
                    for (int i = 0; i < paddedLength; ++i)
                        padded[(size_t) i] = reflected (p, segment, i - pad);
                    const auto spec = stft (padded.data(), paddedLength, nfft, hop, true);
                    for (int f = 0; f < bins; ++f)
                        for (int t = 0; t < le; ++t)
                        {
                            const auto* v = spec.at (t + 2, f);
                            mag.data[(size_t) (c * 2) * plane + (size_t) f * (size_t) le + (size_t) t] = v[0];
                            mag.data[(size_t) (c * 2 + 1) * plane + (size_t) f * (size_t) le + (size_t) t] = v[1];
                        }
                }
                std::vector<Tensor> inputs { std::move (wave), std::move (mag) };
                auto outputs = run (model, inputs);
                const auto* spec = outputs[0].GetTensorData<float>();   // [1, 4, 4, bins, le]
                const auto* time = outputs[1].GetTensorData<float>();   // [1, 4, 2, segment]
                const auto ispecLength = hop * le + 2 * pad;
                for (size_t which = 0; which < sources.size(); ++which)
                for (int c = 0; c < 2; ++c)
                {
                    const auto source = sources[which];
                    auto& sum = sums[which];
                    Spectrogram z;
                    z.bins = bins + 1;
                    z.frames = le + 4;
                    z.data.assign ((size_t) z.bins * (size_t) z.frames * 2, 0.0f);
                    const auto* re = spec + ((size_t) (source * 4 + c * 2)) * plane;
                    const auto* im = spec + ((size_t) (source * 4 + c * 2 + 1)) * plane;
                    for (int f = 0; f < bins; ++f)
                        for (int t = 0; t < le; ++t)
                        {
                            auto* d = z.at (t + 2, f);
                            d[0] = re[(size_t) f * (size_t) le + (size_t) t];
                            d[1] = im[(size_t) f * (size_t) le + (size_t) t];
                        }
                    const auto y = istft (z, nfft, hop, true, ispecLength);
                    const auto* tb = time + ((size_t) (source * 2 + c)) * (size_t) segment;
                    for (int i = 0; i < cl; ++i)
                        sum[(size_t) c][(size_t) (o + i)] += weight[(size_t) i] * (y[(size_t) (pad + i)] + tb[i]);
                }
                for (int i = 0; i < cl; ++i)
                    sumWeight[(size_t) (o + i)] += weight[(size_t) i];
                if (! progress ((double) (k + 1) / pieces))
                    return false;
            }
            results.assign (sources.size(), {});
            for (size_t which = 0; which < sources.size(); ++which)
                for (int c = 0; c < 2; ++c)
                {
                    auto& result = results[which];
                    result[(size_t) c].resize ((size_t) length);
                    for (int i = 0; i < length; ++i)
                        result[(size_t) c][(size_t) i] = sums[which][(size_t) c][(size_t) i] / sumWeight[(size_t) i];
                }
            return true;
        }

        // Demucs's shifts (as its apply_model under separate.py): the sound normalised once by the mono mix's
        // mean and spread; each pass made on it delayed by a share of half a second (silence before it), lined
        // back up and averaged; then the mean and spread put back.
        bool demucsShifted (Model& model, const Stereo& mix, const std::vector<int>& sources, double overlap, int shifts, const Progress& progress,
                            std::vector<Stereo>& results)
        {
            const auto length = mix[0].size();
            double mean = 0.0;
            for (size_t i = 0; i < length; ++i)
                mean += 0.5 * ((double) mix[0][i] + mix[1][i]);
            mean /= (double) juce::jmax ((size_t) 1, length);
            double var = 0.0;
            for (size_t i = 0; i < length; ++i)
            {
                const auto d = 0.5 * ((double) mix[0][i] + mix[1][i]) - mean;
                var += d * d;
            }
            const auto spread = std::sqrt (var / (double) juce::jmax ((size_t) 1, length - 1));
            const auto scale = spread > 1.0e-9 ? spread : 1.0;
            std::vector<std::array<std::vector<double>, 2>> sums (sources.size());
            for (auto& sum : sums)
                for (auto& c : sum)
                    c.assign (length, 0.0);
            for (int s = 0; s < shifts; ++s)
            {
                const auto delay = (size_t) (s * 0.5 * 44100.0 / shifts);
                Stereo in;
                for (int c = 0; c < 2; ++c)
                {
                    in[(size_t) c].assign (length + delay, 0.0f);
                    for (size_t i = 0; i < length; ++i)
                        in[(size_t) c][i + delay] = (float) ((mix[(size_t) c][i] - mean) / scale);
                }
                std::vector<Stereo> got;
                if (! demucsSources (model, in, sources, overlap, [&] (double d) { return progress ((s + d) / shifts); }, got))
                    return false;
                for (size_t which = 0; which < sources.size(); ++which)
                    for (int c = 0; c < 2; ++c)
                        for (size_t i = 0; i < length; ++i)
                            sums[which][(size_t) c][i] += got[which][(size_t) c][i + delay];
            }
            results.assign (sources.size(), {});
            for (size_t which = 0; which < sources.size(); ++which)
                for (int c = 0; c < 2; ++c)
                {
                    results[which][(size_t) c].resize (length);
                    for (size_t i = 0; i < length; ++i)
                        results[which][(size_t) c][i] = (float) (sums[which][(size_t) c][i] / shifts * scale + mean);
                }
            return true;
        }
    }

    bool separateStems (const juce::AudioBuffer<float>& mixBuffer, const juce::File& folder, const StemOptions& options,
                        const std::function<bool (double, const juce::String&)>& progress, StemResult& result)
    {
        if (! StemRuntime::isAvailable())
        {
            result.error = StemRuntime::describe();
            return false;
        }
        for (const auto* file : { "bs_roformer_vocals.onnx", "htdemucs_ft_drums.onnx", "htdemucs_ft_bass.onnx", "scnet_xl.onnx", "htdemucs_6s.onnx" })
            if (! folder.getChildFile (file).existsAsFile() && (options.sixStems || juce::String (file) != "htdemucs_6s.onnx"))
            {
                result.error = "the stem models aren't all in " + folder.getFullPathName() + " (" + file + " missing).";
                return false;
            }
        if (mixBuffer.getNumSamples() < 4096 || mixBuffer.getNumChannels() < 1)
        {
            result.error = "the sound is too short to separate.";
            return false;
        }
        juce::ScopedNoDenormals noDenormals;
        const auto mix = stereoOf (mixBuffer);
        const auto length = mix[0].size();
        const auto cancelled = [&result] { result.error = "Cancelled."; return false; };
        try
        {
            // The shares of the time each takes (the vocal model is most of it).
            const auto six = options.sixStems;
            const double vocalShare = six ? 0.42 : 0.5, demucsShare = six ? 0.25 : 0.3, scnetShare = six ? 0.16 : 0.2,
                         sixShare = six ? 0.17 : 0.0;
            Stereo vocals, rest;
            // (0.282.0) Each model's work in one go: when the graphics card fails while running it, the same work
            // again on the processor (each stage builds its output afresh), and the card isn't asked again.
            // 1: done, 0: stopped (cancelled, or result.error says why), -1: result.error says why.
            const auto stage = [&] (const char* file, const std::function<bool (Model&)>& body) -> int
            {
                for (;;)
                {
                    Model m;
                    if (! openModel (folder.getChildFile (file), options, m, result.error))
                        return -1;
                    const auto onCard = m.device.startsWith ("the graphics card");
                    if (result.device.isEmpty() || ! onCard)
                        result.device = m.device;
                    try
                    {
                        return body (m) ? 1 : 0;
                    }
                    catch (const Ort::Exception& e)
                    {
                        if (! onCard)
                            throw;
                        cardStopped() = true;
                        result.device = "the processor (the graphics card stopped answering)";
                        SessionLog::note ("Stem separation: the graphics card failed running " + juce::String (file) + " ("
                                          + juce::String (e.what()) + "): the processor instead, for the rest of this session");
                    }
                }
            };
            {
                const auto done = stage ("bs_roformer_vocals.onnx", [&] (Model& m)
                {
                    return roformerVocals (m, mix, [&] (double d) { return progress (vocalShare * d, "Finding the vocals"); }, vocals);
                });
                if (done < 0)
                    return false;
                if (done == 0)
                    return result.error.isEmpty() ? cancelled() : false;
            }
            for (int c = 0; c < 2; ++c)
            {
                rest[(size_t) c].resize (length);
                for (size_t i = 0; i < length; ++i)
                    rest[(size_t) c][i] = mix[(size_t) c][i] - vocals[(size_t) c][i];
            }
            const auto overlap = options.best ? 0.5 : 0.25;
            const auto shifts = options.best ? 2 : 1;
            Stereo demucsDrums, demucsBass;
            for (int which = 0; which < 2; ++which)
            {
                const auto base = vocalShare + demucsShare * 0.5 * which;
                const juce::String what = which == 0 ? "Finding the drums" : "Finding the bass";
                const auto done = stage (which == 0 ? "htdemucs_ft_drums.onnx" : "htdemucs_ft_bass.onnx", [&] (Model& m)
                {
                    std::vector<Stereo> got;
                    if (! demucsShifted (m, rest, { which }, overlap, shifts, [&] (double d) { return progress (base + demucsShare * 0.5 * d, what); }, got))
                        return false;
                    (which == 0 ? demucsDrums : demucsBass) = std::move (got[0]);
                    return true;
                });
                if (done < 0)
                    return false;
                if (done == 0)
                    return cancelled();
            }
            Stereo scnetDrums, scnetBass;
            {
                const auto done = stage ("scnet_xl.onnx", [&] (Model& m)
                {
                    return scnetDrumsBass (m, rest, [&] (double d) { return progress (vocalShare + demucsShare + scnetShare * d, "Checking the drums and bass"); },
                                           scnetDrums, scnetBass);
                });
                if (done < 0)
                    return false;
                if (done == 0)
                    return cancelled();
            }
            // (0.335.0) Six stems: Demucs's six-source model on the rest too, its guitar (4) and piano (5).
            Stereo guitar, piano;
            if (six)
            {
                const auto done = stage ("htdemucs_6s.onnx", [&] (Model& m)
                {
                    std::vector<Stereo> got;
                    if (! demucsShifted (m, rest, { 4, 5 }, overlap, shifts,
                                         [&] (double d) { return progress (vocalShare + demucsShare + scnetShare + sixShare * d, "Finding the guitar and piano"); }, got))
                        return false;
                    guitar = std::move (got[0]);
                    piano = std::move (got[1]);
                    return true;
                });
                if (done < 0)
                    return false;
                if (done == 0)
                    return cancelled();
            }
            result.count = six ? numStems : 4;
            for (int s = 0; s < result.count; ++s)
                result.stems[(size_t) s].setSize (2, (int) length);
            for (int c = 0; c < 2; ++c)
            {
                auto* v = result.stems[(size_t) Stem::vocals].getWritePointer (c);
                auto* d = result.stems[(size_t) Stem::drums].getWritePointer (c);
                auto* b = result.stems[(size_t) Stem::bass].getWritePointer (c);
                auto* o = result.stems[(size_t) Stem::other].getWritePointer (c);
                for (size_t i = 0; i < length; ++i)
                {
                    v[i] = vocals[(size_t) c][i];
                    d[i] = 0.7f * scnetDrums[(size_t) c][i] + 0.3f * demucsDrums[(size_t) c][i];
                    b[i] = 0.5f * scnetBass[(size_t) c][i] + 0.5f * demucsBass[(size_t) c][i];
                    o[i] = rest[(size_t) c][i] - d[i] - b[i];
                }
                if (six)
                {
                    auto* g = result.stems[(size_t) Stem::guitar].getWritePointer (c);
                    auto* p = result.stems[(size_t) Stem::piano].getWritePointer (c);
                    for (size_t i = 0; i < length; ++i)
                    {
                        g[i] = guitar[(size_t) c][i];
                        p[i] = piano[(size_t) c][i];
                        o[i] -= g[i] + p[i];   // (still adding up to the mix)
                    }
                }
            }
            progress (1.0, "Done");
            return true;
        }
        catch (const Ort::Exception& e)
        {
            result.error = juce::String ("a model failed: ") + e.what();
        }
        catch (const std::bad_alloc&)
        {
            result.error = "the computer ran out of memory (the vocal model needs about 8 GB).";
        }
        return false;
    }
}

// ---- (0.279.0) Several notes at once: Basic Pitch -------------------------------------------------------------
namespace pr7s
{
    juce::AudioBuffer<float> resampleSound (const juce::AudioBuffer<float>& sound, double from, double to)
    {
        const auto n = sound.getNumSamples();
        if (std::abs (from - to) < 0.5 || n == 0)
            return sound;
        const auto step = from / to;
        const auto out = (int) std::floor ((double) (n - 1) / step) + 1;
        juce::AudioBuffer<float> result (sound.getNumChannels(), juce::jmax (1, out));
        result.clear();
        // Down: a windowed sinc low pass (Blackman, 129 taps) at 0.45 of the new rate first.
        std::vector<float> taps;
        const int half = 64;
        if (to < from)
        {
            const auto cutoff = 0.45 * to / from;
            taps.resize ((size_t) (2 * half + 1));
            double sum = 0.0;
            for (int k = -half; k <= half; ++k)
            {
                const auto pi = juce::MathConstants<double>::pi;
                const auto sinc = k == 0 ? 2.0 * cutoff : std::sin (2.0 * pi * cutoff * k) / (pi * k);
                const auto w = 0.42 - 0.5 * std::cos (2.0 * pi * (k + half) / (2.0 * half)) + 0.08 * std::cos (4.0 * pi * (k + half) / (2.0 * half));
                taps[(size_t) (k + half)] = (float) (sinc * w);
                sum += sinc * w;
            }
            for (auto& t : taps)
                t = (float) (t / sum);
        }
        std::vector<float> x ((size_t) n);
        for (int c = 0; c < sound.getNumChannels(); ++c)
        {
            const auto* in = sound.getReadPointer (c);
            if (taps.empty())
                std::copy (in, in + n, x.begin());
            else
                for (int i = 0; i < n; ++i)
                {
                    float acc = 0.0f;
                    const auto lo = juce::jmax (-half, -i), hi = juce::jmin (half, n - 1 - i);
                    for (int k = lo; k <= hi; ++k)
                        acc += taps[(size_t) (k + half)] * in[i + k];
                    x[(size_t) i] = acc;
                }
            const auto sample = [&] (int i) { return x[(size_t) juce::jlimit (0, n - 1, i)]; };
            auto* y = result.getWritePointer (c);
            for (int j = 0; j < out; ++j)
            {
                const auto p = j * step;
                const auto i = (int) std::floor (p);
                const auto f = (float) (p - i);
                const auto a = sample (i - 1), b = sample (i), cc = sample (i + 1), d = sample (i + 2);
                y[j] = b + 0.5f * f * (cc - a + f * (2.0f * a - 5.0f * b + 4.0f * cc - d + f * (3.0f * (b - cc) + d - a)));   // Catmull-Rom
            }
        }
        return result;
    }

    namespace
    {
        // basic_pitch/constants.py and inference.py
        constexpr int bpRate = 22050, bpHop = 256, bpKeys = 88, bpLowestKey = 21;
        constexpr int bpWindowSamples = bpRate * 2 - bpHop;                 // AUDIO_N_SAMPLES 43844
        constexpr int bpWindowFrames = (bpRate / bpHop) * 2;                // ANNOT_N_FRAMES 172
        constexpr int bpOverlapFrames = 30;                                 // DEFAULT_OVERLAPPING_FRAMES
        constexpr int bpOverlapSamples = bpOverlapFrames * bpHop;           // 7680
        constexpr int bpWindowHop = bpWindowSamples - bpOverlapSamples;     // 36164
        constexpr double bpAlignment = 0.0018;                              // MAGIC_ALIGNMENT_OFFSET
        constexpr int bpEnergyTolerance = 11;

        juce::File& transcriberForTests() { static juce::File f; return f; }

        std::vector<float> monoAt22k (const juce::AudioBuffer<float>& sound, double rate)
        {
            const auto n = sound.getNumSamples();
            juce::AudioBuffer<float> mono (1, juce::jmax (1, n));
            mono.clear();
            const auto channels = juce::jmax (1, sound.getNumChannels());
            for (int c = 0; c < sound.getNumChannels(); ++c)
                mono.addFrom (0, 0, sound, c, 0, n, 1.0f / (float) channels);
            const auto at = resampleSound (mono, rate, bpRate);
            return std::vector<float> (at.getReadPointer (0), at.getReadPointer (0) + at.getNumSamples());
        }

        // model_frames_to_time
        double frameTime (int frame)
        {
            const auto original = (double) frame * bpHop / bpRate;
            const auto window = std::floor ((double) frame / bpWindowFrames);
            const auto offset = ((double) bpHop / bpRate) * (bpWindowFrames - (double) bpWindowSamples / bpHop) + bpAlignment;
            return original - offset * window;
        }
    }

    juce::File transcriberModelFile()
    {
        if (transcriberForTests() != juce::File())
            return transcriberForTests();
        return juce::File::getSpecialLocation (juce::File::currentExecutableFile).getSiblingFile ("basic_pitch.onnx");
    }

    void setTranscriberModelForTests (const juce::File& f) { transcriberForTests() = f; }

    bool transcriberOutputs (const std::vector<float>& audio, std::vector<float>& note, std::vector<float>& onset,
                             int& frames, juce::String& error)
    {
        if (! StemRuntime::isAvailable())
        {
            error = StemRuntime::describe();
            return false;
        }
        const auto file = transcriberModelFile();
        if (! file.existsAsFile())
        {
            error = "the note model isn't beside the app (" + file.getFullPathName() + ").";
            return false;
        }
        try
        {
            StemOptions o;
            o.graphicsCard = false;   // (a small model: the processor reads a song in seconds)
            Model m;
            if (! openModel (file, o, m, error))
                return false;
            int noteOut = -1, onsetOut = -1;
            for (int i = 0; i < (int) m.outputs.size(); ++i)
            {
                if (m.outputs[(size_t) i] == "StatefulPartitionedCall:1") noteOut = i;
                if (m.outputs[(size_t) i] == "StatefulPartitionedCall:2") onsetOut = i;
            }
            if (noteOut < 0 || onsetOut < 0)
            {
                error = file.getFileName() + " isn't the note model expected.";
                return false;
            }
            // get_audio_input: half the overlap of silence before, windows a hop apart, the last padded.
            std::vector<float> padded ((size_t) (bpOverlapSamples / 2), 0.0f);
            padded.insert (padded.end(), audio.begin(), audio.end());
            const auto kept = bpWindowFrames - bpOverlapFrames;   // 142 a window (15 dropped either side)
            note.clear();
            onset.clear();
            for (size_t start = 0; start < padded.size(); start += (size_t) bpWindowHop)
            {
                std::vector<Tensor> in (1);
                in[0].shape = { 1, bpWindowSamples, 1 };
                in[0].data.assign ((size_t) bpWindowSamples, 0.0f);
                const auto count = juce::jmin ((size_t) bpWindowSamples, padded.size() - start);
                std::copy (padded.begin() + (std::ptrdiff_t) start, padded.begin() + (std::ptrdiff_t) (start + count), in[0].data.begin());
                auto out = run (m, in);
                const auto* nn = out[(size_t) noteOut].GetTensorData<float>();
                const auto* on = out[(size_t) onsetOut].GetTensorData<float>();
                const auto skip = bpOverlapFrames / 2;
                note.insert (note.end(), nn + skip * bpKeys, nn + (skip + kept) * bpKeys);
                onset.insert (onset.end(), on + skip * bpKeys, on + (skip + kept) * bpKeys);
            }
            // unwrap_output's trim
            const auto expected = (int) ((double) audio.size() / bpWindowHop * kept);
            frames = juce::jmin (expected, (int) (note.size() / bpKeys));
            note.resize ((size_t) frames * bpKeys);
            onset.resize ((size_t) frames * bpKeys);
            return true;
        }
        catch (const Ort::Exception& e)
        {
            error = juce::String ("the note model failed: ") + e.what();
        }
        return false;
    }

    std::vector<TranscribedNote> notesFromOutputs (std::vector<float> frames, std::vector<float> onsets, int n,
                                                   const TranscribeOptions& options)
    {
        std::vector<TranscribedNote> notes;
        if (n <= 2)
            return notes;
        const auto F = bpKeys;
        const auto idx = [F] (int t, int f) { return (size_t) t * (size_t) F + (size_t) f; };
        const auto onsetThresh = options.onsetThreshold, frameThresh = options.frameThreshold;
        const auto minLength = (int) std::round (options.shortestSeconds * ((double) bpRate / bpHop));

        // constrain_frequency
        const auto toKey = [] (float hz) { return (int) std::round (69.0 + 12.0 * std::log2 (hz / 440.0) - bpLowestKey); };
        const auto lowIdx = options.lowestHz > 0.0f ? juce::jlimit (0, F, toKey (options.lowestHz)) : 0;
        const auto highIdx = options.highestHz > 0.0f ? juce::jlimit (0, F, toKey (options.highestHz)) : F;
        for (int t = 0; t < n; ++t)
            for (int f = 0; f < F; ++f)
                if (f < lowIdx || f >= highIdx)
                    frames[idx (t, f)] = onsets[idx (t, f)] = 0.0f;

        // get_infered_onsets: the smaller rise over one and two frames, scaled to the onsets' top. In doubles,
        // as numpy does it there (its zeros are float64): the largest rise scales to exactly the top onset, and
        // a tie with a real onset next to it (no peak) has to come out a tie here too.
        std::vector<double> inferred (onsets.begin(), onsets.end());
        {
            std::vector<double> diff ((size_t) n * F, 0.0);
            double diffMax = 0.0, onsetMax = 0.0;
            for (int t = 0; t < n; ++t)
                for (int f = 0; f < F; ++f)
                {
                    onsetMax = std::max (onsetMax, (double) onsets[idx (t, f)]);
                    if (t < 2)
                        continue;
                    const auto x = (double) frames[idx (t, f)];
                    const auto d = std::min (x - frames[idx (t - 1, f)], x - frames[idx (t - 2, f)]);
                    if (d > 0.0)
                    {
                        diff[idx (t, f)] = d;
                        diffMax = std::max (diffMax, d);
                    }
                }
            if (diffMax > 0.0)
                for (size_t i = 0; i < diff.size(); ++i)
                    inferred[i] = std::max (inferred[i], onsetMax * diff[i] / diffMax);
        }

        // peaks in time (strictly over both neighbours) at or over the threshold, latest first (then highest key)
        std::vector<std::pair<int, int>> starts;
        for (int t = n - 2; t >= 1; --t)
            for (int f = F - 1; f >= 0; --f)
            {
                const auto x = inferred[idx (t, f)];
                if (x > inferred[idx (t - 1, f)] && x > inferred[idx (t + 1, f)] && x >= onsetThresh)
                    starts.push_back ({ t, f });
            }

        auto remaining = frames;
        const auto clearAround = [&] (int t, int f)
        {
            remaining[idx (t, f)] = 0.0f;
            if (f < F - 1) remaining[idx (t, f + 1)] = 0.0f;
            if (f > 0) remaining[idx (t, f - 1)] = 0.0f;
        };
        const auto mean = [&] (int from, int to, int f)
        {
            double sum = 0.0;
            for (int t = from; t < to; ++t)
                sum += frames[idx (t, f)];
            return to > from ? (float) (sum / (to - from)) : 0.0f;
        };
        struct Made { int start, end, key; float amplitude; };
        std::vector<Made> made;
        for (const auto& [start, f] : starts)
        {
            if (start >= n - 1)
                continue;
            int i = start + 1, k = 0;
            while (i < n - 1 && k < bpEnergyTolerance)
            {
                k = remaining[idx (i, f)] < frameThresh ? k + 1 : 0;
                ++i;
            }
            i -= k;
            if (i - start <= minLength)
                continue;
            for (int t = start; t < i; ++t)
                clearAround (t, f);
            made.push_back ({ start, i, f, mean (start, i, f) });
        }

        if (options.melodia)
        {
            // argmax of what's left, again and again: values only fall to 0, so a heap (largest first, then the
            // first in time-and-key order, as numpy's argmax) with stale entries skipped gives the same order.
            using Entry = std::pair<float, long long>;   // value, -(row-major index)
            std::priority_queue<Entry> heap;
            for (int t = 0; t < n; ++t)
                for (int f = 0; f < F; ++f)
                    if (remaining[idx (t, f)] > frameThresh)
                        heap.push ({ remaining[idx (t, f)], -(long long) idx (t, f) });
            while (! heap.empty())
            {
                const auto [value, negative] = heap.top();
                heap.pop();
                const auto at = (size_t) -negative;
                if (remaining[at] != value || value <= frameThresh)
                    continue;   // (cleared since)
                const auto mid = (int) (at / (size_t) F), f = (int) (at % (size_t) F);
                remaining[at] = 0.0f;
                int i = mid + 1, k = 0;
                while (i < n - 1 && k < bpEnergyTolerance)
                {
                    k = remaining[idx (i, f)] < frameThresh ? k + 1 : 0;
                    clearAround (i, f);
                    ++i;
                }
                const auto end = i - 1 - k;
                i = mid - 1;
                k = 0;
                while (i > 0 && k < bpEnergyTolerance)
                {
                    k = remaining[idx (i, f)] < frameThresh ? k + 1 : 0;
                    clearAround (i, f);
                    --i;
                }
                const auto start = i + 1 + k;
                if (end - start <= minLength)
                    continue;
                made.push_back ({ start, end, f, mean (start, end, f) });
            }
        }

        for (const auto& m : made)
            notes.push_back ({ frameTime (m.start), frameTime (m.end), m.key + bpLowestKey, m.amplitude });
        std::stable_sort (notes.begin(), notes.end(), [] (const TranscribedNote& a, const TranscribedNote& b)
        {
            return a.start != b.start ? a.start < b.start : a.pitch < b.pitch;
        });
        return notes;
    }

    bool transcribeNotes (const juce::AudioBuffer<float>& sound, double rate, const TranscribeOptions& options,
                          const std::function<bool (double)>& progress, std::vector<TranscribedNote>& notes,
                          juce::String& error)
    {
        juce::ScopedNoDenormals noDenormals;
        if (progress && ! progress (0.0))
        {
            error = "Cancelled.";
            return false;
        }
        const auto audio = monoAt22k (sound, rate);
        if (progress && ! progress (0.2))
        {
            error = "Cancelled.";
            return false;
        }
        std::vector<float> note, onset;
        int frames = 0;
        if (! transcriberOutputs (audio, note, onset, frames, error))
            return false;
        if (progress && ! progress (0.9))
        {
            error = "Cancelled.";
            return false;
        }
        notes = notesFromOutputs (std::move (note), std::move (onset), frames, options);
        if (progress)
            progress (1.0);
        return true;
    }
}

// ---- (0.335.0) Several notes at once: dettato ------------------------------------------------------------------
namespace pr7s
{
    namespace
    {
        // dettato/transcriber: frontend.py, core.py, decode.py, its config.json's thresholds
        constexpr int dtRate = 16000, dtWindow = 128000, dtFrames = 400, dtKeys = 88, dtLowestKey = 21, dtMaps = 6;
        constexpr double dtHop = 0.02;
        constexpr float dtOnsetTh = 0.25f, dtSecondTh = 0.3f, dtOffsetTh = 0.3f, dtFrameTh = 0.4f;
        constexpr int dtLowFrames = 2, dtNms = 3, dtOffsetMinFrames = 2;
        constexpr double dtShortest = 0.02;

        // _refine: a peak's place between frames from its two neighbours, within half a frame.
        double dtRefine (const std::vector<float>& p, int frames, int t, int l)
        {
            const auto at = [&] (int f) { return p[(size_t) f * dtKeys + (size_t) l]; };
            const auto c = at (t);
            const auto a = t > 0 ? at (t - 1) : c;
            const auto b = t + 1 < frames ? at (t + 1) : c;
            const auto den = 2.0 * ((double) c - (double) juce::jmin (a, b));
            if (den <= 1.0e-6)
                return 0.0;
            return juce::jlimit (-0.5, 0.5, ((double) b - (double) a) / den);
        }
    }

    juce::File dettatoModelFile (const juce::File& folder) { return folder.getChildFile ("dettato.onnx"); }

    std::vector<TranscribedNote> dettatoDecode (const std::vector<float>& on, const std::vector<float>& fr,
                                                const std::vector<float>& off, int T, float onTh)
    {
        std::vector<TranscribedNote> notes;
        const auto at = [&] (const std::vector<float>& p, int t, int l) { return p[(size_t) t * dtKeys + (size_t) l]; };
        const auto peak = [&] (const std::vector<float>& p, int t, int l, float th)
        {
            const auto v = at (p, t, l);
            const auto left = t > 0 ? at (p, t - 1, l) : -1.0f;
            const auto right = t + 1 < T ? at (p, t + 1, l) : -1.0f;
            return v >= th && v > left && v >= right;
        };
        for (int l = 0; l < dtKeys; ++l)
        {
            std::vector<int> ons, offs, lows;
            for (int t = 0; t < T; ++t)
            {
                if (peak (on, t, l, onTh))
                    ons.push_back (t);
                if (peak (off, t, l, dtOffsetTh))
                    offs.push_back (t);
                auto low = at (fr, t, l) < dtFrameTh;
                for (int k = 1; k < dtLowFrames && low; ++k)
                    if (t + k < T)
                        low = at (fr, t + k, l) < dtFrameTh;
                if (low)
                    lows.push_back (t);
            }
            if (ons.empty())
                continue;
            if (ons.size() > 1)
            {
                // the strongest first; peaks within dtNms frames of a kept one dropped
                std::vector<int> order (ons.size());
                std::iota (order.begin(), order.end(), 0);
                std::stable_sort (order.begin(), order.end(), [&] (int a, int b) { return at (on, ons[(size_t) a], l) > at (on, ons[(size_t) b], l); });
                std::vector<char> keep (ons.size(), 1);
                for (const auto oi : order)
                {
                    if (! keep[(size_t) oi])
                        continue;
                    for (size_t j = 0; j < ons.size(); ++j)
                        if ((int) j != oi && std::abs (ons[j] - ons[(size_t) oi]) <= dtNms)
                            keep[j] = 0;
                }
                std::vector<int> kept;
                for (size_t j = 0; j < ons.size(); ++j)
                    if (keep[j])
                        kept.push_back (ons[j]);
                ons.swap (kept);
            }
            for (size_t i = 0; i < ons.size(); ++i)
            {
                const auto t0 = ons[i];
                const auto u0 = t0 + dtRefine (on, T, t0, l);
                const auto nxt = i + 1 < ons.size() ? ons[i + 1] : T;
                const auto lf = std::lower_bound (lows.begin(), lows.end(), t0 + 1);
                const auto eFr = lf != lows.end() ? *lf : T;
                const auto of = std::lower_bound (offs.begin(), offs.end(), t0 + dtOffsetMinFrames);
                const auto eOff = of != offs.end() ? *of : T;
                double u1;
                if (eOff < T && eOff <= juce::jmin (eFr, nxt))
                    u1 = eOff + dtRefine (off, T, eOff, l);
                else if (eFr <= nxt)
                    u1 = eFr - 0.5;
                else
                    u1 = nxt + (nxt < T ? dtRefine (on, T, nxt, l) : 0.0);
                TranscribedNote n;
                n.start = u0 * dtHop;
                n.end = juce::jmax (u1 * dtHop, u0 * dtHop + dtShortest);
                n.pitch = dtLowestKey + l;
                const auto tf = juce::jlimit (0, T - 1, (int) std::lround (n.start / dtHop));
                n.amplitude = at (on, tf, l);
                notes.push_back (n);
            }
        }
        std::sort (notes.begin(), notes.end(), [] (const TranscribedNote& a, const TranscribedNote& b)
        {
            if (a.start != b.start) return a.start < b.start;
            if (a.end != b.end) return a.end < b.end;
            return a.pitch < b.pitch;
        });
        return notes;
    }

    bool dettatoNotes (const juce::AudioBuffer<float>& sound, double rate, const juce::File& folder, const DettatoOptions& options,
                       const std::function<bool (double)>& progress, std::vector<TranscribedNote>& notes, juce::String& error)
    {
        juce::ScopedNoDenormals noDenormals;
        if (! StemRuntime::isAvailable())
        {
            error = StemRuntime::describe();
            return false;
        }
        const auto file = dettatoModelFile (folder);
        if (! file.existsAsFile())
        {
            error = "the note model (dettato.onnx) isn't downloaded yet: SEPARATE STEMS' DOWNLOAD THE MODELS gets it.";
            return false;
        }
        // 16 kHz mono
        const auto at16 = resampleSound (sound, rate, (double) dtRate);
        const auto n = at16.getNumSamples();
        std::vector<float> audio ((size_t) n, 0.0f);
        for (int c = 0; c < at16.getNumChannels(); ++c)
        {
            const auto* p = at16.getReadPointer (c);
            for (int i = 0; i < n; ++i)
                audio[(size_t) i] += p[i] / (float) at16.getNumChannels();
        }
        // core.py's _layout: the frames, the windows' starts, half a window of silence before
        const auto T = (int) std::ceil ((double) n / dtRate / dtHop);
        const auto step = options.faster ? dtWindow / 2 : dtWindow / 4;
        const auto pad = dtWindow / 2;
        const auto gPad = (int) std::lround (pad / (double) dtRate / dtHop);
        std::vector<float> padded ((size_t) (pad + n + pad + dtWindow), 0.0f);
        std::copy (audio.begin(), audio.end(), padded.begin() + pad);
        std::vector<int> starts;
        for (int s0 = 0; s0 < n + pad; s0 += step)
            starts.push_back (s0);
        std::vector<float> taper ((size_t) dtFrames);
        for (int k = 0; k < dtFrames; ++k)
            taper[(size_t) k] = (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * (k + 1) / (dtFrames + 1)));   // np.hanning (Fw + 2)[1:-1]

        StemOptions o;
        o.graphicsCard = options.graphicsCard;
        o.threads = options.threads;
        for (;;)
        {
            Model m;
            if (! openModel (file, o, m, error))
                return false;
            const auto onCard = m.device.startsWith ("the graphics card");
            std::array<std::vector<float>, dtMaps> sum;
            for (auto& s : sum)
                s.assign ((size_t) juce::jmax (1, T) * dtKeys, 0.0f);
            std::vector<float> weight ((size_t) juce::jmax (1, T), 0.0f);
            try
            {
                for (size_t w = 0; w < starts.size(); ++w)
                {
                    const auto s0 = starts[w];
                    std::vector<Tensor> in (1);
                    in[0].shape = { 1, dtWindow };
                    in[0].data.assign (padded.begin() + s0, padded.begin() + s0 + dtWindow);
                    auto out = run (m, in);
                    const auto* y = out[0].GetTensorData<float>();   // [1, 6, 400, 88] logits
                    const auto g0 = (int) std::lround (s0 / (double) dtRate / dtHop) - gPad;
                    const auto a = juce::jmax (0, g0), b = juce::jmin (T, g0 + dtFrames);
                    for (int f = a; f < b; ++f)
                    {
                        const auto wt = taper[(size_t) (f - g0)];
                        for (int h = 0; h < dtMaps; ++h)
                        {
                            const auto* row = y + ((size_t) h * dtFrames + (size_t) (f - g0)) * dtKeys;
                            auto* to = sum[(size_t) h].data() + (size_t) f * dtKeys;
                            for (int k = 0; k < dtKeys; ++k)
                                to[k] += wt / (1.0f + std::exp (-row[k]));
                        }
                        weight[(size_t) f] += wt;
                    }
                    if (progress && ! progress ((double) (w + 1) / (double) starts.size() * 0.97))
                    {
                        error = "Cancelled.";
                        return false;
                    }
                }
            }
            catch (const Ort::Exception& e)
            {
                if (! onCard)
                {
                    error = juce::String ("the note model failed: ") + e.what();
                    return false;
                }
                cardStopped() = true;
                o.graphicsCard = false;
                SessionLog::note ("Audio to MIDI: the graphics card failed running dettato (" + juce::String (e.what()) + "): the processor instead");
                continue;
            }
            for (int f = 0; f < T; ++f)
            {
                const auto ws = juce::jmax (1.0e-6f, weight[(size_t) f]);
                for (auto& s : sum)
                    for (int k = 0; k < dtKeys; ++k)
                        s[(size_t) f * dtKeys + (size_t) k] /= ws;
            }
            notes = dettatoDecode (sum[0], sum[1], sum[2], T, dtOnsetTh);
            auto second = dettatoDecode (sum[3], sum[4], sum[5], T, dtSecondTh);
            notes.insert (notes.end(), second.begin(), second.end());
            std::stable_sort (notes.begin(), notes.end(), [] (const TranscribedNote& a, const TranscribedNote& b)
            {
                if (a.start != b.start) return a.start < b.start;
                if (a.end != b.end) return a.end < b.end;
                return a.pitch < b.pitch;
            });
            if (progress)
                progress (1.0);
            return true;
        }
    }
}

namespace pr7s
{
    std::vector<TranscribedNote> leaveOutOvertones (const std::vector<TranscribedNote>& notes, float ratio)
    {
        static constexpr int intervals[] { 12, 19, 24, 28, 31, 34, 36 };
        std::vector<TranscribedNote> kept;
        for (const auto& n : notes)
        {
            auto ghost = false;
            for (const auto& under : notes)
            {
                if (&under == &n || under.amplitude * ratio <= n.amplitude)
                    continue;
                // sounding as it starts (or starting within a frame after it)
                if (under.start > n.start + 0.012 || under.end <= n.start)
                    continue;
                const auto gap = n.pitch - under.pitch;
                if (std::find (std::begin (intervals), std::end (intervals), gap) != std::end (intervals))
                {
                    ghost = true;
                    break;
                }
            }
            if (! ghost)
                kept.push_back (n);
        }
        return kept;
    }
}

// ---- (0.280.0) Drums: ADTOF ---------------------------------------------------------------------------------
namespace pr7s
{
    namespace
    {
        constexpr int adRate = 44100, adFft = 2048, adHop = 441, adBins = adFft / 2;
        constexpr float adThresholds[numDrumKinds] { 0.22f, 0.24f, 0.32f, 0.22f, 0.30f };   // FRAME_RNN_THRESHOLDS

        // audio.py's _setup_filterbank: the FFT bins nearest 20 Hz x 2^(k/12) up to 20 kHz, kept rising, then a
        // triangle from each to the one after next, each normalised to sum 1.
        struct DrumFilterbank
        {
            std::vector<std::vector<std::pair<int, float>>> filters;   // (bin, weight)
            std::vector<double> centres;                               // Hz
        };

        const DrumFilterbank& drumFilterbank()
        {
            static const DrumFilterbank fb = []
            {
                std::vector<double> targets;
                for (double f = 20.0; f <= 20000.0 * (1.0 + 1e-12); f *= std::pow (2.0, 1.0 / 12.0))
                    targets.push_back (f);
                std::vector<int> bins;
                for (const auto f : targets)
                {
                    int best = 0;
                    double bestGap = 1e300;
                    for (int k = 0; k < adBins; ++k)
                    {
                        const auto gap = std::abs ((double) k * adRate / adFft - f);
                        if (gap < bestGap) { bestGap = gap; best = k; }   // (argmin: the first of equals)
                    }
                    if (bins.empty() || best > bins.back())
                        bins.push_back (best);
                }
                DrumFilterbank made;
                for (size_t i = 0; i + 2 < bins.size(); ++i)
                {
                    const auto left = bins[i], centre = bins[i + 1], right = bins[i + 2];
                    std::vector<float> w ((size_t) adBins, 0.0f);
                    if (right - left < 2)
                    {
                        if (left >= 0 && left < adBins)
                            w[(size_t) left] = 1.0f;
                    }
                    else
                    {
                        for (int b = left; b < centre; ++b)
                            w[(size_t) b] = (float) (b - left) / (float) (centre - left);
                        if (centre < adBins)
                            w[(size_t) centre] = 1.0f;
                        for (int b = centre + 1; b < juce::jmin (right, adBins); ++b)
                            w[(size_t) b] = (float) (right - b) / (float) (right - centre);
                    }
                    float sum = 0.0f;
                    for (const auto x : w)
                        sum += x;
                    if (sum == 0.0f)
                        sum = 1.0f;
                    std::vector<std::pair<int, float>> filter;
                    for (int b = 0; b < adBins; ++b)
                        if (w[(size_t) b] != 0.0f)
                            filter.push_back ({ b, w[(size_t) b] / sum });
                    made.filters.push_back (std::move (filter));
                    made.centres.push_back ((double) centre * adRate / adFft);
                }
                return made;
            }();
            return fb;
        }

        // Each drum's own frequencies, for our velocities.
        std::pair<double, double> drumBand (DrumKind k)
        {
            switch (k)
            {
                case DrumKind::kick:    return { 35.0, 130.0 };
                case DrumKind::snare:   return { 150.0, 3000.0 };
                case DrumKind::toms:    return { 70.0, 500.0 };
                case DrumKind::hihat:   return { 6000.0, 16000.0 };
                case DrumKind::cymbals: return { 4000.0, 16000.0 };
            }
            return { 20.0, 20000.0 };
        }
    }

    int drumKindGmNote (DrumKind k)
    {
        static constexpr int notes[] { 35, 38, 47, 42, 49 };
        return notes[(int) k];
    }

    juce::File drumModelFile (const juce::File& folder) { return folder.getChildFile ("adtof_drums.onnx"); }

    std::vector<float> drumSpectrogram (const std::vector<float>& x, int& frames)
    {
        const auto& fb = drumFilterbank();
        const auto bands = (int) fb.filters.size();
        const auto n = (int) x.size();
        frames = 1 + n / adHop;   // librosa, centred
        std::vector<float> out ((size_t) frames * (size_t) bands, 0.0f);
        std::vector<float> window ((size_t) adFft);
        for (int i = 0; i < adFft; ++i)
            window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (adFft - 1)));   // np.hanning
        juce::dsp::FFT fft (11);
        std::vector<float> buffer ((size_t) adFft * 2);
        std::vector<float> magnitude ((size_t) adBins);
        for (int t = 0; t < frames; ++t)
        {
            std::fill (buffer.begin(), buffer.end(), 0.0f);
            const auto start = t * adHop - adFft / 2;   // pad_mode constant: silence outside
            for (int i = 0; i < adFft; ++i)
            {
                const auto j = start + i;
                if (j >= 0 && j < n)
                    buffer[(size_t) i] = x[(size_t) j] * window[(size_t) i];
            }
            fft.performRealOnlyForwardTransform (buffer.data(), true);
            for (int b = 0; b < adBins; ++b)
                magnitude[(size_t) b] = std::hypot (buffer[(size_t) (2 * b)], buffer[(size_t) (2 * b + 1)]);
            for (int f = 0; f < bands; ++f)
            {
                float sum = 0.0f;
                for (const auto& [bin, w] : fb.filters[(size_t) f])
                    sum += w * magnitude[(size_t) bin];
                out[(size_t) t * (size_t) bands + (size_t) f] = std::log10 (1.0f + sum);
            }
        }
        return out;
    }

    bool drumActivations (const std::vector<float>& spectrogram, int frames, const juce::File& file,
                          std::vector<float>& activations, juce::String& error)
    {
        if (! StemRuntime::isAvailable())
        {
            error = StemRuntime::describe();
            return false;
        }
        if (! file.existsAsFile())
        {
            error = "the drum model (" + file.getFileName() + ") isn't downloaded yet: SEPARATE STEMS' DOWNLOAD THE MODELS gets it.";
            return false;
        }
        const auto bands = (int) drumFilterbank().filters.size();
        try
        {
            StemOptions o;
            o.graphicsCard = false;
            Model m;
            if (! openModel (file, o, m, error))
                return false;
            activations.assign ((size_t) frames * numDrumKinds, 0.0f);
            // Pieces of a minute, two seconds of context either side (the GRUs read both ways); one piece when short.
            constexpr int piece = 6000, context = 200;
            for (int from = 0; from < frames; from += piece)
            {
                const auto to = juce::jmin (frames, from + piece);
                const auto a = juce::jmax (0, from - context), b = juce::jmin (frames, to + context);
                std::vector<Tensor> in (1);
                in[0].shape = { 1, b - a, bands, 1 };
                in[0].data.assign (spectrogram.begin() + (std::ptrdiff_t) a * bands, spectrogram.begin() + (std::ptrdiff_t) b * bands);
                auto out = run (m, in);
                const auto* y = out[0].GetTensorData<float>();
                for (int t = from; t < to; ++t)
                    for (int c = 0; c < numDrumKinds; ++c)
                        activations[(size_t) t * numDrumKinds + (size_t) c] = y[(size_t) (t - a) * numDrumKinds + (size_t) c];
            }
            return true;
        }
        catch (const Ort::Exception& e)
        {
            error = juce::String ("the drum model failed: ") + e.what();
        }
        return false;
    }

    std::vector<int> pickDrumPeaks (const std::vector<float>& act, float threshold)
    {
        // madmom's NotePeakPickingProcessor at 100 fps as ADTOF-pytorch has it: less the average of the 10 frames
        // before to the 1 after (edges repeated), at least 0; a peak is the largest of the 2 before to the 1
        // after and at or over the threshold; peaks within 2 frames of the last joined (the largest kept).
        const auto n = (int) act.size();
        const auto at = [&] (int i) { return act[(size_t) juce::jlimit (0, n - 1, i)]; };
        std::vector<float> proc ((size_t) n);
        for (int t = 0; t < n; ++t)
        {
            float sum = 0.0f;
            for (int k = -10; k <= 1; ++k)
                sum += at (t + k);
            proc[(size_t) t] = std::max (0.0f, act[(size_t) t] - sum / 12.0f);
        }
        const auto procAt = [&] (int i) { return proc[(size_t) juce::jlimit (0, n - 1, i)]; };
        std::vector<int> peaks;
        for (int t = 0; t < n; ++t)
        {
            auto most = procAt (t - 2);
            for (int k = -1; k <= 1; ++k)
                most = std::max (most, procAt (t + k));
            if (proc[(size_t) t] >= most && proc[(size_t) t] >= threshold)
                peaks.push_back (t);
        }
        std::vector<int> kept;
        size_t g = 0;
        while (g < peaks.size())
        {
            auto best = peaks[g];
            auto last = peaks[g];
            size_t h = g + 1;
            while (h < peaks.size() && peaks[h] - last <= 2)
            {
                if (proc[(size_t) peaks[h]] > proc[(size_t) best])
                    best = peaks[h];
                last = peaks[h];
                ++h;
            }
            kept.push_back (best);
            g = h;
        }
        return kept;
    }

    bool transcribeDrums (const juce::AudioBuffer<float>& sound, double rate, const juce::File& folder,
                          const std::function<bool (double)>& progress, std::vector<DrumHit>& hits, juce::String& error)
    {
        juce::ScopedNoDenormals noDenormals;
        const auto stop = [&] (double done)
        {
            if (progress && ! progress (done))
            {
                error = "Cancelled.";
                return true;
            }
            return false;
        };
        if (stop (0.0))
            return false;
        juce::AudioBuffer<float> mono (1, juce::jmax (1, sound.getNumSamples()));
        mono.clear();
        for (int c = 0; c < sound.getNumChannels(); ++c)
            mono.addFrom (0, 0, sound, c, 0, sound.getNumSamples(), 1.0f / (float) juce::jmax (1, sound.getNumChannels()));
        const auto at44 = resampleSound (mono, rate, adRate);
        const std::vector<float> x (at44.getReadPointer (0), at44.getReadPointer (0) + at44.getNumSamples());
        int frames = 0;
        const auto spectrogram = drumSpectrogram (x, frames);
        if (stop (0.2))
            return false;
        std::vector<float> act;
        if (! drumActivations (spectrogram, frames, drumModelFile (folder), act, error))
            return false;
        if (stop (0.9))
            return false;

        // Our velocities: the level of the drum's own frequencies over the hit's first 30 ms.
        const auto& fb = drumFilterbank();
        const auto bands = (int) fb.filters.size();
        hits.clear();
        for (int k = 0; k < numDrumKinds; ++k)
        {
            std::vector<float> one ((size_t) frames);
            for (int t = 0; t < frames; ++t)
                one[(size_t) t] = act[(size_t) t * numDrumKinds + (size_t) k];
            const auto [low, high] = drumBand ((DrumKind) k);
            std::vector<std::pair<int, double>> found;   // frame, dB
            for (const auto t : pickDrumPeaks (one, adThresholds[k]))
            {
                double most = 0.0;
                for (int u = t; u < juce::jmin (frames, t + 3); ++u)
                {
                    double sum = 0.0;
                    for (int f = 0; f < bands; ++f)
                        if (fb.centres[(size_t) f] >= low && fb.centres[(size_t) f] <= high)
                            sum += std::pow (10.0, (double) spectrogram[(size_t) u * (size_t) bands + (size_t) f]) - 1.0;
                    most = std::max (most, sum);
                }
                found.push_back ({ t, 20.0 * std::log10 (most + 1e-9) });
            }
            double loudest = -1e9;
            for (const auto& f : found)
                loudest = std::max (loudest, f.second);
            for (const auto& [t, db] : found)
            {
                const auto v = juce::jlimit (0.0, 1.0, 1.0 + (db - loudest) / 30.0);
                hits.push_back ({ t / 100.0, (DrumKind) k, (float) juce::jlimit (0.08, 1.0, 0.3 + 0.7 * v) });
            }
        }
        std::stable_sort (hits.begin(), hits.end(), [] (const DrumHit& a, const DrumHit& b)
        {
            return a.time != b.time ? a.time < b.time : (int) a.kind < (int) b.kind;
        });
        if (progress)
            progress (1.0);
        return true;
    }

    // ---- (0.314.0) SwiftF0 ----------------------------------------------------------------------------------

    namespace
    {
        constexpr int sfRate = 16000, sfHop = 256, sfWindowFrames = 1875, sfLeftFrames = 11, sfLookaheadFrames = 10;
        constexpr float sfSilencePeak = 1.0e-3f;

        juce::File& pitchModelForTests() { static juce::File f; return f; }

        // One session for the run (opening takes ~20 ms; ORACLE asks for every recording it opens).
        struct PitchSession
        {
            std::mutex lock;
            juce::File file;
            Model model;
        };
        PitchSession& pitchSession() { static PitchSession s; return s; }
    }

    juce::File pitchModelFile()
    {
        if (pitchModelForTests() != juce::File())
            return pitchModelForTests();
        return juce::File::getSpecialLocation (juce::File::currentExecutableFile).getSiblingFile ("swift_f0.onnx");
    }

    void setPitchModelForTests (const juce::File& f) { pitchModelForTests() = f; }

    bool isAiPitchAvailable() { return pitchModelFile().existsAsFile() && StemRuntime::isAvailable(); }

    bool findAiPitch (const juce::AudioBuffer<float>& sound, double rate, float lowHz, float highHz,
                      AiPitchFrames& result, juce::String& error)
    {
        result.hz.clear();
        result.confidence.clear();
        if (! StemRuntime::isAvailable())
        {
            error = StemRuntime::describe();
            return false;
        }
        const auto file = pitchModelFile();
        if (! file.existsAsFile())
        {
            error = "the pitch model isn't beside the app (" + file.getFullPathName() + ").";
            return false;
        }
        const auto n = sound.getNumSamples();
        if (n <= 0 || sound.getNumChannels() == 0 || rate <= 0.0)
        {
            error = "there's no sound.";
            return false;
        }
        juce::AudioBuffer<float> mono (1, n);
        mono.clear();
        for (int c = 0; c < sound.getNumChannels(); ++c)
            mono.addFrom (0, 0, sound, c, 0, n, 1.0f / (float) sound.getNumChannels());
        const auto at16 = resampleSound (mono, rate, sfRate);
        const auto* signal = at16.getReadPointer (0);
        const auto length = at16.getNumSamples();
        if (length <= 0)
        {
            error = "the sound is too short.";
            return false;
        }
        auto fmin = juce::jlimit (AiPitchFrames::lowestHz, AiPitchFrames::highestHz, lowHz);
        auto fmax = juce::jlimit (fmin, AiPitchFrames::highestHz, highHz);

        auto& session = pitchSession();
        const std::lock_guard<std::mutex> hold (session.lock);
        try
        {
            if (session.model.session == nullptr || session.file != file)
            {
                session.model = {};
                StemOptions o;
                o.graphicsCard = false;   // (a tiny model: a minute of singing in a fraction of a second)
                if (! openModel (file, o, session.model, error))
                    return false;
                session.file = file;
            }
            auto& m = session.model;
            const auto frames = juce::jmax (1, length / sfHop);
            result.hz.assign ((size_t) frames, 0.0f);
            result.confidence.assign ((size_t) frames, 0.0f);
            const auto memory = Ort::MemoryInfo::CreateCpu (OrtArenaAllocator, OrtMemTypeDefault);
            for (int start = 0; start < frames; start += sfWindowFrames)
            {
                const auto end = juce::jmin (start + sfWindowFrames, frames);
                const auto left = juce::jmax (0, start - sfLeftFrames);
                const auto from = left * sfHop;
                const auto to = end < frames ? juce::jmin (length, (end + sfLookaheadFrames) * sfHop) : length;
                std::vector<float> window (signal + from, signal + to);
                const std::array<int64_t, 2> shape { 1, (int64_t) window.size() };
                std::vector<Ort::Value> values;
                std::vector<const char*> names;
                for (const auto& name : m.inputs)
                {
                    names.push_back (name.c_str());
                    if (name == "audio")
                        values.push_back (Ort::Value::CreateTensor<float> (memory, window.data(), window.size(), shape.data(), shape.size()));
                    else if (name == "fmin")
                        values.push_back (Ort::Value::CreateTensor<float> (memory, &fmin, 1, nullptr, 0));
                    else if (name == "fmax")
                        values.push_back (Ort::Value::CreateTensor<float> (memory, &fmax, 1, nullptr, 0));
                    else
                    {
                        error = file.getFileName() + " isn't the pitch model expected.";
                        return false;
                    }
                }
                const char* outs[] = { "pitch", "confidence" };
                auto out = m.session->Run (Ort::RunOptions { nullptr }, names.data(), values.data(), values.size(), outs, 2);
                const auto read = [] (Ort::Value& v, std::vector<float>& into)
                {
                    const auto info = v.GetTensorTypeAndShapeInfo();
                    const auto count = info.GetElementCount();
                    into.resize (count);
                    if (info.GetElementType() == ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE)
                        for (size_t i = 0; i < count; ++i)
                            into[i] = (float) v.GetTensorData<double>()[i];
                    else
                        std::copy (v.GetTensorData<float>(), v.GetTensorData<float>() + count, into.begin());
                };
                std::vector<float> pitch, confidence;
                read (out[0], pitch);
                read (out[1], confidence);
                // The silence gate on this window's own hops (as its _run), then this window's frames kept.
                for (int f = start; f < end; ++f)
                {
                    const auto local = f - left;
                    if (local < 0 || local >= (int) confidence.size() || local >= (int) pitch.size())
                        continue;
                    auto peak = 0.0f;
                    for (int k = from + local * sfHop, last = juce::jmin (length, k + sfHop); k < last; ++k)
                        peak = juce::jmax (peak, std::abs (signal[k]));
                    const auto c = peak < sfSilencePeak ? 0.0f : confidence[(size_t) local];
                    const auto p = pitch[(size_t) local];
                    result.confidence[(size_t) f] = c;
                    result.hz[(size_t) f] = c >= 0.5f && std::isfinite (p) && p > 0.0f ? p : 0.0f;
                }
            }
            return true;
        }
        catch (const Ort::Exception& e)
        {
            session.model = {};
            error = juce::String ("the pitch model failed: ") + e.what();
        }
        return false;
    }

    // ---- (0.316.0) The AI voice engine's network ---------------------------------------------------------------

    namespace
    {
        PitchSession& voiceSession() { static PitchSession s; return s; }
    }

    bool runVoiceModel (const std::vector<float>& mel, const std::vector<float>& f0, int frames, const juce::File& file,
                        std::vector<float>& wave, juce::String& error)
    {
        wave.clear();
        if (! StemRuntime::isAvailable())
        {
            error = StemRuntime::describe();
            return false;
        }
        if (! file.existsAsFile())
        {
            error = "the voice engine isn't downloaded (" + file.getFullPathName() + ").";
            return false;
        }
        if (frames <= 0 || mel.size() != (size_t) frames * voiceMels || f0.size() != (size_t) frames)
        {
            error = "the voice engine was given nothing to sing.";
            return false;
        }
        auto& session = voiceSession();
        const std::lock_guard<std::mutex> hold (session.lock);
        const auto attempt = [&] (bool card) -> bool
        {
            if (session.model.session == nullptr || session.file != file)
            {
                session.model = {};
                StemOptions o;
                o.graphicsCard = card;   // (DirectML when there's a card: several times quicker than the processor)
                if (! openModel (file, o, session.model, error))
                    return false;
                session.file = file;
            }
            auto& m = session.model;
            std::vector<Tensor> in (2);
            for (size_t i = 0; i < m.inputs.size() && i < 2; ++i)
            {
                if (m.inputs[i] == "mel")
                    in[i] = { mel, { 1, frames, voiceMels } };
                else if (m.inputs[i] == "f0")
                    in[i] = { f0, { 1, frames } };
                else
                {
                    error = file.getFileName() + " isn't the voice engine expected.";
                    return false;
                }
            }
            auto out = run (m, in);
            const auto count = out[0].GetTensorTypeAndShapeInfo().GetElementCount();
            const auto* data = out[0].GetTensorData<float>();
            wave.assign (data, data + count);
            return true;
        };
        try
        {
            return attempt (! cardStopped().load());
        }
        catch (const Ort::Exception& e)
        {
            // (as 0.282.0's stems) A card that stopped answering: the processor from now on.
            const auto wasCard = session.model.device.contains ("graphics card");
            session.model = {};
            if (! wasCard)
            {
                error = juce::String ("the voice engine failed: ") + e.what();
                return false;
            }
            cardStopped() = true;
            SessionLog::note ("ORACLE's voice engine: the graphics card stopped (" + juce::String (e.what()) + "): the processor instead");
            try
            {
                return attempt (false);
            }
            catch (const Ort::Exception& again)
            {
                session.model = {};
                error = juce::String ("the voice engine failed: ") + again.what();
            }
        }
        return false;
    }
}
