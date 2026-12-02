#pragma once

#include <array>
#include <atomic>
#include <cstddef>

template <typename T, size_t Capacity>
class SPSCRingBuffer{
    static_assert((Capacity & (Capacity-1)) == 0, "Capacity should be a power of 2.");
    private:
        alignas(64) std::atomic<size_t> write_index_{0};
        alignas(64) std::atomic<size_t> read_index_{0};
        std::array<T, Capacity> buffer_;

        static bool isEmpty(size_t writeIndex, size_t readIndex){
            return readIndex == writeIndex;
        }

        static bool isFull(size_t writeIndex, size_t readIndex){
            return writeIndex-readIndex == Capacity;
        }
    
    public:
        bool tryPush(const T& txt){ //const T& - special exception in c++ that has this dual-binding property
            size_t readIndex = read_index_.load(std::memory_order_acquire);
            size_t writeIndex = write_index_.load(std::memory_order_relaxed);

            if(isFull(writeIndex, readIndex))   return false;
            size_t index = writeIndex & (Capacity-1);
            buffer_[index] = txt;
            write_index_.store(writeIndex+1, std::memory_order_release);
            return true;
        }

        bool tryPop(T* item){
            size_t readIndex = read_index_.load(std::memory_order_relaxed);
            size_t writeIndex = write_index_.load(std::memory_order_acquire);

            if(isEmpty(writeIndex, readIndex))  return false;
            size_t index = readIndex & (Capacity-1);
            *item = buffer_[index];
            read_index_.store(readIndex+1, std::memory_order_release);
            return true;
        }
};