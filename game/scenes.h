#pragma once
#include <memory>
#include <optional>

class Scene;
class Engine;
namespace scene {
    inline std::unique_ptr<Scene> home(Engine&);
    inline std::unique_ptr<Scene> game(Engine&, PlayerStats = {});
    inline std::unique_ptr<Scene> pause(Engine&);
    inline std::unique_ptr<Scene> highscore(Engine&, std::optional<int> score = {});
    inline std::unique_ptr<Scene> demo(Engine&);
}
