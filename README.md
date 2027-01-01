# order-book
Limit order book and matching engine written in C++17. Orders match by price-time
priority and the engine supports limit, market, and cancel orders, partial fills,
and multi-level sweeps.

Processes **15.7 million orders per second** in a Release build on Apple M4
(single thread). Built with CMake and tested with GoogleTest, AddressSanitizer, 
and macOS leaks.

## Demo

Input:
```text
limit 1 bid 30.50 50
limit 2 bid 25.00 100
limit 3 ask 50.00 100
market 4 ask 20

limit 5 bid 12.123 10
limit 6 ask 25.00 60
cancel 2
```

Output:
```text
TRADE bid_id=1 ask_id=4 price=30.50 vol=20
line 6: invalid price format
TRADE bid_id=1 ask_id=6 price=30.50 vol=30
TRADE bid_id=2 ask_id=6 price=25.00 vol=30
```

## Build
This project requires a C++17 compiler and CMake 3.14+.

To configure:
```bash
cmake -S . -B build
```

To build:
```bash
cmake --build build
```

To run all tests:
```bash
./build/tests
```

To run small sample book:
```bash
./build/book data/sample_orders.txt
```

To run benchmark (release build):
```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
./build-release/bench
```

## Input Format
limit order:
```text
limit order_id bid order_price order_volume
limit order_id ask order_price order_volume
```

market order:
```text
market order_id bid order_volume
market order_id ask order_volume
```

cancel order:
```text
cancel order_id
```

### additional notes
- all characters must be lowercase
- blank lines are skipped and extra spaces between words are allowed
- may input prices up to 2 decimals (integer inputs are interpreted in dollars)
- volume and order ID must be integers

### invalid price examples
```text
30.123
30.
.2
-5
```

## Features
The engine handles three types of commands: add limit order, add market order,
and cancel order. The engine checks for matches immediately after accepting a
valid, incoming order. A single order could partially fill a price level,
have the appropriate price and volume to fill multiple price levels, or 
not match at all with the orders currently in the book. The return type
for the functions handling adding limit orders and market orders is a vector
that indicates any trade(s) made as a result of adding that order. If no trades
are made, then the vector is empty.

Every trade executes at the resting order's price, so an incoming order would
receive a price improvement whenever it offered better than the best available
price in the book. All input is validated before it reaches the book. Invalid
orders are rejected with a clear error message, and when running from a file,
the command-line interface reports the line number of rejections before reaching
the engine as well as engine rejections like duplicate IDs and unknown cancels.

More information on each core `Book` function is provided below:

### 1. add limit order

A valid limit order is either a bid or an ask and has a positive price and a
positive volume. To be valid, the order must have a unique ID. 

A limit order is added through the Book function
`std::vector<Trade> add(int order_id, OrderTag tag, int price, int order_vol);`

If successful, the function returns a list of any trades made as an immediate
result of the limit order.

A Trade object has the following struct:
```
struct Trade {
  int bid_id;
  int ask_id;
  int price;
  int vol;
};
```

### 2. add market order

A market order is either a bid or an ask and has a positive volume. A market
order has no set price, and matches with all the resting orders of the opposing
type until there are no more resting orders to match with or the entire market
order volume has been matched. Market orders are never added to the maps
storing the resting orders. To be valid, the order must have a unique ID.

A market order is added through the Book function
`std::vector<Trade> market_order(int order_id, OrderTag tag, int order_vol);`

### 3. cancel order

To cancel an order, call the Book function
`void cancel(int order_id);`

In order to be a valid cancel call, the order must be a resting order in the book
at the time of the function. A partially filled order may be cancelled as well.
If successful, the function returns nothing.

## Key Design Decisions

### 1. prices as integer ticks

To represent prices, I converted any price inputs into a standardized tick format
in `parser.cpp`. All prices passed on to Book functions are integers, to prevent
bugs involving floats.

The following formats are valid price inputs:
```
20.5        // ticks: 2050
20.50       // ticks: 2050
0.5         // ticks: 50
0.05        // ticks: 5
20          // ticks: 2000
```

The following are NOT valid:
```
.5
20.
1.234
-2
```

My parser rejects price inputs with more than two decimal places instead of
rounding because rounding ultimately changes the trade's price.

