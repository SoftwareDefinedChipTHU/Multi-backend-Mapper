"""Audit saved ordinary-MCTS paths as per-source route networks, including aliases."""
import ast
from collections import Counter, defaultdict
from pathlib import Path
import re
import sys

import hashlib

def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def read_graph(path):
    """Independently extract nonconstant operation IDs and dependencies from DOT."""
    identifier = r'("[^\"]+"|[A-Za-z_][A-Za-z_0-9]*)'
    nodes, raw_edges = [], []
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.lstrip().startswith(("//", "#")):
            continue
        edge = re.match(r"\s*" + identifier + r"\s*->\s*" + identifier, line)
        if edge:
            raw_edges.append(tuple(value.strip('"') for value in edge.groups()))
            continue
        node = re.match(r"\s*" + identifier + r"\s*\[", line)
        opcode = re.search(r'\bopcode\s*=\s*"?([^\]\s";]+)', line)
        if node and opcode:
            name = node.group(1).strip('"')
            nodes.append((name, int(re.search(r"(\d+)$", name).group(1)), opcode.group(1)))
        elif "opcode" in line or "->" in line:
            raise ValueError("Unsupported DOT line: " + line)
    if not nodes or len({node[1] for node in nodes}) != len(nodes):
        raise ValueError("Missing or duplicate DOT operation IDs")
    original = {name: opcode for name, _, opcode in nodes}
    retained = [node for node in nodes if node[2] != "const"]
    index = {node[0]: i for i, node in enumerate(retained)}
    edges = []
    for source, target in raw_edges:
        if source not in original or target not in original:
            raise ValueError("Undeclared endpoint")
        if original[source] != "const":
            edges.append([index[source], index[target]])
    routes = [node for node in retained if "route" in node[2].lower()]
    if routes:
        raise ValueError("The zero-routing input already contains route operations")
    return {"ids": [node[1] for node in retained],
            "opcodes": [node[2] for node in retained], "edges": edges,
            "nodes": len(retained), "edge_count": len(edges),
            "constants_removed": len(nodes) - len(retained),
            "memory_nodes": sum(node[2] in ("load", "loadi", "store", "storei") for node in retained),
            "input_route_nodes": len(routes)}


