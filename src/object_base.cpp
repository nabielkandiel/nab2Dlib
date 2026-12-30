#include "nab2D/object_base.hpp"
#include "nab2D/entity_manager.hpp"

#include <memory>

ObjectBase::ObjectBase(EntityManager &manager)
    : entity_manager(std::addressof(manager))
{
    entity_manager->registerEntity(*this);
}

ObjectBase::~ObjectBase()
{
    if (entity_manager != nullptr) {
        entity_manager->unregisterEntity(*this);
    }
}
