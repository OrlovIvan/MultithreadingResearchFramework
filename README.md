# MultithreadingResearchFramework
Multithreading library for testing and researching different approaches to high performance computing and multithreading

The main goal of the Framework is to let researchers and developers choose right multithreaded system architecture and approach that can work their tasks out the most efficient way. This goal is reachable by using the Lock and Lock-free queues with multiple workers using the following FIFO policies:
already implemented:
- Baseline FIFO (the ordinary FIFO)

not yet implemented:
- Priority FIFO (each task has a priority level that cannot be changed)
- Strict FIFO (tasks will be done strictly in predetermined order, not the order they were pushed to a queue)
- FIFO per worker (each worker (thread) has its own FIFO buffer)
- FIFO per worker with work stealing (each worker (thread) has its own FIFO buffer, but can steal work from other worker if free)
- AgingPrioritiesFIFO (once defined priorities for tasks can be increased based on the time a task waits in a queue)
- FairnessFIFO (starvation-free policy with balancing approach for each worker)

The framework may set different amount of threads and set threads affinity to CPU cores to test the chosen approach without context switching.

Profiling and benchmarking tools represent the results and can compare them with baseline FIFO to allow a developer to see the outcomes, advantages and disadvantages for different approaches and policies on different workloads. (Partly implemented)

# Participation in the project
If you are interested in the project and want to contribute, feel free to ask.
The only rule for this is: **No AI. Only human-made code**.
Let's create something great together!
