#include <physics/physics_engine2D.hpp>
#include <ec/components/transform.hpp>
#include <ec/components/rigid_body.hpp>

PhysicsEngine2D::PhysicsEngine2D(ECManager& ecsm)
	: m_ecm(ecsm)
{
	m_ecm.register_component<RigidBody>();
	m_body_query = &ecsm.create_query<Transform, RigidBody>();
}

void PhysicsEngine2D::apply_force(glm::vec2& force, const Entity& entity)
{
	RigidBody& rb = m_ecm.get_component<RigidBody>(entity);
	float mass = rb.mass;
	glm::vec2 acc = force / mass;
	rb.velocity += acc * m_delta_time;
}

bool PhysicsEngine2D::check_collision(const Entity& a, const Entity& b, float radius)
{
	Transform& at = m_ecm.get_component<Transform>(a);
	Transform& bt = m_ecm.get_component<Transform>(b);

	glm::vec2 apos = glm::vec2(at.position.x, at.position.y);
	glm::vec2 bpos = glm::vec2(bt.position.x, bt.position.y);
	glm::vec2 distance = apos - bpos;

	return distance.length() < (2 * radius);
}

void PhysicsEngine2D::update()
{
	for (Entity e : m_body_query->entities())
	{
		Transform& t = m_ecm.get_component<Transform>(e);
		RigidBody& r = m_ecm.get_component<RigidBody>(e);
		t.position += glm::vec3(r.velocity.x, r.velocity.y, 0) * m_delta_time;
	}
}
