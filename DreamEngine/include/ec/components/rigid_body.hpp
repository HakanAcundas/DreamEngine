#pragma once

#include <glm/glm.hpp>

struct RigidBody
{
	glm::vec2 velocity = glm::vec2(0);
	glm::vec2 force = glm::vec2(0);
	float mass = 1.0f;
	float gravity_scale = 1.0f;
	bool grounded = false;
};
