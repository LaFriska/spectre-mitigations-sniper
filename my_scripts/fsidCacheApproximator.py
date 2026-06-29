#!/usr/bin/env python3

"""
Author: Harold Gao
"""

from sys import argv 
import numpy as np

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


class RoundRobinCache:
    def __init__(self, sz):
        assert sz > 0
        self.sz = sz
        self.cache = dict()          # item -> index in self.entries
        self.entries = [None] * sz   # fixed-size storage
        self.next = 0                # next slot to evict/insert into

    def access(self, item):

        if item in self.cache:
            return True
        
        if len(self.cache) == self.sz:
            v = self.entries[self.next]
            del self.cache[v]

        self.entries[self.next] = item
        self.cache[item] = self.next
        self.next = (self.next + 1) % self.sz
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


def simulateLRU(sz, fsidSequence, bestHitRate, fsidSize):
    c = LRUCache(sz)
    hits = 0
    misses = 0
    for fsid in fsidSequence:
        if c.access(fsid):
            hits += 1
        else:
            misses += 1
    hitRate = (1 - misses / fsidSize) * 100
    distanceFromTheoreticalMaximum = bestHitRate - hitRate 
    print(f"    LRU: {hits} hits, {misses} misses, hit rate = {hitRate:.2f}%, distance from theoretical max = {distanceFromTheoreticalMaximum:.2f}%")
    return hitRate


def simulateRoundRobin(sz, fsidSequence, bestHitRate, fsidSize):
    c = RoundRobinCache(sz)
    hits = 0
    misses = 0
    for fsid in fsidSequence:
        if c.access(fsid):
            hits += 1
        else:
            misses += 1
    hitRate = (1 - misses / fsidSize) * 100
    distanceFromTheoreticalMaximum = bestHitRate - hitRate 
    print(f"    Round Robin: {hits} hits, {misses} misses, hit rate = {hitRate:.2f}%, distance from theoretical max = {distanceFromTheoreticalMaximum:.2f}%")
    return hitRate


def simall(path):
    fsidSequence = read_fsids(path)
    fsidSize = len(fsidSequence)
    coldMisses = getColdMisses(fsidSequence)
    bestHitRate = (1 - coldMisses / fsidSize) * 100

    print(f"Total number of stalled false secret accesses: {fsidSize}")
    print(f"Number of cold misses: {coldMisses}")
    print(f"Best theoretical cache hit rate: {bestHitRate:.2f}%")

    sizes = [1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768]
    roundRobinHitRates = []
    diffs = []

    print("\n-- Cache Simulation --\n")
    for sz in sizes:
        print(f"Setting cache size to {sz}:")
        hrLRU = simulateLRU(sz, fsidSequence, bestHitRate, fsidSize)
        hrRR = simulateRoundRobin(sz, fsidSequence, bestHitRate, fsidSize)
        roundRobinHitRates.append(hrRR)
        diff = hrLRU - hrRR 
        print(f"Difference in LRU and RR hit rates: {diff:.2f}%")
        diffs.append(diff)
        print("\n")

    meanDiff = np.mean(diffs)
    print(f"Average difference in LRU and RR hit rates: {meanDiff:.2f}")
    
    # returns the theoretical maximum and round robin hit rates.
    return bestHitRate, roundRobinHitRates 

    

def main():
    path = "./fsidSequence.out" if len(argv) <= 1 else argv[1] + "/fsidSequence.out"
    simall(path)
    # simulate(128, fsidSequence)

if __name__ == "__main__":
    main()
