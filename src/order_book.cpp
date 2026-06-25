#include "order_book.h"
#include "fill.h"
#include "order.h"
#include <chrono>
#include <cstdint>

void OrderBook::matchOrder(){
    while(!buy_map.empty() && !ask_map.empty() && buy_map.begin()->first >= ask_map.begin()->first){
        PriceLevel& buy_level = buy_map.begin()->second;
        PriceLevel& ask_level = ask_map.begin()->second;

        uint64_t buy_id = buy_level.head->order_id;
        uint64_t ask_id = ask_level.head->order_id;

        uint64_t buy_timestamp = master_map[buy_id].order.timestamp;
        uint64_t buy_quantity = master_map[buy_id].order.quantity;
        uint64_t buy_price = master_map[buy_id].order.price;
        uint64_t ask_timestamp = master_map[ask_id].order.timestamp;
        uint64_t ask_quantity = master_map[ask_id].order.quantity;
        uint64_t ask_price = master_map[ask_id].order.price;

        uint64_t timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        uint64_t price = buy_timestamp < ask_timestamp ? buy_price : ask_price;
        uint64_t quantity = buy_quantity < ask_quantity ? buy_quantity : ask_quantity;
        Fill new_fill{timestamp, buy_id, ask_id, price, quantity};

        fills.push_back(new_fill);
        master_map[buy_id].order.quantity -= quantity;
        master_map[ask_id].order.quantity -= quantity;

        if(buy_quantity == quantity) removeOrder(buy_id);
        if(ask_quantity == quantity)    removeOrder(ask_id);
    }
    return;
}

void OrderBook::removeOrder(uint64_t order_id){
    Node* prev_node = master_map[order_id].node->prev;
    Node* next_node = master_map[order_id].node->next;

    Side side = master_map[order_id].order.side;
    uint64_t price = master_map[order_id].order.price;

    PriceLevel& level = (side == Side::BUY) ? buy_map[price] : ask_map[price];
    if(!prev_node && next_node){    //first
        next_node->prev = nullptr;
        level.head = next_node;
    }else if(prev_node && !next_node){ //last
        prev_node->next = nullptr;
        level.tail = prev_node;
    }else if (!prev_node && !next_node){ //only one
        if(side == Side::BUY)   buy_map.erase(price);
        else    ask_map.erase(price);
    }else{ //middle
        prev_node->next = next_node;
        next_node->prev = prev_node;
    }

    deallocateNode(master_map[order_id].node);
    master_map.erase(order_id);
    return;
}

uint64_t OrderBook::addOrder(uint64_t price, uint64_t quantity, Side side){
    Order new_order;
    uint64_t id = ++counter;
    new_order.order_id = id;
    new_order.price = price;
    new_order.quantity = quantity;
    new_order.timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    new_order.side = side;

    OrderEntry entry;
    entry.order = std::move(new_order);
    Node* raw_ptr = allocateNode(id);
    if(!raw_ptr){
        return 0;  //node_pool full failed creating of Order
    }
    entry.node = raw_ptr;

    master_map[id] = std::move(entry);
    
    PriceLevel& level = (side == Side::BUY) ? buy_map[price] : ask_map[price];
    if(level.head == nullptr){
        level.head = raw_ptr;
        level.tail = raw_ptr;
    }else{
        level.tail->next = raw_ptr;
        raw_ptr->prev = level.tail;
        level.tail = raw_ptr;
    }

    matchOrder();

    return id;
}

bool OrderBook::cancelOrder(uint64_t order_id){
    if(master_map.find(order_id) != master_map.end()){
        removeOrder(order_id);
        return true;
    }else   return false;
}

const std::vector<Fill>& OrderBook::getFills() const{
    return fills;
}

bool OrderBook::hasOrder(uint64_t order_id) const{
    return master_map.find(order_id)!=master_map.end();
}

Node* OrderBook::allocateNode(uint64_t order_id){
    if(free_list.empty())   return nullptr;

    uint32_t index = free_list.top();
    free_list.pop();
    node_pool[index].order_id = order_id;
    return &node_pool[index];
}

void OrderBook::deallocateNode(Node* ptr){
    uint32_t index = ptr - &node_pool[0];
    free_list.push(index);
    ptr->next = nullptr;
    ptr->prev = nullptr;
    ptr->order_id = 0;
}

OrderBook::OrderBook() : node_pool(POOL_SIZE){
    int i = POOL_SIZE;
    while(i--){
        free_list.push(i);    //0-based indexing
    }
}