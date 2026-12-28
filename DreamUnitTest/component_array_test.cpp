#include <gtest/gtest.h>
#include <ec/component_array.hpp>

TEST(ComponentArray, RemoveMiddleKeepsOthersCorrect)
{
  ComponentArray<int> arr;
  arr.insert_data(0, 10);
  arr.insert_data(1, 20);
  arr.insert_data(2, 30);

  arr.remove_data(1);

  EXPECT_EQ(arr.get_data(0), 10);
  EXPECT_EQ(arr.get_data(2), 30);
}

TEST(ComponentArray, InsertAndGet)
{
  ComponentArray<int> arr;
  arr.insert_data(3, 30);
  EXPECT_EQ(arr.get_data(3), 30);
}

TEST(ComponentArray, RemoveFirst)
{
  ComponentArray<int> arr;
  for (int i = 0; i < 100; i++)
    arr.insert_data(i, i * 10);

  arr.remove_data(0);
  EXPECT_EQ(arr.size(), 99);

  for (int i = 1; i < 100; i++)
  {
    EXPECT_EQ(arr.get_data(i), i * 10);
  }
}

TEST(ComponentArray, RemoveLast)
{
  ComponentArray<int> arr;
  for (int i = 0; i < 100; i++)
    arr.insert_data(i, i * 10);

  arr.remove_data(99);
  EXPECT_EQ(arr.size(), 99);

  for (int i = 0; i < 99; i++)
  {
    EXPECT_EQ(arr.get_data(i), i * 10);
  }
}

TEST(ComponentArray, RemoveThenInsertAgain)
{
  ComponentArray<int> arr;
  for (int i = 0; i < 100; i++)
    arr.insert_data(i, i * 10);

  arr.remove_data(30);
  EXPECT_EQ(arr.size(), 99);

  arr.insert_data(30, 999);
  EXPECT_EQ(arr.size(), 100);

  for (int i = 0; i < 100; i++)
  {
    if (i != 30)
      EXPECT_EQ(arr.get_data(i), i * 10);
    else
      EXPECT_EQ(arr.get_data(30), 999);
  }
}

TEST(ComponentArray, EntityDestroyedWithoutComponentIsSafe)
{
  ComponentArray<int> arr;
  arr.insert_data(0, 10);
  arr.insert_data(1, 20);
  arr.insert_data(2, 30);

  arr.entity_destroyed(4);
  arr.entity_destroyed(5);

  EXPECT_EQ(arr.get_data(0), 10);
  EXPECT_EQ(arr.get_data(1), 20);
  EXPECT_EQ(arr.get_data(2), 30);
}

TEST(ComponentArray, GetReturnsReference)
{
  ComponentArray<int> arr;
  arr.insert_data(0, 10);
  arr.get_data(0) = 99;
  EXPECT_EQ(arr.get_data(0), 99);
}