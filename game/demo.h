#pragma once

#include "../engine/scene.h"
#include "../engine/engine.h"
#include "../engine/render.h"
#include "../engine/oaml.h"
#include "../engine/loader.h"
#include "scenes.h"

class ON2Collider : public virtual Entity {
public:
    SimpleImage image;
    vec2i pos {0};
    bool move = false;
    virtual void update(class Events &events, float deltaTime) {
        if (!move) return;
        vec2i dir = {
                int(events.isKeyPressed(SDLK_d)) - int(events.isKeyPressed(SDLK_a)),
                int(events.isKeyPressed(SDLK_s)) - int(events.isKeyPressed(SDLK_w))
        };
        pos += dir;
    };

    virtual void render(RenderCtx &ctx) {
        image.renderImage(
                &ctx.fg(),
                0, 0,
                pos.x + 50, pos.y + 50,
                image.getWidth(), image.getHeight());
    };

    ON2Collider(Engine& engine, SimpleImage image) :
            DisplayableObject(&engine.base()),
            Entity(engine),
            image(image)
    {}
};


class DemoScene : public virtual Scene {
public:
    Engine& engine;
    OAML data = OAML::load("demo/demo.toml");
    std::unordered_map<std::string, SimpleImage> imgs = load::imageGroup(data, "demo-sprites");
    entity_ptr<ON2Collider> c {};
    entity_ptr<ON2Collider> star {};
    explicit DemoScene(Engine& engine) :
        engine(engine)
    {}
    // this isn't even a desirable way to do it, performance concerns aside
    // colliders that dynamically change shape mean that doing "realistic" feeling
    // physics is essentially impossible because a frame change introduces huge
    // amounts of energy into the system as the "collider" is teleporting
    // so unless the intention is for us to write a soft-body simulation
    // theres no reasonable way of getting a good-looking dynamic physics simulation
    static inline bool checkImages(SimpleImage& a, SimpleImage& b, vec2i bOffset) {
        for (int ax = 0; ax < a.getWidth(); ax++) {
            for (int ay = 0; ay < a.getHeight(); ay++) {
                auto bPos = vec2i { ax, ay } + bOffset;
                if (bPos.x < 0 || bPos.y < 0) continue;
                if (bPos.x >= b.getWidth() || bPos.y >= b.getHeight()) continue;
                if (a.getPixelColour(ax, ay) != 0 &&
                    b.getPixelColour(bPos.x, bPos.y) != 0) {
                    return true;
                }
            }
        }
        return false;
    }

    virtual void initSprites() {
        c = engine.newEntity(
                new ON2Collider(engine, imgs["c"])
                );
        star = engine.newEntity(
                new ON2Collider(engine, imgs["star"])
                );
        star->move = true;

    }
    void initBackground(RenderCtx& r) override {
        draw::fill(r, r.bg(), Color::black());
    }
    void renderBackground(RenderCtx &r) override {}
    void renderUI(RenderCtx &r) override {
        r.fg().drawFastString(
                500, 5,
                "Pixel Perfect Collisions - SPACE to exit",
                Color::white().raw(),
                engine.base().getFont("PixelifySans.ttf", 24)
                );
        if (checkImages(star->image, c->image, star->pos)) {
            r.fg().drawFastString(500, 60,
                                  "Collidng :D",
                                  Color::white().raw(),
                                  engine.base().getFont("PixelifySans.ttf", 50));
        }
    }
    void renderDebug(RenderCtx &r) override {}
    void preUpdate(Events& evts, float dt) override {}
    void sceneUpdate(Events& evts) override {
        if (evts.isKeyPressed(SDLK_SPACE)) {
            engine.swapScene(scene::home(engine));
            return;
        }
    }
};



inline std::unique_ptr<Scene> scene::demo(Engine& engine) {
    return std::make_unique<DemoScene>(engine);
}

