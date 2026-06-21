#include "order_book.h"
#include <iostream>
int main(){
    OrderBook book;
    book.addOrder(150, 100, Side::SELL);
    book.addOrder(155, 200, Side::SELL);
    book.addOrder(160, 150, Side::SELL);

    book.addOrder(140, 100, Side::BUY);
    book.addOrder(135, 100, Side::BUY);

    book.addOrder(158, 300, Side::BUY);

    const auto& res = book.getFills();
    std::cout<<"timestamp           q    p   buy_id    sell_id\n";
    for(auto &f:res){
        std::cout<<f.timestamp<<" "<<f.quantity<<" "<<f.price<<"    "<<f.buy_order_id<<"        "<<f.sell_order_id<<"\n";
    }

    return 0;
}