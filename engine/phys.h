#pragma once

#include <optional>
#include <iostream>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include <unordered_map>
#include <iterator>
#include <algorithm>
#include <span>

#include "vec2.h"
#include "events.h"

constexpr const size_t PHYS_SUB_STEPS = 8;

namespace vertex {
    constexpr vec2f center(const std::vector<vec2f>& verts) {
        auto total = vec2f(0);
        for (const auto& vert : verts) {
            total += vert;
        }
        return total / float(verts.size());
    }

    constexpr void offset(std::vector<vec2f>& verts, vec2f offset) {
        for (auto& vert : verts) {
            vert += offset;
        }
    }
}

class Bounds {
public:
    vec2f min;
    vec2f max;

    constexpr Bounds(vec2f min, vec2f max) :
            min(min), max(max) {}

    constexpr auto intersects(const Bounds &other) const {
        return innerIntersects(*this, other);
    }

    constexpr void offset(vec2f pos) {
        min += pos;
        max += pos;
    }

    static constexpr Bounds worst() {
        return { {INFINITY } ,  { -INFINITY } };
    }

    static constexpr Bounds largest(Bounds a, Bounds b) {
        return {
                { std::min(a.min.x, b.min.x), std::min(a.min.y, b.min.y) },
                { std::max(a.max.x, b.max.x), std::max(a.max.y, b.max.y) }
        };
    }

private:
    friend constexpr bool innerIntersects(const Bounds &a, const Bounds &b) {
        auto [ax1, ay1] = a.min;
        auto [ax2, ay2] = a.max;
        auto [bx1, by1] = b.min;
        auto [bx2, by2] = b.max;
        return (ax1 < bx2 &&
                ax2 > bx1 &&
                ay1 < by2 &&
                ay2 > by1);
    }
};



struct Groups {
    struct Group {
        uint32_t memberships;
        uint32_t filter;
    };

    Group collide;
    Group solve;

    constexpr bool none() const {
        return !collide.memberships || !collide.filter;
    }

    static constexpr bool check(const Group& a, const Group& b) {
        return (a.memberships & b.filter) != 0 &&
               (b.memberships & a.filter) != 0;
    }

    constexpr Groups(Group collide, Group solve) :
            collide(collide), solve(solve) {}

    explicit constexpr Groups(Group same) : collide(same), solve(same) {}

    constexpr Groups() : collide({0, 0}), solve({0, 0}) {}
};

namespace sat {
    class Projection {
    public:
        float min, max;

        constexpr Projection(float min, float max) : min(min), max(max) {}

        constexpr bool isOverlap(const Projection &other) const {
            return (min < other.max && other.min < max);
        }

        constexpr float overlapAmount(const Projection &other) const {
            return std::min(max, other.max) - std::max(min, other.min);
        }

        constexpr bool contains(const Projection &other) {
            return ( min < other.min && max > other.max);
        }
    };

    class Polygon {
    public:
        std::vector<vec2f> &verts;

        constexpr explicit Polygon(std::vector<vec2f> &verts) : verts(verts) {}

        constexpr void offset(vec2f pos) {
            for (auto &vert: verts) {
                vert += pos;
            }
        }

        constexpr Projection project(vec2f axis) const {
            auto min = INFINITY;
            auto max = -INFINITY;
            for (auto vert: verts) {
                auto proj = axis.dot(vert);
                if (proj < min) {
                    min = proj;
                }
                if (proj > max) {
                    max = proj;
                }
            }
            return {min, max};
        }

        constexpr void axes(std::vector<vec2f> &axisBuf) const {
            axisBuf.reserve(verts.size());
            for (size_t i = 0; i < verts.size(); i++) {
                vec2f cur = verts[i];
                vec2f next = verts[i + 1 == verts.size() ? 0 : i + 1];
                vec2f edge = (cur - next).normalize();
                vec2f normal{ edge.y,  -edge.x };
                axisBuf.push_back(normal);
            }
        }

        constexpr auto axes() const {
            std::vector<vec2f> a{};
            axes(a);
            return a;
        }
    };

