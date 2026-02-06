#pragma once
#include "../engine/engine.h"
#include "../engine/render.h"
#include "../engine/scene.h"
#include "../engine/animation.h"
#include "../engine/oaml.h"
#include "../engine/manip.h"
#include "../engine/loader.h"
#include "groups.h"
#include "data.h"

const float PLAYER_SPEED = 4;

class SteelChair : public virtual Entity {
public:
    Engine& engine;
    OAML& data;
    Animation anim = std::move(load::animationGroup(data, "steel-chair", engine.base())["steel"]);
    body_ptr<AnimatedBody> body;
    float timeToLive = 2;

    void update(Events& events, float dt) override {
        if (timeToLive >= 0) timeToLive -= dt;
    }

    void render(RenderCtx& r) override {
        anim.sprite().draw(r, r.fg(), body->pos);
    }

    SteelChair(Engine& engine, OAML& data, PhysicsEngine& phys, vec2f pos, vec2f initAccel) :
        DisplayableObject(&engine.base()),
        Entity(engine),
        engine(engine),
        data(data),
        body(
            phys.newBody(AnimatedBody {
                pos,
                anim.collider(),
                DynamicMaterial {
                        {
                            1, false,
                            Groups {{   groups::PLAYER + groups::CHAIR, groups::ENEMY + groups::WALL + groups::CHAIR }}
                        },
                        10000.f, 2.f
                }
            })
        )
    {
        body->accel = initAccel;
    }
};

class Player : public virtual Entity {
public:
    struct Animations {
        Animation attack;
        Animation walk;
        Animation idle;
        Animation death;

        static constexpr const load::FillMeta<4> VARS { "attack", "walk", "idle", "death" };

        static Animations load(OAML& data, BaseEngine& baseEngine) {
            auto groupData = load::animationGroup(data, "player_sword_defence0", baseEngine);
            return load::fillStruct<Animations>(
                    groupData
            );
        }
    };
    PlayerStats& stats;
    PhysicsEngine& phys;
    OAML data = OAML::load("dungeon/Sprites/Player/Sword/player.toml");
    Animations animations = Animations::load(data, engine.base());
    Animations flipped = {
            manip::flipAnimation(engine.base(), animations.attack),
            manip::flipAnimation(engine.base(), animations.walk),
            manip::flipAnimation(engine.base(), animations.idle),
            manip::flipAnimation(engine.base(), animations.death),
    };
    Animation* currentAnim = &animations.idle;
    body_ptr<AnimatedBody> body = phys.newBody(AnimatedBody {
            {0},
            currentAnim->collider(),
            DynamicMaterial {
                    {
                        1, true,
                     Groups{{groups::PLAYER,  groups::WALL + groups::PICKUP + groups::ENEMY }}
                    },
                    0.f, 0.f
            }
    });
    body_ptr<DynamicBody> sword = phys.newBody(
            DynamicBody {
                    {0},
                    load::colliderGroup(data, "sword")[0],
                    DynamicMaterial {
                            {1,true, Groups { {groups::PLAYER_ATTACK, groups::NONE}, {} }},
                            0.f, 0.f
                    }
            });
    Collider swordFlipped = load::colliderGroup(data, "sword")[0];
    bool facingForward = true;
    bool attackFacingForward = true;

    Player(Engine &engine, PhysicsEngine &phys, PlayerStats& stats) :
            DisplayableObject(&engine.base()),
            Entity(engine),
            stats(stats),
            phys(phys) {
        animations.attack.loop = false;
        flipped.attack.loop = false;
        animations.death.loop = false;
        flipped.death.loop = false;
        manip::flipColliders(&swordFlipped, &swordFlipped + 1);
    }

    inline bool isAttacking() {
        return currentAnim == &animations.attack || currentAnim == &flipped.attack;
    }

    inline bool isGameOver() {
        return (currentAnim == &animations.death || currentAnim == &flipped.death) && (currentAnim->finished);
    }

    float timeSinceLastMoveEvt = 0;
    float timeSinceLastHit = 0;
    float timeSinceLastChair = 0;

    void update(Events &events, float deltaTime) override {
        currentAnim->step(deltaTime);
        if (currentAnim == &animations.death || currentAnim == &flipped.death) {
            return;
        }
        if (isAttacking() && currentAnim->curFrame == 2)  {
            sword->groups.collide.filter = groups::ENEMY;
        } else {
            sword->groups.collide.filter = groups::NONE;
        }
        if (isAttacking() && currentAnim->finished) {
            currentAnim = &animations.walk;
        }

        vec2i dir = {
                (int) events.isKeyPressed(SDLK_d) - (int) events.isKeyPressed(SDLK_a),
                (int) events.isKeyPressed(SDLK_w) - (int) events.isKeyPressed(SDLK_s)
        };
        body->pos += dir.cast<float>().normalize() * PLAYER_SPEED;

        if (events.isKeyPressed(SDLK_a) && facingForward == true) {
            facingForward = false;
        }
        if (events.isKeyPressed(SDLK_d) && facingForward == false) {
            facingForward = true;
        }

        sword->pos = body->pos;

        Animations& source = facingForward ? animations : flipped;
        if (events.isKeyPressed(SDLK_f)) {
            currentAnim = &source.attack;
            currentAnim->reset();
            if (attackFacingForward != facingForward) {
                std::swap(sword->col, swordFlipped);
                sword->bounds = sword->col.bounds();
            }

            attackFacingForward = facingForward;

        } else if (isAttacking() && !currentAnim->finished) {
            // do nothing
        } else if (dir == vec2i {0}) {
            currentAnim = &source.idle;
        } else {
            currentAnim = &source.walk;
        }

        // publish new move events every 0.3s
        if (timeSinceLastMoveEvt >= 0) {
            events.queue<PlayerMoveEvt>().clear();
        }
        timeSinceLastMoveEvt += deltaTime;
        if (timeSinceLastMoveEvt > 0.3) {
            events.queue<PlayerMoveEvt>().add(PlayerMoveEvt { body->pos });
            timeSinceLastMoveEvt = 0;
        }

        auto& hits = events.queue<PlayerHitEvt>();
        hits.clear();
        auto& dmg = events.queue<DamageEvt>();
        auto& physEvts = events.queue<PhysEvt>();
        for (auto it = physEvts.begin(); it != physEvts.end(); ++it) {
            if (it->a == sword.getId()) {
                dmg.add(DamageEvt { it->b });
                it.consume();
            } else if (it->a == body.getId()) {
                hits.add(PlayerHitEvt { it-> b });
                it.consume();
            }
        }

        timeSinceLastHit += deltaTime;
        auto& hitsTaken = events.queue<PlayerDamageEvt>();
        if (timeSinceLastHit > 0.5 && hitsTaken.begin() != hitsTaken.end()) {
            stats.lives--;
            timeSinceLastHit = 0;
            if (stats.lives <= 0) {
                currentAnim = &source.death;
            }
        }
        hitsTaken.clear();

        auto& chairQueue = events.queue<NewChair>();
        timeSinceLastChair += deltaTime;
        if (events.clickPos && timeSinceLastChair > 0.6) {
            timeSinceLastChair = 0;
            auto target = *events.clickPos - body->pos;
            events.clickPos = {};
            target = target.normalize();
            chairQueue.add({ body->pos, target * 100000 });
        }
    }

    std::optional<vec2f> click {};
    void render(RenderCtx &ctx) override {
        ctx.setCameraCenter(body->pos);
        currentAnim->sprite().draw(ctx, ctx.fg(), body->pos);
    }
};

