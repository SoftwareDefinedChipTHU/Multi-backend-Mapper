"""Check mesh/router CLI, hop limits, exported assignments/CNF and errors."""
import argparse
import ast
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]

def run(binary, directory, args, expected):
    result = subprocess.run([str(binary)] + args, cwd=str(directory),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30,
        encoding='utf-8', errors='replace')
    assert result.returncode == expected, (result.returncode, result.stdout)
    return result.stdout

def paths(text):
    part = text.split('connection paths!\n', 1)[1]
    return ast.literal_eval(re.search(r'\[[\s\S]*?\](?=\s*\n[a-zA-Z]|\s*$)', part).group(0))

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--mapper', type=Path, default=ROOT/'build/sat/satmapper.exe')
    parser.add_argument('--minrouting', type=Path, default=ROOT/'build/sat/satmapper_minrouting.exe')
    parser.add_argument('--work-dir', type=Path, default=ROOT/'build/cli_tests')
    args = parser.parse_args()
    binary, minimum = args.mapper.resolve(), args.minrouting.resolve()
    work = args.work_dir.resolve()
    work.mkdir(parents=True, exist_ok=True)
    dot = ROOT/'examples/tiny.ll.dot'
    # Default mesh, explicit mesh, and both router physical interconnects.
    for router in (0, 1):
        for kind in (1, 2):
            prefix = work/('r%d_k%d' % (router, kind))
            cnf = Path(str(prefix)+'.cnf')
            run(binary, work, ['--dot', dot.as_posix(), '--cgra', '36', '--upper', '16',
                '--router', str(router), '--router-like', str(kind), '--router-slots', '16',
                '--max-fanout', '4', '--max-route', '3', '--time-limit', '10',
                '--output', prefix.as_posix(), '--json', str(prefix)+'.json', '--dump-cnf', cnf.as_posix()], 0)
            stats = json.loads(Path(str(prefix)+'.json').read_text())
            assert stats['validation'] == 'PASS' and stats['nodes'] == 3
            assert stats['max_pe_load'] <= 16 and stats['max_fanout'] == 4
            assert stats.get('router', False) == bool(router)
            assert Path(str(prefix)+'.sat.txt').read_text().startswith('s SATISFIABLE\n')
            assert 'mapping dumped over!' in Path(str(prefix)+'.sat.map').read_text()
            dimacs = cnf.read_text().splitlines()
            assert int(dimacs[0].split()[3]) == len(dimacs)-1 == stats['clauses']
            assert Path(str(cnf)+'.vars').is_file()
    # Forced nonlocal dependency. Same DOT/matrix, different hop ABI per mode.
    for router in (0, 1):
        for hops in (2, 3):
            prefix = work/('forced_r%d_h%d' % (router, hops))
            run(binary, work, ['--dot', (ROOT/'examples/route3.ll.dot').as_posix(),
                '--topology', (ROOT/'examples/route3.topology').as_posix(), '--ls-count', '2',
                '--upper', '1', '--router', str(router), '--max-route', str(hops),
                '--max-fanout', '4', '--time-limit', '10', '--output', prefix.as_posix(),
                '--json', str(prefix)+'.json'], 2 if hops == 2 else 0)
            stats = json.loads(Path(str(prefix)+'.json').read_text())
            if hops == 3:
                expected = [[2, 6, 5, 4, 7, 3]] if router else [[2, 1, 0, 3]]
                assert paths(Path(str(prefix)+'.sat.map').read_text()) == expected
                assert stats['forwarding'] == (0 if router else 2)
                if router:
                    assert stats['router_entries'] == 4 and stats['max_router_load'] == 1
            else:
                assert 'UNSATISFIABLE' in Path(str(prefix)+'.sat.map').read_text()
    for router in (0, 1):
        prefix = work/('unsat%d' % router)
        Path(str(prefix)+'.sat.map').write_text('STALE MAP')
        run(binary, work, ['--dot', dot.as_posix(), '--cgra', '1', '--upper', '1',
            '--router', str(router), '--output', prefix.as_posix()], 2)
        assert 'STALE' not in Path(str(prefix)+'.sat.map').read_text()
    for command in (['--dot', dot.as_posix(), '--router', '2'],
                    ['--dot', dot.as_posix(), '--router-like', '0'],
                    ['--dot', dot.as_posix(), '--router', '1', '--router-slots', '3'],
                    ['--dot', dot.as_posix(), '--max-fanout', '1'],
                    ['--dot', (work/'missing.dot').as_posix()]):
        run(binary, work, command, 1)
    assert '--router 0|1' in run(binary, work, ['--help'], 0)
    if minimum.is_file():
        prefix = work/'minimum_mesh'
        run(minimum, work, ['--dot', (ROOT/'examples/route3.ll.dot').as_posix(),
            '--topology', (ROOT/'examples/route3.topology').as_posix(), '--ls-count', '2', '--upper', '1',
            '--max-route', '3', '--time-limit', '10', '--output', prefix.as_posix(), '--json', str(prefix)+'.json'], 0)
        stats = json.loads(Path(str(prefix)+'.json').read_text())
        assert stats['validation'] == 'PASS' and stats['routing_optimal']
        assert stats['routing_cost'] == stats['routing_lower_bound'] == 2
    print('PASS: mesh/router four/eight neighbours, forced three-hop ABI, CNF/assignments, UNSAT/errors' +
          (', mesh minimum-routing optimum' if minimum.is_file() else ''))

if __name__ == '__main__':
    main()
