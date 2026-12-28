#include <gtest/gtest.h>
#include <ec/ec_manager.hpp>
#include "test_components.hpp"

class ECManagerTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    ecm.init();
    ecm.register_component<Position>();
    ecm.register_component<Velocity>();
  }

  ECManager ecm;
};

TEST_F(ECManagerTest, AddThenHasAndGet)
{
  Entity e = ecm.create_entity();
  ecm.add_component<Position>(e, Position{ 1, 2 });

  EXPECT_TRUE(ecm.has_component<Position>(e));
  EXPECT_FALSE(ecm.has_component<Velocity>(e));

  EXPECT_EQ(ecm.get_component<Position>(e).x, 1);
  EXPECT_EQ(ecm.get_component<Position>(e).y, 2);
}

TEST_F(ECManagerTest, RemoveClearsHas)
{
  Entity e = ecm.create_entity();
  ecm.add_component<Position>(e, Position{ 1, 2 });
  ecm.remove_component<Position>(e);
  EXPECT_FALSE(ecm.has_component<Position>(e));
}

TEST_F(ECManagerTest, RemoveOneTypeKeepsOther)
{
  Entity e = ecm.create_entity();
  ecm.add_component<Position>(e, Position{ 1, 2 });
  ecm.add_component<Velocity>(e, Velocity{ 0.1f, 0.2f });

  ecm.remove_component<Velocity>(e);
  EXPECT_TRUE(ecm.has_component<Position>(e));
  EXPECT_EQ(ecm.get_component<Position>(e).x, 1);
  EXPECT_EQ(ecm.get_component<Position>(e).y, 2);
}

TEST_F(ECManagerTest, DestroyEntityClearsComponents)
{
  Entity e = ecm.create_entity();
  ecm.add_component<Position>(e, Position{ 1, 2 });
  ecm.add_component<Velocity>(e, Velocity{ 0.1f, 0.2f });

  ecm.destroy_entity(e);
  EXPECT_FALSE(ecm.has_component<Position>(e));
  EXPECT_FALSE(ecm.has_component<Velocity>(e));
}

TEST_F(ECManagerTest, ComponentsAreIndependentPerEntity)
{
  Entity e1 = ecm.create_entity();
  ecm.add_component<Position>(e1, Position{ 1, 2 });
  ecm.add_component<Velocity>(e1, Velocity{ 0.1f, 0.2f });

  Entity e2 = ecm.create_entity();
  ecm.add_component<Position>(e2, Position{ 3, 4 });
  ecm.add_component<Velocity>(e2, Velocity{ 0.3f, 0.4f });

  EXPECT_EQ(ecm.get_component<Position>(e1).x, 1);
  EXPECT_EQ(ecm.get_component<Position>(e1).y, 2);
  EXPECT_EQ(ecm.get_component<Velocity>(e1).dx, 0.1f);
  EXPECT_EQ(ecm.get_component<Velocity>(e1).dy, 0.2f);

  EXPECT_EQ(ecm.get_component<Position>(e2).x, 3);
  EXPECT_EQ(ecm.get_component<Position>(e2).y, 4);
  EXPECT_EQ(ecm.get_component<Velocity>(e2).dx, 0.3f);
  EXPECT_EQ(ecm.get_component<Velocity>(e2).dy, 0.4f);
}

TEST_F(ECManagerTest, RemoveMiddleEntityKeepsOthers)
{
  Entity e1 = ecm.create_entity();
  ecm.add_component<Position>(e1, Position{ 1, 2 });

  Entity e2 = ecm.create_entity();
  ecm.add_component<Position>(e2, Position{ 3, 4 });

  Entity e3 = ecm.create_entity();
  ecm.add_component<Position>(e3, Position{ 5, 6 });

  ecm.destroy_entity(e2);

  EXPECT_EQ(ecm.get_component<Position>(e1).x, 1);
  EXPECT_EQ(ecm.get_component<Position>(e1).y, 2);

  EXPECT_FALSE(ecm.has_component<Position>(e2));

  EXPECT_EQ(ecm.get_component<Position>(e3).x, 5);
  EXPECT_EQ(ecm.get_component<Position>(e3).y, 6);
}