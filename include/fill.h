#pragma once

#include <cstdint>

struct Fill{
    uint64_t timestamp;
    uint64_t buy_order_id;
    uint64_t sell_order_id;
    uint64_t price;
    uint64_t quantity;
};