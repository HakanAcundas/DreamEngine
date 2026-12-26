#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <utils/log.hpp>
#include <assert.h>
#include <renderer/texture_manager.hpp>

TextureManager::TextureManager()
{
	// White Handle (index 0) creation.
	uint8_t white[4] = { 255, 255, 255, 255 };
	create(1, 1, white);
}

TextureManager::~TextureManager()
{
	for (const TextureData& tex : m_textures)
	{
		if (tex.id)
			glDeleteTextures(1, &tex.id);
	}
}

TexHandle TextureManager::load(const std::string& path)
{
	// Already loaded? Then return the same handle.
	auto it = m_path_to_handle.find(path);
	if (it != m_path_to_handle.end())
		return it->second;

	stbi_set_flip_vertically_on_load(true);  // OpenGL UV origin is bottom-left

	int w, h, channels;
	uint8_t* data = stbi_load(path.c_str(), &w, &h, &channels, 4);
	if (!data)
	{
		DREAM_LOG_TAG_ERROR("TEXTURE", "Failed to load texture: {}", path);
		return WHITE;
	}

	TexHandle handle = create(static_cast<unsigned int>(w), static_cast<unsigned int>(h), data);
	stbi_image_free(data);

	m_path_to_handle[path] = handle;
	return handle;
}

TexHandle TextureManager::create(unsigned int w, unsigned int h, const uint8_t* rgba)
{
	TextureData tex;
	tex.id = upload(w, h, rgba);
	tex.width = w;
	tex.height = h;
	m_textures.push_back(tex);
	return static_cast<TexHandle>(m_textures.size() - 1);
}

const TextureData& TextureManager::get(TexHandle handle) const
{
	assert(handle < m_textures.size() && "Invalid texture handle.");
	return m_textures[handle];
}

unsigned int TextureManager::upload(unsigned int width, unsigned int height, const uint8_t* rgba)
{
	unsigned int id = 0;
	glGenTextures(1, &id);
	glBindTexture(GL_TEXTURE_2D, id);

	// Pixel-art games: no blurring when scaling
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	// Don't repeat texture at edges
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
		GL_RGBA, GL_UNSIGNED_BYTE, rgba);

	glBindTexture(GL_TEXTURE_2D, 0);
	return id;
}
