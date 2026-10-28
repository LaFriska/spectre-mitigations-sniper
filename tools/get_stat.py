#!/usr/bin/env python3

"""
This script retrieves a single stat from a given directory. 
We get the stat from core 0 since all STTHint experiments are
single-core experiments, TODO: generalise to multiple cores,
although this is not necessary for this research project.
"""

import sniper_lib as sniper
import sys
from sys import argv

def usage():
    print("usage: $SNIPER_ROOT/tools/get_stat.py <results-directory> <stat name>")


def main():
    argc = len(argv) 
    if argc < 3:
        usage()
        return 1
    directory = argv[1]
    stat_name = argv[2]
    results = sniper.get_results(jobid=0, resultsdir=directory, partial=["roi-begin", "roi-end"])
    stats = results["results"]
    
    try:
        stat = stats[stat_name][0]
        print(str(stat), end="")
    except KeyError as e:
        print(f"error: stat named \'{stat_name}\' not found")
        return 1

if __name__ == "__main__":
    exit_code = main()
    sys.exit(exit_code)
