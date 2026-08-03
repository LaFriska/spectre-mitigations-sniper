## Meeting Conclusion

I should take a step back from my optimisation and look at STT itself first, before we can optimise it.

1. Look deeper, why does STT perform so badly over GAPBS benchmarks?
2. Will it perform well over parsec? Maybe if it gives us similar performance degradation to GAP benchmarks there may be a discrepancy? If so, fix it.
3. Use larger graphs, 2^16 nodes does not fully saturate the memory system.
4. Look closer at the configurations I'm using... What's the effect of using hardware prefetch? Do I get a similar degradation?
5. How can we do better? Are there any performance metrics we can use? Maybe it can be related to MLP stacks?
6. What about a full STT implementation that covers all side-channels? How is that different to only caring about explicit loads?
    - Maybe this will give us performance metrics we can use? Find the effect of each type of stalled transmitters, and how that might relate to the benchmarks I'm using.
7. Maybe analyse the author's performance claims of STT, some CPI bars are higher than others in both parsec and SPEC workloads, why?
8. How can we further modify MLP stack to be more insightful in this case? Do we care that much about prefetching?
