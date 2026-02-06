#pragma once

#include "../engine/scene.h"
#include "game.h"
#include "scenes.h"




class PauseMenu : public virtual Scene {
public:
    Engine& engine;
    std::unique_ptr<Scene> underlying {};
    std::vector<CDrawingSurface> frames {};
    int curFrame = 0;
    float sinceLastFrame = 0;


    explicit PauseMenu(Engine& engine) : engine(engine) {
        OAML data = OAML::load("pause.toml");
        auto imgs = load::imageGroup(data, "pause-menu");


        frames.push_back(fromImage(imgs["pause-f0"]));
        frames.push_back(fromImage(imgs["pause-f1"]));
        frames.push_back(fromImage(imgs["pause-f2"]));
        frames.push_back(fromImage(imgs["pause-f3"]));
        frames.push_back(fromImage(imgs["pause-f4"]));
        frames.push_back(fromImage(imgs["pause-f5"]));
        frames.push_back(fromImage(imgs["pause-f6"]));
        frames.push_back(fromImage(imgs["pause-f7"]));
        frames.push_back(fromImage(imgs["pause-f8"]));
        frames.push_back(fromImage(imgs["pause-f9"]));

    }

    inline CDrawingSurface fromImage(SimpleImage& img) {
        CDrawingSurface sf { engine.base(), {img.getWidth(), img.getWidth() }};
        sf.setDrawPointsFilter(nullptr);
        img.renderImage(
                &sf,
                0, 0, 0, 0,
                img.getWidth(), img.getHeight()
                );
        return sf;
    }

    inline void setUnderlyingScene(std::unique_ptr<Scene> scene) {
        underlying = std::move(scene);
    }

    void initSprites() override {
        engine.running = false;
    }
    void initBackground(RenderCtx& r) override {}

    void renderBackground(class RenderCtx &r) override {

    }

    bool copySurfaces(class RenderCtx &r) override {
        r.fg().copyEntireSurface(&frames[curFrame]);
        return true;
    }

    void renderUI(RenderCtx& r) override {}
    void renderDebug(class RenderCtx &r) override {}
    void preUpdate(Events& evts, float dt) override {
        sinceLastFrame += dt;
        if (sinceLastFrame > 0.2) {

            curFrame = (curFrame + 1) % frames.size();
            sinceLastFrame = 0;
        }

    }

    void sceneUpdate(Events &evts) override {
        if (evts.isKeyPressed(SDLK_u)) {
            engine.running = true;
            engine.swapScene(std::move(underlying), false);
        }
    }
};

inline std::unique_ptr<Scene> scene::pause(Engine& engine) {
    return std::make_unique<PauseMenu>(PauseMenu { engine });
}
