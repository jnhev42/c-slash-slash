#pragma once

#include "../engine/engine.h"
#include "../engine/scene.h"
#include "../engine/oaml.h"
#include "../engine/loader.h"
#include "../engine/text_input.h"

#include "scenes.h"

class Highscore : public virtual Scene {
public:
    Engine& engine;
    OAML data = OAML::load("highscore.toml");
    SimpleImage bg = load::imageGroup(data, "highscore")["background"];
    std::optional<int> achievedScore {};
    TextInputHandler handler {};
    int highscore = 0;
    std::string highscoreName {};

    inline void loadHighscore() {
        std::ifstream file { "highscore.txt" };
        if (!file.good()) {
            highscore = -1;
            highscoreName = "Nobody";
            return;
        }
        std::string line;
        bool ln = bool(std::getline(file, line));
        if (!ln) {
            highscore = -1;
            highscoreName = "Nobody";
            return;
        }
        auto res = *better_regex_search(line, R"((\w*)=(\d*))");
        highscoreName = res[1];
        highscore = std::stoi(res[2]);
    }

    inline void saveHighscore() {
        if (achievedScore && *achievedScore > highscore) {
            std::string save = handler.input+"="+std::to_string(*achievedScore)+"\n";
            std::ofstream out("highscore.txt");
            out << save;
        }
    }

    void initSprites() override {}
    void initBackground(class RenderCtx& r) override {

    }
    void renderBackground(class RenderCtx &r) override {
        bg.renderImage(&r.bg(),
                       0, 0, 0, 0,
                       bg.getWidth(), bg.getHeight());
    }
    void renderUI(class RenderCtx &r) override {
        if (achievedScore) {

            char buf[512];
            snprintf(buf, sizeof(buf), "Old Higscore: %d by %s", highscore, highscoreName.c_str());
            r.fg().drawFastString(
                    10, 600,
                    buf,
                    Color::white().raw(),
                    r.baseEngine().getFont("PixelifySans.ttf", 35)
            );

            snprintf(buf, sizeof(buf), "Your Highscore: %d by %s [Enter Name Here]", *achievedScore, handler.input.c_str());
            r.fg().drawFastString(
                    10, 640,
                    buf,
                    Color::white().raw(),
                    r.baseEngine().getFont("PixelifySans.ttf", 35)
            );

            r.fg().drawFastString(
                    10, 750,
                    "SPACE save your highscore and go back to the hub",
                    Color::white().raw(),
                    r.baseEngine().getFont("PixelifySans.ttf", 35)
            );
        } else {
            char buf[512];
            snprintf(buf, sizeof(buf), "Highest: %d by %s", highscore, highscoreName.c_str());
            r.fg().drawFastString(
                    10, 600,
                    buf,
                    Color::white().raw(),
                    r.baseEngine().getFont("PixelifySans.ttf", 35)
                    );

            r.fg().drawFastString(
                    10, 750,
                    "SPACE to go back to the hub",
                    Color::white().raw(),
                    r.baseEngine().getFont("PixelifySans.ttf", 35)
            );
        }

    }
    void renderDebug(class RenderCtx &r) override {}
    void preUpdate(class Events& evts, float dt) override {
        handler.update(evts, dt);
    }
    void sceneUpdate(class Events& evts) override {
        if (evts.isKeyPressed(SDLK_SPACE)) {
            saveHighscore();
            engine.swapScene(scene::home(engine));
            return;
        }
    };

    Highscore(Engine& engine, std::optional<int> attempt) :
        engine(engine),
        achievedScore(attempt)
    {
        loadHighscore();
    }
};


std::unique_ptr<Scene> scene::highscore(Engine& engine, std::optional<int> attempt) {
    return std::make_unique<Highscore>(engine, attempt);
}