    class Mtv {
    public:
        float overlap;
        vec2f axis;

        constexpr explicit Mtv(float overlap, vec2f axis) : overlap(overlap), axis(axis) {}

        constexpr Mtv() : overlap(0), axis(0) {}
    };

    constexpr bool
    checkAxes(const Polygon &a, const Polygon &b, const std::vector<vec2f> &axes, std::vector<Mtv> &mtvs) {
        for (auto axis: axes) {
            Projection aProj = a.project(axis);
            Projection bProj = b.project(axis);
            if (!aProj.isOverlap(bProj)) {
                return false;
            } else {
                float overlap = aProj.overlapAmount(bProj);
                mtvs.emplace_back(overlap, axis);
            }
        }
        return true;
    }

    constexpr std::vector<Mtv> sat(const Polygon &a, const Polygon &b) {
        std::vector<Mtv> mtvs{};
        if (!checkAxes(a, b, a.axes(), mtvs)) return {};
        if (!checkAxes(a, b, b.axes(), mtvs)) return {};
        return mtvs;
    }
}


class BodyId {
public:
    size_t idx;
    size_t gen;
    bool inUse{true};

    constexpr BodyId(size_t idx, size_t gen) : idx(idx), gen(gen) {}

    constexpr auto operator==(const BodyId &other) const {
        return (idx == other.idx) && (gen == other.gen) && (inUse == other.inUse);
    }

    constexpr auto isEmpty() const {
        return !inUse;
    }

    constexpr void setEmpty() {
        inUse = false;
    }

    constexpr BodyId ancestor(size_t newIdx) const {
        return {newIdx, gen + 1};
    }

    constexpr static BodyId invalid() {
        return {SIZE_MAX, 0};
    }

    constexpr bool isValid() const {
        return idx != SIZE_MAX;
    }
};


class CollisionData {
public:
    constexpr static const size_t MAX_COLS = 4;
    std::array<sat::Mtv, MAX_COLS> mtvs {};
    size_t len {0};

    constexpr auto begin() {
        return mtvs.begin();
    }

    constexpr auto end() {
        return mtvs.begin() + len;
    }

    constexpr void add(sat::Mtv mtv) {
        if (len == MAX_COLS) return;
        mtvs[len++] = mtv;
    }

    constexpr bool isFull() {
        return len == MAX_COLS;
    }

    constexpr bool isEmpty() {
        return len == 0;
    }

    constexpr CollisionData() {}


    constexpr void invert() {
        for (auto& mtv : mtvs) {
            mtv.axis *= -1;
        }
    }

    constexpr void half() {
        for (auto& mtv : mtvs) {
            mtv.overlap /= 2;
        }
    }

    constexpr static CollisionData one(sat::Mtv mtv) {
        CollisionData cd {};
        cd.mtvs[0] = mtv;
        cd.len = 1;
        return cd;
    }
};

class Collider {
public:
    vec2f center;
    std::vector<vec2f> vertBuf;
    std::vector<vec2f> vertOffsets;


    constexpr Bounds bounds() const {
        auto best = Bounds::worst();
        for (const auto &vert: vertOffsets) {
            if (vert.x > best.max.x) best.max.x = vert.x;
            if (vert.y > best.max.y) best.max.y = vert.y;
            if (vert.x < best.min.x) best.min.x = vert.x;
            if (vert.y < best.min.y) best.min.y = vert.y;
        }
        return best;
    }

    constexpr explicit Collider(std::vector<vec2f> verts) noexcept:
            center(vertex::center(verts)), vertBuf(verts), vertOffsets(std::move(verts))  {}

    constexpr sat::Polygon poly() {
        vertBuf = vertOffsets;
        return sat::Polygon{vertBuf};
    }

    constexpr std::optional<sat::Mtv> check(const vec2f &thisPos, Collider &other, const vec2f &otherPos) {
        auto thisPoly = this->poly();
        thisPoly.offset(thisPos);
        auto otherPoly = other.poly();
        otherPoly.offset(otherPos);
        auto mtvs = sat::sat(thisPoly, otherPoly);
        if (mtvs.empty()) return {};
        auto orig = (thisPos + center) - (otherPos + other.center);
        std::optional<sat::Mtv> minMtv;
        for (auto& mtv : mtvs) {
            if (orig.dot(mtv.axis) <= 0) continue;
            if (!minMtv.has_value() || mtv.overlap < minMtv->overlap) {
                minMtv = mtv;
            }
        }
        return minMtv;
    }
};

