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

  Entity make_body(glm::vec2 pos, float mass = 1.0f, float gravity_scale = 1.0f)
  {
    Entity e = ecm.create_entity();
    ecm.add_component(e, Transform{
      .position = glm::vec3(pos, 0.0f),
      .rotation = glm::quat(1, 0, 0, 0),
      .scale = glm::vec3(1.0f) });
    ecm.add_component(e, RigidBody{ .mass = mass, .gravity_scale = gravity_scale });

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

  Entity make_dynamic_box(glm::vec2 pos)
  {
    Entity e = make_box(pos);
    ecm.add_component(e, RigidBody{});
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
  physics->update(PhysicsEngine2D::FIXED_DT);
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

TEST_F(PhysicsTest, NoGravityByDefault)
{
  EXPECT_EQ(physics->get_gravity().x, 0.0f);
  EXPECT_EQ(physics->get_gravity().y, 0.0f);
}

TEST_F(PhysicsTest, GravityIgnoresMass)
{
  physics->set_gravity({0.0f, -10.0f});
  Entity light = make_body({0, 0}, 1.0f);
  Entity heavy = make_body({5, 0}, 10.0f);

  physics->update(PhysicsEngine2D::FIXED_DT);

  EXPECT_FLOAT_EQ(ecm.get_component<RigidBody>(light).velocity.y,
                  ecm.get_component<RigidBody>(heavy).velocity.y);
}

TEST_F(PhysicsTest, GravityPullsDown)
{
  physics->set_gravity({ 0.0f, -10.0f });
  Entity e = make_body({ 0, 0 }, 1.0f);
  physics->update(PhysicsEngine2D::FIXED_DT);
  RigidBody rb = ecm.get_component<RigidBody>(e);

  EXPECT_FLOAT_EQ(rb.velocity.y, -10 * PhysicsEngine2D::FIXED_DT);
}

TEST_F(PhysicsTest, GravityScaleZeroIgnoresGravity)
{
  physics->set_gravity({ 0.0f, -10.0f });
  Entity e = make_body({ 0, 0 }, 1.0f, 0.0f);
  physics->update(PhysicsEngine2D::FIXED_DT);
  RigidBody rb = ecm.get_component<RigidBody>(e);

  EXPECT_FLOAT_EQ(rb.velocity.y, 0.0f);
}

TEST_F(PhysicsTest, ForceDependsOnMass)
{
  Entity e = make_body({ 0, 0 }, 2.0f);
  glm::vec2 force_push { 10.0f, 0.0f };
  physics->apply_force(force_push, e);
  physics->update(PhysicsEngine2D::FIXED_DT);
  RigidBody rb = ecm.get_component<RigidBody>(e);

  EXPECT_FLOAT_EQ(rb.velocity.x, 5 * PhysicsEngine2D::FIXED_DT);
}

TEST_F(PhysicsTest, ForceIsClearedAfterUpdate)
{
  Entity e = make_body({ 0, 0 }, 1.0f);
  glm::vec2 force_push { 10.0f, 0.0f };
  physics->apply_force(force_push, e);
  physics->update(PhysicsEngine2D::FIXED_DT);

  // Save the veloctiy before second update
  glm::vec2 velocity_stamp = ecm.get_component<RigidBody>(e).velocity;
  physics->update(PhysicsEngine2D::FIXED_DT);

  RigidBody rb = ecm.get_component<RigidBody>(e);
  EXPECT_FLOAT_EQ(rb.velocity.x, velocity_stamp.x);
}

TEST_F(PhysicsTest, ImpulseChangesVelocityImmediately)
{
  Entity e = make_body({ 0, 0 }, 1.0f);
  glm::vec2 impulse_push { 10.0f, 0.0f };
  physics->apply_impulse(impulse_push, e);
  RigidBody rb = ecm.get_component<RigidBody>(e);

  EXPECT_FLOAT_EQ(rb.velocity.x, 10.0f);
}

TEST_F(PhysicsTest, FallingSpeedsUp)
{
  physics->set_gravity({ 0.0f, -10.0f });
  Entity e = make_body({ 0, 0 }, 1.0f);

  for (int i = 0; i < 60; i++)
    physics->update(PhysicsEngine2D::FIXED_DT);

  Transform t = ecm.get_component<Transform>(e);
  RigidBody rb = ecm.get_component<RigidBody>(e);
  EXPECT_NEAR(t.position.y, -5.0f, 0.1f);
  EXPECT_NEAR(rb.velocity.y, -10.0f, 0.1f);
}

TEST_F(PhysicsTest, FallsOntoGroundAndStops)
{
  physics->set_gravity({ 0.0f, -10.0f });
  make_box({ 0, 0 }, { 5.0f, 0.5f });
  Entity box = make_dynamic_box({ 0, 3 });

  for (int i = 0; i < 120; ++i)
    physics->update(PhysicsEngine2D::FIXED_DT);

  EXPECT_NEAR(ecm.get_component<Transform>(box).position.y, 1.0f, 0.01f);
  EXPECT_FLOAT_EQ(ecm.get_component<RigidBody>(box).velocity.y, 0.0f);
}

TEST_F(PhysicsTest, GroundedWhenResting)
{
  physics->set_gravity({ 0.0f, -10.0f });
  make_box({ 0, 0 }, { 5.0f, 0.5f });
  Entity box = make_dynamic_box({ 0, 3 });

  for (int i = 0; i < 120; ++i)
    physics->update(PhysicsEngine2D::FIXED_DT);

  // The box was pushed up by the ground, so it stands on something
  EXPECT_TRUE(ecm.get_component<RigidBody>(box).grounded);
}

TEST_F(PhysicsTest, NotGroundedInAir)
{
  physics->set_gravity({ 0.0f, -10.0f });
  Entity box = make_dynamic_box({ 0, 3 });

  physics->update(PhysicsEngine2D::FIXED_DT);

  EXPECT_FALSE(ecm.get_component<RigidBody>(box).grounded);
}

TEST_F(PhysicsTest, WallStopsHorizontalMovement)
{
  make_box({ 3, 0 }, { 0.5f, 5.0f }); // wall: left edge at x = 2.5
  Entity box = make_dynamic_box({ 0, 0 });
  ecm.get_component<RigidBody>(box).velocity = { 5.0f, 0.0f };

  for (int i = 0; i < 60; ++i)
    physics->update(PhysicsEngine2D::FIXED_DT);

  EXPECT_NEAR(ecm.get_component<Transform>(box).position.x, 2.0f, 0.01f);
  EXPECT_FLOAT_EQ(ecm.get_component<RigidBody>(box).velocity.x, 0.0f);
}

TEST_F(PhysicsTest, CeilingIsNotGround)
{
  make_box({ 0, 3 }, { 5.0f, 0.5f }); // ceiling: bottom edge at y = 2.5
  Entity box = make_dynamic_box({ 0, 0 });
  ecm.get_component<RigidBody>(box).velocity = { 0.0f, 5.0f };

  for (int i = 0; i < 60; ++i)
    physics->update(PhysicsEngine2D::FIXED_DT);

  // Stopped under the ceiling: 2.5 - 0.5 = 2.0
  EXPECT_NEAR(ecm.get_component<Transform>(box).position.y, 2.0f, 0.01f);
  // Pushed down, not up, so this is not "standing on" something
  EXPECT_FALSE(ecm.get_component<RigidBody>(box).grounded);
}

TEST_F(PhysicsTest, StaticBodyDoesNotMove)
{
  physics->set_gravity({ 0.0f, -10.0f });
  Entity ground = make_box({ 0, 0 }, { 5.0f, 0.5f });
  make_dynamic_box({ 0, 3 });

  for (int i = 0; i < 120; ++i)
    physics->update(PhysicsEngine2D::FIXED_DT);

  // No RigidBody means static: the box lands on it, but it never moves
  glm::vec3 pos = ecm.get_component<Transform>(ground).position;
  EXPECT_FLOAT_EQ(pos.x, 0.0f);
  EXPECT_FLOAT_EQ(pos.y, 0.0f);
}

TEST_F(PhysicsTest, BodyWithoutColliderPassesThrough)
{
  physics->set_gravity({ 0.0f, -10.0f });
  make_box({ 0, 0 }, { 5.0f, 0.5f });
  Entity ghost = make_body({ 0, 3 });

  for (int i = 0; i < 120; ++i)
    physics->update(PhysicsEngine2D::FIXED_DT);

  // Without a collider nothing stops it, so it falls through the ground
  EXPECT_LT(ecm.get_component<Transform>(ghost).position.y, 0.0f);
}