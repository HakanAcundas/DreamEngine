#pragma once

#include <glm/glm.hpp>

struct BoxCollider
{
  glm::vec2 half_size = { 0.5f, 0.5f };
  glm::vec2 offset = { 0.0f, 0.0f };
};