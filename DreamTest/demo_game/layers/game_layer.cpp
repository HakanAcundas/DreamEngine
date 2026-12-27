#include "game_layer.hpp"
#include <utils/log.hpp>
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
		m_event_dispatcher(event_dispatcher),
		m_physics_engine2D(physics_engine)
{
	m_camera = Camera(0.0f, 16.0f, 0.0f, 9.0f);
	m_event_dispatcher.listen(EventType::MouseMovedEvent, std::bind(&Camera::on_event, m_camera, std::placeholders::_1));

	std::default_random_engine generator;
	std::uniform_real_distribution<float> randPosition(-100.0f, 100.0f);
	std::uniform_real_distribution<float> randRotation(0.0f, 3.0f);
	std::uniform_real_distribution<float> randScale(3.0f, 5.0f);
	std::uniform_real_distribution<float> randGravity(-10.0f, -1.0f);

	float scale = randScale(generator);
	const float dt = 0.1f;

	player = ecm.create_entity();
	ecm.add_component(player, Transform{
			.position = glm::vec3(8.0f, 4.5f, 0.0f),
			.rotation = glm::vec3(randRotation(generator), randRotation(generator), randRotation(generator)),
			.scale = glm::vec3(scale, scale, scale)
		});
	ecm.add_component(player, RigidBody{
			.velocity = glm::vec2(0),
			.mass = 1.0f,
		});
	TexHandle player_text = textures.load("assets/Background/Blue.png");
	ecm.add_component(player, Sprite{ .handle = player_text });

	glm::vec2 gravity = glm::vec2(0.0f, -1.0f);
	m_physics_engine2D.apply_force(gravity, player);
	
	// Add more entity
	const char* colors[] = { "Green", "Pink", "Yellow" };
	for (int i = 0; i < 3; i++)
	{
		Entity e = ecm.create_entity();
		ecm.add_component(e, Transform{
			.position = glm::vec3(3.0f + i * 4.0f, 7.5f, 0.0f),
			.rotation = glm::quat(1, 0, 0, 0),
			.scale = glm::vec3(1.5f)
			});

		std::string path = std::string("assets/Background/") + colors[i] + ".png";
		ecm.add_component(e, Sprite { .handle = textures.load(path)});

		// Add mass to only a one entity
		if (i == 1)
		{
			ecm.add_component(e, RigidBody{ .mass = 1.0f });
			m_physics_engine2D.apply_force(gravity, e);
		}
	}

	Entity hidden = ecm.create_entity();
	ecm.add_component(hidden, Transform{
		.position = glm::vec3(8, 1, 0),
		.rotation = glm::quat(1,0,0,0),
		.scale = glm::vec3(1) });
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

	m_physics_engine2D.update();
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
