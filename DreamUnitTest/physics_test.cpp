#include <gtest/gtest.h>
#include <ec/ec_manager.hpp>
#include <ec/components/box_collider.hpp>
#include <ec/components/transform.hpp>
#include <ec/components/rigid_body.hpp>
#include <physics/physics_engine2D.hpp>
#include <memory>
#include <cmath>

class PhysicsTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    ecm.init();
    ecm.register_component<Transform>();
    physics = std::make_unique<PhysicsEngine2D>(ecm);
  }

  Entity make_body(glm::vec2 pos, float mass = 1.0f)
  {
    Entity e = ecm.create_entity();
    ecm.add_component(e, Transform{
      .position = glm::vec3(pos, 0.0f),
      .rotation = glm::quat(1, 0, 0, 0),
      .scale = glm::vec3(1.0f) });
    ecm.add_component(e, RigidBody{ .mass = mass });

    return e;
  }

  Entity make_box(glm::vec2 pos, glm::vec2 half_size = { 0.5f, 0.5f }, glm::vec2 offset = { 0, 0 })
  {
    Entity e = ecm.create_entity();
    ecm.add_component(e, Transform{
      .position = glm::vec3(pos, 0.0f),
      .rotation = glm::quat(1, 0, 0, 0),
      .scale = glm::vec3(1.0f) });

    ecm.add_component(e, BoxCollider{ .half_size = half_size, .offset = offset });

    return e;
  }

  ECManager ecm;
  std::unique_ptr<PhysicsEngine2D> physics;
};

TEST_F(PhysicsTest, DefaultMassIsNotZero)
{
  RigidBody rb{};
  EXPECT_GT(rb.mass, 0.0f);
}

TEST_F(PhysicsTest, ApplyForceOnDefaultBodyGivesFiniteVelocity)
{
  Entity e = ecm.create_entity();
  ecm.add_component(e, Transform{ .position = glm::vec3(0), .rotation = glm::quat(1,0,0,0), .scale = glm::vec3(1) });
  ecm.add_component(e, RigidBody{});

  glm::vec2 force{ 0.0f, -10.0f };
  physics->apply_force(force, e);

  EXPECT_TRUE(std::isfinite(ecm.get_component<RigidBody>(e).velocity.y));
}

TEST_F(PhysicsTest, FarApartDoNotCollide)
{
  Entity a = make_box({ 0, 0 });
  Entity b = make_box({ 10, 0 });
  EXPECT_FALSE(physics->check_collision(a, b));
}

TEST_F(PhysicsTest, OverlappingBoxesCollide)
{
  Entity a = make_box({ 0, 0 });
  Entity b = make_box({ 0.5f, 0 });
  EXPECT_TRUE(physics->check_collision(a, b));
}

TEST_F(PhysicsTest, TouchingEdgesDoNotCollide)
{
  Entity a = make_box({ 0, 0 });
  Entity b = make_box({ 1, 0 });
  EXPECT_FALSE(physics->check_collision(a, b));
}

TEST_F(PhysicsTest, OverlapOnOneAxisOnlyDoesNotCollide)
{
  Entity a = make_box({ 0, 0 });
  Entity b = make_box({ 0.2, 5 });
  EXPECT_FALSE(physics->check_collision(a, b));
}

TEST_F(PhysicsTest, DifferentSizesCollide)
{
  Entity big = make_box({ 0.0f, 0.0f }, { 2.0f, 2.0f });
  Entity small = make_box({ 2.05f, 0.0f }, { 0.1f, 0.1f });
  EXPECT_TRUE(physics->check_collision(big, small));
}

TEST_F(PhysicsTest, OffsetIsUsed)
{
  Entity a = make_box({ 0.0f, 0.0f }, { 0.5f, 0.5f }, { 5.0f, 0.0f });
  Entity b = make_box({ 5.0f, 0.0f });
  EXPECT_TRUE(physics->check_collision(a, b));
}

TEST_F(PhysicsTest, LessThanOneStepDoesNotMove)
{
  Entity e = make_body({ 0, 0 });
  ecm.get_component<RigidBody>(e).velocity = { 1.0f, 0.0f };

  physics->update(PhysicsEngine2D::FIXED_DT * 0.5f);

  EXPECT_EQ(ecm.get_component<Transform>(e).position.x, 0.0f);
}

TEST_F(PhysicsTest, AccumulatedTimeEventuallySteps)
{
  Entity e = make_body({ 0, 0 });
  ecm.get_component<RigidBody>(e).velocity = { 1.0f, 0.0f };

  physics->update(PhysicsEngine2D::FIXED_DT * 0.5f); // half a step: accumulator half full
  EXPECT_EQ(ecm.get_component<Transform>(e).position.x, 0.0f);   // no movement yet

  physics->update(PhysicsEngine2D::FIXED_DT * 0.5f); // another half: accumulator full
  EXPECT_FLOAT_EQ(ecm.get_component<Transform>(e).position.x, PhysicsEngine2D::FIXED_DT);
}

TEST_F(PhysicsTest, SameSpeedAt60And144Hz)
{
  Entity e = make_body({ 0, 0 });
  ecm.get_component<RigidBody>(e).velocity = { 1.0f, 0.0f };

  for (int i = 0; i < 144; ++i) // one second at 144 Hz
    physics->update(1.0f / 144.0f);

  // Allow one step of error: float sums may leave the last step for the next frame
  EXPECT_NEAR(ecm.get_component<Transform>(e).position.x, 1.0f, PhysicsEngine2D::FIXED_DT * 1.5f);
}

TEST_F(PhysicsTest, SlowFramesStillCatchUp)
{
  Entity e = make_body({ 0, 0 });
  ecm.get_component<RigidBody>(e).velocity = { 1.0f, 0.0f };

  for (int i = 0; i < 30; ++i) // second at 30 FPS (two steps per frame)
    physics->update(1.0f / 30.0f);

  EXPECT_NEAR(ecm.get_component<Transform>(e).position.x, 1.0f, PhysicsEngine2D::FIXED_DT * 1.5f);
}

TEST_F(PhysicsTest, HugeDtIsClamped)
{
  Entity e = make_body({ 0, 0 });
  ecm.get_component<RigidBody>(e).velocity = { 1.0f, 0.0f };

  physics->update(10.0f); // the game froze for 10 seconds

  // Clamped to MAX_ACCUMULATED, so the body moves 0.25 units instead of 10
  EXPECT_NEAR(ecm.get_component<Transform>(e).position.x,
    PhysicsEngine2D::MAX_ACCUMULATED, PhysicsEngine2D::FIXED_DT * 1.5f);
}