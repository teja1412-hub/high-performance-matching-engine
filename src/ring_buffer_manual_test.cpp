#include "spsc_ring_buffer.h"
#include <iostream>

int main(){
    SPSCRingBuffer<int, 4> buffer;
    if(!buffer.tryPush(10)) std::cout<<"Error: tryPush(10)"<<"\n";
    else std::cout<<"Success: tryPush(10)"<<"\n";
    if(!buffer.tryPush(20)) std::cout<<"Error: tryPush(20)"<<"\n";
    else std::cout<<"Success: tryPush(20)"<<"\n";    
    if(!buffer.tryPush(30)) std::cout<<"Error: tryPush(30)"<<"\n";
    else std::cout<<"Success: tryPush(30)"<<"\n";

    int ans, *ptr = &ans;
    while(buffer.tryPop(ptr)) std::cout<<*ptr<<"\n";

    int cap = 4;
    while(cap--)    buffer.tryPush(50);
    if(buffer.tryPush(50)) std::cout<<"Error: trypush more than cap"<<"\n";
    else std::cout<<"Success: trypush more than cap"<<"\n";

    cap = 4;
    while(cap--)    buffer.tryPop(ptr);
    if(buffer.tryPop(ptr))  std::cout<<"Error: trypop for empty buffer"<<"\n";
    else std::cout<<"Success: trypop for empty buffer"<<"\n";

    return 0;
}