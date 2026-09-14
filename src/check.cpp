#include <iostream>
#include "order.h"    // wherever your real Order struct lives
#include "side.h"

int main() {
    std::cout << "sizeof(Side): "  << sizeof(Side)  << " bytes\n";
    std::cout << "sizeof(Order): " << sizeof(Order) << " bytes\n";
    std::cout << "alignof(Order): " << alignof(Order) << " bytes\n";
    return 0;
}