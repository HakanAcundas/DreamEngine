#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <glad/glad.h>
#include <ec/components/texture2d.hpp>  // TexHandle

struct TextureData
{
  unsigned int id = 0;		// GL id
  unsigned int width = 0;
  unsigned int height = 0;
};

class TextureManager
{
public:
	TextureManager();		// Created 0 handle, in other words: creates white texture.
	~TextureManager();
  TextureManager(const TextureManager&) = delete;
  TextureManager& operator=(const TextureManager&) = delete;

  TexHandle load(const std::string& path);
  TexHandle create(uint32_t w, uint32_t h, const uint8_t* rgba);
  const TextureData& get(TexHandle handle) const;

  static constexpr TexHandle WHITE = 0;

private:
  unsigned int upload(unsigned int w, unsigned int h, const uint8_t* rgba);

  std::vector<TextureData> m_textures;  // Each index represents a handle.
  std::unordered_map<std::string, TexHandle> m_path_to_handle;
};