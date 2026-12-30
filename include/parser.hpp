#ifndef PARSER_HPP
#define PARSER_HPP

#include "types.hpp"

#include <variant>
#include <string>


struct LimitOrder {
  int order_id;
  OrderTag tag;
  int price;
  int order_vol;
};

struct MarketOrder {
  int order_id;
  OrderTag tag;
  int order_vol;
};

struct CancelOrder {
  int order_id;
};

using Input = std::variant<LimitOrder, MarketOrder, CancelOrder>;

Input parse_line(const std::string &line);
OrderTag parse_tag(const std::string &tag);
int parse_price(const std::string &price);

#endif
