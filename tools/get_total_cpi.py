#!/usr/bin/env python3

"""
This script prints the total CPI to stdout. 
"""

import cpistack
import sys
from sys import argv

def usage():
    print("usage: $SNIPER_ROOT/tools/get_total_cpi.py <results-directory>")


def get_cpi(resultsdir):
    results = cpistack.cpistack_compute(jobid=0, resultsdir=resultsdir, partial=["roi-begin", "roi-end"])
    cpi_results = results.get_data('cpi')
    total_cpi = 0
    for label in results.labels:
        total_cpi += cpi_results[0][label]
    return total_cpi

def main():
    argc = len(argv) 
    if argc < 2:
        usage()
        return 1
    directory = argv[1]
    cpi = get_cpi(directory)
    print(cpi, end="")
    return 0

if __name__ == "__main__":
    exit_code = main()
    sys.exit(exit_code)
