#pragma once

#include "../src/BaseEngine.h"

#include "phys.h"
#include "oaml.h"
#include "animation.h"

namespace load {
    inline
    Collider collider(OAML &oaml, const std::string &name, const vec2f& imageBounds) {
        auto& polyVertProps = oaml[name]
                .get<OAML::Props>("verts");
        std::vector<vec2f> poly {};
        for (auto& vertProp : polyVertProps) {
            auto screenVert = vertProp.get<vec2i>();
            auto worldVert = screenVert.cast<float>() - (imageBounds / 2);
            worldVert.y *= -1;
            poly.push_back(worldVert);
        }

        return Collider { poly };
    }

    inline
    std::vector<Collider> colliderGroup(OAML& oaml, const std::string &name) {
        auto& colsObj = oaml[name];
        auto imageBounds = colsObj.get<vec2i>("image_size").cast<float>();

        std::vector<Collider> cols {};
        for (auto& polyName : colsObj.get<OAML::Props>("polys")) {
            cols.push_back(collider(
                    oaml,
                    polyName.get<std::string>(),
                    imageBounds
                    ));
        }

        return cols;
    }

    inline
    Frame frame(OAML &oaml, const std::string &name, const std::string& basePath, BaseEngine& base) {
        auto& frameObj = oaml[name];
        SimpleImage image = ImageManager::loadImage(
                basePath + frameObj.get<std::string>("file"), true
        );
        image.setTransparencyColour(0x000000);
        vec2f imageBounds = vec2i { image.getWidth(), image.getHeight() }.cast<float>();

        return Frame {
            Sprite(image, base),
            frameObj.get<float>("duration"),
        };
    }

    inline
    Animation animation(
            OAML &oaml, const std::string& name, const std::string& basePath,
            std::vector<Collider> cols, BaseEngine& baseEngine) {
        std::vector<Frame> frames {};
        auto& variantFrames = oaml[name]
                .get<OAML::Props>("frames");

        for (auto& frameProp : variantFrames) {
            frames.push_back(frame(
                    oaml,
                    frameProp.get<std::string>(),
                    basePath,
                    baseEngine
            ));
        }

        return Animation { std::move(frames), std::move(cols) };
    }

    inline
    std::unordered_map<std::string, Animation> animationGroup(OAML &oaml, const std::string &name, BaseEngine& baseEngine) {
        std::unordered_map<std::string, Animation> anims {};

        auto& animsSpec = oaml[name];
        auto& basePath = animsSpec.get<std::string>("base_path");
        auto& variantNames = animsSpec.get<OAML::Props>("variants");
        auto& imageBounds = animsSpec.get<vec2i>("image_size");


        std::vector<Collider> cols {};
        for(auto& polyName : animsSpec.get<OAML::Props>("polys")) {
            cols.push_back(collider(
                    oaml,
                    polyName.get<std::string>(),
                    imageBounds.cast<float>()
            ));
        }

        for (auto& nameProp : variantNames) {
            auto& animName = nameProp.get<std::string>();
            auto anim = animation(oaml, animName, basePath, cols, baseEngine);
            anims.insert({animName, std::move(anim)});
        }


        return anims;
    }

    inline
    std::unordered_map<std::string, SimpleImage> imageGroup(OAML& oaml, const std::string &name) {
        auto& imgsSpec = oaml[name];
        auto& basePath = imgsSpec.get<std::string>("base_path");
        OAML::Props imageList {};
        if (imgsSpec.has<std::string>("images")) {
            auto& regex = imgsSpec.get<std::string>("images");
            for (auto& [imageName, obj] : oaml.objs) {
                if (imageName == name) continue;
                std::regex r(regex);
                std::smatch match;
                if (std::regex_match(imageName, match, r)) {
                    imageList.push_back(OAML::Prop { imageName });
                }
            }
        } else {
            imageList = imgsSpec.get<OAML::Props>("images");
        }

        std::unordered_map<std::string, SimpleImage> imgs {};
        for (auto& imgProp : imageList) {
            auto& imgName = imgProp.get<std::string >();
            auto& imgSpec = oaml[imgName];
            auto img = ImageManager::loadImage(
                    basePath + imgSpec.get<std::string>("path"),
                    true);
            img.setTransparencyColour(0x000000);
            imgs.insert({imgName, img});
        }
        return imgs;
    }

    inline
    std::vector<std::vector<char>> levelData(const std::string& filename) {
        std::ifstream file { filename };
        std::string buf;
        std::vector<std::vector<char>> lines {};
        while (std::getline(file, buf)) {
            lines.emplace_back( buf.begin(), buf.end() );
        }
        return lines;
    }

    template<size_t Fields>
    using FillMeta = std::array<std::string_view, Fields>;

    template<typename T, typename TMember>
    static inline T fillStruct(std::unordered_map<std::string, TMember>& anims) {
        if constexpr (T::VARS.size() == 1) {
            auto [a1] = T::VARS;
            return T{std::move(anims[std::string(a1)])};
        } else if constexpr (T::VARS.size() == 2) {
            auto [a1, a2] = T::VARS;
            return T{std::move(anims[std::string(a1)]),
                     std::move(anims[std::string(a2)])};
        } else if constexpr (T::VARS.size() == 3) {
            auto [a1, a2, a3] = T::VARS;
            return T{std::move(anims[std::string(a1)]),
                     std::move(anims[std::string(a2)]),
                     std::move(anims[std::string(a3)])};
        } else if constexpr (T::VARS.size() == 4) {
            auto [a1, a2, a3, a4] = T::VARS;
            return T{std::move(anims[std::string(a1)]),
                     std::move(anims[std::string(a2)]),
                     std::move(anims[std::string(a3)]),
                     std::move(anims[std::string(a4)])};
        } else if constexpr (T::VARS.size() == 5) {
            auto [a1, a2, a3, a4, a5] = T::VARS;
            return T{std::move(anims[std::string(a1)]),
                     std::move(anims[std::string(a2)]),
                     std::move(anims[std::string(a3)]),
                     std::move(anims[std::string(a4)]),
                     std::move(anims[std::string(a5)])};
        } else if constexpr (T::VARS.size() == 6) {
            auto [a1, a2, a3, a4, a5, a6] = T::VARS;
            return T{std::move(anims[std::string(a1)]),
                     std::move(anims[std::string(a2)]),
                     std::move(anims[std::string(a3)]),
                     std::move(anims[std::string(a4)]),
                     std::move(anims[std::string(a5)]),
                     std::move(anims[std::string(a6)])};
        } else {
            static_assert(true, "too many VARS");
        }
    }
}