struct PhysicsMaterial {
    ssize_t dominance;
    bool events;
    Groups groups;
};

struct DynamicMaterial : public PhysicsMaterial {
    vec2f max_speed;
    vec2f friction;
};

class BaseBody {
public:
    Bounds bounds;
    ssize_t dominance;
    bool events;
    vec2f pos;
    Groups groups;

    BaseBody(vec2f pos, Bounds bounds, PhysicsMaterial mat) :
        bounds(bounds), dominance(mat.dominance),
        events(mat.events), pos(pos),
        groups(mat.groups) {}
};

class DynBaseBody : public BaseBody {
public:
    vec2f last_pos;
    vec2f accel { 0 };
    vec2f max_speed;
    vec2f friction;
    vec2f correction { 0 };

    constexpr void step_dyn(float dt) {
        vec2f vel = pos - last_pos;
        vel *= (vec2f {1} - (friction * dt));
        vel = vel.clamp(max_speed * dt);
        last_pos = pos;
        pos += vel + accel * dt * dt * PHYS_SUB_STEPS;
        accel = vec2f(0);
        correction = vec2f(0);
    }

    DynBaseBody(vec2f pos, Bounds b, DynamicMaterial mat) :
        BaseBody(pos, b, mat),
        last_pos(pos), max_speed(mat.max_speed), friction(mat.friction) {}

    constexpr void solve_dyn(CollisionData& cd) {
        for (auto& mtv : cd) {
            auto proj = correction.dot(mtv.axis * mtv.overlap);
            if (proj < 1) {
                auto comp = mtv.axis * ((1 - proj) * mtv.overlap);
                pos += comp;
                correction += comp;
            }
        }
    }

    constexpr vec2f velocity() const {
        return pos - last_pos;
    }
};

class DynamicBody : public DynBaseBody {
public:
    Collider col;

    DynamicBody(vec2f pos, Collider col, DynamicMaterial mat) :
            DynBaseBody(pos, col.bounds(), mat), col(std::move(col)) {}

    constexpr void step(float dt) {
        step_dyn(dt);
    }

    constexpr auto colliders() {
        return std::make_pair(&col, &col + 1);
    }

    constexpr void solve(CollisionData& cd) {
        solve_dyn(cd);
    }
};

template<size_t NCol>
class MultiDynBody : public DynBaseBody {
public:
    std::array<Collider, NCol> cols;

    static constexpr Bounds max_bounds(const std::array<Collider, NCol>& cols) {
        auto best = Bounds::worst();
        for (const auto& col : cols) {
            best = Bounds::largest(best, col.bounds());
        }
        return best;
    }

    constexpr auto colliders() {
        return std::make_pair(cols.begin(), cols.end());
    }

    MultiDynBody(vec2f pos, std::array<Collider, NCol> cols, DynamicMaterial mat) :
        DynBaseBody(pos, max_bounds(cols), mat) {}

    constexpr void step(float dt) {
        step_dyn(dt);
    }

    constexpr void solve(CollisionData& cd) {
        solve_dyn(cd);
    }
};

/**
 * Holds a reference to a list of colliders for efficient inter-frame changes
 */
class AnimatedBody : public DynBaseBody {
public:
    std::vector<Collider> cols;

    static constexpr Bounds max_bounds(const std::vector<Collider>& cols) {
        auto best = Bounds::worst();
        for (const auto& col : cols) {
            best = Bounds::largest(best, col.bounds());
        }
        return best;
    }

    AnimatedBody(vec2f pos, std::vector<Collider> cols, DynamicMaterial mat) :
            DynBaseBody(pos, max_bounds(cols), mat), cols(std::move(cols)) {}

    constexpr void step(float dt) {
        step_dyn(dt);
    }

