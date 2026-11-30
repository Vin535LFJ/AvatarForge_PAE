#pragma once

// Additive texture decoding for the PBR appearance pass (Demo Level 2). Decodes
// an in-memory PNG/JPEG (e.g. a CC0 MakeHuman skin atlas) to RGBA8 via stb_image.
// Does not touch the frozen 64B vertex format / UBO / JNI ABI.

#include <cstdint>
#include <string>
#include <vector>

namespace pae {

struct DecodedImage {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> rgba;  // width*height*4, top-to-bottom
};

// Decode image bytes to RGBA8. Returns false on failure.
bool decodeImage(const std::string& bytes, DecodedImage& out);

} // namespace pae