#include "StemSeparator.h"

#include "SessionLog.h"

#include <juce_dsp/juce_dsp.h>

#define ORT_API_MANUAL_INIT
#include <onnxruntime_cxx_api.h>

#include <cmath>
#include <map>
#include <memory>
#include <mutex>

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
        }
        return "";
    }

    const std::vector<StemModelFile>& stemModelFiles()
    {
        static const std::vector<StemModelFile> files {
            { "bs_roformer_vocals.onnx", "vocals (BS-RoFormer, viperx's)", 645290799 },
            { "htdemucs_ft_drums.onnx",  "drums (Demucs v4 fine-tuned)",   174263437 },
            { "htdemucs_ft_bass.onnx",   "bass (Demucs v4 fine-tuned)",    174263437 },
            { "scnet_xl.onnx",           "drums and bass (SCNet XL)",      214455598 },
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
            const auto useCard = options.graphicsCard && r.appendDml != nullptr;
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
        bool demucsSource (Model& model, const Stereo& x, int source, double overlap, const Progress& progress, Stereo& result)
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
            Stereo sum;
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
                for (int c = 0; c < 2; ++c)
                {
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
            for (int c = 0; c < 2; ++c)
            {
                result[(size_t) c].resize ((size_t) length);
                for (int i = 0; i < length; ++i)
                    result[(size_t) c][(size_t) i] = sum[(size_t) c][(size_t) i] / sumWeight[(size_t) i];
            }
            return true;
        }

        // Demucs's shifts (as its apply_model under separate.py): the sound normalised once by the mono mix's
        // mean and spread; each pass made on it delayed by a share of half a second (silence before it), lined
        // back up and averaged; then the mean and spread put back.
        bool demucsShifted (Model& model, const Stereo& mix, int source, double overlap, int shifts, const Progress& progress, Stereo& result)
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
            std::vector<double> sum[2] { std::vector<double> (length, 0.0), std::vector<double> (length, 0.0) };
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
                Stereo got;
                if (! demucsSource (model, in, source, overlap, [&] (double d) { return progress ((s + d) / shifts); }, got))
                    return false;
                for (int c = 0; c < 2; ++c)
                    for (size_t i = 0; i < length; ++i)
                        sum[c][i] += got[(size_t) c][i + delay];
            }
            for (int c = 0; c < 2; ++c)
            {
                result[(size_t) c].resize (length);
                for (size_t i = 0; i < length; ++i)
                    result[(size_t) c][i] = (float) (sum[c][i] / shifts * scale + mean);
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
        if (const auto missing = missingStemModels (folder); ! missing.empty())
        {
            result.error = "the stem models aren't all in " + folder.getFullPathName() + " (" + missing.front() + " missing).";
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
            constexpr double vocalShare = 0.5, demucsShare = 0.3, scnetShare = 0.2;
            Stereo vocals, rest;
            {
                Model m;
                if (! openModel (folder.getChildFile ("bs_roformer_vocals.onnx"), options, m, result.error))
                    return false;
                result.device = m.device;
                if (! roformerVocals (m, mix, [&] (double d) { return progress (vocalShare * d, "Finding the vocals"); }, vocals))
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
                Model m;
                if (! openModel (folder.getChildFile (which == 0 ? "htdemucs_ft_drums.onnx" : "htdemucs_ft_bass.onnx"), options, m, result.error))
                    return false;
                const auto base = vocalShare + demucsShare * 0.5 * which;
                const juce::String what = which == 0 ? "Finding the drums" : "Finding the bass";
                if (! demucsShifted (m, rest, which, overlap, shifts, [&] (double d) { return progress (base + demucsShare * 0.5 * d, what); },
                                     which == 0 ? demucsDrums : demucsBass))
                    return cancelled();
            }
            Stereo scnetDrums, scnetBass;
            {
                Model m;
                if (! openModel (folder.getChildFile ("scnet_xl.onnx"), options, m, result.error))
                    return false;
                if (! scnetDrumsBass (m, rest, [&] (double d) { return progress (vocalShare + demucsShare + scnetShare * d, "Checking the drums and bass"); },
                                     scnetDrums, scnetBass))
                    return cancelled();
            }
            for (auto& s : result.stems)
                s.setSize (2, (int) length);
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
