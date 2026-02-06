
#include "entity.h"
#include "engine.h"

Entity::Entity(Engine &engine) :
        DisplayableObject(0, 0,
                          &engine.base(),
                          0, 0),
        engine(engine) {
    setShouldDeleteOnRemoval(false);
}

void Entity::virtDoUpdate(int iCurrentTime) {
    if (engine.running)
        update(engine.events, engine.getDeltaTime());
}

void Entity::virtDraw() {
    if (engine.running)
        render(engine.render);
}
