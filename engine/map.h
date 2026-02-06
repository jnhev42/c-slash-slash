#pragma once


#include "../src/TileManager.h"
#include "patched.h"
#include "vec2.h"

/*
 * Template for storing more complex tile data than an integer
 *
 * SAFETY: Must not be declared const, or inside any declared const
 * containers.
 */
template<typename TTile>
class Map : public virtual TileManager {
    RenderCtx ctx;
public:
    vec2i mapSize;
    vec2f tileSize;
    std::vector<TTile> map;
private:
    CDrawingSurface surface;

    void virtDrawTileAt(BaseEngine *pEngine, DrawingSurface *pSurface, int iMapX, int iMapY, int iStartPositionScreenX,
                        int iStartPositionScreenY) const override {
        vec2i coords{iMapX, iMapY};
        auto pos = tilePos(coords);
        auto &mut_this = *const_cast<Map<TTile> *>(this);
        mut_this.drawTile(mut_this.ctx, mut_this.surface, coords, pos);
    }

public:
    Map(RenderCtx &worldCtx, vec2i mapSize, vec2f tileSize, auto&& genDefault) :
            TileManager(
                    1, 1,
                    mapSize.x, mapSize.y),
            ctx(
                    worldCtx.baseEngine(), worldCtx.getScreenScale(),
                    (mapSize.cast<float>() * tileSize * worldCtx.getScreenScale()).ceil().cast<int>() + 1
            ),
            mapSize(mapSize),
            tileSize(tileSize),
            map(),
            surface(ctx.baseEngine(), ctx.windowSize()) {
        map.resize(mapSize.x * mapSize.y);
        std::generate(map.begin(), map.end(), genDefault);
        surface.removeBoundsCheck();
        surface.setDrawPointsFilter(nullptr);
    }

    inline void redrawTile(vec2i tile) {
        drawTile(ctx, surface, tile, tilePos(tile));
    }

    virtual void drawTile(RenderCtx &ctx, DrawingSurface &surface, vec2i tile, vec2f pos) = 0;

    void render(RenderCtx &worldCtx, DrawingSurface &renderSurface) {
        auto start = ctx.toScreen(worldCtx.cameraPos);
        start -= worldCtx.windowSize() / 2;

        renderSurface.copyRectangleFrom(&surface, 0, 0,
                                        worldCtx.windowSize().x,
                                        worldCtx.windowSize().y,
                                        start.x, start.y);
    }

    void redrawAll() {
        drawAllTiles(&ctx.baseEngine(), &surface);
    }

    TTile& getTile(vec2i pos) {
        if (pos.x >= mapSize.x || pos.y >= mapSize.y) {
            std::cerr << "Get tile out of bounds: " << pos.str() << " inside " << mapSize.str() << std::endl;
            exit(-1);
        }

        return map.at(pos.x + pos.y * mapSize.y);
    }

    void setTile(vec2i pos, TTile tile) {
        if (pos.x >= mapSize.x || pos.y >= mapSize.y) exit(-1);
        std::exchange(getTile(pos), std::move(tile));
    }

    vec2f tilePos(vec2i coords) const {
        return (coords.cast<float>() - mapSize.cast<float>() / 2) * tileSize + (tileSize / 2);
    }

    vec2i tileCoords(vec2f pos) {
        return ((pos - tileSize / 2) / tileSize + mapSize.cast<float>() / 2).trunc().cast<int>();
    }

    vec2f getTileSize() const {
        return tileSize;
    }

    vec2i getMapSize() const {
        return mapSize;
    }

    DrawingSurface &tileSurface() {
        return surface;
    }
};
