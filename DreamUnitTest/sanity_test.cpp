#include <gtest/gtest.h>
#include <ec/ec_manager.hpp>

TEST(Sanity, GTestWorks)
{
	EXPECT_EQ(1 + 1, 2);
}

TEST(Sanity, EngineHeadersCompile)
{
	ECManager ecm;
	ecm.init();
	Entity e = ecm.create_entity();
	EXPECT_LT(e, MAX_ENTITIES);
}