#include "render.h"
#include "vec2.h"
#include "phys.h"
#include "../src/header.h"
#include "../src/DrawingSurface.h"
#include "animation.h"

namespace draw {
    void pixel(RenderCtx &ctx, DrawingSurface &surface, vec2f pos, Color c) {
        vec2i screenPos = ctx.toScreen(pos);
        surface.setPixel(screenPos.x, screenPos.y, c.raw());
    }

    void fill(RenderCtx &ctx, DrawingSurface &surface, Color c) {
        surface.fillSurface(c.raw());
    }

    void rect(RenderCtx &ctx, DrawingSurface &surface, vec2f center, vec2f size, Color c) {
        auto halfSize = (size / 2);
        halfSize.y *= -1;
        auto worldTL = center - halfSize;
        auto worldBR = center + halfSize;
        vec2i screenTL = ctx.toScreen(worldTL);
        vec2i screenBR = ctx.toScreen(worldBR);
        vec2i w = ctx.windowSize();
        if ((screenBR.x >= 0 && screenBR.y >= 0) &&
            (screenTL.x <= w.x && screenTL.y <= w.y)) {
            surface.drawRectangle(screenTL.x, screenTL.y, screenBR.x, screenBR.y, c.raw());
        }
    }

    void image(RenderCtx& ctx, DrawingSurface& surface, SimpleImage& image, vec2f center) {
        auto size = vec2i { image.getWidth(), image.getHeight() };
        auto screenTL = ctx.toScreen(center - ((size.cast<float>() * vec2f(1, -1)) / 2));
        image.renderImage(
                &surface,
                0, 0,
                screenTL.x, screenTL.y,
                size.x, size.y);
    }

    void phys(RenderCtx &ctx, DrawingSurface &surface, ::PhysicsEngine &phys) {
        for (auto &body: phys.bodies) {
            if (body.id.isEmpty()) continue;
            if (body.groups().none()) continue;

            for (auto& col : body.colliders()) {
                auto poly = col.poly();
                poly.offset(body.pos());
                auto& verts = poly.verts;
                auto axes = poly.axes();
                for (size_t i = 0; i < verts.size(); i++) {
                    auto l1 = ctx.toScreen(verts[i]);
                    auto l2 = ctx.toScreen(verts[i + 1 == verts.size() ? 0 : i + 1]);
                    surface.drawLine(l1.x, l1.y, l2.x, l2.y, Color::white().raw());
                    auto midpoint = (l1 + l2)/2;

                    auto flippedAxis = axes[i] * vec2f (1, -1);
                    auto axisEnd = midpoint + (flippedAxis * 20).round().cast<int>();
                    surface.drawLine(midpoint.x, midpoint.y, axisEnd.x, axisEnd.y, Color::rgb(255, 0, 0).raw());
                }
                if (auto db = std::get_if<AnimatedBody>(&body.inner)) {
                    auto center = ctx.toScreen(body.pos() + col.center).cast<float>();
                    auto flippedCorrection = db->correction * vec2f (1, -1);
                    auto correction = center + flippedCorrection * 10;

                    surface.drawLine(center.x, center.y, correction.x, correction.y, Color::rgb(0, 255, 0).raw());
                }

                draw::rect(ctx, surface, body.pos() + col.center, vec2f(5), Color::rgb(255, 255, 255));
            }
            auto bounds = body.bounds();
            bounds.offset(body.pos());
            auto p1 = ctx.toScreen(bounds.min);
            auto p2 = ctx.toScreen(bounds.max);
            surface.drawLine(p1.x, p1.y, p2.x, p2.y, Color::black().raw());
        }
    }
}

void Sprite::draw(RenderCtx &ctx, DrawingSurface &surface, vec2f center) {
    auto i = info();
    auto sz = size(i);
    auto screenTL = ctx.toScreen(center - ((sz.cast<float>() * vec2f(1, -1)) / 2));
    if (auto mapped = std::get_if<MappedImage>(&k)) {
        mapped->image.renderImageApplyingMapping(
                &ctx.baseEngine(), &ctx.fg(),
                screenTL.x, screenTL.y,
                sz.x, sz.y,
                &*mapped->map
                );
    } else if (auto spriteSurface = std::get_if<DrawingSurface*>(&i))  {
        surface.copyRectangleFrom(
                *spriteSurface,
                screenTL.x, screenTL.y,
                sz.x, sz.y,
                -screenTL.x, -screenTL.y);
    } else if (auto img = std::get_if<SimpleImage*>(&i)) {
        (*img)->renderImage(
                &surface,
                0, 0,
                screenTL.x, screenTL.y,
                sz.x, sz.y
        );
    } else {
        std::cout << "[Warning] Sprite Draw Info Not supported\n";
    }
}