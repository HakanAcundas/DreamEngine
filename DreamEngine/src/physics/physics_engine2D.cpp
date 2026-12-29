#include <physics/physics_engine2D.hpp>
#include <ec/components/box_collider.hpp>
#include <ec/components/transform.hpp>
#include <ec/components/rigid_body.hpp>

PhysicsEngine2D::PhysicsEngine2D(ECManager& ecsm)
	: m_ecm(ecsm)
{
	m_ecm.register_component<RigidBody>();
	m_ecm.register_component<BoxCollider>();
	m_body_query = &ecsm.create_query<Transform, RigidBody>();
}

void PhysicsEngine2D::apply_force(glm::vec2& force, const Entity& entity)
{
	RigidBody& rb = m_ecm.get_component<RigidBody>(entity);
	float mass = rb.mass;
	glm::vec2 acc = force / mass;
	// Temporary fix.
	rb.velocity += acc * FIXED_DT;
}

bool PhysicsEngine2D::check_collision(const Entity& a, const Entity& b)
{
	Transform& at = m_ecm.get_component<Transform>(a);
	Transform& bt = m_ecm.get_component<Transform>(b);
	glm::vec2 apos = glm::vec2(at.position.x, at.position.y);
	glm::vec2 bpos = glm::vec2(bt.position.x, bt.position.y);

	BoxCollider& abc = m_ecm.get_component<BoxCollider>(a);
	BoxCollider& bbc = m_ecm.get_component<BoxCollider>(b);
	glm::vec2 a_center = apos + abc.offset;
	glm::vec2 b_center = bpos + bbc.offset;

	glm::vec2 distance = glm::abs(a_center - b_center);
	glm::vec2 limit = abc.half_size + bbc.half_size;

	return distance.x < limit.x && distance.y < limit.y;
}

void PhysicsEngine2D::update(float dt)
{
	m_accumulator += dt;
	if (m_accumulator > MAX_ACCUMULATED)
		m_accumulator = MAX_ACCUMULATED;

	while (m_accumulator >= FIXED_DT)
	{
		step(FIXED_DT);
		m_accumulator -= FIXED_DT;
	}
}

void PhysicsEngine2D::step(float dt)
{
	for (Entity e : m_body_query->entities())
	{
		Transform& t = m_ecm.get_component<Transform>(e);
		RigidBody& r = m_ecm.get_component<RigidBody>(e);
		t.position += glm::vec3(r.velocity.x, r.velocity.y, 0) * dt;
	}
}