### 2. data structures

`Book` has a few key structures to manage orders, all defined in `engine.hpp`.

#### `std::map<int, Limit> m_asks_tree;`
- `std::map` structure in order to continually update the order price levels
  so the lowest ones have the highest priority
- entries consist of `Limit` object that contains pointers to head and tail of
  a doubly linked `Order` list operating with first-in-first-out (head being
  highest priority and tail being lowest)

#### `std::map<int, Limit, std::greater<int>> m_bids_tree;`
- `std::map` with doubly linked list per level
- the best bid has the greatest price, so requires additional `std::greater`
  argument so `begin()` still returns the correct value

#### per-level doubly linked list
- each level's orders sit in the order in which they arrive. Each Order's prev
  and next order pointers allow any order to be unlinked in O(1) time

#### `std::unordered_map<int, Order*> m_orders_idx;`
- to keep track of orders currently in the book, I used `std::unordered_map`
  because I needed a structure to map an order ID directly to its order so
  `cancel` operations can unlink and delete orders in O(1)
- values contain pointers to the corresponding `Order` struct. This struct must
  live in the heap and I must manually allocate its memory with `new` because
  two structures point to it

#### `std::unordered_set<int> m_all_id;`
- tracks the ID of all orders that have gone through the book, regardless of
  whether they are currently in the book
- does not require order or any value, simply a list of IDs, so `std::unordered_set`
  was the best option for low time complexity

### 3. market orders method
I wrote a separate function to handle market orders so there is no meaningless
price parameter and so it is clear what each method does for anybody calling
them. Internally, the function uses the max / min int price depending on if the
market order is a bid or an ask. Anything leftover is not added to the book.

### 4. matching algorithm

A bid order requires working with the ask tree and to check that the incoming
price is greater than or equal to the best resting ask price for a match, while
an ask order works with the bid tree and checks if the incoming price is less
than or equal to the best resting bid price. Aside from these differences,
matching operates the same way for bids and asks, but since the trees holding
the resting orders are different data structures, I chose to use `template` for
both sides and `key_comp` for price comparisons to reduce repetition in code.

Similarly, adding resting orders to their respective trees follows the same logic
but works with different data structures so I used `template` for that function
as well.

### 5. validation and sequencing

The sequence of orders coming into the book is determined by when the engine
receives them rather than based on a timestamp assigned by the trader to 
prevent unfair time manipulation in a real-world use case. My engine does not
use the timestamp, but still assigns an integer value indicating time priority
for every order for bookkeeping.

To simulate real-world order books, price, volume, and order ID must be 
integers greater than 0 to be valid. To be valid, an order ID must also be unique
from the entire set of orders that have been processed through the book, which 
includes market orders that were never rested. As a result, I added
`std::unordered_set<int> m_all_id` into `Book`.

All validation is done before an order is added to the book so rejected orders
do not use up order IDs.

### 6. code structure

Main processes are separated into `engine.cpp`, `parser.cpp`, and `utils.cpp`.

`engine.hpp` declares the `Book` class, which contains all adding and matching
logic, and defines all supporting structs. `engine.cpp` implements the class.
It is the core algorithm behind the order book. The only public parts of this
class are the commands that the participant can send and a few read-only queries.
All data structures and helper functions are private, so the book can only be
changed through the three commands: adding limit order, adding market order, or
cancelling order.

The parser allows the program to take inputs through .txt files. It ensures that
the line is in a valid format, based on the intended command, and ensures all
arguments are valid as well (e.g. volume contains only numbers). If all checks
pass, the parser packs all parameters into a struct corresponding to the intended
function, all of which fall under `Input` using `std::variant`.

`main.cpp` and `benchmark.cpp` require the same helper function for translating structs
defined in `parser` into parameters to pass through the correct `Book` method.
To prevent repetitive code, I wrote this helper function in `utils.cpp`.


## Complexity

Let M = the number of price levels on one side and F = number of fills an
order causes.

| Operation | Time | Notes |
| --------- | ---- | ----- |
| add limit order (no match) | O(log M) | Must find or create the price level in `std::map`, appending to the list and updating index are O(1) | 
| add limit order (match) | O(F + log M) | Each fill requires modifying linked list and erasing from the index, which is O(1). If there exists leftover volume that makes a resting order, also requires O(log M) |
| market order | O(F) | Same steps as matching limit order but market order never rests |
| cancel | O(1) average | O(1) for index lookup and unlinking, in case where an emptied price level is erased, takes an additional O(log M) |
| best bid / ask | O(1) | uses `begin()` from `std::map` |

