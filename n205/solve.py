import json
import sys
import time

import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp
from scipy.sparse import coo_matrix, csr_matrix, vstack


def solve(data, mode, seconds, detailed=False):
    n = int(data['n'])
    base = int(data['base'])
    normal = data['normal']
    extra = data['special']
    # The four cases are a disjoint partition of all pairs of marked columns.
    groups = range(len(extra)) if mode >= 2 else range(mode, len(extra), 2)
    if mode not in range(4):
        raise ValueError('bad mode')
    group = list(groups)
    edges = np.asarray(normal + [extra[k] for k in group], dtype=np.int64)
    nn = len(normal)
    m = len(edges)
    u, v, w = edges.T
    assert (u >= 0).all() and (u < v).all() and (v < n).all()
    cols = np.arange(m, dtype=np.int64)
    degree = coo_matrix((np.ones(2*m), (np.r_[u, v], np.r_[cols, cols])), shape=(n,m)).tocsr()
    marker = np.arange(nn,m, dtype=np.int64)
    links = degree[:, nn:]
    bound = base - 1
    rows = [degree, csr_matrix(w[None, :])]
    lo = [*np.full(n,2), -np.inf]
    hi = [*np.full(n,2), bound]
    def row(ix, val, low, high):
        rows.append(csr_matrix((val, (np.zeros(len(ix), dtype=np.int64), ix)), shape=(1,m)))
        lo.append(low)
        hi.append(high)

    rows.append(csr_matrix((links.data, links.indices+nn, links.indptr), shape=(n,m)))
    lo.extend([-np.inf]*n)
    hi.extend([1]*n)
    if mode < 2:
        row(marker, np.ones(len(group)), 2, 2)
    else:
        sg = np.asarray(group, dtype=np.int64)
        for k in (0,1):
            ids = marker[sg%2==k]
            row(ids, np.ones(len(ids)), 1, 1)
        coeff = sg * np.where(sg%2==0, -1, 1)
        row(marker, coeff, 1 if mode == 2 else -np.inf, np.inf if mode == 2 else -1)

    start = time.monotonic()
    cuts = set()
    for iteration in range(1,151):
        remaining = seconds - (time.monotonic()-start)
        if remaining <= .05:
            break
        result = milp(w, integrality=np.ones(m, dtype=np.int8), bounds=Bounds(0,1),
                      constraints=LinearConstraint(vstack(rows, format='csr'), lo, hi),
                      options={'time_limit':remaining,'mip_rel_gap':0.})
        if result.status == 2:
            return dict(status='infeasible_numeric',cuts=len(cuts),iterations=iteration)
        if result.x is None:
            return dict(status='inconclusive',cuts=len(cuts),iterations=iteration)
        x = result.x
        selected = np.flatnonzero(x>.5)
        if np.max(np.abs(x-np.rint(x)))>1e-5:
            return dict(status='inconclusive',cuts=len(cuts),iterations=iteration)
        assert len(selected)==n and int(w[selected].sum())<=bound
        marked=[group[i-nn] for i in selected if i>=nn]
        assert len(marked)==2
        ends=[j for i in selected if i>=nn for j in (u[i], v[i])]
        assert len(set(ends))==4
        if mode<2:assert all(i%2==mode for i in marked)
        else:
            assert marked[0]%2!=marked[1]%2
            assert marked[0]%2==mode-2
        adj=[[]for _ in range(n)]
        for a,b in zip(u[selected],v[selected]):
            adj[a].append(int(b))
            adj[b].append(int(a))
        assert all(len(s)==2 for s in adj)
        done=set()
        parts=[]
        for i in range(n):
            if i in done:
                continue
            q=[i]
            done.add(i)
            for a in q:
                for b in adj[a]:
                    if b not in done:
                        done.add(b)
                        q.append(b)
            parts.append(q)
        marks_by_vertex=np.zeros(n,dtype='int64')
        for i in selected:
            if i>=nn:marks_by_vertex[u[i]]+=1
        mark_counts=[int(marks_by_vertex[s].sum())for s in parts]
        if sorted(mark_counts)==[1,1]:
            ans=dict(status='candidate_found',cuts=len(cuts),iterations=iteration)
            if detailed:
                ans.update(selected=[[*edges[i].tolist(),bool(i>=nn)]for i in selected],marked=marked,
                           objective=int(w[selected].sum()))
            return ans
        added=False
        for s,nmarks in zip(parts,mark_counts):
            if nmarks:continue
            k=tuple(sorted(s))
            if k in cuts:continue
            cuts.add(k)
            member=np.zeros(n,dtype='bool')
            member[list(k)]=True
            iv=np.flatnonzero(member[u]!=member[v])
            inside=marker[member[u[marker]]&member[v[marker]]]
            if len(iv)+2*len(inside)<2:
                return dict(status='infeasible_cut',cuts=len(cuts),iterations=iteration)
            row(np.r_[iv,inside],np.r_[np.ones(len(iv)),2*np.ones(len(inside))],2,np.inf)
            added=True
        if not added:
            row(selected,np.ones(len(selected)),-np.inf,len(selected)-1)
    return dict(status='inconclusive',cuts=len(cuts),iterations=iteration-1)


if __name__ == '__main__':
    source, mode, seconds, *args = sys.argv[1:]
    with open(source) as handle:
        data=json.load(handle)
    print(json.dumps(solve(data,int(mode),float(seconds),args==['--detail']),separators=(',',':')),flush=True)
