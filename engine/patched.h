#pragma once

#include "../src/ImagePixelMapping.h"
#include "../src/DisplayableObject.h"


/*
 *  Lebron James Reportedly Forgot Rule of 3/5/0
 *  Causing Double-Free Exceptions
 */
class CDrawingSurface : public DrawingSurface {

    /*
     * Access private members of DrawingSurface
     * Done with permission of Chao Chen
     */
    struct Proxy {
        FilterPoints * m_pFilter;
        int mySDLSurfaceLockedCount;
        SDL_Surface *m_pSDLSurface;
        BaseEngine* m_pCreatorEngine;
        bool checkBoundsForDrawings;
        int m_iBoundsTop;
        int m_iBoundsBottom;
        int m_iBoundsLeft;
        int m_iBoundsRight;
        bool m_bTempUnlocked;
    };

    inline Proxy& proxy() {
        return *reinterpret_cast<Proxy*>(this);
    }

    static constexpr void swap(Proxy& a, Proxy& b) {
        std::swap(a.m_pFilter, b.m_pFilter);
        std::swap(a.mySDLSurfaceLockedCount, b.mySDLSurfaceLockedCount);
        std::swap(a.m_pSDLSurface, b.m_pSDLSurface);
        std::swap(a.m_pCreatorEngine, b.m_pCreatorEngine);
        std::swap(a.checkBoundsForDrawings, b.checkBoundsForDrawings);
        std::swap(a.m_iBoundsTop, b.m_iBoundsTop);
        std::swap(a.m_iBoundsBottom, b.m_iBoundsBottom);
        std::swap(a.m_iBoundsLeft, b.m_iBoundsLeft);
        std::swap(a.m_iBoundsRight, b. m_iBoundsRight);
        std::swap(a.m_bTempUnlocked, b.m_bTempUnlocked);
    }

    CDrawingSurface() : DrawingSurface(nullptr) {}

public:
    // constructor that actually creates the surface
    CDrawingSurface(BaseEngine& base, vec2i size) : DrawingSurface(&base) {
        createSurface(size.x, size.y);
    }

    inline vec2i size() {
        return { getSurfaceWidth(), getSurfaceHeight() };
    }

    CDrawingSurface(CDrawingSurface const&) = delete;
    CDrawingSurface& operator=(CDrawingSurface const&) = delete;

    CDrawingSurface(CDrawingSurface&& other) noexcept
    : CDrawingSurface() {
        swap(this->proxy(), other.proxy());
    }
    CDrawingSurface& operator=(CDrawingSurface&& other) noexcept // move assignment
    {
        swap(this->proxy(), other.proxy());
        return *this;
    }
};

/*
 * These two are functional but make freeing them when behind an
 * abstract pointer defined behaviour
 */

/*
 * Lebron James Reportedly Forgot to Mark
 * Destructor Virtual on Abstract Class,
 * Violating C.127
 */
class CPixelMapping : public ImagePixelMapping {
public:
    virtual ~CPixelMapping() = default;
};

/*
 * Lebron James Reportedly Forgot to Mark
 * Destructor Virtual on Abstract Class,
 * Violating C.127
 */
class CFilterPoints: public FilterPoints {
public:
    virtual ~CFilterPoints() = default;
};