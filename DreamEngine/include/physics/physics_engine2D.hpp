#pragma once

#include <memory>
#include <glm/glm.hpp>
#include <ec/entity.hpp>
#include <ec/ec_manager.hpp>


class PhysicsEngine2D
{
public:
	explicit PhysicsEngine2D(ECManager& ecsm);

	bool check_collision(const Entity& a, const Entity& b, float radius);
	void apply_force(glm::vec2& force, const Entity& entity);
	void update();

private:
	ECManager& m_ecm;
	EntityQuery* m_body_query = nullptr;
	float m_delta_time = 0.016f; // 60 FPS
};
