u7869833@finch1:~/spectre-research/snipersim$ ./run-sniper --sde-arch=tgl -- /home/users/u7869833/spectre-research/parsec-benchmark/pkgs/apps/bodytrack/inst/amd64-linux.gcc/bin/bodytrack $TEMP/inputs/sequenceB_1/ 4 1 1000 5 0 1
[SNIPER] Start
[SNIPER] --------------------------------------------------------------------------------
[SNIPER] Sniper using SIFT/trace-driven frontend
[SNIPER] Running full application in DETAILED mode
[SNIPER] --------------------------------------------------------------------------------
[SNIPER] Enabling performance models
[SNIPER] Setting instrumentation mode to DETAILED
[RECORD-TRACE] Using the SDE frontend (sift/recorder)
PARSEC Benchmark Suite Version 3.0-beta-20150206
Threading with Posix Threads
Number of threads : 1
[TRACE:2] -- DONE --
Using dataset : /home/users/u7869833/spectre-research/parsec-benchmark/pkgs/apps/bodytrack/inputs/sequenceB_1/
1000 particles with 5 annealing layers

Processing frame 0
[TRACE:1] -- DONE --
[TRACE:0] -- DONE --
[SNIPER] Disabling performance models
[SNIPER] Leaving ROI after 10222.04 seconds
[SNIPER] Simulated 5928.2M instructions, 3115.7M cycles, 1.90 IPC
[SNIPER] Simulation Time 1.171
[SNIPER] Simulation speed 579.9 KIPS (579.9 KIPS / target core - 1724.3ns/instr)
[SNIPER] Setting instrumentation mode to FAST_FORWARD
[SNIPER] End
[SNIPER] Elapsed time: 10206.59 seconds

