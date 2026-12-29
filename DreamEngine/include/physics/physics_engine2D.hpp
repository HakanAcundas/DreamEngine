#pragma once

#include <memory>
#include <glm/glm.hpp>
#include <ec/entity.hpp>
#include <ec/ec_manager.hpp>


class PhysicsEngine2D
{
public:
	explicit PhysicsEngine2D(ECManager& ecsm);

	bool check_collision(const Entity& a, const Entity& b);
	void apply_force(glm::vec2& force, const Entity& entity);
	void update(float dt);

	static constexpr float FIXED_DT = 1.0f / 60.0f;
	static constexpr float MAX_ACCUMULATED = 0.25f;

private:
	void step(float dt);

	ECManager& m_ecm;
	EntityQuery* m_body_query = nullptr;
	float m_accumulator = 0.0f;
};
