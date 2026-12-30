#include "parser.hpp"

#include <string>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
  int string_int_helpr(const std::string &word) {
    for (size_t i = 0; i < word.size(); i++) {
      if (word[i] < '0' || word[i] > '9') {
        throw std::invalid_argument("invalid number");
      }
    }

    return std::stoi(word);
  }
}

Input parse_line(const std::string &line) {
  std::istringstream iss(line);
  std::vector<std::string> words;
  std::string w;
  while (iss >> w) {
    words.push_back(w);
  }

  if (words.empty()) {
    throw std::invalid_argument("empty arguments");
  }

  std::string type = words[0];
  if (type == "limit") {
    if (words.size() != 5u) {
      throw std::invalid_argument("incorrect number of arguments");
    }

    int order_id = string_int_helpr(words[1]);
    OrderTag tag = parse_tag(words[2]);
    int price = parse_price(words[3]);
    int order_vol = string_int_helpr(words[4]);

    return LimitOrder{order_id, tag, price, order_vol};
 
  } else if (type == "market") {
    if (words.size() != 4u) {
      throw std::invalid_argument("incorrect number of arguments");
    }

    int order_id = string_int_helpr(words[1]);
    OrderTag tag = parse_tag(words[2]);
    int order_vol = string_int_helpr(words[3]);

    return MarketOrder{order_id, tag, order_vol};

  } else if (type == "cancel") {
    if (words.size() != 2u) {
      throw std::invalid_argument("incorrect number of arguments");
    }

    int order_id = string_int_helpr(words[1]);

    return CancelOrder{order_id};

  } else {
    throw std::invalid_argument("invalid type");
  }

}

OrderTag parse_tag(const std::string &tag) {
  if (tag == "bid") {
    return OrderTag::BID;
  } else if (tag == "ask") {
    return OrderTag::ASK;
  } else {
    throw std::invalid_argument("invalid tag");
  }
}


int parse_price(const std::string &price) {
  try {
    size_t dec = price.find('.');
    if (dec == std::string::npos) {
      return string_int_helpr(price) * 100;
    }

    std::string before_dec = price.substr(0, dec);
    std::string after_dec = price.substr(dec + 1);

    if (before_dec.size() == 0u) {
      throw std::invalid_argument("error");
    }
    int before = string_int_helpr(before_dec);

    if (after_dec.size() == 0u || after_dec.size() > 2u) {
      throw std::invalid_argument("error");
    }

    int after = string_int_helpr(after_dec);

    if (after_dec.size() == 1u) {
      after *= 10;
    }

    return before * 100 + after;
  } catch (const std::invalid_argument &) {
    throw std::invalid_argument("invalid price format");
  }
}

