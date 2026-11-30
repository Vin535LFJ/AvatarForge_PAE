#include "renderer/gl/TextureLoader.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#include "third_party/stb_image.h"

#include <cstring>

namespace pae {

bool decodeImage(const std::string& bytes, DecodedImage& out) {
    int w = 0, h = 0, comp = 0;
    stbi_uc* data = stbi_load_from_memory(
        reinterpret_cast<const stbi_uc*>(bytes.data()),
        static_cast<int>(bytes.size()), &w, &h, &comp, 4);
    if (!data || w <= 0 || h <= 0) {
        if (data) stbi_image_free(data);
        return false;
    }
    out.width = w;
    out.height = h;
    out.rgba.resize(static_cast<size_t>(w) * h * 4);
    // Flip vertically: stb is top-to-bottom; GL texcoord v=0 is the bottom row,
    // matching the MakeHuman UV convention (v increases upward).
    const size_t rowBytes = static_cast<size_t>(w) * 4;
    for (int y = 0; y < h; ++y) {
        std::memcpy(out.rgba.data() + static_cast<size_t>(y) * rowBytes,
                    data + static_cast<size_t>(h - 1 - y) * rowBytes, rowBytes);
    }
    stbi_image_free(data);
    return true;
}

} // namespace pae