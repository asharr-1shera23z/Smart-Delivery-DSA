# Progress log (development evidence)

- Proposal agreed: Project 3, three modules (Ashar routing, Rubina
  packages, Aleena vehicles/simulation), console C++17, text datasets.
- Base structures built and tested: graph + Dijkstra, hash table,
  max-heap, linked route list, queues, stack.
- Simulator integrated: minute clock, events, dispatch rules, movement,
  constraint checks after every event.
- Dynamic scenarios added: NEW, PRIORITY, CANCEL, VDOWN/VUP, BLOCK,
  OPEN, TRAFFIC, plus the mandatory combined scenario (option 6).
- Baseline FIFO strategy added on the same simulator for comparison;
  small / medium / large datasets generated with a fixed seed.
- Simplified final version: same requirements and member division,
  shorter and more basic logic (one Dispatcher with a smart/baseline
  switch instead of separate strategy classes, first-feasible swap,
  shared depot-return logic). All 26 tests pass; scenario P9 at minute 24.
- Further simplified: fixed-size arrays instead of grow/delete code,
  two-step stop ordering, lowest-key swap, small handler per event type,
  general files (Types/main/Simulator/tests) shared with owner-marked
  functions inside, smaller round-number datasets (10 / 50 / 250).

Add one dated line per work session from here, with the member's name.
