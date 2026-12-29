#pragma once

#include <glm/glm.hpp>

struct RigidBody
{
	glm::vec2 velocity = glm::vec2(0);
	float mass = 1.0f;
};
