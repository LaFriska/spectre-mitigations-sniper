# STTHint Artefact

By Harold Gao, supervised by Dr. Shoaib Akram.

This repository extends [The Sniper Multi-Core Simulator](https://github.com/snipersim/snipersim) which provides hardware simulation for STTHint, my novel mechanism to accelerate Speculative Taint Tracking (Yu et al., 2019). This README describes instructions to reproduce my experiments. This repository is a fork of Sniper. Please read my [report](https://www.researchgate.net/publication/419955047_STTHint_Accelerating_Speculative_Taint_Tracking_by_Hinting_Safe_Memory_Objects_to_the_Hardware) which establishes the motivation, technical details and the experimental results of STTHint.

*Note*: The original Sniper README can be found [here](README-sniper.md).

## Requirements

This repository has been tested on the following operating systems:

- Linux Mint 22.1
- Ubuntu 24.04.4

It is expected that this project will also run smoothly on neighbouring Ubuntu/Mint versions, however it is unlikely that it will work outside of Linux. 

It is recommended to run experiments on a native processor with at least 24 cores, with at least 16 GB of RAM.

## Repository Structure

This repository is a direct fork from Sniper at commit `9ccff91`. It also wraps two benchmark sets:
- `./gapbs` holds a copy of the [GAP Benchmark Suite](https://github.com/sbeamer/gapbs). 
- `./parsec` holds a copy of the [PARSEC Benchmark](https://github.com/cirosantilli/parsec-benchmark).

The benchmark source code and configuration files have been modified to accomodate STTHint. This includes inserting `shint` and `sunhint` instructions (see `include/stthint.h`).

Most scripts used to run experiments are held in `./spectre-research-scripts`. Meanwhile, `./assets` contains some miscellaneous files, unneeded to reproduce experiments.

All of Sniper's backend performance model code is implemented in `common`. Most changes are in the ROB timer: `./common/performance_model/performance_models/rob_performance_model/rob_timer.cc`.

## Instructions

> **Warning**: all of the following operations, unless otherwise specified, should be executed in the repository root directory (directory holding this README). Running these operations elsewhere results in undefined behaviour. 

### 1. Setting up the Environment

First, source the `env.sh` file by running `. env.sh`. This defines important environment variables to run the experiments safely, and adds `spectre-research-scripts` to the environment path, so that scripts can be run directly. Then, we must resolve dependencies.

- First, install all Sniper dependencies. See [this page](https://snipersim.org/w/Getting_Started) for instructions. After this is done, run `make` to compile Sniper. This compilation is slow, parallelise across `n` core using the `-j n` flag.
- To run PARSEC benchmarks, all dependencies needed to run PARSEC apps need to be installed. There are many, so I have provided a script to do it all at once. Run `configure-parsec`, this may take a while. 
- Configuring GAP benchmarks is easier, `cd` into `./gapbs`, and simply run `make`. Again, it is recommended to parallelise compilation using `-j`.
- For plotting, please install [matplotlib](https://matplotlib.org/). 

### 2. Running Experiments

Usually, I run multiple Sniper experiments (around 20 processes) all at once, parallelised across multiple CPU cores. To do so, you may use the `run-all-benchmarks` script. Running `run-all-benchmarks -h` displays a set of flags to configure your experiment. 

Here is a quick command to test that Sniper and PARSEC is compiled correctly:

```
$ run-all-benchmarks --parsec --print --no-parallel -a 'ferret' -m 'STT' -i simmedium -f 1M:1M
```

The experiment should terminate with the following lines if successful.

```
[SNIPER] Setting instrumentation mode to FAST_FORWARD
[SNIPER] End
[SNIPER] Elapsed time: 9.49 seconds
```

Likewise, the following command tests that Sniper experiments work well over a GAP benchmark.

```
run-all-benchmarks --gap --print --no-parallel -k 'bfs' -m 'STTHint' -s 4
```

Depending on the configuration, experiments may take hours to complete. It is recommended to use `nohup` for long-running experiments. See `man nohup`.

To reproduce our experiments of STT over PARSEC:

**Note**: depending on how many cores you own, you may have to adjust the `-c` flag, which ensures two processes do not run on the same core to maximise performance.

```
$ run-all-benchmarks --parsec -a "bodytrack facesim ferret fluidanimate freqmine raytrace swaptions vips x264" -m "Baseline STT" -f 3B:3B
$ run-all-benchmarks --parsec -a blackscholes -m "Baseline STT" -c 50
```

Here, we run blackscholes separately because it is not long enough for our 3 billion instruction warmup and 3 billion instruction detailed simulation setting.

To reproduce our experiments of STT and STTHint over GAP workloads, run the following command.

```
$ run-all-benchmarks --gap -s 18 -m "Baseline STT STTHint"
```

We also provide a way to manage currently running benchmarks. Running `track-benchmarks` displays (and updates in real time) how many Sniper workloads are currently running on your computer. Note that this also counts Sniper experiments run by other users. `reap-all-benchmarks` attempts to kill any process named `sniper` or any process with the name identical to a GAP workload, or PARSEC app. 

#### Varying Sniper Configurations

One could change the Sniper configurations using the `-g` flag. For reference, the following is an example to run the same experiments used for varying the ROB:

```
run-all-benchmarks --gap -s 18 -m "Baseline STT STTHint" -c 10 \
  -g perf_model/core/interval_timer/window_size=32 \ 
  -g perf_model/core/interval_timer/dispatch_width=1 \
  -g perf_model/core/rob_timer/issue_contention=false
```

To vary the cache for example, we used the following command.

```
run-all-benchmarks --gap -s 18 -m "Baseline STT STTHint" -c 10 \
  -g perf_model/l1_dcache/cache_size=128 \
  -g perf_model/l2_dcache/cache_size=1024
```


### 3. Analysing Results

PARSEC and GAP results are saved in the `./parsec_results` directory and `./gapbs_results` directory respectively. Within these folders, the results for a single Sniper experiment is stored in the `m/w/` subdirectory, where `m` is the mitigation: either baseline (none), STT, or STTHint, and `w` is the workload name. For example, `./gapbs_results/STT/bfs/` contains results of running `bfs` over a simulated STT processor. Each individual experiment directory contains various files representing different aspects of the experiment.
- `sim.out` summarises the experiment.
- `sim.sqlite` is a database of all metrics such as cache hits, CPI for specific instructions, etc. 
- `accessor_blame.csv` and `transmitter_blame.csv` maps runtime instruction PC to blame portions.
- `stdout.log` contains the output printed to stdout. This file is only defined if you didn't pass `--print` into `run-all-benchmarks`. 

We provide many scripts to analyse the results. All of these scripts accept the `-h` flag to display its usage instruction.
- `deg` prints the performance degradation of either STT or STTHint compared to baseline. 
  - Example: `deg -d gapbs_results/ -s STTHint`.
- `gen-blame-stacks` generates all the blame stacks, and stores more detailed results in additional text files.
- `gen-cpi-plot` creates a plot comparing the CPI of each mitigation and workload.
- `gen-deg-plot` creates a histogram showing CPI overhead of either STT or STTHint compared to baseline.

Sniper tracks experimental results through *metrics*, which are stored in the `sim.sqlite` file. Sniper provides a way to list all metrics and their corresponding values for a successfully finished experiment in `./tools/`.

To test it, try running

```
./tools/dumpstats.py -d saved_results/report-results/gapbs_results/STTHint/bc/
```

I have also implemented a way to print a single metric given its name. The script lies in `./tools/get_stat.py`. For example, to see the total number of instructions executed:

```
./tools/get_stat.py saved_results/report-results/gapbs_results/STTHint/bc/ core.instructions
```

All results used for the report are held in `saved_results/report-results`. Other directories in `saved_results` are from earlier experiments, which may not reflect the final STTHint implementation, and may lack metrics. `report-results` also has results from running experiments by varying the caches, and OoO window. Scripts used to plot results from varying the cache and OoO window is in `assets/scripts`. 

## Code Documentation

This section documents code changes, including Sniper backend, introduced metrics, Sniper configurations etc.

### Backend Changes

Please refer to the comments above my code for specific documentation of introduced functions, variables, etc. Every file below is in the `./common/performance_model/performance_models/rob_performance_model/` directory.

Most backend changes were added in the ROB performance model, inside the ROB timer: 
- `rob_timer.cc` and `rob_timer.h`: the C++ implementation of the ROB timer.

To facilitate hinting, I also implemented the hint buffer and hint predictor in the following files.
- `hint_buffer.h` and `hint_buffer.cc`: C++ implementation of hint buffer.
- `hint_predictor.h`: interface for interacting with the hint predictor.
- `1bit_bimodal_hint_predictor.cc` and `1bit_bimodal_hint_predictor.h` a specific inheritance of `HintPredictor` class which uses history table where each entry is 1 bit. 

Some other changes include those to `common/system/simulator.cc`, to save instruction blame files to CSV files when the experiments terminate. Changes to other files in the Sniper backend are either making `shint` and `sunhint` instructions visible to the ROB timer, or exposing various ROB timer metrics to the simulator. 

### Additional Metrics

We provide additional metrics for our experiments (saved in `sim.sqlite` for each experiment).
- `rob_timer.totalTransmitterBlame`: total number of transmitter instructions that stalled at least 1 cycle. (**T** in the report Chapter 4)
- `rob_timer.totalAccessorBlame`: total number of accessor instructions which serves as a taint root for at least one transmitter that stalled for at least 1 cycle. (**A** in the report Chapter 4)
- `rob_timer.numCorrectHintPrediction`: number of instructions predicted correctly by the hint predictor.
- `rob_timer.numHintMisprediction`: number of instructions mispredicted by the hint predictor.
- `rob_timer.numSHints`: number of dynamic `shint` instructions executed.
- `rob_timer.numSunhints`: number of dynamic `sunhint` instructions executed.

### Configurations

The `./config` contains Sniper configurations used. I used Sniper's default `gainestown.cfg` and `rob.cfg` for my experiments. In addition, I added configurations used by the scripts to run STT and STTHint. 

-  `Baseline.cfg`: no Spectre mitigations enabled.
-  `STT.cfg`: runs STT which classify loads, branches, and various floating-point instructions as transmitters. (See report Chapter 6).
- `STTHint.cfg`: runs STTHint. 
- `DelayExecute.cfg`: trivially block loads from speculatively executing (simple but very inefficient Spectre mitigation).

Due to time constraints, I did not make hint predictor and hint buffer parameters configurable.

### Frontend

- `frontend/pin-frontend/pin_frontend.cc` was modified to detect `shint` and `sunhint` instructions (which are really just `nops` with a magic number for the purpose of Sniper simulations). I also fixed a bug in the this file that does not correctly identify Sniper's ROI regions.

### Scripts

The scripts in `spectre-research-scripts` are there for two reasons:
1. Running benchmarks
2. Analysing results.



## Acknowledgements

This project uses various open-source software, tools, and our ideas extend Spectre mitigations in academic literature.

### Generative AI

Although generative AI has been used throughout this project, I have been using it *responsibly*, which means AI generated outputs are manually checked, and verified to be correct. Note that most work presented here, including the entirity of Sniper backend changes are **not** AI-generated. AI has largely been used in tasks such as writing python scripts to plot data.

The following LLM tools have been used. Any LLM-assisted code has been appropriately cited.
- [Claude](https://claude.ai/)
- [Claude Code](https://claude.com/product/claude-code)
- [ChatGPT](https://chatgpt.com/)
- [GPT Codex](https://chatgpt.com/codex/)

### Open-Source Software

This project incorporates and modifies the following open-source software. We acknowledge and thank the authors of the following
works.

- [The Sniper Multi-Core Simulator](https://github.com/snipersim/snipersim), by Trevor E. Carlsen, Wim Heirman. Lieven Eeckhout, Ibrahim Hur, and subsequent contributors.  
- [img2pdf](https://github.com/myollie/img2pdf/blob/master/src/img2pdf.py), by Johannes 'josch' Schauer.
- [GAP Benchmark Suite](https://github.com/sbeamer/gapbs), by Scott Beamer, Krste Asanović, David Patterson along with subsequent contributors.
- [PARSEC Benchmark](https://github.com/cirosantilli/parsec-benchmark), by Princeton University and subsequent contributors.
- [matplotlib](https://matplotlib.org/), by John Hunter (1968–2012) and subsequent contributors.

### References

- Yu, J., Yan, M., Khyzha, A., Morrison, A., Torrellas, J. and Fletcher, C.W., 2019, October. Speculative taint tracking (stt) a comprehensive protection for speculatively accessed data. In Proceedings of the 52nd Annual IEEE/ACM International Symposium on Microarchitecture (pp. 954-968).