    constexpr auto colliders() {
        return std::make_pair(cols.begin(), cols.end());
    }

    constexpr void solve(CollisionData& cd) {
        solve_dyn(cd);
    }

    constexpr void setCollider(std::vector<Collider>& newCols) {
        bounds = max_bounds(newCols);
        cols = std::move(newCols);
    }

};

typedef std::variant<
        DynamicBody,
//        MultiDynBody<2>,
//        MultiDynBody<3>,
//        MultiDynBody<4>,
//        MultiDynBody<5>,
        AnimatedBody
> PhysicsBodyInner;

constexpr CollisionData check(const DynamicBody& a, const DynamicBody& b);

class PhysicsBody {
public:
    PhysicsBodyInner inner;
    BodyId id;

    explicit PhysicsBody(PhysicsBodyInner inner, BodyId id) : inner(std::move(inner)), id(id) {}

    constexpr void step(float dt) {
        std::visit([&](auto &body) { body.step(dt); }, inner);
    }

    constexpr CollisionData check(PhysicsBody &other) {
        return std::visit([&](auto &body) {
            return std::visit([&](auto &other) {
                auto cd = PhysicsBody::checkBodies(body, other);
                return cd;
            }, other.inner);
        }, inner);
    }

    constexpr void solve(CollisionData& cd) {
        std::visit([&](auto &body) { body.solve(cd); }, inner);
    }

    // access members of BaseBody

    constexpr vec2f &pos() {
        return std::visit([&](auto &body) -> auto & { return body.pos; }, inner);
    }

    constexpr Bounds bounds() {
        return std::visit([&](auto &body) { return body.bounds; }, inner);
    }

    constexpr ssize_t dominance() const {
        return std::visit([&](auto &body) { return body.dominance; }, inner);
    }

    constexpr bool events() const {
        return std::visit([&](auto &body) { return body.events; }, inner);
    }

    constexpr Groups groups() const {
        return std::visit([&](auto &body) { return body.groups; }, inner);
    }


    // unbelievably inefficient but its just a debug outline
    constexpr auto colliders() {
        return std::visit([&](auto &body) {
            auto [begin, end] = body.colliders();
            return std::vector<Collider> { begin, end };
        }, inner);
    }

    template<typename TBegin, typename TEnd, typename UBegin, typename UEnd>
    static constexpr CollisionData check_cols(
            TBegin beginA, TEnd endA, vec2f posA,
            UBegin beginB, UEnd endB, vec2f posB) {
        CollisionData cd {};
        for (auto itA = beginA; itA != endA; ++itA) {
            auto& aCol = *itA;
            for (auto itB = beginB; itB != endB; ++itB) {
                auto& bCol = *itB;
                if (auto col = aCol.check(posA, bCol, posB)) {
                    cd.add(*col);
                    if (cd.isFull()) return cd;
                }
            }
        }

        return cd;
    }

    static constexpr CollisionData checkBodies(auto& a, auto& b) {
        auto [aBegin, aEnd] = a.colliders();
        auto [bBegin, bEnd] = b.colliders();
        return check_cols(aBegin, aEnd, a.pos, bBegin, bEnd, b.pos);
    }
};

template<typename T>
class body_ptr {
    friend class PhysicsEngine;

    BodyId id = BodyId::invalid();

    class PhysicsEngine* engine = nullptr;

    constexpr T &getBody();

public:
    constexpr body_ptr() = default;
    constexpr explicit body_ptr(PhysicsEngine* engine, BodyId id) : id(id), engine(engine) {}

    // disable copies
    body_ptr(const body_ptr &obj) = delete;

    body_ptr &operator=(const body_ptr &obj) = delete;

    constexpr void swap(body_ptr<T>& other) {
        std::swap(this->engine, other.engine);
        std::swap(this->id, other.id);
    }

    // enable moves
    constexpr body_ptr &operator=(body_ptr &&obj) noexcept {
        std::swap(this->engine, obj.engine);
        std::swap(this->id, obj.id);
        return *this;
    }



