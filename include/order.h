#pragma once

#include "side.h"
#include <cstdint>

struct Order{
    uint64_t order_id;
    uint64_t price;        //price is stored in paise
    uint64_t quantity;
    uint64_t timestamp;
    Side side;
};