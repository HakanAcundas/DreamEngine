#pragma once

#include <memory>
#include <glm/glm.hpp>
#include <ec/entity.hpp>
#include <ec/ec_manager.hpp>


class PhysicsEngine2D
{
public:
	explicit PhysicsEngine2D(ECManager& ecsm);

	void apply_force(const glm::vec2& force, const Entity& entity);
	void apply_impulse(const glm::vec2& impulse, const Entity& entity);
	bool check_collision(const Entity& a, const Entity& b);
	void resolve_collisions();
	void update(float dt);
	
	void set_gravity(const glm::vec2& gravity) { m_gravity = gravity; }
	const glm::vec2& get_gravity() const { return m_gravity; }

	static constexpr float FIXED_DT = 1.0f / 60.0f;
	static constexpr float MAX_ACCUMULATED = 0.25f;

private:
	void step(float dt);
	glm::vec2 center(Entity e);
	glm::vec2 penetration(Entity a, Entity b);

	ECManager& m_ecm;
	EntityQuery* m_body_query = nullptr;
	EntityQuery* m_dynamic_query = nullptr;
	EntityQuery* m_collider_query = nullptr;
	glm::vec2 m_gravity = glm::vec2(0);
	float m_accumulator = 0.0f;
};
