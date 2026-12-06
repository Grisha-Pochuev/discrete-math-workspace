# n227: paired-window cycle repair benchmark

Twenty bounded cycle-repair instances test whether combining changes at separated path windows can improve on a reference threshold. The supplied parent cycle may be above the reference. Each instance keeps fixed path segments and changes only the candidate local connectors. Four modes count new links between separate optimized windows (0, 1, 2, and 3 or more). Several inputs are matched local-only controls without the additional partner windows.

Strict cutoff is one unit below the reference, not one unit below the supplied parent. If the strict model is infeasible, the diagnostic may return a distinct nearby cycle for analysis. Large solver outcomes are numerical statuses, not formal proofs. Small instances use exhaustive independent cycle enumeration as a regression check.

Fixtures contain local vertex indices, transformed integral costs, fixed connections, and flags. No source coordinate data or vertex mapping is distributed.
