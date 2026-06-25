#!/usr/bin/env python3

"""
Author: Harold Gao
"""

from sys import argv 


class LRUCache:
    
    def __init__(self, sz):
        assert sz > 0
        self.sz = sz
        self.cache = dict()
    
    def access(self, item):
        """
        returns true if hit, false if miss.
        """
        # cache hit
        if item in self.cache:
            del self.cache[item]
            self.cache[item] = None 
            return True
        
        # miss
        if len(self.cache) < self.sz:
            self.cache[item] = None
        else:
            # evict least-recently used element
            first = next(iter(self.cache))
            self.cache.pop(first)
            self.cache[item] = None
        return False

def read_fsids(path):
    with open(path, "r") as file:
        contents = file.read()

    return [int(x.strip()) for x in contents.split(",") if x.strip()]


def getColdMisses(fsidSequence):
    nums = set()
    for fsid in fsidSequence:
        nums.add(fsid)
    return len(nums)


def simulate(sz, fsidSequence):
    c = LRUCache(sz)
    hits = 0
    misses = 0
    for fsid in fsidSequence:
        if c.access(fsid):
            hits += 1
        else:
            misses += 1
    return hits, misses 



def main():
    path = "./fsidSequence.out" if len(argv) <= 1 else argv[1] + "/fsidSequence.out"
    fsidSequence = read_fsids(path)
    fsidSize = len(fsidSequence)
    coldMisses = getColdMisses(fsidSequence)
    bestHitRate = (1 - coldMisses / fsidSize) * 100

    print(f"Total number of stalled false secret accesses: {fsidSize}")
    print(f"Number of cold misses: {coldMisses}")
    print(f"Best theoretical cache hit rate: {bestHitRate:.2f}%")

    sizes = [1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768]

    print("-- LRU Cache Simulation --")
    for sz in sizes:
        hits, misses = simulate(sz, fsidSequence)
        hitRate = (1 - misses / fsidSize) * 100
        distanceFromTheoreticalMaximum = bestHitRate - hitRate 
        print(f"cache size = {sz}: {hits} hits, {misses} misses, hit rate = {hitRate:.2f}%, distance from theoretical max = {distanceFromTheoreticalMaximum:.2f}%")



    # simulate(128, fsidSequence)

if __name__ == "__main__":
    main()