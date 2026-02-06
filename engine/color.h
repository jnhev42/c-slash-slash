#pragma once

class Color {
    unsigned int inner;

    explicit constexpr Color(unsigned int inner) : inner(inner) {}

public:
    static constexpr Color rgb(int r, int g, int b) {
        return Color(static_cast<unsigned int>((r << 16) + (g << 8) + (b)));
    }

    unsigned int raw() const {
        return inner;
    }

    static constexpr Color white() {
        return Color::rgb(255, 255, 255);
    }

    static constexpr Color black() {
        return Color::rgb(0, 0, 0);
    }
};
