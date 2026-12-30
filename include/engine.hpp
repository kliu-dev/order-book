#ifndef ENGINE_HPP
#define ENGINE_HPP

#include "types.hpp"

#include <map>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <vector>


struct Order;
struct Limit;

struct Order {
  int id_number;
  OrderTag tag;
  int price;
  int entry_time;
  int order_vol = 0;
  Order *next_order = nullptr;
  Order *prev_order = nullptr;
  Limit *parent_limit = nullptr;
};

struct Limit {
  int limit_price;
  int total_vol = 0;
  Order *head_order = nullptr;
  Order *tail_order = nullptr;
};

struct Trade {
  int bid_id;
  int ask_id;
  int price;
  int vol;
};

const int EMPTY = -1;


class Book {
  public:
    ~Book();

    std::vector<Trade> add(int order_id, OrderTag tag, int price, int order_vol);
    std::vector<Trade> market_order(int order_id, OrderTag tag, int order_vol);

    void cancel(int order_id);

    bool has_order(int order_id);

    int best_bid();
    int best_ask();

  private:
    std::map<int, Limit, std::greater<int>> m_bids_tree;
    std::map<int, Limit> m_asks_tree;

    std::unordered_map<int, Order*> m_orders_idx;
    std::unordered_set<int> m_all_id;

    int m_counter = 0;
    
    void validate_reg(int order_id, int order_vol);

    template <typename Map>
    void rest_order(Map &tree, Order *order);
    
    template <typename Map>
    std::vector<Trade> execute(Map &tree, int order_id, OrderTag tag,
                               int price, int &order_vol);
};

#endif
