#include "engine.hpp"
#include "parser.hpp"
#include "utils.hpp"

#include <random>
#include <chrono>
#include <iostream>
#include <algorithm>
#include <vector>
#include <variant>
#include <cmath>


int main() {
  const int N = 1'000'000;

  // 1. generate orders
  std::mt19937 gen(420);

  std::discrete_distribution<int> type_dist({50, 3, 47});
  std::discrete_distribution<int> tag_dist({1, 1});

  const int MID = 6000;
  std::normal_distribution<double> bid_price(MID - 5, 20.0);
  std::normal_distribution<double> ask_price(MID + 5, 20.0);

  std::uniform_int_distribution<int> volume(1, 100);

  std::vector<Input> orders;
  orders.reserve(N);

  std::vector<int> candidates;

  Book test;
  for (int i = 1; i <= N; i++) {
    int type = type_dist(gen);
    Input ord;

    if (type == 2) {
      bool valid = false;
      while (!candidates.empty()) {
        std::uniform_int_distribution<int> pick(0, candidates.size() - 1);
        int idx = pick(gen);
        int id = candidates[idx];

        candidates[idx] = candidates.back();
        candidates.pop_back();

        if (test.has_order(id)) {
          ord = CancelOrder{id};
          valid = true;
          break;
        }
      }

      if (!valid) {
        type = 0;
      }
    }

    if (type == 0) {
      int tag_int = tag_dist(gen);
      OrderTag tag;

      int price;
      if (tag_int == 0) {
        // bid
        price = std::max(1, static_cast<int>(std::lround(bid_price(gen))));
        tag = OrderTag::BID;
      } else {
        // ask
        price = std::max(1, static_cast<int>(std::lround(ask_price(gen))));
        tag = OrderTag::ASK;
      }
      int vol = volume(gen);

      ord = LimitOrder{i, tag, price, vol};
      candidates.push_back(i);

    } else if (type == 1) {
      OrderTag tag;

      if (tag_dist(gen) == 0) {
        tag = OrderTag::BID;
      } else {
        tag = OrderTag::ASK;
      }
      int vol = volume(gen);

      ord = MarketOrder{i, tag, vol};
      candidates.push_back(i);
    }

    process(test, ord);
    orders.push_back(ord);

  }

  // 2. time engine
  Book b;
  std::vector <long long> latencies;
  latencies.reserve(N);

  auto total_start = std::chrono::steady_clock::now();

  for (const Input &ord : orders) {
    auto start = std::chrono::steady_clock::now();

    process(b, ord);

    auto end = std::chrono::steady_clock::now();
    latencies.push_back(
      std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()
    );
  }

  auto total_end = std::chrono::steady_clock::now();

  // 3. results
  double secs = std::chrono::duration<double>(total_end - total_start).count();
  std::sort(latencies.begin(), latencies.end());

  std::cout << "orders: " << N << "\n"
            << "time: " << secs << "\n"
            << "throughput: " << N / secs << "\n"
            << "p50: " << latencies[N / 2] << "\n"
            << "p99: " << latencies[N * 99 / 100] << "ns\n";
}
