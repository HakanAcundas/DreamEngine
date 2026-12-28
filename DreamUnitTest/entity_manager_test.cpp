#include <gtest/gtest.h>
#include <ec/entity_manager.hpp>
#include <set>

TEST(EntityManager, CreateReturnsUniqueIds)
{
  EntityManager em;
  std::set<Entity> ids;
  for (int i = 0; i < 100; i++)
    ids.insert(em.create_entity());

  EXPECT_EQ(ids.size(), 100u);
}

TEST(EntityManager, DestroyResetsSignature)
{
  EntityManager em;
  Entity e = em.create_entity();
  em.set_signature(e, Signature("101"));
  em.destroy_entity(e);

  EXPECT_TRUE(em.get_signature(e).none());
}

TEST(EntityManager, FirstIdsAreSequential)
{
  EntityManager em;
  for (int i = 0; i < 3; i++)
    EXPECT_EQ(i, em.create_entity());
}

TEST(EntityManager, DestroyedIdIsNotReusedImmediately)
{
  EntityManager em;
  Entity a = em.create_entity();
  Entity b = em.create_entity();

  em.destroy_entity(a);
  Entity c = em.create_entity();

  EXPECT_NE(a, c);
}

TEST(EntityManager, NewEntityHasEmptySignature)
{
  EntityManager em;
  Entity a = em.create_entity();
  EXPECT_TRUE(em.get_signature(a).none());
}

TEST(EntityManager, SetAndGetSignature)
{
  EntityManager em;
  Entity a = em.create_entity();
  em.set_signature(a, Signature("100"));
  EXPECT_EQ(em.get_signature(a), Signature("100"));

  em.set_signature(a, Signature("111"));
  EXPECT_EQ(em.get_signature(a), Signature("111"));
}

TEST(EntityManager, DestroyedIdIsReusedAfterAllOthers)
{
  EntityManager em;
  std::set<Entity> ids;
  
  for (int i = 0; i < MAX_ENTITIES; i++)
    ids.insert(em.create_entity());
  EXPECT_EQ(ids.size(), MAX_ENTITIES);
  
  em.destroy_entity(1881);
  EXPECT_EQ(em.create_entity(), 1881);
}