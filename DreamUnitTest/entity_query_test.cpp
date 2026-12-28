#include <gtest/gtest.h>
#include <ec/ec_manager.hpp>
#include "test_components.hpp"
#include <vector>

class EntityQueryTest : public ::testing::Test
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

TEST_F(EntityQueryTest, FindsOnlyMatchingEntities)
{
	Entity both = ecm.create_entity();
	ecm.add_component(both, Position{});
	ecm.add_component(both, Velocity{});

	Entity only_pos = ecm.create_entity();
	ecm.add_component(only_pos, Position{});

	EntityQuery& q = ecm.create_query<Position, Velocity>();

	EXPECT_EQ(q.entities().size(), 1u);
	EXPECT_TRUE(q.entities().contains(both));
	EXPECT_FALSE(q.entities().contains(only_pos));
}

TEST_F(EntityQueryTest, CollectThenDestroyEmptiesQuery)
{
	for (int i = 0; i < 5; ++i)
	{
		Entity e = ecm.create_entity();
		ecm.add_component(e, Position{});
	}

	EntityQuery& q = ecm.create_query<Position>();
	std::vector<Entity> to_destroy(q.entities().begin(), q.entities().end());
	for (Entity e : to_destroy)
		ecm.destroy_entity(e);

	EXPECT_TRUE(q.entities().empty());
}

TEST_F(EntityQueryTest, CreatedAfterEntitiesSeesThem)
{
	for (int i = 0; i < 3; ++i)
	{
		Entity e = ecm.create_entity();
		ecm.add_component(e, Position{});
	}

	EntityQuery& q = ecm.create_query<Position>();
	EXPECT_EQ(q.entities().size(), 3);
}

TEST_F(EntityQueryTest, CreatedBeforeEntitiesUpdates)
{
	EntityQuery& q = ecm.create_query<Position>();
	for (int i = 0; i < 3; ++i)
	{
		Entity e = ecm.create_entity();
		ecm.add_component(e, Position{});
	}
	EXPECT_EQ(q.entities().size(), 3);
}

TEST_F(EntityQueryTest, AddComponentJoinsQuery)
{
	Entity e = ecm.create_entity();
	ecm.add_component<Position>(e, Position{});

	EntityQuery& q = ecm.create_query<Position, Velocity>();
	EXPECT_TRUE(q.entities().empty());
	
	ecm.add_component<Velocity>(e, Velocity{});
	EXPECT_TRUE(q.entities().contains(e));
}

TEST_F(EntityQueryTest, RemoveComponentLeavesQuery)
{
	EntityQuery& q = ecm.create_query<Position, Velocity>();
	Entity e = ecm.create_entity();
	ecm.add_component<Position>(e, Position{});
	ecm.add_component<Velocity>(e, Velocity{});
	EXPECT_TRUE(q.entities().contains(e));

	ecm.remove_component<Velocity>(e);
	EXPECT_TRUE(q.entities().empty());
}

TEST_F(EntityQueryTest, DestroyEntityLeavesQuery)
{
	EntityQuery& q = ecm.create_query<Position>();
	Entity e = ecm.create_entity();
	
	ecm.add_component<Position>(e, Position{});
	EXPECT_TRUE(q.entities().contains(e));

	ecm.destroy_entity(e);
	EXPECT_TRUE(q.entities().empty());
}

TEST_F(EntityQueryTest, TwoQueriesAreIndependent)
{
	EntityQuery& q1 = ecm.create_query<Position>();
	EntityQuery& q2 = ecm.create_query<Position, Velocity>();

	Entity e = ecm.create_entity();
	ecm.add_component(e, Position{});

	EXPECT_TRUE(q1.entities().contains(e));
	EXPECT_TRUE(q2.entities().empty());

	ecm.add_component<Velocity>(e, Velocity{});
	EXPECT_TRUE(q1.entities().contains(e));
	EXPECT_TRUE(q2.entities().contains(e));
}

TEST_F(EntityQueryTest, QueryReferenceSurvivesMoreQueries)
{
	EntityQuery& q1 = ecm.create_query<Position>();

	for (int i = 0; i < 10; ++i)
		ecm.create_query<Velocity>();

	Entity e = ecm.create_entity();
	ecm.add_component(e, Position{});

	EXPECT_TRUE(q1.entities().contains(e));
}