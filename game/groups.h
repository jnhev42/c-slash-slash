#pragma once

#include <cstdint>

namespace groups {
    const constexpr uint32_t NONE = 0;
    const constexpr uint32_t PLAYER = 1 << 0;
    const constexpr uint32_t PLAYER_ATTACK = 1 << 1;
    const constexpr uint32_t ENEMY = 1 << 2;
    const constexpr uint32_t WALL = 1 << 3;
    const constexpr uint32_t PICKUP = 1 << 4;
    const constexpr uint32_t CHAIR = 1 << 5;
}
