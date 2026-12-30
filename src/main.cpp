#include "engine.hpp"
#include "parser.hpp"
#include "types.hpp"

#include <iostream>
#include <fstream>
#include <string>
#include <variant>
#include <stdexcept>
#include <vector>

namespace {
  std::string tic_to_dlr(int p) {
    int dollar = p / 100;
    int cents = p % 100;

    if (cents < 10) {
      return std::to_string(dollar) + ".0" + std::to_string(cents); 
    }

    return std::to_string(dollar) + '.' + std::to_string(cents); 
  }
}

int main(int argc, char* argv[]) {

  if (argc == 1) {
    std::cerr << "no arguments\n";
    return 1;
  }

  std::ifstream file(argv[1]);
  if (!file) {
    std::cerr << "unable to open file\n";
    return 1;
  }

  Book b;

  std::string line;
  int line_num = 0;
  while (std::getline(file, line)) {
    line_num++;

    if (line.find_first_not_of(" \t\r") == std::string::npos) {
      continue;
    }

    try {
      Input input = parse_line(line);
      std::vector<Trade> trades;

      if (auto* lim = std::get_if<LimitOrder>(&input)) {
        trades = b.add(lim->order_id, lim->tag, lim->price, lim->order_vol);
      } else if (auto* mkt = std::get_if<MarketOrder>(&input)) {
        trades = b.market_order(mkt->order_id, mkt->tag, mkt->order_vol);
      } else if (auto* cancl = std::get_if<CancelOrder>(&input)) {
        b.cancel(cancl->order_id);
      }

      for (size_t i = 0; i < trades.size(); i++) {
        Trade t = trades[i];
        
        std::cout << "TRADE bid_id=" << t.bid_id
                  << " ask_id=" << t.ask_id
                  << " price=" << tic_to_dlr(t.price)
                  << " vol=" << t.vol << "\n";
      }

    } catch (const std::exception &e) {
      std::cerr << "line " << line_num << ": " << e.what() << "\n";
    }
  }

  return 0;
}
