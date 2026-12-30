#pragma once

#include <SDL3/SDL_render.h>

class EntityManager;

// Something that is updated and drawn every frame. Registers itself with the
// EntityManager for as long as it is alive, so the manager has to outlive it.
// Derive from this to add whatever else your objects need.
class ObjectBase
{

  public:
    ObjectBase(EntityManager &manager);
    ObjectBase(const ObjectBase &) = default;
    ObjectBase(ObjectBase &&) = delete;
    ObjectBase &operator=(const ObjectBase &) = default;
    ObjectBase &operator=(ObjectBase &&) = delete;
    virtual ~ObjectBase();

    // apply changes to object to objects position
    virtual void update(float delat_t) = 0;
    virtual void render(SDL_Renderer *renderer) = 0;

  private:
    EntityManager *entity_manager{nullptr};
};
