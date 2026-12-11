#pragma once

// Where a texture pack's picture shows its art across the picture, against the disc's: a pack's icon drawn narrow for a 16:9 TV
// can keep its edge beside the text next to it instead of its middle (the credits icon in Gran Turismo mode's header), so
// widened about the picture's middle it lies beside the disc icon's place.

#include "formats/gs_memory.h"
#include "formats/tex1.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace gt4r::menu {

// A picture's art across it, each pixel by its opacity: its middle and its spread about that, in parts of the picture's width.
struct PictureArt {
    float x = 0.5f, spread = 0;
};

inline std::optional<PictureArt> picture_art(const gt3r::Tex1::Image& img) {
    if (!img.width || !img.height || img.rgba.size() < size_t(img.width) * img.height) return std::nullopt;
    double sum = 0, sum_x = 0, sum_xx = 0;
    for (u32 y = 0; y < img.height; ++y)
        for (u32 x = 0; x < img.width; ++x) {
            const double a = img.rgba[size_t(y) * img.width + x] >> 24, at = (x + 0.5) / img.width;
            sum += a, sum_x += a * at, sum_xx += a * at * at;
        }
    if (sum <= 0) return std::nullopt;
    const double middle = sum_x / sum;
    return PictureArt{float(middle), float(std::sqrt(std::max(0.0, sum_xx / sum - middle * middle)))};
}

// A pack's picture's art and that of the disc's picture it stands for.
struct PicturePlace {
    PictureArt pack, disc;

    static std::optional<PicturePlace> of(const gt3r::Tex1::Image& pack, const gt3r::Tex1::Image& disc) {
        const std::optional<PictureArt> p = picture_art(pack), d = picture_art(disc);
        if (!p || !d) return std::nullopt;
        return PicturePlace{*p, *d};
    }
    // For the first picture of `set` (uploaded into `gs`); none for one a third of the page wide or more, which keeps its place.
    static std::optional<PicturePlace> of_icon(const gt3r::Tex1::Image& pack, const gt3r::Tex1& set, const gt3r::GsMemory& gs) {
        if (pack.layout_width() * 3 >= 640) return std::nullopt;
        return of(pack, set.decode(gs, 0));
    }
    // How far across the picture, drawn `factor` wider about its middle, moves for its art to lie on the disc's (parts of the
    // picture's width before widening). 0 when its art is not as wide as the disc's (a quarter more or less): other art;
    // and when it is already within a sixteenth of the width: the same place, its art or shadow drawn a little differently.
    float move(float factor) const {
        const float wide = pack.spread * factor;
        if (wide > disc.spread * 1.25f || disc.spread > wide * 1.25f) return 0;
        const float off = disc.x - (0.5f + (pack.x - 0.5f) * factor);
        return std::fabs(off) < 1.0f / 16 ? 0 : off;
    }
};

} // namespace gt4r::menu
