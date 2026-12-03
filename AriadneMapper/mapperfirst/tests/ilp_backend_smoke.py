"""Check backend dispatch, physical maps and fail/timeout status handling."""
import argparse
import ast
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

def section(text, title):
    part = text.split(title + '\n', 1)[1]
    return ast.literal_eval(re.search(r'\[[\s\S]*?\](?=\s*\n[a-zA-Z]|\s*$)', part).group(0))

def run(binary, directory, args, code=0):
    result = subprocess.run([str(binary)] + args, cwd=str(directory),
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            timeout=90, encoding='utf-8', errors='replace')
    accepted = code if isinstance(code, tuple) else (code,)
    assert result.returncode in accepted, (args, result.returncode, result.stdout[-4000:])
    return result.stdout

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--mapper', type=Path, required=True)
    parser.add_argument('--baseline', type=Path)
    args = parser.parse_args()
    binary = args.mapper.resolve()
    root = Path(__file__).resolve().parents[1]
    output = root / 'build/backend_checks'
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=str(output), prefix='smoke_') as temp:
        directory = Path(temp)
        dot = directory / 'chain.ll.dot'
        dot.write_text('digraph G {\n' + '\n'.join(
            'add%d[opcode=add][level=0][inner=0][depth=0];' % n for n in range(4)) +
            '\n' + '\n'.join('add%d->add%d[operand=0];' % (n, n+1) for n in range(3)) +
            '\n}\n', encoding='utf-8')
        for router in (0, 1):
            for kind in (0, 1, 2):
                prefix = directory / ('r%d_k%d' % (router, kind))
                run(binary, directory, ['--ilp=1', '--infile', str(dot), '--router', str(router),
                    '--router-like', str(kind), '--cgra_len', '4', '--upper', '1',
                    '--max-fanout', '4', '--max-route=3', '--time-limit', '20', '--threads', '1',
                    '--output', str(prefix), '--json', str(prefix)+'.json'])
                stats = json.loads(Path(str(prefix)+'.json').read_text())
                assert stats['router'] == bool(router) and stats['max_route'] == 3
                assert stats['status'] == 'SATISFIABLE'
                text = Path(str(prefix)+'.ilp.map').read_text()
                assert 'mapping dumped over!' in text
                # Audit the physical paths against the actual topology emitted by Utils.
                matrix = [list(map(int, row.split())) for row in
                          re.findall(r'\[\s*([0-9\s]+)\]', (directory/'CGRA_shape.txt').read_text())]
                paths = section(text, 'connection paths!')
                for path in paths:
                    # This fixture has no multicast, so legacy aliases do not occur.
                    assert min(path) >= 0
                    if router and len(path) > 2:
                        assert path[1] == path[0]+4 and path[-2] == path[-1]+4
                        assert len(path)-3 <= 3
                        physical = [p-4 for p in path[1:-1]]
                    else:
                        physical = path
                    assert all(matrix[p][q] == 1 for p, q in zip(physical, physical[1:]))
        for router in (0, 1):
            prefix = directory / ('unsat%d' % router)
            Path(str(prefix)+'.ilp.map').write_text('STALE MAP')
            run(binary, directory, ['--ilp', '1', '--dot', str(dot), '--router', str(router),
                '--cgra', '1', '--upper', '1', '--output', str(prefix)], code=2)
            assert 'STALE' not in Path(str(prefix)+'.ilp.map').read_text()
            prefix = directory / ('timeout%d' % router)
            report = Path(str(prefix)+'.json')
            run(binary, directory, ['--ilp', '1', '--dot', str(dot), '--router', str(router),
                '--cgra', '4', '--upper', '1', '--time-limit=0.000000001', '--output', str(prefix),
                '--json', str(report)], code=3 if router else (0, 3))
            state = json.loads(report.read_text())
            # A mesh heuristic may find an incumbent before Gurobi checks TimeLimit.
            # Exporting it is correct; do not discard a feasible map at a time limit.
            if state['status'] == 'UNKNOWN':
                assert 'UNKNOWN' in Path(str(prefix)+'.ilp.map').read_text()
                assert 'UNKNOWN' in Path(str(prefix)+'.ilp.txt').read_text()
            else:
                assert not router and state['solver_status'] == 9
                assert 'mapping dumped over!' in Path(str(prefix)+'.ilp.map').read_text()
        for invalid in (['--ilp'], ['--ilp=2'], ['--ilp=0', '--ilp=1'],
                        ['--ilp=1', '--dot', str(dot), '--II=2'],
                        ['--ilp=1', '--dot', str(dot), '--threads=0'],
                        ['--ilp=1', '--dot', str(dot), '--time-limit=0'],
                        ['--ilp=1', '--dot', str(dot), '--cgra=6'],
                        ['--ilp=1', '--dot', str(dot), '--sim_num=300'],
                        ['--ilp=1', '--dot', str(dot), '--max-fanout=1']):
            run(binary, directory, invalid, code=1)
        if args.baseline:
            # Same compiler and seeded parallel executor: exact exported maps.
            baseline = args.baseline.resolve()
            environment = os.environ.copy()
            os.environ['ARIADNE_MCTS_SEED'] = '20261011'
            try:
                for router in (0, 1):
                    command = ['--infile', str(dot), '--cgra_len', '4', '--upper', '2',
                        '--max', '0', '--sim_num', '30', '--threads', '2', '--cluster', '0',
                        '--II', '1', '--router', str(router), '--router-like', '2',
                        '--child-lookahead', '--commit-fallback', '--autoB', '--frontier-guard',
                        '--remainestimate']
                    old = run(baseline, directory, command)
                    mapped = Path(str(dot)+'.map').read_bytes()
                    for selector in ([], ['--ilp=0']):
                        new = run(binary, directory, selector + command)
                        assert Path(str(dot)+'.map').read_bytes() == mapped
                        assert '[ilp]' not in new and '[backend] ILP' not in new
                    assert run(binary, directory, ['--help']) == run(baseline, directory, ['--help'])
            finally:
                os.environ.clear(); os.environ.update(environment)
    print('PASS: mesh/router ILP (12/8/4 neighbours), infeasible/timeout, CLI dispatch' +
          (', byte-identical default/off MCTS maps and help' if args.baseline else ''))

if __name__ == '__main__':
    main()
