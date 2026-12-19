#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

namespace pr7s
{
    // (0.346.0, the owner: audio from outside the MediaBay imported at the song's sample rate
    // and tempo, as the other DAW does.) Its manual, Audio File Import > Setting up Audio File
    // Import Options, Import Options Dialog for Audio Files, On Import Audio Files Settings and
    // Tempo Matching Audio > Musical Mode, read in full:
    //   - Copy File to Project Folder: the clip refers to a copy in the song's audio folder; off,
    //     to the file where it is ("external"). A compressed file (MP3, Ogg) is always written out
    //     as a WAV (the manual: every compressed format but FLAC).
    //   - Convert to Project Settings: the file is converted when its sample rate or bit depth
    //     differs from the project's (for one file, which of the two can be chosen); a converted
    //     file always goes into the folder.
    //   - Split Channels: a stereo file becomes a mono file per side, each on its own track,
    //     named by the Name Format.
    //   - Import Files on One Track (several files).
    //   - Preferences > Editing > Audio > On Import Audio Files: Open Options Dialog (the box on
    //     every import, with Do not ask again) or Use Settings.
    //   - Musical Mode is turned on by itself only for ACID loops (a tempo and length inside the
    //     file): the loop then follows the song's tempo. Nothing else is stretched: a vocal goes
    //     in at its own speed there too.
    // The project's settings here: the engine's sample rate and 24-bit (what the studio records).
    struct AudioImportOptions
    {
        bool copyToFolder = true;
        bool convertRate = true;         // to the song's sample rate
        bool convertBits = true;         // to 24-bit
        bool splitChannels = false;
        int nameFormat = 0;              // splitChannels' names: see splitNameFormats()
        bool followTempo = true;         // a loop with its tempo inside (ACID, Apple loop) follows the song
        bool guessTempo = false;         // (ours) also a tempo from the name, or by listening
        // (0.347.0) The tempo these files were recorded at, typed for this import only (never saved):
        // 20-400 fits each file to the song from it, whatever it says inside; 0 none.
        double fileBpm = 0.0;
        bool operator== (const AudioImportOptions&) const = default;

        juce::String toString() const;
        static AudioImportOptions fromString (const juce::String&);
    };

    // The split files' names: "Vocal-L" / "Vocal-R" and the like.
    const juce::StringArray& splitNameFormats();     // shown in the box
    juce::String splitName (const juce::String& base, int format, bool right);

    // What a file says about its own tempo (ACID in a WAV, an Apple loop in an AIFF). Beats 0:
    // nothing usable (no info, or a one-shot).
    struct LoopInfo
    {
        double beats = 0.0, bpm = 0.0;
    };
    LoopInfo loopInfoOf (const juce::AudioFormatReader&);

    // A sample-rate conversion for files: a Kaiser-windowed sinc (32 zero crossings each side),
    // its cut-off below the lower of the two Nyquists. The same length in seconds.
    juce::AudioBuffer<float> convertRate (const juce::AudioBuffer<float>&, double from, double to);

    // The bit depth a reader's file holds, as the studio counts it: 32 means 32-bit float.
    int bitsOf (const juce::AudioFormatReader&);
}
