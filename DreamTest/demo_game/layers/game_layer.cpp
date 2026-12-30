#include "game_layer.hpp"
#include <utils/log.hpp>
#include <ec/components/box_collider.hpp>
#include <ec/components/transform.hpp>
#include <ec/components/rigid_body.hpp>
#include <ec/components/sprite.hpp>
#include <utils/metric_utils.hpp>
#include <random>
#include <string>

using namespace dream;
using namespace graphics;

GameLayer::GameLayer(
	Renderer2D& renderer,
	TextureManager& textures,
	ECManager& ecm,
	PhysicsEngine2D& physics_engine,
	EventDispatcher& event_dispatcher)
	: Layer("GameLayer"),
		m_renderer(renderer),
		m_textures(textures),
		m_ecm(ecm),
		m_sprite_query(ecm.create_query<Transform, Sprite>()),
		m_body_query(ecm.create_query<RigidBody>()),
		m_event_dispatcher(event_dispatcher),
		m_physics_engine2D(physics_engine)
{
	m_camera = Camera(0.0f, 16.0f, 0.0f, 9.0f);
	m_event_dispatcher.listen(EventType::MouseMovedEvent, std::bind(&Camera::on_event, m_camera, std::placeholders::_1));
	m_physics_engine2D.set_gravity({ 0.0f, -9.81f });

	// Set entitiy properties
	m_heavy_box = make_box({ 1, 7 }, "assets/Background/Yellow.png", {0.0f, 0.0f}, 10.0f);
	m_light_box = make_box({ 2.5, 7 }, "assets/Background/Blue.png");
	m_wall_left = make_static({ 0.5f, 0.5f }, { 1, 16 }, "assets/Background/Brown.png");
  m_wall_right = make_static({ 15.5f, 3 }, { 1, 16 }, "assets/Background/Brown.png");
	m_ground = make_static({ 8, 0.5f }, { 16, 1 }, "assets/Background/Gray.png");
}

void GameLayer::on_update()
{
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	m_renderer.begin_scene({ m_camera.get_projection_view_mat(), m_light_pos });
	m_camera.on_update();

	// DRAW OBJECTS START
	//m_renderer.draw_label("Hello World!", glm::vec2(4.5f, 8.0f), 0.025f, "assets/Fonts/Arial.ttf", glm::vec4(1.0f, 1.0f, 0.5f, 0.0f));
	for (Entity e : m_sprite_query.entities())
	{
		Transform& t = m_ecm.get_component<Transform>(e);
		Sprite& s = m_ecm.get_component<Sprite>(e);

		glm::vec2 pos = { t.position.x, t.position.y };
		glm::vec2 size = { t.scale.x, t.scale.y };
		m_renderer.draw_sprite(pos, size, s.handle, 0.0f, { 1,1,1,1 }, s.uv_rect);
	}
	// DRAW OBJECTS END

	// Apply force to all rigid body entities
	for (Entity e : m_body_query.entities())
		m_physics_engine2D.apply_force(m_wind, e);

	// Out of boundry
	respawn_if_fallen(m_heavy_box, { 1, 7 });
	respawn_if_fallen(m_light_box, { 2.5f, 7 });
	m_renderer.end_scene();
}

bool GameLayer::on_mouse_moved()
{
	return true;
}

bool GameLayer::on_key_pressed()
{
	return true;
}

Entity GameLayer::make_box(glm::vec2 pos, const char* texture,
	glm::vec2 velocity, float mass, float gravity_scale)
{
	Entity e = m_ecm.create_entity();
	m_ecm.add_component(e, Transform 
		{
		.position = glm::vec3(pos, 0.0f),
		.rotation = glm::quat(1, 0, 0, 0),
		.scale = glm::vec3(1.0f)
		});
	m_ecm.add_component(e, Sprite{ .handle = m_textures.load(texture) });
	m_ecm.add_component(e, RigidBody{ .velocity = velocity, .mass = mass, .gravity_scale = gravity_scale });
	m_ecm.add_component(e, BoxCollider{});

	return e;
}

Entity GameLayer::make_static(glm::vec2 pos, glm::vec2 size, const char* texture)
{
	Entity e = m_ecm.create_entity();
	m_ecm.add_component(e, Transform
		{
		.position = glm::vec3(pos, 0.0f),
		.rotation = glm::quat(1, 0, 0, 0),
		.scale = glm::vec3(size, 1.0f)
		});
	m_ecm.add_component(e, Sprite{ .handle = m_textures.load(texture) });
	m_ecm.add_component(e, BoxCollider{ .half_size = size * 0.5f });

	return e;
}

void GameLayer::respawn_if_fallen(Entity e, glm::vec2 start)
{
	Transform& t = m_ecm.get_component<Transform>(e);
	if (t.position.y < -1.0f)
	{
		t.position = glm::vec3(start, 0.0f);
		m_ecm.get_component<RigidBody>(e).velocity = glm::vec2(0.0f);
	}
}