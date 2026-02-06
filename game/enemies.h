
#pragma once

#include <random>
#include "../engine/engine.h"
#include "../engine/entity.h"
#include "../engine/manip.h"
#include "level.h"
#include "data.h"

// 3 Enemy Types
// Random Bounce Until They get near you
// Dijkstras hunters who move faster than you
// Parabolic firebombers or something, predicts your movement and puts down flames
/*
 * 3 Enemy Types
 * 1. Random Bounce then Home
 * 2. A* Hunters
 * 3. Parabolic Firebombs, predict where you'll be next and zone you off
 */

/*
 * "Director" spawns all of them, has a budget
 */

class Slime : public virtual Entity { public:
    std::mt19937 randGen {};
    PhysicsEngine& phys;
    struct Animations {
        Animation alive;
        Animation death;

        static constexpr const load::FillMeta<2> VARS { "alive", "death" };

        static Animations load(OAML& data, BaseEngine& baseEngine) {
            auto groupData = load::animationGroup(data, "slime-anim", baseEngine);
            return load::fillStruct<Animations>(groupData);
        }
    };


    OAML& data;
    Animations animations = Animations::load(data, engine.base());
    Animations flipped = {
            manip::flipAnimation(engine.base(), animations.alive),
            manip::flipAnimation(engine.base(), animations.death)
    };
    Animation* currentAnim = &animations.alive;

    body_ptr<DynamicBody> body;

    inline void intelligence(vec2f playerPos) {
        auto dist = playerPos - body->pos;

        if (dist.magnitude() < 400) {
            body->accel += dist.normalize() * 20000;
        } else {
            if (body->velocity().magnitude() - 0.2 < 0.f) {
                std::uniform_real_distribution<> distr { -1.0, 1.0 };
                body->pos += vec2<double> {
                        distr(randGen), distr(randGen)
                }.cast<float>();
            }
        }
    }

    void update(Events &events, float deltaTime) override {
        if (currentAnim == &animations.death) {
            currentAnim->step(deltaTime);
            return;
        }

        if (body->velocity().x > 0) {
            currentAnim = &animations.alive;
        } else {
            currentAnim = &flipped.alive;
        }

        currentAnim->step(deltaTime);




        auto& playerMoves = events.queue<PlayerMoveEvt>();
        if (playerMoves.begin() != playerMoves.end()) {
            intelligence(playerMoves.begin()->pos);
        }


    }

    void render(RenderCtx &ctx) override {
        currentAnim->sprite().draw(ctx, ctx.fg(), body->pos);
    }


    Slime(Engine& engine, vec2f pos, PhysicsEngine& phys, OAML& data) :
        DisplayableObject(&engine.base()),
        Entity(engine),
        phys(phys),
        data(data),
        body(
                phys.newBody(DynamicBody {
                    pos,
                    currentAnim->collider()[0],
                    {
                        {1, false,
                         Groups { { groups::ENEMY, groups::PLAYER + groups::WALL + groups::ENEMY + groups::PLAYER_ATTACK }}
                         },
                        400.f, 5.f}

                }))
         {
        animations.death.loop = false;
    }
};

namespace prices {
    constexpr const float SLIME = 200;
}


inline vec2i randomCoord(vec2i min, vec2i max, std::mt19937& randGen) {
    std::uniform_int_distribution<int> xDist {min.x, max.x};
    std::uniform_int_distribution<int> yDist {min.y, max.y};

    return vec2i { xDist(randGen), yDist(randGen) };
}

class Director {
public:

    OAML slimeData = OAML::load("dungeon/Sprites/Monsters/Slime/slime.toml");
    PlayerStats& stats;
    Engine& engine;
    std::mt19937 randGen { (unsigned long) (engine.getDeltaTime())};
    PhysicsEngine& phys;
    Level& level;
    float budget = 1000;
    float income = 120;
    std::vector<entity_ptr<Slime>> slimes {};
    std::vector<entity_ptr<Slime>> dying {};

    Director(Level& level, Engine& engine, PhysicsEngine& phys, PlayerStats& stats) :
        stats(stats),
        engine(engine),
        phys(phys),
        level(level)
    {}

    inline vec2i findEmptyTile() {
        auto chosen = vec2i { -1 };
        while (chosen == vec2i { -1 }) {
            auto test = randomCoord({0}, level.mapSize - 1, randGen);
            auto& tile = level.getTile(test);
            if (std::holds_alternative<Tile::Empty>(tile.k)) {
                chosen = test;
            }
        }
        return chosen;
    }

    inline void update(Events& events, float dt) {
        budget += dt * income;

        if (budget > prices::SLIME) {
            budget -= prices::SLIME;
            auto coords = findEmptyTile();
            auto pos = level.tilePos(coords);
            slimes.push_back(engine.newEntity(
                    new Slime(engine, pos, phys, slimeData)
                    ));
        }

        auto& dmgs = events.queue<DamageEvt>();

        auto deadIt = std::remove_if(slimes.begin(), slimes.end(),  [&](auto& s) {
            for (auto it = dmgs.begin(); it != dmgs.end(); ++it) {
                if (s->body.getId() == it->target)  {
                    it.consume();
                    return true;
                }
            }
            return false;
        });

        // C++ is a language for psychotics
        while(deadIt != slimes.end()) {
            auto toDie = std::move(slimes.back());
            slimes.pop_back();

            stats.score += 5;
            toDie->currentAnim = &toDie->animations.death;

            dying.push_back(std::move(toDie));
        }

        dmgs.clear();

        auto& hits = events.queue<PlayerHitEvt>();
        auto& playerDmgs = events.queue<PlayerDamageEvt>();
        for (auto it = hits.begin(); it != hits.end(); ++it) {
            for (auto& slime : slimes) {
                if (it->other == slime->body.getId()) {
                    playerDmgs.add(PlayerDamageEvt {});
                    it.consume();
                    break;
                }
            }
        }

        dying.erase(std::remove_if(dying.begin(), dying.end(), [](auto& s) {
            return s->currentAnim->finished;
        }), dying.end());
    }
};

