#pragma once

#include "../src/header.h"
#include "../src/BaseEngine.h"
#include <vector>
#include <unordered_map>

class EventQueueBase {
public:
    virtual ~EventQueueBase() = default;

    virtual void clear() = 0;
};

template<class TEvt>
class EventQueue : public EventQueueBase {
    // unsigned overflow is defined
    // so even if we make 18 quintillion events
    // we're fine as long as some of them are being removed
    size_t id = 0;
public:
    std::unordered_map<size_t, TEvt> evts;

    constexpr auto begin() {
        return iterator(evts.begin(), *this);
    }

    constexpr auto end() {
        return iterator(evts.end(), *this);
    }

    constexpr void add(TEvt &&evt) {
        constexpr bool hasId = requires(const TEvt &t) {
            t.id();
        };

        if constexpr (hasId) {
            evts.insert({evt.id(), std::move(evt)});
        } else {
            evts.insert({id++, std::move(evt)});
        }

    }

    constexpr void clear() override {
        evts.clear();
    }

    struct iterator {
        using inner_iter = std::unordered_map<size_t, TEvt>::iterator;
        using iterator_category = std::forward_iterator_tag;
        using difference_type = inner_iter::difference_type;
        using value_type = TEvt;
        using pointer = value_type *;
        using reference = value_type &;
        typedef inner_iter InnerIter;

        InnerIter inner;
        EventQueue<TEvt> &q;
        bool consumeCurrent = false;

        iterator(InnerIter inner, EventQueue<TEvt> &q) : inner(inner), q(q) {}

        reference operator*() const {
            return inner->second;
        }

        pointer operator->() {
            return &inner->second;
        }

        iterator &operator++() {
            auto currentInner = inner;
            inner++;
            if (consumeCurrent) {
                q.evts.erase(currentInner);
            }
            consumeCurrent = false;
            return *this;
        }

        constexpr void consume() {
            consumeCurrent = true;
        }

        // Postfix increment
        iterator operator++(int) {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        friend bool operator==(const iterator &a, const iterator &b) {
            return a.inner == b.inner;
        };

        friend bool operator!=(const iterator &a, const iterator &b) {
            return a.inner != b.inner;
        };
    };
};


class Events {
    BaseEngine &base;
public:
    std::unordered_map<size_t, EventQueueBase *> qs{};

    template<class TEvt>
    constexpr EventQueue<TEvt> &queue() {
        auto key = typeid(TEvt).hash_code();
        if (!qs.contains(key)) {
            qs.insert({key, static_cast<EventQueueBase *>(new EventQueue<TEvt>())});
        }
        return *static_cast<EventQueue<TEvt> *>(qs.at(key));
    }

    explicit Events(BaseEngine &base) : base(base) {}

    bool isKeyPressed(int keyCode) {
        return base.isKeyPressed(keyCode);
    }

    inline void clearAll() {
        for (auto& [_k, q] : qs) {
            q->clear();
        }
    }

    std::optional<vec2f> clickPos {};

    ~Events() {
        for (auto &[_k, v]: qs) {
            // SAFETY: EventQueueBase must have a virtual destructor
            delete v;
        }
    }
};
