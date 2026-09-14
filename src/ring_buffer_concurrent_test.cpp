#include <cstddef>
#include <iostream>
#include <thread>
#include <atomic>
#include "spsc_ring_buffer.h"

int main(){
    SPSCRingBuffer<size_t, 1024> buffer;
    constexpr size_t NUM_Messages = 10'000'000; //10million iterations
    std::atomic<bool> flag = false;

    std::thread p([&](){
        size_t var = 0, i = NUM_Messages;
        while(i--){
            while(!buffer.tryPush(var));
            var++;
        }        
    });

    std::thread c([&](){
        size_t var = 0, nxt = 0, i = NUM_Messages;
        while(i--){
            while(!buffer.tryPop(&var));
            if(var != nxt)  flag.store(true);
            nxt++;
        }
    });

    p.join();
    c.join();

    if(flag.load() == true) std::cout<<"Error: Concurrency test failed. Numbers might be lost/corrrupted.\n";
    else std::cout<<"Success: Concurrency test passed.\n";

    return 0;
}