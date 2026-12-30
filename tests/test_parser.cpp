#include "parser.hpp"
#include "types.hpp"

#include <gtest/gtest.h>
#include <vector>
#include <stdexcept>


// test price parser
TEST(parse_price, price_1) {
  EXPECT_EQ(parse_price("50"), 5000);
}

TEST(parse_price, price_2) {
  EXPECT_EQ(parse_price("30.5"), 3050);
}

TEST(parse_price, price_3) {
  EXPECT_EQ(parse_price("20.10"), 2010);
}

TEST(parse_price, price_4) {
  EXPECT_EQ(parse_price("0.07"), 7);
}

TEST(parse_price, price_5) {
  EXPECT_THROW(parse_price(".1"), std::invalid_argument);
}

TEST(parse_price, price_6) {
  EXPECT_THROW(parse_price("11."), std::invalid_argument);
}

TEST(parse_price, price_7) {
  EXPECT_THROW(parse_price(""), std::invalid_argument);
}

TEST(parse_price, price_8) {
  EXPECT_THROW(parse_price("1.2.3"), std::invalid_argument);
}

TEST(parse_price, price_9) {
  EXPECT_THROW(parse_price("-5"), std::invalid_argument);
}

TEST(parse_price, price_10) {
  EXPECT_THROW(parse_price(".1"), std::invalid_argument);
}

TEST(parse_price, price_11) {
  EXPECT_THROW(parse_price("20.123"), std::invalid_argument);
}

// test tag parser
TEST(parse_tag, tag_1) {
  EXPECT_EQ(parse_tag("bid"), OrderTag::BID);
}

TEST(parse_tag, tag_2) {
  EXPECT_EQ(parse_tag("ask"), OrderTag::ASK);
}

TEST(parse_tag, tag_3) {
  EXPECT_THROW(parse_tag("ASK"), std::invalid_argument);
}

TEST(parse_tag, tag_4) {
  EXPECT_THROW(parse_tag("buy"), std::invalid_argument);
}

// test line parser
TEST(parse_line, line_1) {
  Input rv = parse_line("limit 1 bid 20.10 20");

  auto* order = std::get_if<LimitOrder>(&rv);
  ASSERT_NE(order, nullptr);

  EXPECT_EQ(order->order_id, 1);
  EXPECT_EQ(order->tag, OrderTag::BID);
  EXPECT_EQ(order->price, 2010);
  EXPECT_EQ(order->order_vol, 20);
}

TEST(parse_line, line_2) {
  Input rv = parse_line("market 1 ask 20");

  auto* order = std::get_if<MarketOrder>(&rv);
  ASSERT_NE(order, nullptr);

  EXPECT_EQ(order->order_id, 1);
  EXPECT_EQ(order->tag, OrderTag::ASK);
  EXPECT_EQ(order->order_vol, 20);
}

TEST(parse_line, line_3) {
  Input rv = parse_line("cancel 10");

  auto* order = std::get_if<CancelOrder>(&rv);
  ASSERT_NE(order, nullptr);

  EXPECT_EQ(order->order_id, 10);
}

TEST(parse_line, line_4) {
  Input rv = parse_line("limit 1 bid 20.10    20");
  
  auto* order = std::get_if<LimitOrder>(&rv);
  ASSERT_NE(order, nullptr);

  EXPECT_EQ(order->order_id, 1);
  EXPECT_EQ(order->tag, OrderTag::BID);
  EXPECT_EQ(order->price, 2010);
  EXPECT_EQ(order->order_vol, 20);
}

TEST(parse_line, line_5) {
  EXPECT_THROW(parse_line(""), std::invalid_argument);
}

TEST(parse_line, line_6) {
  EXPECT_THROW(parse_line("limit 1"), std::invalid_argument);
}

TEST(parse_line, line_7) {
  EXPECT_THROW(parse_line("market 20 20 20"), std::invalid_argument);
}

TEST(parse_line, line_8) {
  EXPECT_THROW(parse_line("limit 1 bid 10 4x"), std::invalid_argument);
}

TEST(parse_line, line_9) {
  EXPECT_THROW(parse_line("cancel 23 1"), std::invalid_argument);
}