def audit_mapping(mapping, log, graph, links, max_fanout=0, upper=16, ls_count=12, router_slots=None):
    text = Path(mapping).read_text(encoding='utf-8')
    field = lambda label: text.split(label + '\n', 1)[1].splitlines()[0]
    ids = lambda label: [int(value) for value in re.findall(r'-?\d+', field(label))]
    original, processed, final = [ids(label) for label in
        ('original ops!', 'fanout reduced ops!', 'final processing ops!')]
    rows = [(int(slot), int(pe)) for slot, pe in re.findall(r'\[\s*(-?\d+)\s+(-?\d+)\]',
        text.split('placement results!\n', 1)[1].split('original ops!\n', 1)[0])]
    placement = [pe for slot, pe in rows]
    edges, paths = [ast.literal_eval(field(label)) for label in ('connections!', 'connection paths!')]

    def check(condition, message):
        if not condition: raise ValueError(message)

    pe_count = len(links)
    check(original == graph['ids'], 'Original operation IDs differ from input')
    check(len(processed) == len(set(processed)) == len(final) == len(placement), 'Processed node count/IDs invalid')
    check(final == list(range(len(final))), 'Final operation IDs are not consecutive')
    check([value for value in processed if value in set(original)] == original, 'Original operations were lost or reordered')
    check(all(slot == 0 and 0 <= pe < pe_count for slot, pe in rows), 'Invalid placement or II')
    check(len(edges) == len(paths) and len({tuple(edge) for edge in edges}) == len(edges), 'Missing/duplicate route records')
    check(all(len(edge) == 2 and all(0 <= node < len(final) for node in edge) for edge in edges), 'Invalid DFG edge')

    # Contract parser-generated fanout/long-edge nodes back to the original DFG.
    original_ids = set(original)
    added = set(processed) - original_ids
    incoming = defaultdict(set)
    for source, target in edges:
        incoming[processed[target]].add(processed[source])
    check(all(len(incoming[value]) == 1 for value in added), 'Generated routing operation has no unique parent')

    def origin(value):
        visited = set()
        while value in added:
            check(value not in visited, 'Generated routing cycle')
            visited.add(value)
            value = next(iter(incoming[value]))
        check(value in original_ids, 'Routing chain has no original source')
        return value

    contracted = {(origin(processed[source]), processed[target]) for source, target in edges
                  if processed[target] in original_ids}
    expected = {(original[source], original[target]) for source, target in graph['edges']}
    check(contracted == expected, 'Generated routing does not preserve original dependencies')

    adjacency = defaultdict(lambda: defaultdict(set))
    by_source = defaultdict(list)
    alias_starts = 0
    router_audit = None
    if router_slots is not None:
        from audit_router import audit_paths
        router_audit = audit_paths(placement, edges, paths, links, router_slots)
    for (source, target), path in zip(edges, paths):
        if router_audit is not None:
            continue
        check(len(path) >= 2 and all(0 <= pe < pe_count for pe in path), 'Invalid routing path')
        check(path[-1] == placement[target], 'Path destination differs from placement')
        alias_starts += path[0] != placement[source]
        by_source[source].append((target, path[0]))
        for a, b in zip(path, path[1:]):
            check(links[a][b] == 1, 'Path uses a nonphysical hop')
            adjacency[source][a].add(b)
    for source, destinations in by_source.items():
        reached, pending = {placement[source]}, [placement[source]]
        for pe in pending:
            for target_pe in adjacency[source][pe]:
                if target_pe not in reached:
                    reached.add(target_pe)
                    pending.append(target_pe)
        check(all(alias in reached and placement[target] in reached for target, alias in destinations),
              'Source route network cannot reach an alias or destination')

    opcodes = dict(zip(original, graph['opcodes']))
    check(all(opcodes.get(value) not in ('load', 'loadi', 'store', 'storei') or pe >= pe_count - ls_count
              for value, pe in zip(processed, placement)), 'Memory operation outside memory PEs')
    fanout = Counter(source for source, target in edges)
    if max_fanout > 0:
        check(max(fanout.values(), default=0) <= max_fanout, 'Processed fanout exceeds bound')
    before = re.findall(r'Nodes before opt has (\d+)', log)
    check(bool(before), 'Missing fanout preprocessing boundary count')
    splitter_count = int(before[-1]) - len(original)
    check(splitter_count >= 0 and (max_fanout != 0 or splitter_count == 0), 'Unexpected fanout splitter count')

    # dumpMapping saves shortened alias paths, not the full addedRoute ledger.
    # Their middle-PE sum is a separate statistic, not actual resource usage.
    validators = re.findall(r'\[validator\] (\d+) error\(s\), (\d+) warning\(s\), recomputed max PE units (\d+)', log)
    check(bool(validators) and int(validators[-1][0]) == 0, 'Native full-state validator failed')
    maximum = int(validators[-1][2])
    check(maximum <= upper, 'Native full-state PE capacity exceeded')
    forwarding = re.findall(r'How many routing pe added:\s*(\d+)', log)
    check(bool(forwarding), 'Missing native forwarding ledger count')
    forwarding_count = int(forwarding[-1])
    if router_audit is not None:
        check(forwarding_count == 0, 'Router forwarding consumed PE instructions')
    check(len(final) + forwarding_count <= pe_count * upper, 'Total native instructions exceed array capacity')
    check(max(Counter(placement).values(), default=0) <= maximum, 'Placement occupancy exceeds native maximum')
    long_edges = len(final) - int(before[-1])
    check(long_edges >= 0, 'Invalid long-edge count')
    audit = {'status': 'PASS', 'checked_nodes': len(final), 'checked_processed_edges': len(edges),
             'checked_original_unique_edges': len(expected), 'alias_start_paths': alias_starts,
             'reachability': 'per-source union of physical route paths',
             'capacity_evidence': 'native validator recomputes every operation and addedRoute ledger entry',
             'native_validator_errors': 0, 'native_validator_warnings': int(validators[-1][1])}
    if router_audit is not None:
        audit.update(router_audit)
        audit['reachability'] = 'one router tree per source plus direct fixed-network deliveries'
    return {'original_operations': len(original), 'fanout_routing': splitter_count,
            'long_edge_or_cluster_routing': long_edges, 'processed_nodes': len(final),
            'path_forwarding_routing': forwarding_count, 'mapper_forwarding_ledger': forwarding_count,
            'serialized_path_middle_count': sum(len(path) - 2 for path in paths),
            'added_routing': splitter_count + long_edges + forwarding_count,
            'final_instructions': len(final) + forwarding_count,
            'maximum_pe_instructions': maximum, 'processed_max_fanout': max(fanout.values(), default=0),
            'operation_counts': [placement.count(pe) for pe in range(pe_count)],
            'map': str(mapping), 'map_sha256': digest(Path(mapping)), 'audit': audit}
