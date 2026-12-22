#include <gtest/gtest.h>
#include "engine.hpp"

int add(int a, int b) {
  return a + b;
}

TEST(book, empty_book) {
  EXPECT_EQ(add(2, 3), 5);
}
