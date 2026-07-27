#!/usr/bin/env python3

import getopt, sys,  sniper_lib

"""
Calculates the hit rate of the false secret address buffer
TODO: redundant, use get_stat.py instead.
"""

def usage():
    print("Usage: $SNIPER_ROOT/tools/fsab-hit-rate -d <results-directory>")

def main():
    try:
        opts, args = getopt.getopt(sys.argv[1:], "d:")
    except getopt.GetoptError as error:
        print(error, file=sys.stderr)
        usage()
        return 1

    resdir = None
    for o, arg in opts:
        if o == "-d":
            resdir = arg

    if resdir is None or args:
        usage()
        return 1

    results = sniper_lib.get_results(
        jobid=0,
        resultsdir=resdir,
        partial=["roi-begin", "roi-end"],
    )

    stats = results["results"]

    try:
        hits = stats["rob_timer.fsabHits"][0]
        misses = stats["rob_timer.fsabMisses"][0]
    except KeyError as error:
        print(f"error: fsab stats not found", file=sys.stderr)
        return 1

    total = hits + misses
    hit_rate = (hits / total) if total > 0 else 0.0

    print(f"FSAB hits: {hits}")
    print(f"FSAB misses: {misses}")
    print(f"FSAB hit rate: {hit_rate:.2%}")

    return 0

if __name__ == "__main__":
    sys.exit(main())
