#include <application.hpp>
#include <ec/components/transform.hpp>
#include <ec/components/sprite.hpp>
#include <algorithm>

using namespace dream::graphics;
namespace dream 
{
	Application *Application::s_application = nullptr;

	Application::Application()
	{
		s_application = this;

		m_window = std::make_unique<Window>("Dream Engine", 1280, 720);
		m_window->set_event_callback([this](Event& e)
		{
			this->on_event(e);
		});
		m_textures = std::make_unique<TextureManager>();
		m_renderer = std::make_unique<Renderer2D>(*m_textures);
		m_dispatcher = std::make_unique<EventDispatcher>();
		m_ecm = std::make_unique<ECManager>();
		m_ecm->init();
		m_ecm->register_component<Transform>();
		m_ecm->register_component<Sprite>();
		m_physics_engine = std::make_unique<PhysicsEngine2D>(*m_ecm);
	}

	Application::~Application()
	{
		s_application = nullptr;
	}

	void Application::push_layer(std::shared_ptr<Layer> spLayer)
	{
		m_layers.emplace_back(spLayer);
	}

	void Application::pop_layer(std::shared_ptr <Layer> spLayer)
	{
		auto it = std::find(m_layers.begin(), m_layers.end(), spLayer);
		if (it != m_layers.end())
			m_layers.erase(it);
	}

	void Application::on_event(Event& event)
	{
		m_dispatcher->post(event);
	}

	bool Application::on_key_pressed()
	{
		return false;
	}

	void Application::run()
	{
		double last_time = glfwGetTime();	
		while (!glfwWindowShouldClose(m_window->get_glfw_window()))
		{
			double now = glfwGetTime();
			float dt = static_cast<float>(now - last_time);
			last_time = now;
			m_physics_engine->update(dt);

			m_window->clear();
			for (auto layer : m_layers)
				layer->on_update();
			m_window->on_update();
		}
	}
}