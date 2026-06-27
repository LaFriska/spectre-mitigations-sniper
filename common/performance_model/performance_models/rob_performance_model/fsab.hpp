/*
Represents the FSAB used to optimise speculative taint tracking.
This class models a simple round-robin cache. FSAB stands for 
false secret address buffer.
*/

#ifndef FSAB_H
#define FSAB_H

#include <vector>
#include <list>
#include <fixed_types.h>
#include <unordered_map>
#include <iostream>
#include <cassert>

class FSABuffer {
    private:
        std::vector<UInt64> cache;
        std::unordered_map<UInt64, uint64_t> addressToIndex;
        std::list<uint64_t> freeIndices;
        uint64_t nextEvict;
        // uint64_t ins;
        const uint64_t capacity;
    public:
        FSABuffer(uint64_t c)
        : cache(c)
        , nextEvict(0)
        // , ins(0)
        , capacity(c)
        {
            for(uint64_t i = 0; i < capacity; i++)
                freeIndices.push_back(i);
        }

        /*
        * Called when a store becomes visible, evict the cache entry holding
        * the address. Returns whether the address was held here in the first place.
        */
        bool invalidate(UInt64 address){
            // std::cout << "invalidate" << std::endl;
            if(!addressToIndex.contains(address)) return false;
            uint64_t i = addressToIndex[address];
            addressToIndex.erase(address);
            auto it = freeIndices.begin();
            while (it != freeIndices.end() && *it < i) {
                ++it;
            }
            freeIndices.insert(it, i);
            return true;
        }
        
        /**
        Without changing cache state, makes an access and return wheter 
        a hit or a miss. True means hit, false means miss.
        */
        bool access(UInt64 address){
            // std::cout << "access" << std::endl;
            return addressToIndex.contains(address);
        }

        /**
        Updates cache to contain address.
        */
        void insert(UInt64 address){
            // std::cout << "insert: " << ins++ << std::endl;
            // assert(!addressToIndex.contains(address));
            if(addressToIndex.contains(address)) return;
            if(!freeIndices.empty()){
                uint64_t i = freeIndices.front();
                cache[i] = address;
                addressToIndex[address] = i;
                freeIndices.pop_front();
                return;
            }

            //need to evict
            UInt64 victim = cache[nextEvict];
            addressToIndex.erase(victim);
            addressToIndex[address] = nextEvict;
            cache[nextEvict] = address; 
            nextEvict = (nextEvict + 1) % capacity;
        }


        ~FSABuffer(){}
};

#endif 