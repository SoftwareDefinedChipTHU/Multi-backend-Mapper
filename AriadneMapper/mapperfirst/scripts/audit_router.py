"""Independently reconstruct mapper router trees and check the hardware ABI."""
from collections import defaultdict


def audit_paths(placement, edges, paths, links, slots):
    p = len(links)
    if slots <= 1 or slots & (slots - 1):
        raise ValueError('Router slots must be a power of two greater than one')

    def check(ok, message):
        if not ok:
            raise ValueError(message)

    parents = defaultdict(dict)
    vertices = defaultdict(set)
    adjacency = defaultdict(lambda: defaultdict(set))
    starts = defaultdict(list)
    entries = [set() for _ in range(p)]
    load = defaultdict(set)
    routed, branches, pe_aliases = 0, 0, 0
    for (source, target), path in zip(edges, paths):
        ps, pd = placement[source], placement[target]
        check(len(path) >= 2 and all(0 <= r < 2*p for r in path), 'Invalid PE/router node')
        check(path[-1] == pd, 'Router path destination differs from placement')
        starts[source].append(path[0])
        if all(r < p for r in path):
            check(path == [ps, pd] and links[ps][pd] == 1, 'Router mode fixed path is not a direct neighbour delivery')
            adjacency[source][ps].add(pd)
            continue
        routed += 1
        check(links[ps][pd] != 1, 'Router delivers to a source fixed-network neighbour')
        first = 1 if path[0] < p else 0
        check(len(path) >= first+2 and path[-2] == pd+p, 'Router must deliver to its local PE')
        if first:
            check(path[:2] == [ps, ps+p], 'PE can inject only into its own router')
            check(parents[source].get(ps, -1) == -1, 'Router root has an incoming parent')
            parents[source][ps] = -1
            adjacency[source][ps].add(ps+p)
        else:
            branches += 1
        hops = [r-p for r in path[first:-1]]
        check(all(0 <= r < p for r in hops) and len(hops) == len(set(hops)), 'Mixed PE/router path or router cycle')
        vertices[source].update(hops)
        for a, b in zip(hops, hops[1:]):
            check(a != b and links[a][b] == 1, 'Disconnected router hop')
            check(b not in parents[source] or parents[source][b] == a, 'Router has two parents; assembler would graft')
            parents[source][b] = a
            adjacency[source][a+p].add(b+p)
            load[a, b].add(source)
        adjacency[source][pd+p].add(pd)
    for source, routers in vertices.items():
        ps = placement[source]
        check(parents[source].get(ps) == -1, 'Router tree has no source injection')
        for r in routers:
            seen, cursor = set(), r
            while cursor != ps and cursor not in seen:
                seen.add(cursor)
                cursor = parents[source].get(cursor, -1)
            check(cursor == ps, 'Router branch is disconnected from its source')
            entries[r].add(source)
    for source, origins in starts.items():
        reached, pending = {placement[source]}, [placement[source]]
        for r in pending:
            for child in adjacency[source][r]:
                if child not in reached:
                    reached.add(child)
                    pending.append(child)
        check(all(r in reached for r in origins), 'Branch origin is outside its source tree')
        check(all(placement[t] in reached for s, t in edges if s == source), 'Source cannot reach a consumer')
    check(all(len(tags) <= slots for tags in entries), 'Router table capacity exceeded')
    return {
        'router_connections': routed, 'router_branch_paths': branches,
        'router_entries': sum(map(len, entries)), 'maximum_router_entries': max(map(len, entries), default=0),
        'router_sources': [sorted(tags) for tags in entries],
        'router_link_load': {str(a+p)+':'+str(b+p): len(tags) for (a, b), tags in sorted(load.items())},
        'grafted_hops': 0, 'pe_alias_start_paths': pe_aliases,
    }
