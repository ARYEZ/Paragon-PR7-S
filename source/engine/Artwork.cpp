#include "Artwork.h"

namespace pr7s
{
    namespace
    {
        bool isJpeg (const juce::MemoryBlock& d)
        {
            const auto* b = static_cast<const juce::uint8*> (d.getData());
            return d.getSize() > 3 && b[0] == 0xFF && b[1] == 0xD8;
        }

        bool isPng (const juce::MemoryBlock& d)
        {
            const auto* b = static_cast<const juce::uint8*> (d.getData());
            return d.getSize() > 8 && b[0] == 0x89 && b[1] == 'P' && b[2] == 'N' && b[3] == 'G';
        }

        void put32 (juce::MemoryOutputStream& out, juce::uint32 v)
        {
            out.writeByte ((char) ((v >> 24) & 0xff));
            out.writeByte ((char) ((v >> 16) & 0xff));
            out.writeByte ((char) ((v >> 8) & 0xff));
            out.writeByte ((char) (v & 0xff));
        }

        juce::uint32 get32 (const juce::uint8* p)
        {
            return ((juce::uint32) p[0] << 24) | ((juce::uint32) p[1] << 16) | ((juce::uint32) p[2] << 8) | (juce::uint32) p[3];
        }

        // A FLAC metadata block in the file: where its header starts, its type, its length.
        struct Block { size_t at = 0; int type = 0; size_t length = 0; bool last = false; };

        bool blocksOf (const juce::MemoryBlock& file, std::vector<Block>& blocks, size_t& audioAt)
        {
            const auto* b = static_cast<const juce::uint8*> (file.getData());
            const auto size = file.getSize();
            if (size < 8 || std::memcmp (b, "fLaC", 4) != 0)
                return false;
            size_t at = 4;
            for (;;)
            {
                if (at + 4 > size)
                    return false;
                Block block;
                block.at = at;
                block.last = (b[at] & 0x80) != 0;
                block.type = b[at] & 0x7f;
                block.length = ((size_t) b[at + 1] << 16) | ((size_t) b[at + 2] << 8) | (size_t) b[at + 3];
                if (at + 4 + block.length > size)
                    return false;
                blocks.push_back (block);
                at += 4 + block.length;
                if (block.last)
                    break;
            }
            audioAt = at;
            return ! blocks.empty() && blocks.front().type == 0;   // STREAMINFO first, as the format asks
        }
    }

    Artwork loadArtwork (const juce::File& file, juce::String& error, int largestSide, size_t mostBytes)
    {
        Artwork art;
        juce::MemoryBlock bytes;
        if (! file.existsAsFile() || ! file.loadFileAsData (bytes) || bytes.isEmpty())
        {
            error = "Couldn't read the artwork " + file.getFullPathName();
            return {};
        }
        auto image = juce::ImageFileFormat::loadFrom (bytes.getData(), bytes.getSize());
        if (! image.isValid())
        {
            error = "The artwork isn't a picture this studio can read (JPEG, PNG or GIF): " + file.getFileName();
            return {};
        }
        const auto jpeg = isJpeg (bytes), png = isPng (bytes);
        const auto longest = juce::jmax (image.getWidth(), image.getHeight());
        if ((jpeg || png) && longest <= largestSide && bytes.getSize() <= mostBytes)
        {
            art.data = std::move (bytes);
            art.mime = jpeg ? "image/jpeg" : "image/png";
            art.width = image.getWidth();
            art.height = image.getHeight();
            art.depth = png && image.hasAlphaChannel() ? 32 : 24;
            return art;
        }
        // Too big, or another kind: a JPEG fitted into largestSide.
        if (longest > largestSide)
        {
            const auto scale = (double) largestSide / (double) longest;
            image = image.rescaled (juce::jmax (1, juce::roundToInt (image.getWidth() * scale)),
                                    juce::jmax (1, juce::roundToInt (image.getHeight() * scale)),
                                    juce::Graphics::highResamplingQuality);
        }
        if (image.hasAlphaChannel())   // JPEG has no transparency: over black, as players show it
        {
            juce::Image flat (juce::Image::RGB, image.getWidth(), image.getHeight(), true);
            juce::Graphics g (flat);
            g.fillAll (juce::Colours::black);
            g.drawImageAt (image, 0, 0);
            image = flat;
        }
        juce::MemoryOutputStream out (art.data, false);
        juce::JPEGImageFormat format;
        format.setQuality (0.92f);
        if (! format.writeImageToStream (image, out))
        {
            error = "Couldn't make a JPEG of the artwork " + file.getFileName();
            return {};
        }
        out.flush();
        art.mime = "image/jpeg";
        art.width = image.getWidth();
        art.height = image.getHeight();
        art.depth = 24;
        return art;
    }

