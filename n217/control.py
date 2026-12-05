"""Small exact regression; no production input or external access."""
from collections import Counter
from itertools import combinations, permutations
from random import Random
from solve import solve

def covers(n):
    sets = set()
    for p in permutations(range(n)):
        if any(i == j for i, j in enumerate(p)):
            continue
        unseen = set(range(n))
        components = []
        while unseen:
            i = min(unseen)
            vertices = []
            j = i
            while j in unseen:
                unseen.remove(j)
                vertices.append(j)
                j = p[j]
            es = tuple(sorted(tuple(sorted((k, p[k]))) for k in vertices))
            components.append(es)
        record = tuple(sorted(components))
        if record in sets:
            continue
        sets.add(record)
        yield record

def enumerate_best(data):
    n = data['n']
    ordinary = {tuple(e[:2]):e[2] for e in data['normal']}
    special = {tuple(e[:2]):(i,e[2]) for i,e in enumerate(data['special'])}
    best = [None]*4
    for ring_set in covers(n):
        if len(ring_set) > 3:
            continue
        counts = Counter(e for ring in ring_set for e in ring)
        special_choices = [e for e in counts if e in special]
        for marker in combinations(special_choices,4):
            if len({v for e in marker for v in e}) != 8:
                continue
            active = set(marker)
            if any(not (active & set(ring)) for ring in ring_set):
                continue
            cost = 0
            for edge, k in counts.items():
                m = edge in active
                if k-int(m)>1 or (k-int(m) and edge not in ordinary):
                    break
                cost += (ordinary[edge] if k-int(m) else 0) + (special[edge][1] if m else 0)
            else:
                level = min(3,sum(special[e][0]%2 for e in marker))
                best[level] = cost if best[level] is None else min(best[level],cost)
    return best

rng=Random(217)
pairs=list(combinations(range(8),2))
observed=set()
for k in range(7):
    normal = pairs if k<5 else [(0,1),(2,3),(4,5),(6,7)] + ([(1,2),(0,3)] if k==6 else [])
    marks = list(pairs if k<5 else [(0,1),(2,3),(4,5),(6,7)])
    rng.shuffle(marks)
    data = dict(n=8,base=[0,12,24,36,48,100,100][k],
        normal=[[*e,rng.randint(1,14)] for e in normal],
        special=[[*e,rng.randint(-6,13)] for e in marks])
    best=enumerate_best(data)
    for mode,cost in enumerate(best):
        got=solve(data,mode,12,detailed=True)
        allowed=cost is not None and cost<data['base']
        assert got['status']!='inconclusive',(k,mode,got)
        assert (got['status']=='candidate_found')==allowed,(k,mode,got,cost)
        observed.add(allowed)
        if allowed:
            assert got['objective']==cost and got['delta']==cost-data['base']
            assert 1<=len(got['component_sizes'])<=3 and sum(got['marked_per_component'])==4
assert observed == {False,True}
print("28 independent exact comparisons passed")
