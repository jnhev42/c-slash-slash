#pragma once
#include "../engine/oaml.h"
#include "../engine/loader.h"
#include "../engine/render.h"

#include "data.h"


class HUD {
public:
    PlayerStats& stats;
    OAML data = OAML::load("dungeon/HUD/hud.toml");
    struct HitPoints {
        SimpleImage v0;
        SimpleImage v1;
        SimpleImage v2;
        SimpleImage v3;
        SimpleImage v4;
        SimpleImage v5;

        static constexpr load::FillMeta<6> VARS { "hp-0", "hp-1", "hp-2", "hp-3", "hp-4", "hp-5" };

        inline static HitPoints load(OAML& data) {
            auto imgs = load::imageGroup(data, "health");
            return load::fillStruct<HitPoints>(imgs);
        }
    };
    HitPoints hp = HitPoints::load(data);

    inline SimpleImage& currentHP() {
        switch (stats.lives) {
            case 0: return hp.v0;
            case 1: return hp.v1;
            case 2: return hp.v2;
            case 3: return hp.v3;
            case 4: return hp.v4;
            case 5: return hp.v5;
            default: return hp.v5;
        }
    }

    explicit HUD(PlayerStats& stats) :
        stats(stats) {}

    inline void render(RenderCtx& r) {
        auto& img = currentHP();
        draw::image(r, r.fg(), img, {0, float(r.windowSize().y)/2 - 20 });

        char buf[512];
        snprintf(buf, sizeof(buf), "Score: %d     Level: %d", stats.score, stats.level);
        r.fg().drawFastString(
                8, 8,
                buf,
                Color::white().raw(),
                r.baseEngine().getFont("PixelifySans.ttf", 32)
                );
    }
};