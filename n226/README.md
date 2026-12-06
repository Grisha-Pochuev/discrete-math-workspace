# n226: cycle overlay and connector benchmark

This test joins several same-cost, independently validated cycles on a common vertex set. It preserves fixed path segments, allows the union of the supplied overlays, and adds a bounded menu of further connector edges. Twenty inputs vary the neighborhood radius and connector density. Each input checks four disjoint bands for the number of selected additional connectors: 0, 1, 2, and 3 or more.

The strict cutoff is one unit below the reference cycle cost. A separate bounded diagnostic seeks a distinct cycle near reference cost. The exhaustive small-graph test compares solver outcomes with every undirected cycle; large-model solver statuses are numerical, not formal infeasibility proofs.

The input format contains local indices, integer costs, flags and fixed connections. Neither the source data nor its vertex mapping is part of the test fixture.
