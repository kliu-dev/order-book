#include "engine.hpp"

#include <gtest/gtest.h>
#include <vector>
#include <stdexcept>


// resting order tests
TEST(rest, simple_order) {
  Book b;
  b.add(12, OrderTag::BID, 1000, 10);

  EXPECT_EQ(b.best_bid(), 1000);
  EXPECT_EQ(b.best_ask(), -1);
}

TEST(rest, dup_order) {
  Book b;
  b.add(5, OrderTag::ASK, 200, 20);

  EXPECT_THROW(b.add(5, OrderTag::BID, 10, 20), std::invalid_argument);
  EXPECT_EQ(b.best_bid(), -1);
  EXPECT_EQ(b.best_ask(), 200);
}

TEST(rest, multiple_orders) {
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

// cancel order tests
TEST(cancel, simple_cancel) {
  Book b;
  b.add(1, OrderTag::BID, 100, 10);

  EXPECT_EQ(b.best_bid(), 100);

  b.cancel(1);
  EXPECT_EQ(b.best_bid(), EMPTY);
}

TEST(cancel, invalid_cancel) {
  Book b;
  EXPECT_THROW(b.cancel(2), std::invalid_argument);
}

TEST(cancel, middle_cancel) {
  Book b;

  b.add(1, OrderTag::ASK, 100, 10);
  b.add(2, OrderTag::ASK, 100, 20);
  b.add(3, OrderTag::ASK, 100, 5);

  b.cancel(2);
  EXPECT_EQ(b.best_ask(), 100);

  b.cancel(1);
  b.cancel(3);
  EXPECT_EQ(b.best_ask(), EMPTY);

  EXPECT_THROW(b.cancel(2), std::invalid_argument);
}

TEST(cancel, head_cancel) {
  Book b;

  b.add(1, OrderTag::ASK, 100, 10);
  b.add(2, OrderTag::ASK, 100, 20);
  b.add(3, OrderTag::ASK, 100, 5);

  b.cancel(1);
  b.cancel(2);

  EXPECT_EQ(b.best_ask(), 100);

  b.cancel(3);
  EXPECT_EQ(b.best_ask(), EMPTY);
}

TEST(cancel, mult_prices) {
  Book b;

  b.add(1, OrderTag::ASK, 100, 10);
  b.add(2, OrderTag::ASK, 100, 20);
  b.add(3, OrderTag::ASK, 100, 5);

  b.add(4, OrderTag::ASK, 50, 10);
  b.add(5, OrderTag::ASK, 25, 20);
  b.add(6, OrderTag::ASK, 25, 5);

  b.cancel(5);
  b.cancel(6);

  EXPECT_EQ(b.best_ask(), 50);
  
  b.cancel(4);
  EXPECT_EQ(b.best_ask(), 100);
}
