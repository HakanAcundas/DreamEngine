#pragma once

#include <renderer/texture_manager.hpp>
#include <glm/glm.hpp>

struct Sprite
{
  TexHandle handle = TextureManager::WHITE;
  glm::vec4 uv_rect = { 0, 0, 1, 1 };
};