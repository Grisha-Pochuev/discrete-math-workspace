# n225: sparse cycle reconstruction test

This benchmark exercises an integer edge-cost implementation of a single-cycle optimizer. It keeps a disjoint set of fixed paths and tests four disjoint bands for the number of selected marked edges: 0, 1, 2, and 3 or more. Marked edges come from generated multi-vertex block exchanges that extend a previous sparse candidate menu. Each strict pass tests a cutoff one unit below its starting solution. The diagnostic pass allows a small gap and requires a distinct solution.

The format contains local indices, integer costs, flags and fixed connections; it does not contain coordinates or a correspondence to source data. The exhaustive small-graph test compares selected costs and bands with all undirected cycles. Large-model solver statuses are numerical, not formal feasibility certificates.
