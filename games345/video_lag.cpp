#define wide60 wide60now
#define compose slugComposeNow
#if defined(__linux__) || defined(__APPLE__)
#include "slug_one_copy.h"
#endif
#if SLUG_GAME == 3
#include "ms3/shared.cpp"
#elif SLUG_GAME == 4
#include "ms4/shared.cpp"
#else
#include "ms5/shared.cpp"
#endif
#undef compose
#undef wide60
#include "../shared/slug_margin_keep.inc"

namespace neogecomp {
void wide60(const uint32_t *in, std::vector<uint32_t> &out) {
    if (ms3edge::width() != 320)
        ms3edge::compose(in, out);
    else
        out.assign(in, in + 320 * 224);
}
} // namespace neogecomp
