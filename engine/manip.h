#pragma once

#include "patched.h"
#include "../src/ImagePixelMapping.h"
#include "../src/RawImageData.h"

#include "animation.h"
#include "phys.h"
#include "vec2.h"

template<bool Horizontal, bool Vertical>
class ImagePixelFlip : public virtual CPixelMapping {
public:
    ImagePixelFlip() {
        static_assert(Horizontal || Vertical, "FlipImage must be at least vertical or horizontal");
    }

    bool mapCoordinates(double &x, double &y, const SimpleImage &image) override {

        auto screenPos = vec2<double>(x, y);
        auto imageSize = vec2i(image.getWidth(), image.getHeight()).cast<double>();
        auto imageCenter = imageSize / 2;
        // reproject over the coordinate space around the image

        auto proj = screenPos - imageCenter;
        // flip x and/or y
        if constexpr (Horizontal) {
            proj.x *= -1;
        }
        if constexpr (Vertical) {
            proj.y *= -1;
        }
        // project our flipped coordinate back onto the screen
        auto newPos = proj + imageCenter;

        // ugly write-back
        x = newPos.x;
        y = newPos.y;
        return true;
    }

    bool changePixelColour(int x, int y, int &colour, DrawingSurface *pTarget) override {
        return colour != Color::black().raw();
    }
};


namespace manip {
    inline Animation flipAnimation(BaseEngine& base, Animation& anim) {
        std::vector<Frame> flipped {};
        std::vector<Collider> cols {};


        for (auto& frame : anim.frames) {
            auto& sprite = frame.sprite;

            auto image = std::get<SimpleImage>(sprite.k);
            vec2f imageSize { float(image.getWidth()), float(image.getHeight()) };

            flipped.push_back(Frame {
                Sprite(MappedImage { image, std::unique_ptr<CPixelMapping> { new ImagePixelFlip<true, false>() }}, base),
                frame.duration,
            });
        }

        return Animation {std::move(flipped), anim.cols };
    }

    constexpr void flipColliders(auto begin, auto end) {
        for (auto it = begin; it != end;++it) {
            auto& col = *it;
            auto newCenter = col.center;
            newCenter.x *= -1;
            for(auto& vert : col.vertOffsets) {
                vert -= col.center;
                vert.x *= -1;
                vert += newCenter;
            }
            col.center = newCenter;
        }
    }
}


