#pragma once

#include <utility>
#include <vector>
#include <optional>

#include "../src/header.h"
#include "../src/BaseEngine.h"
#include "vec2.h"
#include "render.h"
#include "events.h"
#include "entity.h"
#include "phys.h"
#include "scene.h"
#include "patched.h"


class WindowDesc {
    friend class Engine;

    vec2i dim;
    std::string title = "Jonah's Game";
    std::string fontName = "Cornerstone Regular.ttf";
    int fontSize{24};

public:
    WindowDesc(int width, int height) : dim(width, height) {}

    void setTitle(std::string newTitle) {
        title = std::move(newTitle);
    }

    void setFont(std::string newFontName) {
        fontName = std::move(newFontName);
    }

    void setFont(int newFontSize) {
        fontSize = newFontSize;
    }

    void setFont(std::string newFontName, int newFontSize) {
        setFont(std::move(newFontName));
        setFont(newFontSize);
    }
};

/**
 * A different interface for interacting with the base
 * engine, still using it internally though
 */
class Engine : private BaseEngine {
public:
    RenderCtx render;
    Events events{base()};
    WindowDesc window;
    std::unique_ptr<Scene> scene {};
    bool running = true;
    bool debug = false;

    Engine(vec2f screenScale, const WindowDesc &window) :
            render(base(), screenScale, window.dim),
            window(window) {};

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;
    Engine(Engine&&) noexcept = delete;
    Engine& operator=(Engine&&) noexcept = delete;


    BaseEngine &base() {
        return *dynamic_cast<BaseEngine *>(this);
    }

    inline void init() {
        initialise(
                window.title.c_str(),
                window.dim.x,
                window.dim.y,
                window.fontName.c_str(),
                window.fontSize
        );
    }

    inline void run() {
        mainLoop();
    }

    inline void deinit() {
        deinitialise();
    }

    constexpr float getDeltaTime() const {
        return deltaTime;
    }

    ~Engine() override {
        // avoid iterating this in the destructor
        m_vecDisplayableObjects.clear();
    }

    inline std::unique_ptr<Scene> swapScene(std::unique_ptr<Scene> newScene, bool setup = true) {
        auto ret = std::exchange(scene, std::move(newScene));
        if (setup) {
            events.clearAll();
            setupScene();
        }
        return ret;
    }

    template<class TScene>
    inline TScene* getCurrent() {
        return dynamic_cast<TScene*>(&*scene);
    }

private:
    // copy of
    inline void setupScene() {
        lockAndSetupBackground();
        virtInitialiseObjects();
    }

    // don't initialise without a scene
    // as this leads to uninitialized reads
    int virtInitialise() override {
        return 0;
    }

    void copyAllBackgroundBuffer() override {
        if (!scene->copySurfaces(render)) {
            m_pForegroundSurface->copyEntireSurface(m_pBackgroundSurface);
        }
    }


    void virtMainLoopStartIteration() override {
        scene->sceneUpdate(events);
    }

    void virtMouseDown(int iButton, int iX, int iY) override {
        if (iButton & 1) {
            events.clickPos = render.toWorld({iX, iY});
        }
    }

    void virtSetupBackgroundBuffer() override {
        scene->initBackground(render);
        scene->renderBackground(render);
    }

    void virtDrawStringsOnTop() override {
        // stop doing camera offset so hud is drawn in same place every time
        auto tmpCamera = render.cameraPos;
        render.setCameraCenter({0});
        scene->renderUI(render);
        render.cameraPos = tmpCamera;
    }

    int virtInitialiseObjects() override {
        drawableObjectsChanged();
        //destroyOldObjects(true);
        scene->initSprites();
        return 0;
    }


    int lastUpdateMS{0};
    float deltaTime{0};

    void virtMainLoopDoBeforeUpdate() override {
        scene->renderBackground(render);

        int currentUpdateMS = getRawTime();
        deltaTime = (float) (currentUpdateMS - lastUpdateMS) / 1000;
        lastUpdateMS = currentUpdateMS;

        scene->preUpdate(events, deltaTime);
    }

    void virtMainLoopPostUpdate() override {
        scene->postUpdate(events, deltaTime);
        redrawDisplay();
    }

    void virtPostDraw() override {
        if (events.isKeyPressed(SDLK_PERIOD)) {
            debug = true;
        }
        if (events.isKeyPressed(SDLK_COMMA)) {
            debug = false;
        }
        if (debug) {
            scene->renderDebug(render);
        }
        events.clickPos = {};
    }

public:
    void addSprite(class Entity &entity) {
        entity.base()->setShouldDeleteOnRemoval(false);
        appendObjectToArray(entity.base());
    }

    // must be allocated with new
    template<class TEntity>
    requires
        std::is_base_of_v<Entity, TEntity>
    inline entity_ptr<TEntity> newEntity(TEntity* newEntity) {
        // this approach treats the DisplayableObject container
        // as a "generational arena", with indexes as pointers
        // and no actual generations (but the memory re-use of a generational arena)
        int index = -1;
        newEntity->base()->setShouldDeleteOnRemoval(false);
        auto empty = std::find(m_vecDisplayableObjects.begin(), m_vecDisplayableObjects.end(), nullptr);
        if (empty == m_vecDisplayableObjects.end()) {
            index = int(m_vecDisplayableObjects.size());
            appendObjectToArray(newEntity->base());
        } else {
            index = int(empty - m_vecDisplayableObjects.begin());
            storeObjectInArray(index, newEntity->base());
        }
        return entity_ptr<TEntity>(&m_vecDisplayableObjects, index);
    }
};
