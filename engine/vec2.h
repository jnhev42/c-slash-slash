#pragma once

#include <cmath>
#include <string>
#include <iostream>

template<typename T>
class vec2 {
public:
    constexpr vec2(T v) : x(v), y(v) {} // NOLINT(*-explicit-constructor)
    constexpr vec2(T x, T y) : x(x), y(y) {}

    T x, y;

    constexpr vec2<T> operator*(const vec2<T> &other) const {
        return {x * other.x, y * other.y};
    }

    constexpr vec2<T> operator*(const T &other) const {
        return {x * other, y * other};
    }

    constexpr vec2<T> operator*=(const auto &other) {
        return *this = *this * other;
    }

    constexpr vec2<T> operator+(const vec2<T> &other) const {
        return {x + other.x, y + other.y};
    }

    constexpr vec2<T> operator+=(const auto &other) {
        return *this = *this + other;
    }

    constexpr vec2<T> operator+(const T &other) const {
        return {x + other, y + other};
    }

    constexpr vec2<T> operator-(const vec2<T> &other) const {
        return {x - other.x, y - other.y};
    }

    constexpr vec2<T> operator-(const T &other) const {
        return {x - other, y - other};
    }

    constexpr vec2<T> operator-=(const auto &other) {
        return *this = *this - other;
    }

    constexpr vec2<T> operator-() const {
        return {-x, -y};
    };

    constexpr vec2<T> operator/(const vec2<T> &other) const {
        return {x / other.x, y / other.y};
    }

    constexpr vec2<T> operator/(const T &other) const {
        return {x / other, y / other};
    }

    constexpr vec2<T> operator/=(const auto &other) {
        return *this = *this / other;
    }

    friend constexpr bool operator==(const vec2<T> &a, const vec2<T> &b) {
        if constexpr (std::is_floating_point<T>()) {
            return a.x - b.x < std::numeric_limits<T>::epsilon() &&
                   a.y - b.y < std::numeric_limits<T>::epsilon();
        } else {
            return a.x == b.x && a.y == b.y;
        }
    }

    constexpr vec2<double> round() const {
        return map<double>([](T v) { return std::round(v); });
    }

    constexpr vec2<double> trunc() const {
        return map<double>([](T v) { return std::trunc(v); });
    }

    constexpr vec2<float> ceil() const {
        return map<float>([](T v) { return std::ceil(v); });
    }

    template<typename U>
    constexpr vec2<U> cast() const {
        return map<U>([](T v) { return static_cast<U>(v); });
    }

    template<typename U, std::regular_invocable<U> Fn>
    constexpr vec2<U> map(const Fn &&f) const {
        return {f(x), f(y)};
    }

    constexpr vec2<T> normalize() const {
        T mag = magnitude();
        if constexpr (std::is_floating_point<T>()) {
            if (std::fpclassify(mag) == FP_ZERO) {
                return vec2<T>(static_cast<T>(0));
            }
        } else {
            if (mag == 0) {
                return vec2<T>(static_cast<T>(0));
            }
        }
        return *this / mag;
    }

    constexpr T magnitude() const {
        return std::sqrt(x * x + y * y);
    }

    constexpr vec2<T> clamp(T max) const {
        auto mag = magnitude();
        if constexpr (std::is_floating_point<T>()) {
            if (std::fpclassify(mag) == FP_ZERO) {
                return vec2<T>(static_cast<T>(0));
            }
        } else {
            if (mag == 0) {
                return vec2<T>(static_cast<T>(0));
            }
        }

        if (mag > max) {
            return *this * (max / mag);
        }
        return *this;
    }

    constexpr vec2<T> clamp(const vec2<T>& max) const {
        vec2<T> n = *this;
        if (std::abs(x) > max.x) {
             n.x = x > 0 ? max.x : -max.x;
        }
        if (std::abs(y) > max.y) {
            n.y = y > 0 ? max.y : -max.y;
        }
        return n;
    }

    constexpr T sum() const {
        return x + y;
    }

    constexpr T dot(const vec2<T> &other) const {
        return (*this * other).sum();
    }

    constexpr std::string str() const {
        return std::to_string(x) + " , " + std::to_string(y);
    }
};

template <typename T>
struct std::hash<vec2<T>>
{
    std::size_t operator()(const vec2<T>& v) const
    {
        return std::hash<T>()(v.x)
               ^ (std::hash<T>()(v.y) << 1);
    }
};

typedef vec2<float> vec2f;
typedef vec2<int> vec2i;
