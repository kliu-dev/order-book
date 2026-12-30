#include "utils.hpp"
#include "engine.hpp"
#include "parser.hpp"

#include <vector>
#include <variant>

std::vector<Trade> process(Book &b, const Input &ord) {
  std::vector<Trade> rv;

  if (auto *lim = std::get_if<LimitOrder>(&ord)) {
    rv = b.add(lim->order_id, lim->tag, lim->price, lim->order_vol);
  } else if (auto *mkt = std::get_if<MarketOrder>(&ord)) {
    rv = b.market_order(mkt->order_id, mkt->tag, mkt->order_vol);
  } else if (auto *cancl = std::get_if<CancelOrder>(&ord)) {
    b.cancel(cancl->order_id);
  }

  return rv;

}
