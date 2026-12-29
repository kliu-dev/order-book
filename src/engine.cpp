#include "engine.hpp"

#include <map>
#include <unordered_map>
#include <functional>
#include <vector>
#include <stdexcept>


std::vector<Trade> Book::add(int order_id, OrderTag tag, int price, int order_vol) {
  // check that the order id is not a duplicate
  if (m_orders_idx.find(order_id) != m_orders_idx.end()) {
    throw std::invalid_argument("duplicate order id");
  }

  // check if there is a matching trade
  std::vector<Trade> rv;
  if (tag == OrderTag::BID) {
    if (!m_asks_tree.empty() && m_asks_tree.begin()->first <= price) {
      rv = execute(order_id, tag, price, order_vol);
    }
  } else {
    if (!m_bids_tree.empty() && m_bids_tree.begin()->first >= price) {
      rv = execute(order_id, tag, price, order_vol);
    }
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

std::vector<Trade> Book::execute(int order_id, OrderTag tag, int price,
                           int &order_vol) {
  std::vector<Trade> t;
  return t;
}

Book::~Book() {
  for (auto &[id, order]: m_orders_idx) {
    delete order;
  }
}

