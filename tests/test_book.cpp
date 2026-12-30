 #include "engine.hpp"

#include <gtest/gtest.h>
#include <vector>
#include <stdexcept>


// helper function to compare Trade objects
void compare_trade(const Trade &t, int bid_id, int ask_id, int price, int vol) {
  EXPECT_EQ(t.bid_id, bid_id);
  EXPECT_EQ(t.ask_id, ask_id);
  EXPECT_EQ(t.price, price);
  EXPECT_EQ(t.vol, vol);
}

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

TEST(rest, invalid_price) {
  Book b;
  EXPECT_THROW(b.add(1, OrderTag::BID, -10, 20), std::invalid_argument);
}

TEST(rest, invalid_vol) {
  Book b;
  EXPECT_THROW(b.add(1, OrderTag::BID, 10, 0), std::invalid_argument);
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

// matching algorithm tests
TEST(match, match_1) {
  Book b;

  b.add(1, OrderTag::BID, 100, 10);
  
  b.add(2, OrderTag::ASK, 200, 10);
  std::vector<Trade> trades = b.add(3, OrderTag::ASK, 200, 50);

  EXPECT_TRUE(trades.empty());

  trades = b.add(4, OrderTag::BID, 250, 50);
  
  ASSERT_EQ(trades.size(), 2u);
  compare_trade(trades[0], 4, 2, 200, 10);
  compare_trade(trades[1], 4, 3, 200, 40);

  EXPECT_EQ(b.best_bid(), 100);
  EXPECT_EQ(b.best_ask(), 200);
}

TEST(match, match_2) {
  Book b;

  b.add(1, OrderTag::BID, 100, 10);
  std::vector<Trade> trades = b.add(2, OrderTag::ASK, 50, 5);

  ASSERT_EQ(trades.size(), 1u);
  compare_trade(trades[0], 1, 2, 100, 5);

  EXPECT_EQ(b.best_bid(), 100);
  EXPECT_EQ(b.best_ask(), EMPTY);
}

TEST(match, match_3) {
  Book b;

  b.add(1, OrderTag::BID, 100, 10);
  b.add(2, OrderTag::BID, 100, 30);
  b.add(3, OrderTag::BID, 100, 20);

  std::vector<Trade> trades = b.add(4, OrderTag::ASK, 50, 100);

  ASSERT_EQ(trades.size(), 3u);
  compare_trade(trades[0], 1, 4, 100, 10);
  compare_trade(trades[1], 2, 4, 100, 30);
  compare_trade(trades[2], 3, 4, 100, 20);

  EXPECT_EQ(b.best_bid(), EMPTY);
  EXPECT_EQ(b.best_ask(), 50);
}

TEST(match, match_4) {
  Book b;

  b.add(1, OrderTag::BID, 75, 100);

  b.add(2, OrderTag::BID, 100, 10);
  b.add(3, OrderTag::BID, 100, 30);
  b.add(4, OrderTag::BID, 100, 20);

  std::vector<Trade> trades = b.add(5, OrderTag::ASK, 50, 100);

  ASSERT_EQ(trades.size(), 4u);
  compare_trade(trades[0], 2, 5, 100, 10);
  compare_trade(trades[1], 3, 5, 100, 30);
  compare_trade(trades[2], 4, 5, 100, 20);
  compare_trade(trades[3], 1, 5, 75, 40);

  EXPECT_EQ(b.best_bid(), 75);
  EXPECT_EQ(b.best_ask(), EMPTY);
}

TEST(match, match_5) {
  Book b;

  b.add(1, OrderTag::BID, 100, 10);
  b.add(2, OrderTag::BID, 100, 10);

  std::vector<Trade> trades = b.add(3, OrderTag::ASK, 100, 20);
  
  ASSERT_EQ(trades.size(), 2u);
  compare_trade(trades[0], 1, 3, 100, 10);
  compare_trade(trades[1], 2, 3, 100, 10);

  EXPECT_EQ(b.best_bid(), EMPTY);
  EXPECT_EQ(b.best_ask(), EMPTY);
}

TEST(match, match_6) {
  Book b;

  b.add(1, OrderTag::BID, 100, 10);
  std::vector<Trade> trades = b.add(2, OrderTag::ASK, 101, 20);

  EXPECT_TRUE(trades.empty());
}

TEST(match, match_7) {
  Book b;

  b.add(1, OrderTag::BID, 100, 10);
  b.add(2, OrderTag::ASK, 50, 20);

  EXPECT_THROW(b.cancel(1), std::invalid_argument);
  EXPECT_THROW(b.add(1, OrderTag::ASK, 20, 20), std::invalid_argument);

  b.cancel(2);
  EXPECT_EQ(b.best_ask(), EMPTY);
}

TEST(match, match_8) {
  Book b;

  b.add(1, OrderTag::BID, 75, 100);

  b.add(2, OrderTag::BID, 100, 10);
  b.add(3, OrderTag::BID, 100, 30);
  b.add(4, OrderTag::BID, 100, 20);

  std::vector<Trade> trades = b.add(5, OrderTag::ASK, 50, 160);

  ASSERT_EQ(trades.size(), 4u);
  compare_trade(trades[0], 2, 5, 100, 10);
  compare_trade(trades[1], 3, 5, 100, 30);
  compare_trade(trades[2], 4, 5, 100, 20);
  compare_trade(trades[3], 1, 5, 75, 100);

  EXPECT_EQ(b.best_bid(), EMPTY);
  EXPECT_EQ(b.best_ask(), EMPTY);

}

TEST(match, match_9) {
  Book b;

  b.add(1, OrderTag::BID, 10, 100);

  b.add(2, OrderTag::BID, 100, 10);
  b.add(3, OrderTag::BID, 100, 30);
  b.add(4, OrderTag::BID, 100, 20);

  std::vector<Trade> trades = b.add(5, OrderTag::ASK, 50, 100);

  ASSERT_EQ(trades.size(), 3u);
  compare_trade(trades[0], 2, 5, 100, 10);
  compare_trade(trades[1], 3, 5, 100, 30);
  compare_trade(trades[2], 4, 5, 100, 20);

  EXPECT_EQ(b.best_bid(), 10);
  EXPECT_EQ(b.best_ask(), 50);
}

// market order tests
TEST(market_order, sweep_bids) {
  Book b;

  b.add(1, OrderTag::BID, 100, 10);
  b.add(2, OrderTag::BID, 200, 10);
  b.add(3, OrderTag::BID, 300, 10);
  b.add(4, OrderTag::BID, 400, 10);
  b.add(5, OrderTag::BID, 500, 10);

  std::vector<Trade> trades = b.market_order(10, OrderTag::ASK, 100);

  ASSERT_EQ(trades.size(), 5u);
  compare_trade(trades[0], 5, 10, 500, 10);
  compare_trade(trades[1], 4, 10, 400, 10);
  compare_trade(trades[2], 3, 10, 300, 10);
  compare_trade(trades[3], 2, 10, 200, 10);
  compare_trade(trades[4], 1, 10, 100, 10);

  EXPECT_EQ(b.best_bid(), EMPTY);
  EXPECT_EQ(b.best_ask(), EMPTY);
}

TEST(market_order, sweep_asks) {
  Book b;

  b.add(1, OrderTag::ASK, 100, 10);
  b.add(2, OrderTag::ASK, 200, 10);
  b.add(3, OrderTag::ASK, 300, 10);
  b.add(4, OrderTag::ASK, 400, 10);
  b.add(5, OrderTag::ASK, 500, 10);

  std::vector<Trade> trades = b.market_order(10, OrderTag::BID, 20);

  ASSERT_EQ(trades.size(), 2u);
  compare_trade(trades[0], 10, 1, 100, 10);
  compare_trade(trades[1], 10, 2, 200, 10);

  EXPECT_EQ(b.best_bid(), EMPTY);
  EXPECT_EQ(b.best_ask(), 300);
}

TEST(market_order, empty_book) {
  Book b;
  b.market_order(10, OrderTag::BID, 20);

  EXPECT_EQ(b.best_bid(), EMPTY);
  EXPECT_EQ(b.best_ask(), EMPTY);
}

TEST(market_order, invalid_id) {
  Book b;
  b.add(1, OrderTag::ASK, 100, 10);
  EXPECT_THROW(b.market_order(1, OrderTag::BID, 50), std::invalid_argument);
}

TEST(market_order, neg_id) {
  Book b;
  EXPECT_THROW(b.market_order(-1, OrderTag::BID, 50), std::invalid_argument);
}

TEST(market_order, invalid_vol) {
  Book b;
  EXPECT_THROW(b.market_order(0, OrderTag::BID, -10), std::invalid_argument);
}

TEST(market_order, dup_order) {
  Book b;
  b.market_order(10, OrderTag::BID, 20);
  EXPECT_THROW(b.add(10, OrderTag::ASK, 20, 20), std::invalid_argument);
}
