#pragma once

#include <variant>

#include "patched.h"
#include "sprite.h"
#include "vec2.h"


struct SimpleImageRegion {
    SimpleImage image{};
    vec2i offset {0};
    vec2i size {0};
};

struct MappedImage {
    SimpleImage image {};
    std::unique_ptr<CPixelMapping> map {};
};

class Sprite {
public:
    using Kind = std::variant<
        SimpleImage,
        SimpleImageRegion,
        CDrawingSurface,
        MappedImage
    >;

    Kind k;
    BaseEngine& base;

    explicit Sprite(Kind k, BaseEngine& base) : k(std::move(k)), base(base) {}

    using DrawInfo = std::variant<
            SimpleImage*,
            DrawingSurface*,
            SimpleImageRegion*
    >;

    constexpr DrawInfo info() {
        if (auto surface = get_if<CDrawingSurface>(&k)) {
            return surface;
        } else if (auto image = get_if<SimpleImage>(&k)) {
            return image;
        } else if (auto reg = get_if<SimpleImageRegion>(&k)) {
            return reg;
        } else if (auto mapped = get_if<MappedImage>(&k)) {
            return &mapped->image;
        }
        // this really shouldn't ever happen
        return (DrawingSurface*) nullptr;
    }

    static constexpr vec2i size(DrawInfo& d) {
        if (auto sfp = get_if<DrawingSurface*>(&d)) {
            auto sf = *sfp;
            return { sf->getSurfaceWidth(), sf->getSurfaceHeight() };
        } else if (auto regp = get_if<SimpleImageRegion*>(&d)) {
            auto reg = *regp;
            return reg->size;
        } else if (auto imgp = get_if<SimpleImage*>(&d)) {
            auto img = *imgp;
            return { img->getWidth(), img->getHeight() };
        }
    }

    void draw(class RenderCtx &ctx, DrawingSurface& surface, vec2f center);
};
