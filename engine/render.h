#pragma once

#include "vec2.h"
#include "../src/header.h"
#include "../src/DrawingSurface.h"
#include "../src/BaseEngine.h"
#include "color.h"

class RenderCtx {
    BaseEngine &base;
    vec2i window;
    vec2f screenScale;
public:
    vec2f cameraPos{0, 0};

    RenderCtx(BaseEngine &base, vec2f screenScale, vec2i windowSize) :
            base(base), window(windowSize),
            screenScale(screenScale) {}

    DrawingSurface &bg() {
        return *base.getBackgroundSurface();
    }

    DrawingSurface &fg() {
        return *base.getForegroundSurface();
    }

    // seriously reconsider your life choices
    BaseEngine &baseEngine() {
        return base;
    }

    constexpr vec2i toScreen(vec2f worldPos) const {
        // going from centered with upwards y
        // to top-left with downwards y
        vec2i screenCentered = ((worldPos - cameraPos) * screenScale).cast<int>();
        screenCentered.y *= -1;
        return screenCentered + (window / 2);
    }

    constexpr vec2f toWorld(vec2i screenPos) const {
        auto proj = screenPos - (window/2);
        proj.y *= -1;
        return proj.cast<float>() + cameraPos;
    }

    constexpr void setCameraCenter(const vec2f &center) {
        cameraPos = center;
    }

    constexpr auto getScreenScale() {
        return screenScale;
    }


    constexpr vec2i windowSize() const {
        return window;
    }

    constexpr vec2f cameraSize() const {
        return windowSize().cast<float>() * screenScale;
    }
};

class PhysicsEngine;

class Sprite;

namespace draw {
    void pixel(RenderCtx &ctx, DrawingSurface &surface, vec2f pos, Color c);

    void fill(RenderCtx &ctx, DrawingSurface &surface, Color c);

    void rect(RenderCtx &ctx, DrawingSurface &surface, vec2f center, vec2f size, Color c);

    void image(RenderCtx& ctx, DrawingSurface& surface, SimpleImage& image, vec2f center);

    void sprite(RenderCtx& ctx, DrawingSurface& surface, Sprite& sprite, vec2f center);

    void phys(RenderCtx &ctx, DrawingSurface &surface, PhysicsEngine &phys);
}
