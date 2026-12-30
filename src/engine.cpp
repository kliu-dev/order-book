#include "engine.hpp"

#include <map>
#include <unordered_map>
#include <functional>
#include <vector>
#include <stdexcept>
#include <limits>


void Book::validate_reg(int order_id, int order_vol) {
  if (order_vol <= 0) {
    throw std::invalid_argument("invalid volume");
  }

  if (order_id <= 0) {
    throw std::invalid_argument("invalid order id");
  }

  if (m_all_id.find(order_id) != m_all_id.end()) {
    throw std::invalid_argument("duplicate order id");
  }

  m_all_id.insert(order_id);
}

std::vector<Trade> Book::add(int order_id, OrderTag tag, int price, int order_vol) {
  if (price <= 0) {
    throw std::invalid_argument("invalid price");
  }

  validate_reg(order_id, order_vol);

  // check if there is a matching trade
  std::vector<Trade> rv;
  if (tag == OrderTag::BID) {
    rv = execute(m_asks_tree, order_id, tag, price, order_vol);
  } else {
    rv = execute(m_bids_tree, order_id, tag, price, order_vol);
  }
  
  // remaining is resting order
  if (order_vol > 0) {
    Order *order = new Order{order_id, tag, price, m_counter, order_vol};
    m_counter++;

    if (tag == OrderTag::BID) {
      rest_order(m_bids_tree, order);
    } else {
      rest_order(m_asks_tree, order);
    }
  }

  return rv;
}

std::vector<Trade> Book::market_order(int order_id, OrderTag tag, int order_vol) {
  validate_reg(order_id, order_vol);

  int price;
  std::vector<Trade> rv;

  if (tag == OrderTag::BID) {
    price = std::numeric_limits<int>::max();
    rv = execute(m_asks_tree, order_id, tag, price, order_vol);
  } else {
    price = std::numeric_limits<int>::min();
    rv = execute(m_bids_tree, order_id, tag, price, order_vol);
  }

  return rv;
}

void Book::cancel(int order_id) {
  // check if order exists
  if (m_orders_idx.find(order_id) == m_orders_idx.end()) {
    throw std::invalid_argument("order id does not exist");
  }

  // cancel order
  Order *order = m_orders_idx[order_id];
  order->parent_limit->total_vol -= order->order_vol;

  Order *next = order->next_order;
  Order *prev = order->prev_order;

  if (next == nullptr) {
    order->parent_limit->tail_order = prev;
  } else {
    next->prev_order = prev;
  }

  if (prev == nullptr) {
    order->parent_limit->head_order = next;
  } else {
    prev->next_order = next;
  }

  if (order->parent_limit->head_order == nullptr) {
    if (order->tag == OrderTag::BID) {
      m_bids_tree.erase(order->price);
    } else {
      m_asks_tree.erase(order->price);
    }
  }

  m_orders_idx.erase(order_id);
  delete order;
}

bool Book::has_order(int order_id) {
  return !(m_orders_idx.find(order_id) == m_orders_idx.end());
}

int Book::best_bid() {
  if (!m_bids_tree.empty()) {
    return m_bids_tree.begin()->first;
  }

  return EMPTY;
}

int Book::best_ask() {
  if (!m_asks_tree.empty()) {
    return m_asks_tree.begin()->first;
  }

  return EMPTY;
}

template <typename Map>
void Book::rest_order(Map &tree, Order *order) {
  Limit &limit = tree[order->price];
  
  if (limit.head_order == nullptr) {
    limit.limit_price = order->price;

    limit.head_order = order;
    limit.tail_order = order;
  } else {
    Order *temp = limit.tail_order;
    limit.tail_order = order;
    limit.tail_order->prev_order = temp;
    temp->next_order = order;
  }

  limit.total_vol += order->order_vol;
  order->parent_limit = &limit;

  m_orders_idx[order->id_number] = order;

}

template <typename Map>
std::vector<Trade> Book::execute(Map &tree, int order_id, OrderTag tag,
                                 int price, int &order_vol) {
  std::vector<Trade> rv;

  while (!tree.empty() && !tree.key_comp()(price, tree.begin()->first)
         && order_vol > 0) {
    Limit &limit = tree.begin()->second;

    Order *head = limit.head_order;
    int id = head->id_number;

    int trade_vol;
    int trade_price = tree.begin()->first;

    if (head->order_vol <= order_vol) {
      trade_vol = head->order_vol;
      order_vol -= head->order_vol;
      
      Order *next = head->next_order;
      if (next == nullptr) {
        limit.tail_order = nullptr;
      } else {
        next->prev_order = nullptr;
      }
      limit.head_order = next;

      m_orders_idx.erase(head->id_number);
      delete head;

    } else {
      trade_vol = order_vol;

      head->order_vol -= order_vol;
      order_vol = 0;
    }
    
    limit.total_vol -= trade_vol;

    // remove limit if now empty
    if (limit.head_order == nullptr) {
      tree.erase(tree.begin());
    }
    
    Trade t{order_id, order_id, trade_price, trade_vol};
    if (tag == OrderTag::BID) {
      t.ask_id = id;
    } else {
      t.bid_id = id;
    }

    rv.push_back(t);
  }

  return rv;
}


Book::~Book() {
  for (auto &[id, order]: m_orders_idx) {
    delete order;
  }
}