    bool addFlacPicture (const juce::File& flac, const Artwork& art, juce::String& error)
    {
        if (art.isEmpty())
            return true;
        juce::MemoryBlock file;
        if (! flac.loadFileAsData (file))
        {
            error = "Couldn't read " + flac.getFullPathName();
            return false;
        }
        std::vector<Block> blocks;
        size_t audioAt = 0;
        if (! blocksOf (file, blocks, audioAt))
        {
            error = flac.getFileName() + " isn't a FLAC file this studio can add a picture to.";
            return false;
        }
        // The PICTURE block's body (the FLAC format's METADATA_BLOCK_PICTURE).
        juce::MemoryOutputStream picture;
        put32 (picture, 3);   // the front cover
        const auto mime = art.mime.toStdString();
        put32 (picture, (juce::uint32) mime.size());
        picture.write (mime.data(), mime.size());
        put32 (picture, 0);   // no description
        put32 (picture, (juce::uint32) art.width);
        put32 (picture, (juce::uint32) art.height);
        put32 (picture, (juce::uint32) art.depth);
        put32 (picture, 0);   // not an indexed-colour picture
        put32 (picture, (juce::uint32) art.data.getSize());
        picture.write (art.data.getData(), art.data.getSize());
        if (picture.getDataSize() >= (1u << 24))
        {
            error = "The artwork is too big for a FLAC file (16 MB at most).";
            return false;
        }

        // STREAMINFO, the new picture, the other blocks but old pictures; the last one marked last.
        const auto* b = static_cast<const juce::uint8*> (file.getData());
        std::vector<std::pair<int, juce::MemoryBlock>> kept;   // type, body
        for (size_t i = 0; i < blocks.size(); ++i)
        {
            if (blocks[i].type == 6)
                continue;
            kept.push_back ({ blocks[i].type, juce::MemoryBlock (b + blocks[i].at + 4, blocks[i].length) });
            if (i == 0)
                kept.push_back ({ 6, picture.getMemoryBlock() });
        }
        juce::MemoryOutputStream out;
        out.write ("fLaC", 4);
        for (size_t i = 0; i < kept.size(); ++i)
        {
            const auto length = kept[i].second.getSize();
            out.writeByte ((char) ((i + 1 == kept.size() ? 0x80 : 0) | kept[i].first));
            out.writeByte ((char) ((length >> 16) & 0xff));
            out.writeByte ((char) ((length >> 8) & 0xff));
            out.writeByte ((char) (length & 0xff));
            out.write (kept[i].second.getData(), length);
        }
        out.write (b + audioAt, file.getSize() - audioAt);

        juce::TemporaryFile temp (flac);
        if (! temp.getFile().replaceWithData (out.getData(), out.getDataSize()) || ! temp.overwriteTargetFileWithTemporary())
        {
            error = "Couldn't write the artwork into " + flac.getFullPathName();
            return false;
        }
        return true;
    }

    std::vector<Artwork> readFlacPictures (const juce::File& flac)
    {
        std::vector<Artwork> found;
        juce::MemoryBlock file;
        std::vector<Block> blocks;
        size_t audioAt = 0;
        if (! flac.loadFileAsData (file) || ! blocksOf (file, blocks, audioAt))
            return found;
        const auto* b = static_cast<const juce::uint8*> (file.getData());
        for (const auto& block : blocks)
        {
            if (block.type != 6 || block.length < 32)
                continue;
            const auto* p = b + block.at + 4;
            const auto* end = p + block.length;
            Artwork art;
            p += 4;
            const auto mimeLength = get32 (p); p += 4;
            if (p + mimeLength > end) continue;
            art.mime = juce::String (reinterpret_cast<const char*> (p), mimeLength); p += mimeLength;
            const auto descLength = get32 (p); p += 4 + descLength;
            if (p + 20 > end) continue;
            art.width = (int) get32 (p); art.height = (int) get32 (p + 4); art.depth = (int) get32 (p + 8);
            p += 16;
            const auto length = get32 (p); p += 4;
            if (p + length > end) continue;
            art.data = juce::MemoryBlock (p, length);
            found.push_back (std::move (art));
        }
        return found;
    }
}
