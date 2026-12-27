#pragma once

#include <set>
#include <ec/entity.hpp>
#include <ec/signature.hpp>

class EntityQuery
{
public:
  explicit EntityQuery(Signature mask) : m_mask(mask) { }
  
  const std::set<Entity>& entities() { return m_entities; }

private:
  friend class ECManager;

  void on_signature_changed(Entity entity, Signature signature)
  {
    if ((signature & m_mask) == m_mask)
      m_entities.insert(entity);
    else
      m_entities.erase(entity);
  }

  void on_entity_destroyed(Entity entity)
  {
    m_entities.erase(entity);
  }

  Signature m_mask;
  std::set<Entity> m_entities;
};