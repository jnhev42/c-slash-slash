#pragma once

#include "../engine/vec2.h"
#include "../engine/events.h"

constexpr const int LEVEL_COUNT = 3;

struct NextLevelEvt {

};

struct PlayerMoveEvt {
    vec2f pos;
};

struct PlayerHitEvt {
    BodyId other;
};

struct NewChair {
    vec2f pos;
    vec2f accel;
};

struct PlayerDamageEvt {
    int amount = 1;
};

struct DamageEvt {
    BodyId target;
};

struct PlayerStats {
    int score = 0;
    int lives = 5;
    int level = 1;
};
