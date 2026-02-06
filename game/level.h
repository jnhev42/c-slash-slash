#pragma once
#include "../engine/render.h"
#include "../engine/map.h"
#include "../engine/oaml.h"
#include "../engine/phys.h"
#include "../engine/loader.h"

#include "groups.h"



constexpr Collider makeRect(vec2f size) {
    auto hs = size / 2;
    std::vector<vec2f> verts {
            hs * vec2f {-1, 1},
            hs * vec2f {1, 1},
            hs * vec2f {1, -1},
            hs * vec2f {-1, -1}
    };
    return Collider { verts };
}

struct Tile {
    static const constexpr vec2f SIZE = {160};

    struct Wall {
        body_ptr<DynamicBody> b;

        static constexpr const DynamicMaterial MATERIAL = {
                {
                    99,
                    false,
                    Groups({groups::WALL, groups::PLAYER + groups::ENEMY })
                    },
                0, 0
        };

        Wall(PhysicsEngine& phys, vec2f pos) :
            b(
                phys.newBody(DynamicBody { pos, makeRect(Tile::SIZE), Wall::MATERIAL })
            ) {}
    };

    struct Door {
        body_ptr<DynamicBody> b;

        Door(PhysicsEngine& phys, vec2f pos) :
                b(
                        phys.newBody(DynamicBody { pos, makeRect(Tile::SIZE), Wall::MATERIAL })
                ) {}
    };

    struct Key {
        body_ptr<DynamicBody> b;

        Key(PhysicsEngine& phys, vec2f pos) :
            b(
                phys.newBody(DynamicBody { pos, makeRect(Tile::SIZE/2), MATERIAL})
            ) {}

        static constexpr const DynamicMaterial MATERIAL = {
                {
                        0,
                        true,
                        Groups{ {groups::PICKUP, groups::PLAYER}, Groups::Group {} }
                },
                0, 0
        };

    };

    struct Next {
        body_ptr<DynamicBody> b;

        Next(PhysicsEngine& phys, vec2f pos) :
            b(
                phys.newBody(DynamicBody { pos, makeRect(Tile::SIZE/2), Key::MATERIAL})
            )
        {}
    };

    struct Empty {};
    struct Unset {};

    using Kind = std::variant<
            Wall,
            Unset,
            Empty,
            Door,
            Key,
            Next
    >;
    Kind k { Unset {} };
    vec2i coords {-1, -1};
    Tile() = default;
    explicit Tile(Kind k, vec2i coords) : k(std::move(k)), coords(coords) {}
    struct Code {
        char code;

        constexpr bool operator==(const Code& other) const {
            return code == other.code;
        }

        constexpr bool isWall() const {
            return code == 'W';
        }
    };

    constexpr static Code WALL =  { 'W' };
    constexpr static Code EMPTY = { '.' };
    constexpr static Code KEY = { 'k' };
    constexpr static Code DOOR = { 'D' };
    constexpr static Code NEXT = { 'N' };

    constexpr Code getCode() const {
        if (std::holds_alternative<Wall>(k)) return WALL;
        else if (std::holds_alternative<Empty>(k)) return EMPTY;
        else if (std::holds_alternative<Key>(k)) return KEY;
        else if (std::holds_alternative<Door>(k)) return DOOR;
        else if (std::holds_alternative<Next>(k)) return NEXT;
        return EMPTY;
    }
};

class Level : public virtual Map<Tile> {
public:
    struct AdjTiles {
        Tile::Code north;
        Tile::Code east;
        Tile::Code south;
        Tile::Code west;
    };

    std::unordered_map<std::string, SimpleImage> imgs {};

    std::vector<vec2i> doors {};
    std::optional<vec2i> key {};
    std::optional<vec2i> next {};

    Level(RenderCtx &ctx, vec2i mapSize, PhysicsEngine& phys, std::string levelFile) :
        TileManager(1, 1, mapSize.x, mapSize.y),
        Map(ctx, mapSize, Tile::SIZE, []() { return Tile{}; }) {
        auto data = load::levelData(levelFile);
        Tile t = Tile {};
        //Tile t_ = t;
        for (int y = 0; y < data.size(); y++) {
            for (int x = 0; x < data[y].size(); x++) {
                Tile::Code code { data[y][x] };
                auto coords = vec2i { x, int(data[x].size()) - y - 1 };
                if (code == Tile::WALL) {
                    setTile(coords, Tile { Tile::Wall(phys, tilePos(coords)), coords });
                } else if (code == Tile::DOOR)  {
                    setTile(coords, Tile { Tile::Door(phys, tilePos(coords)), coords });
                    doors.push_back(coords);
                } else if (code == Tile::KEY) {
                    setTile(coords, Tile { Tile::Key(phys, tilePos(coords)), coords });
                    key = coords;
                } else if (code == Tile::NEXT) {
                    setTile(coords, Tile { Tile::Next(phys, tilePos(coords)), coords });
                    next = coords;
                } else {
                    setTile(coords, Tile { Tile::Empty {}, coords});
                }
            }
        }

        OAML oaml = OAML::load("bg/images.toml");
        imgs = load::imageGroup(oaml, "background");
    }

