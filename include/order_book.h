#pragma once

#include "fill.h"
#include "order.h"
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <map>
#include <vector>
#include <functional>

struct Node{
  uint64_t order_id;
  Node* prev = nullptr;
  Node* next = nullptr;

  Node(uint64_t id) : order_id(id), prev(nullptr), next(nullptr) {}
};

struct PriceLevel{
  Node* head = nullptr;
  Node* tail = nullptr;
};

struct OrderEntry{
  Order order;
  std::unique_ptr<Node> node;
};

class OrderBook{
    std::unordered_map<uint64_t, OrderEntry> master_map;
    std::map<uint64_t, PriceLevel, std::greater<uint64_t>> buy_map;
    std::map<uint64_t, PriceLevel> ask_map;
    std::vector<Fill> fills;

    uint64_t counter=0;

    void matchOrder();
    void removeOrder(uint64_t order_id);

  public:
    uint64_t addOrder(uint64_t price, uint64_t quantity, Side type);
    bool cancelOrder(uint64_t order_id);
    const std::vector<Fill>& getFills() const;
    bool hasOrder(uint64_t order_id)  const;
};