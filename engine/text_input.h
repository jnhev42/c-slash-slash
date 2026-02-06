#pragma once

#include "../src/header.h"
#include "events.h"



class TextInputHandler {
    float sinceLastInput { 0 };


    constexpr static const std::string_view VALID_KEYS =
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIKLMNOPQRSTUVWXYZ._-";

public:
    std::string input {};

    TextInputHandler() = default;

    constexpr void update(Events& events, float dt) {
        sinceLastInput += dt;
        if (sinceLastInput < 0.3) return;
        for (const auto ch : VALID_KEYS) {
            if (events.isKeyPressed(ch)) {
                input += ch;
                sinceLastInput = 0;
            }
        }

        if (events.isKeyPressed(SDLK_DELETE) || events.isKeyPressed(SDLK_BACKSPACE)) {
            if (!input.empty()) {
                input.pop_back();
            }
            sinceLastInput = 0;
        }
    }
};