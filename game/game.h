#pragma once

#include "../engine/scene.h"
#include "../engine/engine.h"
#include "player.h"
#include "level.h"
#include "pause.h"
#include "main_menu.h"
#include "scenes.h"
#include "enemies.h"
#include "hud.h"
#include "highscore.h"

class MainScene : public virtual Scene {
public:
    Engine &engine;
    PhysicsEngine phys{};
    PlayerStats stats;
private:
    entity_ptr<Player> player {};
    std::vector<entity_ptr<SteelChair>> chairs {};
    Level level {engine.render, {20}, phys, "level/level" + std::to_string(stats.level)};
    Director director { level, engine, phys, stats };
    HUD hud { stats };
public:
    explicit MainScene(Engine &engine, PlayerStats stats) :
        engine(engine), stats(stats)
    {}

    bool copySurfaces(class RenderCtx &r) override {
        r.fg().fillSurface(Color::black().raw());
        level.render(r, r.fg());
        return true;
    }

    void renderBackground(RenderCtx &r) override {
        draw::fill(r, r.bg(), Color::rgb(0, 0, 0));
    }

    void preUpdate(Events& evts, float dt) override {
        director.update(evts, dt);
        phys.fixedUpdate(engine.events, engine.getDeltaTime());
        level.update(engine.events);

        chairs.erase(std::remove_if(
                chairs.begin(), chairs.end(),
                [](auto& c){ return c->timeToLive <= 0; }
                ),
             chairs.end()
         );
    }

    OAML data = OAML::load("dungeon/Sprites/Player/Sword/player.toml");
    void postUpdate(Events &evts, float dt) override {
        for (auto& chairData : evts.queue<NewChair>()) {
            chairs.push_back(
                    engine.newEntity(new SteelChair(
                            engine, data, phys, chairData.pos, chairData.accel))
                    );

        }
        evts.queue<NewChair>().clear();
    }

    void initBackground(RenderCtx &r) override {
        level.redrawAll();
    }

    void initSprites() override {
        player = engine.newEntity<Player>(
                new Player { engine, phys, stats }
        );
    }

    void renderDebug(RenderCtx &ctx) override {
        draw::phys(ctx, ctx.fg(), phys);
    }

    void renderUI(class RenderCtx &r) override {
        hud.render(r);
    }

    void sceneUpdate(Events &evts) override {
        if (evts.isKeyPressed(SDLK_p)) {
            auto underlying = engine.swapScene( scene::pause(engine));
            engine.getCurrent<PauseMenu>()->setUnderlyingScene(std::move(underlying));
            return;
        }
        if (evts.isKeyPressed(SDLK_m)) {
            engine.swapScene(scene::home(engine));
            return;
        }
        if (player->isGameOver()) {
            engine.swapScene(scene::highscore(engine, stats.score));
            return;
        }
        auto& nextLevels = evts.queue<NextLevelEvt>();
        if (nextLevels.begin() != nextLevels.end()) {
            stats.level += 1;
            if (stats.level > LEVEL_COUNT) {
                stats.score += 100;
                engine.swapScene(scene::highscore(engine, stats.score));
                return;
            } else {
                engine.swapScene(scene::game(engine, stats));
                return;
            }
        }
    }
};

inline std::unique_ptr<Scene> scene::game(Engine& engine, PlayerStats stats) {
    return std::unique_ptr<MainScene> { new MainScene { engine, stats } };
}