## Testing

### 1. GoogleTest
While building this project, I also wrote corresponding tests and ran them using
GoogleTest.

Because `engine.cpp` and `parser.cpp` handle separate tasks, I wrote the tests
for them in two separate files.

`test_book.cpp` includes tests for the engine in these categories:
- rest
- cancel
- match
- market order

`test_parser.cpp` includes tests for the parser in these categories:
- parse price
- parse tag
- parse line

### 2. AddressSanitizer and macOS leaks
After passing all written tests, I used `AddressSanitizer` to check memory
access.

To run, uncomment the following lines in `CMakeLists.txt`:
```bash
target_compile_options(tests PRIVATE -fsanitize=address -g)
target_link_options(tests PRIVATE -fsanitize=address)
```

Then, rebuild the program and run the tests:
```bash
rm -rf build
cmake -S . -B build
cmake --build build
./build/tests
```

To check for memory leaks, I used the macOS tool `leaks`.

To run, build without `AddressSanitizer`:
```bash
cmake --build build
leaks --atExit -- ./build/tests
```

### 3. results

All tests pass cleanly under AddressSanitizer and `leaks` reports zero leaks.

## Benchmark

### 1. method

To benchmark the speed of my engine, I randomly generated one million commands
using `std::mt19937` seeded with 420 and the following distributions for
specific parameters, in an attempt to best reflect distribution of order types,
prices, and volumes in the real world:
- `std::discrete_distribution` with 50:3:47 (limit:market:cancel) for the type
  of order, and 1:1 (ask:bid) for the side choice for limit and market orders
- `std::normal_distribution` for the bid and ask prices, clustered around $60.00
  so matches can occur; bids are 5 ticks below and asks are 5 ticks above, both
  have standard deviation 20
- `std::uniform_int_distribution` to choose random volumes from 1 to 100 and
  to choose a random cancel order candidate

`benchmark.cpp` first creates a list of valid commands, using a shadow book to
ensure all cancel IDs are in the book at the time of canceling. Then, it uses
`std::chrono::steady_clock` to time the speed of running all the commands
through the engine, for both total throughput and per-command latency metrics.

### 2. results

|   | Default Build | Release |
| - | ------------- | ------- |
| orders | 1'000'000 | 1'000'000 |
| time (s) | 0.518782 | 0.0635026 |
| throughput (orders/s) | 1.92759e+06 | 1.57474e+07 |
| p50 (ns) | 417 | 42 |
| p99 (ns) | 1083 | 125 |

As shown by the benchmark results, the release version had an 8x speedup. The
Release build latencies are exactly 1 and 3 ticks of the Apple Silicon timer,
so they seem to be limited by timer resolution.

## Limitations and Future Work

### 1. limitations
- every resting order is created with `new` and freed with `delete`, harming
  performance by adding allocator overhead and scattering orders across memory
- `std::map` makes finding a price level O(log M) and its tree nodes are also
  scattered in memory
- the engine manages one book and processes commands sequentially
- the benchmark data was randomly generated to simulate real orders, but the
  results may differ compared to real markets
- per-command latencies include the cost of reading the clock and are limited
  by the timer resolution on Apple Silicon, so the reported latencies are
  upper bounds
  overestimations
- the order types are limited to the most basic add limit order, add market
  order, and cancel order

### 2. future work
- memory pool for orders for better memory management
- array-based price levels for O(1) access
- implement more order types
- test on real exchange data

## Repo Structure
```
order-book/
├── include/
│   ├── engine.hpp
│   ├── parser.hpp
│   ├── types.hpp
│   └── utils.hpp
├── src/
│   ├── engine.cpp
│   ├── main.cpp
│   ├── parser.cpp
│   └── utils.cpp
├── tests/
│   ├── test_book.cpp
│   └── test_parser.cpp
├── data/
│   └── sample_orders.txt
├── bench/
│   └── benchmark.cpp
├── CMakeLists.txt
└── README.md
```
