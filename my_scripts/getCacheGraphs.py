#!/usr/bin/env python3

from fsidCacheApproximator import simall
import matplotlib.pyplot as plt
from pathlib import Path

P = "./gapbs_results/fsids"

def plot_hitrates(benchmarks, thmrs, hitRatesAll, max_cache_size=32768):
    cache_sizes = []

    cache_size = 1
    while cache_size <= max_cache_size:
        cache_sizes.append(cache_size)
        cache_size = cache_size * 2

    plt.figure(figsize=(10, 6))

    for benchmark in benchmarks:
        hit_rates = hitRatesAll[benchmark]

        x_values = cache_sizes[:len(hit_rates)]
        y_values = hit_rates[:len(cache_sizes)]
        thmr = thmrs[benchmark]
        
        line, = plt.plot(x_values, y_values, marker="o", label=benchmark)
        col = line.get_color()
        plt.axhline(y=thmr, color=col, linestyle="--", linewidth=1)

    plt.xscale("log", base=2)

    plt.xticks(cache_sizes, [str(size) for size in cache_sizes])
    plt.yticks(range(0, 101, 10))

    plt.ylim(0, 100)

    plt.xlabel("Cache size (number of false secret addresses)")
    plt.ylabel("Hit rate (%)")
    plt.title("Simulated round robin cache hit rate over FSIDs")

    plt.legend()
    plt.grid(True)

    plt.tight_layout()
    plt.savefig("./my_scripts/approxHitRates.png")

def main():
    thmrs = {}
    benchmarks = [] 
    hitRatesAll = {}
    directory = Path(P)

    for subdir in directory.iterdir():
        if not subdir.is_dir():
            continue
        benchmarks.append(subdir.name)
        thmr, hitRates = simall(str(subdir) + "/fsidSequence.out")
        thmrs[subdir.name] = thmr
        hitRatesAll[subdir.name]  = hitRates;
    plot_hitrates(benchmarks, thmrs, hitRatesAll)
        
        

if __name__ == "__main__":
    main()
