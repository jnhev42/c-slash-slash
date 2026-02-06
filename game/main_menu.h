#pragma once

#include "../engine/scene.h"
#include "../engine/animation.h"
#include "../engine/loader.h"
#include "game.h"
#include "scenes.h"
#include "demo.h"

class MenuPlayer : public virtual Entity {
public:
    struct Animations {
        Animation walk;
        Animation idle;

        static constexpr const load::FillMeta<2> VARS { "walk", "idle" };

        static Animations load(OAML& data, BaseEngine& baseEngine) {
            auto groupData = load::animationGroup(data, "player_sword_defence0", baseEngine);
            return load::fillStruct<Animations>(
                    groupData
            );
        }
    };

    PhysicsEngine& phys;
    OAML data = OAML::load("dungeon/Sprites/Player/Sword/player.toml");
    Animations animations = Animations::load(data, engine.base());
    Animations flipped = {
            manip::flipAnimation(engine.base(), animations.walk),
            manip::flipAnimation(engine.base(), animations.idle)
    };
    Animation* currentAnim = &animations.idle;

    body_ptr<AnimatedBody> body = phys.newBody(AnimatedBody {
            {-500, 222},
            currentAnim->collider(),
            DynamicMaterial {
                    {
                            2, false,
                            Groups{{groups::PLAYER,  groups::WALL + groups::PICKUP }}
                    },
                    {500.f, 100000.f}, {32.f, 0.5f}
            }
    });
    body_ptr<DynamicBody> feet = phys.newBody(DynamicBody {
            {0},
            Collider { { {-7, 5}, {7, 5}, {7, -5}, {-7, -5} } },
            DynamicMaterial {
                    {99, true,
                     Groups{ {groups::PLAYER, groups::WALL }, Groups::Group {}}},
                     0.f, 0.f
            }
    });



    bool facingForward = true;



    MenuPlayer(Engine &engine, PhysicsEngine &phys) :
        DisplayableObject(&engine.base()),
        Entity(engine),
        phys(phys) {}

    int framesSinceCollide = 0;
    void update(Events &events, float deltaTime) override {


        bool isTouchingGround = false;
        {
            auto& physEvts = events.queue<PhysEvt>();
            for (auto& evt : physEvts) {
                if (evt.a == feet.getId()) {
                    isTouchingGround = true;
                    break;
                }
            }

        }

        if (events.isKeyPressed(SDLK_r)) {
            body->pos = {-500, 222};
            body->last_pos = {-500, 222};
        }

        int dir = (int) events.isKeyPressed(SDLK_d) - (int) events.isKeyPressed(SDLK_a);

        float velX = float(dir) * (isTouchingGround ? 4 : 2);
        body->pos.x += velX;

        if (isTouchingGround && events.isKeyPressed(SDLK_w)) body->pos.y += 1.3f;

        body->accel.y -= 6000;

        if (events.isKeyPressed(SDLK_a)) {
            facingForward = false;
        }
        if (events.isKeyPressed(SDLK_d)) {
            facingForward = true;
        }


        feet->pos = body->pos + vec2f {0, -80};


        currentAnim->step(deltaTime);
        Animations& source = facingForward ? animations : flipped;
        currentAnim = dir == 0 ? &source.idle : &source.walk;
    }

    void render(RenderCtx &ctx) override {
        currentAnim->sprite().draw(ctx, ctx.fg(), body->pos);
    }
};



class MainMenu : public virtual Scene {
public:
    Engine& engine;
    PhysicsEngine phys {};
    OAML data = OAML::load("menu_assets.toml");
    std::unordered_map<std::string, SimpleImage> images = load::imageGroup(data, "main-menu");
    body_ptr<AnimatedBody> platforms = phys.newBody(AnimatedBody {
            {0, 0},
            load::colliderGroup(data, "main-menu-platforms"),
            DynamicMaterial {
                    {
                        99, false, Groups { { groups::WALL, groups::PLAYER } }
                    }, 0, 0
            }
    });

    struct Sensors {
        static constexpr const DynamicMaterial MATERIAL = {
                {99, true, Groups { { groups::PICKUP, groups::PLAYER}, {}}},
                {0.f}, {0.f}
        };

        PhysicsEngine& phys;
        OAML& data;

        body_ptr<DynamicBody> play = phys.newBody(DynamicBody {
                {0},
                load::colliderGroup(data, "main-menu-play")[0],
                MATERIAL
        });

        body_ptr<DynamicBody> exit = phys.newBody(DynamicBody {
                {0},
                load::colliderGroup(data, "main-menu-exit")[0],
                MATERIAL
        });

        body_ptr<DynamicBody> highscore = phys.newBody(DynamicBody {
                {0},
                load::colliderGroup(data, "main-menu-highscore")[0],
                MATERIAL
        });

        body_ptr<DynamicBody> demo = phys.newBody(DynamicBody {
                {0},
                load::colliderGroup(data, "main-menu-demo")[0],
                MATERIAL
        });

        Sensors(PhysicsEngine& phys, OAML& data) :
            phys(phys), data(data) {}
    };

    Sensors sensors { phys, data };

    entity_ptr<MenuPlayer> player {};


    explicit MainMenu(Engine& engine) : engine(engine) {}

    void initSprites() override {
        player = engine.newEntity(
                new MenuPlayer(engine, phys)
                );
    }
    void initBackground(RenderCtx& r) override {
        r.cameraPos = {0, 0};
        draw::image(r, r.bg(), images["mm-asset-bg"], {0, 0});
    }

    void renderBackground(class RenderCtx &r) override {
    }

    void renderUI(RenderCtx& r) override {}
    void renderDebug(class RenderCtx &r) override {
        draw::phys(r, r.fg(), phys);
    }
    void preUpdate(Events& evts, float dt) override {
        phys.fixedUpdate(engine.events, engine.getDeltaTime());
    }

    void sceneUpdate(Events &evts) override {
        if (evts.isKeyPressed(SDLK_i)) {
            engine.swapScene(scene::game(engine));
            return;
        }

        auto& physEvts = evts.queue<PhysEvt>();
        for (auto& evt : physEvts) {
            if (evt.b == player->body.getId()) {
                if (evt.a == sensors.play.getId()) {
                    engine.swapScene(scene::game(engine));
                    return;
                }
                if (evt.a == sensors.highscore.getId()) {
                    engine.swapScene(scene::highscore(engine));
                    return;
                }
                if (evt.a == sensors.demo.getId()) {
                    engine.swapScene(scene::demo(engine));
                    return;
                }

                if (evt.a == sensors.exit.getId()) {
                    engine.base().setExitWithCode(0);
                    return;
                }
            }
        }
    }
};

inline std::unique_ptr<Scene> scene::home(Engine& engine) {
    return std::unique_ptr<MainMenu> { new MainMenu { engine } };
}
