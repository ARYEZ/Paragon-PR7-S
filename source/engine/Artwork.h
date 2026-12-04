#pragma once

#include <juce_graphics/juce_graphics.h>

namespace pr7s
{
    // (0.313.0, the owner asked: "set album artwork when we export a MP3 or flac") A picture carried
    // into an exported file: MP3 in the ID3 v2 tag (an APIC frame, through LAME), FLAC as a PICTURE
    // metadata block (type 3, the front cover), the way players, phones and stores read it.
    struct Artwork
    {
        juce::MemoryBlock data;     // the picture file's bytes: JPEG or PNG
        juce::String mime;          // "image/jpeg" or "image/png"
        int width = 0, height = 0;  // pixels
        int depth = 24;             // bits a pixel
        bool isEmpty() const noexcept { return data.isEmpty(); }
    };

    // The picture as it goes into a file. JPEG and PNG up to `largestSide` pixels and `mostBytes` are
    // kept as they are; anything else JUCE can read (GIF, or a bigger picture) is written as a JPEG
    // fitted into largestSide (our choice: 3000, what music stores ask at most). Empty, with `error`
    // set, when the file can't be read as a picture.
    Artwork loadArtwork (const juce::File&, juce::String& error, int largestSide = 3000, size_t mostBytes = 8 * 1024 * 1024);

    // A FLAC file's PICTURE block (the front cover) put right after its STREAMINFO block; any picture
    // block it had already goes. False (the file untouched) when it isn't a FLAC file or can't be written.
    bool addFlacPicture (const juce::File& flac, const Artwork&, juce::String& error);

    // The pictures a FLAC file holds (tests): each one's mime type and bytes.
    std::vector<Artwork> readFlacPictures (const juce::File& flac);
}
