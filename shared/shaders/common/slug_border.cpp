// SPDX-License-Identifier: GPL-3.0-only
// slug_border.h's pictures read, by stb_image (Sean Barrett and others, public domain or MIT: the launcher has the same
// file)
#include "slug_border.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 16384
#include "stb_image.h"

#include <cstring>

namespace neogecomp {
bool ReadPicture(const std::filesystem::path &file, std::vector<uint32_t> &pixels, int &width, int &height) {
    std::ifstream in(file, std::ios::binary);
    const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    int kinds = 0;
    stbi_uc *got = bytes.empty()
        ? nullptr
        : stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &kinds, 4);
    if (!got) {
        fprintf(stderr, "border: %s couldn't be read: %s\n", recomp::shaders::Utf8(file).c_str(),
            bytes.empty() ? "empty, or not there" : stbi_failure_reason());
        return false;
    }
    const size_t count = static_cast<size_t>(width) * height;
    pixels.resize(count);
    std::memcpy(pixels.data(), got, count * 4);
    stbi_image_free(got);
    return count > 0;
}
} // namespace neogecomp
