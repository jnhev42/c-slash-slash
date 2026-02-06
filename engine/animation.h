#pragma once

#include <vector>
#include <optional>
#include <variant>
#include <unordered_map>

#include "../src/RawImageData.h"
#include "../src/SimpleImage.h"
#include "vec2.h"
#include "sprite.h"
#include "phys.h"

struct Frame {
    Sprite sprite;
    float duration;
};

class Animation { public:
    std::vector<Frame> frames;
    std::vector<Collider> cols;
    size_t curFrame {0};
    float untilNextFrame {0};
    bool loop = true;
    bool finished = false;
    Animation() = default;
    explicit Animation(std::vector<Frame> frames, std::vector<Collider> cols) :
        frames(std::move(frames)), cols(std::move(cols)) {
        if (!this->frames.empty()) {
            untilNextFrame = this->frames[0].duration;
        }
    }

    constexpr void step(float dt) {
        untilNextFrame -= dt;
        if (untilNextFrame < 0) {
            curFrame++;
            if (curFrame == frames.size()) {
                if (loop) {
                    curFrame = 0;
                } else {
                    finished = true;
                    curFrame--;
                }
            }
            untilNextFrame += frames[curFrame].duration;
        }
    }

    constexpr Sprite& sprite() {
        return frames[curFrame].sprite;
    }

    constexpr void reset() {
        finished = false;
        curFrame = 0;
    }


    constexpr std::vector<Collider> collider() {
        return cols;
    }
};
