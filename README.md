# Smart Delivery and Logistics Optimization System (Simplified Final)

CSC211 Data Structures Lab, Project 3. Console simulator in C++17.
One depot, several vehicles, packages with weight / priority / deadline,
a road graph with changing conditions, and two strategies compared on
identical inputs: **Proposed** (priority heap + grouping + swap) and
**Baseline** (FIFO + first-fit).

## Compile and run

Run these from this folder (the one containing `main.cpp` and `data/`):

```bash
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o delivery
./delivery
```

Windows PowerShell: same compile line with `-o delivery.exe`, then `.\delivery.exe`.

Tests:

```bash
g++ -std=c++17 -Wall -Wextra -O2 tests.cpp -o tests
./tests
```

## Menu

| Key | Action |
|---|---|
| 1 | Choose dataset: small (10), medium (50), large (250), scenario_cc, custom folder |
| 2 | Show map size, connectivity (BFS) and vehicles |
| 3 | Run Proposed strategy |
| 4 | Run Baseline (FIFO) strategy |
| 5 | Compare both strategies on the selected dataset |
| 6 | Mandatory combined scenario, both strategies with decision log |
| 7 | Add a manual event for the next runs, e.g. `5 BLOCK 2 3` |
| 8 | Search a package by id in the last single run |
| 9 | Compare small / medium / large |
| 0 | Exit |

Start with option **6** to see the mandatory scenario: road 2-3 blocks at
minute 5, urgent P9 arrives, P4 is bumped so P9 can travel, and P9 is
delivered at minute 24 (deadline 25). The baseline delivers it late.

## Files and owners

| File | Owner | What it does |
|---|---|---|
| `Types.h` | All | Package / Edge / Event structs and constants |
| `Graph.h` | Ashar (A) | Adjacency-list road graph, BFS connectivity |
| `Router.h` | Ashar (A) | Min-heap, Dijkstra, stack-based path building |
| `Metrics.h` | Ashar (A) | Travel, on-time %, utilisation, delays, replan time |
| `HashTable.h` | Rubina (B) | Package lookup by id, chaining |
| `PackagePQ.h` | Rubina (B) | Max-heap of pending packages |
| `Loader.h` | Rubina (B) | Reads the four data files, sorts events by time |
| `main.cpp` | Rubina (B) | Console menu, comparison, manual events, search |
| `RouteList.h` | Aleena (C) | Linked list of stops + queue of road nodes |
| `Vehicle.h` | Aleena (C) | Vehicle state and capacity check |
| `Dispatcher.h` | Aleena (C) | Scoring, assignment, stop order, swap, dispatch rules |
| `Simulator.h` | Aleena (C) | Clock, events, movement, constraint checks, report |
| `tests.cpp` | All | 26 checks: structures + whole system |
| `generate_data.py` | Rubina (B) | Regenerates small / medium / large datasets (fixed seed) |

## Input formats

Each dataset folder has four files:

```text
map.txt       NODES 10 / EDGES 12 / then "u v cost" per road (undirected)
vehicles.txt  V1 100                      (id, capacity kg)
packages.txt  P1 2 35 1 40 0              (id, dest, kg, priority, deadline, arrival)
events.txt    5 BLOCK 2 3
              5 NEW P9 3 20 3 25          (dest, kg, priority, deadline)
              15 PRIORITY P4 3
              25 TRAFFIC 4 5 12           (new cost of road 4-5)
              30 VDOWN V2   /   60 VUP V2
              35 CANCEL P7  /   40 OPEN 2 3
```

Priority: 1 normal, 2 high, 3 urgent. Node 0 is the only depot.
Invalid lines (duplicate id, unknown node, overweight package, bad
priority) are rejected with a printed reason and the run continues.

## Rules the program never breaks

H1 load never exceeds capacity · H2 a DOWN vehicle carries nothing ·
H3 no package is in two routes · H4 future driving never uses a blocked
road · H5 loading only at the depot. `verifyConstraints()` checks these
after every event. Deadlines are soft: late and undelivered packages are
reported with reasons, never hidden.
