# n231: Sparse reconnection benchmark

Benchmark for an integer single-cycle solver on 20 finite weighted graphs.
Fixed edges represent paths whose internal order must not change.
Marked edges are a separately sampled set of long-range reconnection
options. Four independent modes cover zero, one, two, and three or more
marked edges; each mode uses degree constraints followed by connectivity
cuts. Neutral vertex potentials are included in the integer weights;
degree-feasible solutions have a common offset.

The checked-in instances are relabelled projections, with no vertex
coordinates, original labels, path lengths, or inverse maps. The public
key seals candidate edge selections to their owner for a separate final
check. Run the exact small-instance controls with
`python n231/control.py`; a packaged instance can be unpacked with
`cat n231/d00.*.txt | base64 -d | gzip -d > input.bin`, then benchmarked
with `python n231/check.py input.bin 3 30 n231/replay-public.pem`.

Reported infeasibility is scoped to an individual finite instance and
solver run; a time limit is not a negative result. Do not treat solver
output as a proof for a larger input.
