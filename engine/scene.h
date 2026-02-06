#pragma once

class Scene {
public:
    virtual void initSprites() = 0;
    virtual void initBackground(class RenderCtx& r) = 0;
    virtual void renderBackground(class RenderCtx &r) = 0;
    virtual void renderUI(class RenderCtx &r) = 0;
    virtual void renderDebug(class RenderCtx &r) = 0;
    virtual void preUpdate(class Events& evts, float dt) = 0;
    virtual void postUpdate(class Events& evts, float dt) {};
    virtual void sceneUpdate(class Events& evts) = 0;
    virtual bool copySurfaces(class RenderCtx& r) { return false; }

    virtual ~Scene() = default;

protected:
    Scene() = default;
};