    inline auto getAdjacent(vec2i coords) {
        auto north = coords + vec2i {0, 1 };
        auto east = coords + vec2i { 1, 0 };
        auto south = coords + vec2i { 0, -1 };
        auto west = coords + vec2i { -1, 0 };

        return AdjTiles {
            north.y == mapSize.y ? Tile::WALL : getTile(north).getCode(),
            east.x == mapSize.x ? Tile::WALL : getTile(east).getCode(),
            south.y < 0 ? Tile::WALL : getTile(south).getCode(),
            west.x < 0 ? Tile::WALL : getTile(west).getCode()
        };
    }


    inline SimpleImage& getImage(vec2i tile) {
        auto code = getTile(tile).getCode();
        if (code == Tile::DOOR) {
            return imgs["door"];
        }
        if (code == Tile::NEXT) {
            return imgs["next-level"];
        }
        if (code != Tile::WALL) return imgs["blank"];
        auto adjs = getAdjacent(tile);
        if (adjs.north.isWall() && adjs.east.isWall() && adjs.south.isWall() && adjs.west.isWall()) {
            return imgs["empty"];
        }
        // TODO - compute diag adjs to add corners, would look nicer
        if (adjs.south.isWall()) {
            // not south wall
            if (adjs.north.isWall()) {
                // side wall
                if (adjs.west.isWall()) {
                    return imgs["wall-east-center"];
                } else if (adjs.east.isWall()) {
                    return imgs["wall-west-center"];
                } else {
                    std::cout << "Unsupported 1 Wide extrusion\n";
                    return imgs["empty"];
                }
            } else {
                // north wall
                if (adjs.east.isWall() && adjs.west.isWall()) {
                    return imgs["wall-north-full"];
                } else if (adjs.west.isWall()) {
                    return imgs["wall-north-right"];
                } else if (adjs.east.isWall()) {
                    return imgs["wall-north-left"];
                } else {
                    std::cout << "Unsupported 1 Wide extrusion\n";
                    return imgs["wall-north-full"];
                }
            }
        } else {
            // must be south
            if (adjs.west.isWall() && adjs.east.isWall()) {
                return imgs["wall-south-full"];
            } else if (adjs.west.isWall()) {
                return imgs["wall-south-right"];
            } else if (adjs.east.isWall()) {
                return imgs["wall-south-left"];
            } else {
                return imgs["wall-south-center"];
            }
        }
    }


    void drawTile
        (RenderCtx &ctx, DrawingSurface &tileSurface, vec2i tile, vec2f pos) override {
        auto& t = getTile(tile);
        auto& image = getImage(tile);

//        if (std::holds_alternative<Tile::Door>(t.k)) {
//            image = imgs["door"];
//        }

        draw::image(ctx, tileSurface,  image, pos);

        if (std::holds_alternative<Tile::Key>(t.k)) {
            draw::image(ctx, tileSurface, imgs["keys"], pos);
        }



//        auto screenPos = ctx.toScreen(pos);
//        std::string coords  = tile.str();
//        tileSurface.drawFastString(screenPos.x -70 , screenPos.y, coords.c_str(), Color::white().raw() ,nullptr);
    }


    inline void openDoors() {
        for (auto &door: doors) {
            //setTile(door, Tile{Tile::Door::open(), door});
            setTile(door, Tile { Tile::Empty(), door } );
            redrawTile(door);
        }
        doors.clear();
    }

    inline void update(Events& evts) {
        if (key) {
            auto& keyInner = get<Tile::Key>(getTile(*key).k);
            for(auto& evt : evts.queue<PhysEvt>()) {
                if (evt.a != keyInner.b.getId()) continue;
                openDoors();
                setTile(*key, Tile { Tile::Empty {}, *key });
                redrawTile(*key);
                key = {};
                break;
            }
        }

        if (next) {
            auto& nextInner = get<Tile::Next>(getTile(*next).k);
            for (auto& evt : evts.queue<PhysEvt>()) {
                if (evt.a != nextInner.b.getId()) continue;
                evts.queue<NextLevelEvt>().add({});
            }
        }

    }
};
