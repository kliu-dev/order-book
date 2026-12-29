#include "engine.hpp"

#include <gtest/gtest.h>
#include <vector>
#include <stdexcept>


TEST(rest_book, simple_order) {
  Book b;
  b.add(12, OrderTag::BID, 1000, 10);

  EXPECT_EQ(b.best_bid(), 1000);
  EXPECT_EQ(b.best_ask(), -1);
}

TEST(rest_book, dup_order) {
  Book b;
  b.add(5, OrderTag::ASK, 200, 20);

  EXPECT_THROW(b.add(5, OrderTag::BID, 10, 20), std::invalid_argument);
  EXPECT_EQ(b.best_bid(), -1);
  EXPECT_EQ(b.best_ask(), 200);
}

TEST(rest_book, multiple_orders) {
  Book b;

  EXPECT_TRUE(b.add(1, OrderTag::BID, 100, 10).empty());
  EXPECT_TRUE(b.add(2, OrderTag::BID, 100, 20).empty());

  EXPECT_EQ(b.best_bid(), 100);
  EXPECT_EQ(b.best_ask(), -1);

  EXPECT_TRUE(b.add(3, OrderTag::BID, 200, 5).empty());

  EXPECT_TRUE(b.add(4, OrderTag::ASK, 300, 20).empty());
  EXPECT_TRUE(b.add(5, OrderTag::ASK, 350, 20).empty());

  EXPECT_EQ(b.best_bid(), 200);
  EXPECT_EQ(b.best_ask(), 300);
}
