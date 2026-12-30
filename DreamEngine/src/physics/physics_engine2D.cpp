#include <physics/physics_engine2D.hpp>
#include <ec/components/box_collider.hpp>
#include <ec/components/transform.hpp>
#include <ec/components/rigid_body.hpp>

PhysicsEngine2D::PhysicsEngine2D(ECManager& ecm)
	: m_ecm(ecm)
{
	m_ecm.register_component<RigidBody>();
	m_ecm.register_component<BoxCollider>();
	m_body_query = &ecm.create_query<Transform, RigidBody>();
	m_dynamic_query = &ecm.create_query<Transform, RigidBody, BoxCollider>();
	m_collider_query = &ecm.create_query<Transform, BoxCollider>();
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
	glm::vec2 pen = penetration(a, b);
	return pen.x > 0.0f && pen.y > 0.0f;
}

void PhysicsEngine2D::resolve_collisions()
{
	for (Entity d : m_dynamic_query->entities())
	{
		Transform& t = m_ecm.get_component<Transform>(d);
		RigidBody& rb = m_ecm.get_component<RigidBody>(d);
		rb.grounded = false;

		for (Entity s : m_collider_query->entities())
		{
			if (s == d || m_ecm.has_component<RigidBody>(s))
				continue;

			glm::vec2 pen = penetration(d, s);
			if (pen.x <= 0.0f || pen.y <= 0.0f) // No collision
				continue;

			glm::vec2 dir = center(d) - center(s);
			if (pen.x < pen.y)
			{
				float push = (dir.x < 0.0f) ? -pen.x : pen.x;
				t.position.x += push;
				if (push * rb.velocity.x < 0.0f)
					rb.velocity.x = 0.0f;
			}
			else
			{
				float push = (dir.y < 0.0f) ? -pen.y : pen.y;
				t.position.y += push;
				if (push * rb.velocity.y < 0.0f)
					rb.velocity.y = 0.0f;
				if (push > 0.0f)
					rb.grounded = true;
			}
		}
	}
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
	resolve_collisions();
}

glm::vec2 PhysicsEngine2D::center(Entity e)
{
	const Transform& t = m_ecm.get_component<Transform>(e);
	const BoxCollider& c = m_ecm.get_component<BoxCollider>(e);
	return glm::vec2(t.position) + c.offset;
}

glm::vec2 PhysicsEngine2D::penetration(Entity a, Entity b)
{
	const BoxCollider& ac = m_ecm.get_component<BoxCollider>(a);
	const BoxCollider& bc = m_ecm.get_component<BoxCollider>(b);

	glm::vec2 distance = glm::abs(center(a) - center(b));
	glm::vec2 limit = ac.half_size + bc.half_size;
	return limit - distance;
}