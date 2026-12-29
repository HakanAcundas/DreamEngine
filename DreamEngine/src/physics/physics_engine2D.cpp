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

void PhysicsEngine2D::apply_force(const glm::vec2& force, const Entity& entity)
{
	m_ecm.get_component<RigidBody>(entity).force += force; // only accumulate
}

void PhysicsEngine2D::apply_impulse(const glm::vec2& impulse, const Entity& entity)
{
	RigidBody& rb = m_ecm.get_component<RigidBody>(entity);
	rb.velocity += impulse / rb.mass; // takes effect immediately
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

	// Clear forces once per frame, after all steps
	for (Entity e : m_body_query->entities())
		m_ecm.get_component<RigidBody>(e).force = glm::vec2(0.0f);
}

void PhysicsEngine2D::step(float dt)
{
	for (Entity e : m_body_query->entities())
	{
		Transform& t = m_ecm.get_component<Transform>(e);
		RigidBody& rb = m_ecm.get_component<RigidBody>(e);

		glm::vec2 acceleration = (rb.force / rb.mass) + (m_gravity * rb.gravity_scale);
		rb.velocity += acceleration * dt;
		t.position += glm::vec3(rb.velocity.x, rb.velocity.y, 0) * dt;
	}
}