    constexpr body_ptr(body_ptr &&obj) noexcept: body_ptr() {
        std::swap(this->engine, obj.engine);
        std::swap(this->id, obj.id);
    }

    constexpr T *operator->() {
        return &getBody();
    }

    constexpr T &operator*() {
        return getBody();
    }

    constexpr BodyId getId() const {
        return id;
    }

    constexpr bool operator==(const body_ptr &other) {
        return id == other.id;
    }

    constexpr explicit operator bool() {
        return id != BodyId::invalid();
    }

    constexpr ~body_ptr();
};

struct PhysEvt {
    BodyId a;
    BodyId b;

    constexpr size_t id() const {
        return (a.idx << 32) + b.idx;
    }
};

class PhysicsEngine {
public:
    std::vector<PhysicsBody> bodies{};
    float targetFramerate{60.f};

    PhysicsEngine() = default;

    // to move that which has smart pointers to it is sin
    PhysicsEngine(const PhysicsEngine&) = delete;
    PhysicsEngine& operator=(const PhysicsEngine&) = delete;
    PhysicsEngine(PhysicsEngine&&) noexcept = delete;
    PhysicsEngine& operator=(PhysicsEngine&&) noexcept = delete;

    template<class TBody>
    body_ptr<TBody> newBody(TBody bodyInner) {
        for (size_t i = 0; i < bodies.size(); i++) {
            auto &body = bodies[i].id;
            if (body.isEmpty()) {
                bodies[i].inner = std::move(bodyInner);
                bodies[i].id = body.ancestor(i);
                return body_ptr<TBody>(this, bodies[i].id);
            }
        }

        PhysicsBody newBody{std::move(bodyInner), {bodies.size(), 0}};
        bodies.push_back(newBody);
        return body_ptr<TBody>(this, newBody.id);
    }

    template<class TBody>
    constexpr TBody &getBody(const body_ptr<TBody> &ptr) {
        auto &body = bodies[ptr.id.idx];
        if (body.id.gen < ptr.id.gen) {
            std::cout << "[Warning] Using dead body" << std::endl;
        }
        return get<TBody>(body.inner);
    }

    template<class TBody>
    void deleteBody(const body_ptr<TBody> &ptr) {
        bodies[ptr.id.idx].id.setEmpty();
    }

    void fixedUpdate(Events &evts, float dt) {
        auto &physQueue = evts.queue<PhysEvt>();
        physQueue.clear();

        for (size_t i = 0; i < PHYS_SUB_STEPS; i++) {
            for (auto ita = bodies.begin(); ita < bodies.end(); ita++) {
                auto &a = *ita;
                if (a.id.isEmpty()) continue;
                if (a.groups().none()) continue;

                a.step(dt / PHYS_SUB_STEPS);

                auto aBounds = a.bounds();
                aBounds.offset(a.pos());

                for (auto itb = ita + 1; itb < bodies.end(); itb++) {
                    auto &b = *itb;
                    if (b.id.isEmpty()) continue;
                    if (!Groups::check(a.groups().collide, b.groups().collide)) continue;
                    auto bBounds = b.bounds();
                    bBounds.offset(b.pos());

                    if (aBounds.intersects(bBounds)) {
                        auto cd = a.check(b);
                        if (cd.isEmpty()) continue;

                        if (Groups::check(a.groups().solve, b.groups().solve)) {
                            if (a.dominance() == b.dominance()) {
                                cd.half();
                                a.solve(cd);
                                cd.invert();
                                b.solve(cd);
                            } else if (a.dominance() > b.dominance()) {
                                cd.invert();
                                b.solve(cd);
                            } else {
                                a.solve(cd);
                            }
                        }
                        if (a.events()) {
                            physQueue.add(PhysEvt{a.id, b.id});
                        }
                        if (b.events()) {
                            physQueue.add(PhysEvt{b.id, a.id});
                        }
                    }
                }
            }
        }
    }
};

template<class T>
constexpr body_ptr<T>::~body_ptr() {
    if (id.isValid()) {
        engine->deleteBody(*this);
    }
}

template<class T>
constexpr T &body_ptr<T>::getBody() {
    return engine->getBody(*this);
}
