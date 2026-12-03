"""Build and check MCTS core, CLI, native mappings and header dependencies.

Example: python scripts/check_mcts.py --out build/mcts_checks/run1
All generated DOT/map/log/object files are isolated under --out.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import datetime as dt
import json
import math
import os
from pathlib import Path
import re
import shutil
import subprocess
import time
import xml.etree.ElementTree as ET

from audit_mcts import audit_mapping, digest, read_graph

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ['CNF', 'cluster_mapping_validator', 'dynamic_mapping_validator', 'Env',
           'montecarlo', 'multithreading', 'RunMapper', 'verifying']
TESTS = ['mcts_state_regression', 'quality_estimate_regression', 'route_cost_mode_regression',
         'direct_candidates_test', 'rollout_routing_test', 'child_lookahead_test',
         'commit_fallback_test', 'fanout_zero_test', 'alias_routing_test', 'auto_b_test', 'frontier_guard_test', 'backtrack_test', 'remainestimate_test', 'longcut_test', 'mcts_parameters_test', 'router_routing_test']
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--out', type=Path, required=True)
parser.add_argument('--compiler', default='E:/WinLib/mingw64/bin/g++.exe')
parser.add_argument('--gurobi-home', default='D:/Gurobi/win64')
parser.add_argument('--make', default='E:/Cygwin/bin/make.exe')
parser.add_argument('--msbuild', default='E:/Visual_Studio/MSBuild/Current/Bin/amd64/MSBuild.exe')
parser.add_argument('--skip-msbuild', action='store_true')
parser.add_argument('--resume', action='store_true', help='Archive failed check logs and reuse source-identical core objects')
args = parser.parse_args()
out = args.out.resolve()
previous = None
if out.exists():
    if not args.resume: parser.error('--out must be a new directory; earlier records are retained')
    previous = json.loads((out / 'manifest.json').read_text(encoding='utf-8'))
    history = out / ('history_' + dt.datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
    history.mkdir()
    shutil.copy2(out / 'manifest.json', history / 'manifest.json')
    shutil.copytree(out / 'logs', history / 'logs')
for name in ('obj', 'bin', 'logs', 'smoke'):
    (out / name).mkdir(parents=True, exist_ok=True)
env = dict(os.environ)
for key in list(env):
    if key.startswith('ARIADNE_MCTS_'): env.pop(key)
env['ARIADNE_MCTS_SEED'] = '20261006'
env['PATH'] = 'E:/Cygwin/bin' + os.pathsep + env.get('PATH', '')
manifest = {'status': 'BUILDING', 'started_at': dt.datetime.now(dt.timezone(dt.timedelta(hours=8))).isoformat(),
            'project': str(ROOT), 'output': str(out), 'compiler': args.compiler,
            'commands': [], 'tests': {}, 'cli_checks': [], 'smoke': {},
            'source_hashes': {p.name: digest(p) for p in list(ROOT.glob('*.h')) + [ROOT / (s + '.cpp') for s in SOURCES]}}


def save():
    (out / 'manifest.json').write_text(json.dumps(manifest, indent=2), encoding='utf-8')


def execute(command, label, directory=ROOT, timeout=180):
    manifest['commands'].append(command)
    log_path = out / 'logs' / (label + '.log')
    with log_path.open('wb') as log:
        result = subprocess.run(command, cwd=str(directory), env=env, stdout=log,
                                stderr=subprocess.STDOUT, timeout=timeout)
    return result.returncode, log_path.read_text(encoding='utf-8', errors='replace')


flags = ['-O2', '-DNDEBUG', '-std=c++14', '-pthread', '-include', 'climits', '-I.',
         '-I' + args.gurobi_home + '/include', '-MMD', '-MP']


def compile_one(name, is_test=False):
    source = ('tests/' if is_test else '') + name + '.cpp'
    object_path = os.path.relpath(out / 'obj' / (name + '.o'), ROOT).replace('\\', '/')
    extra = ['-DARIADNE_TEST_REAL_ROUTING'] if name == 'route_cost_mode_regression' else []
    code, text = execute([args.compiler] + flags + extra + ['-c', source, '-o', object_path],
                         'compile_' + name)
    if code: raise RuntimeError('Compilation failed: ' + name)
    print('compiled ' + name, flush=True)


try:
    save()
    for file in ('mapperfirst.vcxproj', 'mapperfirst.vcxproj.filters'): ET.parse(ROOT / file)
    if previous and previous['compiler'] == args.compiler and previous['source_hashes'] == manifest['source_hashes']:
        manifest['reused_objects'] = {name: digest(out / 'obj' / (name + '.o')) for name in SOURCES}
        manifest['previous_checks'] = str(history / 'manifest.json')
    else:
        with ThreadPoolExecutor(max_workers=3) as pool:
            for future in as_completed([pool.submit(compile_one, name) for name in SOURCES]): future.result()
    mapper = out / 'bin/mapRelease.exe'
    objects = [str(out / 'obj' / (s + '.o')) for s in SOURCES]
    code, text = execute([args.compiler, '-static', '-pthread'] + objects + ['-o', str(mapper)], 'link_mapper')
    if code: raise RuntimeError('Mapper linking failed')
    manifest['mingw_binary_sha256'] = digest(mapper)
    for name in TESTS:
        compile_one(name, True)
        executable = out / 'bin' / (name + '.exe')
        test_objects = [str(out / 'obj' / (name + '.o'))] + [str(out / 'obj' / (s + '.o')) for s in SOURCES if s != 'RunMapper']
        code, text = execute([args.compiler, '-static', '-pthread'] + test_objects + ['-o', str(executable)], 'link_' + name)
        if code: raise RuntimeError('Test linking failed: ' + name)
        fixture_names = ['kmp', 'nwno'] if name == 'child_lookahead_test' else ['nwno', 'enns_flat'] if name == 'direct_candidates_test' else []
        fixtures = [str(ROOT / 'tests/fixtures' / (n + '.txt')) for n in fixture_names]
        if name == 'longcut_test': fixtures = [str(ROOT / 'CsourceTest/result/nomerge/nwno.ll.dot')]
        code, text = execute([str(executable)] + fixtures, name, directory=out, timeout=60)
        manifest['tests'][name] = {'exit_code': code, 'log': text}
        if code: raise RuntimeError('Regression failed: ' + name)
        print('PASS ' + name, flush=True)
        save()

    manifest['status'] = 'CHECKING'
    for label, command, expected in [('help', ['--help'], 0), ('negative_max', ['--max', '-1', '--infile', 'unused.dot'], 1)]:
        code, text = execute([str(mapper)] + command, 'cli_' + label, timeout=30)
        if code != expected: raise RuntimeError('CLI check failed: ' + label)
        if label == 'help' and not all(flag in text for flag in ('--rollout-routing', '--child-lookahead', '--commit-fallback', '--autoB', '--frontier-guard', '--backtrack', '--stride', '--longcut', '--GAMA', '--THETA', '--LAMBDA', '--route_barrier_eta', 'stridedback', '0 disables fan-out splitting')):
            raise RuntimeError('CLI help lost a migrated option')
        manifest['cli_checks'].append({'label': label, 'status': 'PASS'})
    for label, command in [('missing', ['--longcut']), ('empty', ['--longcut=']),
                           ('negative', ['--longcut', '-1']), ('two', ['--longcut', '2']),
                           ('fraction', ['--longcut', '0.5']), ('text', ['--longcut', 'off']),
                           ('duplicate', ['--longcut', '0', '--longcut', '1'])]:
        code, text = execute([str(mapper)] + command + ['--infile', 'unused.dot'], 'cli_longcut_' + label, timeout=30)
        if code != 1: raise RuntimeError('Invalid longcut option accepted: ' + label)
        manifest['cli_checks'].append({'label': 'longcut_' + label, 'status': 'PASS'})
    for flag, alias in [('--GAMA', '--gama'), ('--THETA', '--theta'),
                        ('--LAMBDA', '--lambda'), ('--route_barrier_eta', '--route-barrier-eta')]:
        cases = [('missing', [flag], 'Missing value'), ('empty', [flag + '='], 'Missing value'),
                 ('duplicate', [flag, '1', flag, '2'], 'Duplicate option'),
                 ('duplicate_alias', [flag, '1', alias, '2'], 'Duplicate option')]
        for suffix, value in [('negative', '-1'), ('nan', 'NaN'), ('infinity', 'inf'),
                              ('trailing', '1oops'), ('overflow', '1e309'), ('text', 'sqrt(2)')]:
            cases.append((suffix, [flag, value], 'Invalid finite nonnegative weight'))
        cases.append(('numeric_range', [flag, '1e300', '--route-cost-mode', 'smooth'], 'numeric range'))
        for suffix, command, diagnostic in cases:
            label = flag[2:] + '_' + suffix
            code, text = execute([str(mapper)] + command + ['--infile', 'unused.dot'], 'cli_' + label, timeout=30)
            if code != 1 or diagnostic not in text:
                raise RuntimeError('Invalid parameter accepted or wrong rejection: ' + label)
            manifest['cli_checks'].append({'label': label, 'status': 'PASS'})
    for flag in ('--rollout-routing', '--child-lookahead', '--commit-fallback', '--autoB', '--frontier-guard', '--remainestimate'):
        cases = [('duplicate', [flag, flag, '--infile', 'unused.dot']),
                 ('value', [flag + '=0', '--infile', 'unused.dot'])]
        if flag != '--rollout-routing':
            cases += [('cluster', [flag, '--cluster', '1', '--infile', 'unused.dot']),
                      ('ii', [flag, '--II', '2', '--infile', 'unused.dot'])]
        if flag == '--frontier-guard':
            cases += [('missing_fallback', [flag, '--infile', 'unused.dot'])]
        for suffix, command in cases:
            label = flag[2:] + '_' + suffix
            code, text = execute([str(mapper)] + command, 'cli_' + label, timeout=30)
            if code != 1: raise RuntimeError('Invalid CLI combination accepted: ' + label)
            manifest['cli_checks'].append({'label': label, 'status': 'PASS'})

    for label, command in [('missing', ['--backtrack']), ('empty', ['--backtrack=']),
                           ('negative', ['--backtrack', '-1']), ('fraction', ['--backtrack', '1.5']),
                           ('text', ['--backtrack', 'eight']), ('overflow', ['--backtrack', '2147483648']),
                           ('cluster', ['--backtrack', '16', '--cluster', '1']),
                           ('ii', ['--backtrack', '16', '--II', '2']),
                           ('duplicate', ['--backtrack', '8', '--backtrack', '16'])]:
        code, text = execute([str(mapper)] + command + ['--infile', 'unused.dot'], 'cli_backtrack_' + label, timeout=30)
        if code != 1: raise RuntimeError('Invalid backtrack option accepted: ' + label)
        manifest['cli_checks'].append({'label': 'backtrack_' + label, 'status': 'PASS'})

    for label, command in [('missing', ['--stride']), ('empty', ['--stride=']),
                           ('zero', ['--stride', '0']), ('negative', ['--stride', '-1']),
                           ('fraction', ['--stride', '1.5']), ('text', ['--stride', 'four']),
                           ('overflow', ['--stride', '2147483648']),
                           ('duplicate', ['--stride', '4', '--stride', '8'])]:
        code, text = execute([str(mapper)] + command + ['--infile', 'unused.dot'], 'cli_stride_' + label, timeout=30)
        if code != 1: raise RuntimeError('Invalid stride option accepted: ' + label)
        manifest['cli_checks'].append({'label': 'stride_' + label, 'status': 'PASS'})

    def smoke(executable, label, threads=1, pes=36, fanout=4, cluster=0, switches=(), highq=True, backtrack=None, stride=None, stride_equals=False, route_mode='smooth'):
        directory = out / 'smoke' / label
        directory.mkdir(exist_ok=args.resume)
        dot = directory / 'atax.ll.dot'
        shutil.copy2(ROOT / 'tests/fixtures/atax.ll.dot', dot)
        command = [str(executable), '--infile', dot.as_posix(), '--threads', str(threads), '--sim_num', '30',
                   '--cgra_len', str(pes), '--upper', '16', '--II', '1', '--max', str(fanout),
                   '--rangesNum', '1', '--cluster', str(cluster), '--route-cost-mode', route_mode] + list(switches)
        if highq: command += ['--highq-only']
        if backtrack is not None: command += ['--backtrack', str(backtrack)]
        if stride is not None: command += ['--stride=' + str(stride)] if stride_equals else ['--stride', str(stride)]
        if cluster: command += ['--averageInst', '4']
        started = time.perf_counter()
        code, log = execute(command, label, directory=directory)
        wall = time.perf_counter() - started
        if code or 'Successfully mapped!' not in log or 'validation success!' not in log:
            raise RuntimeError('Native mapping failed: ' + label)
        for flag in ('--rollout-routing', '--child-lookahead', '--commit-fallback', '--autoB', '--frontier-guard', '--remainestimate'):
            expected = flag in switches or (flag == '--commit-fallback' and backtrack is not None and backtrack > 0)
            expected = expected or ('--remainestimate' in switches and flag in ('--commit-fallback', '--frontier-guard'))
            if '[mapper] {}={}'.format(flag[2:], int(expected)) not in log:
                raise RuntimeError('Runtime switch mismatch: ' + label)
        result = {'status': 'PASS', 'wall_seconds': wall, 'command': command}
        aliases = {'--gama': 'GAMA', '--theta': 'THETA', '--lambda': 'LAMBDA', '--route-barrier-eta': 'route_barrier_eta'}
        weights = dict(GAMA=math.sqrt(2)/2, THETA=math.sqrt(2), LAMBDA=math.sqrt(2)/2, route_barrier_eta=1.)
        for i, argument in enumerate(switches):
            option, equals, value = argument.partition('=')
            key = aliases.get(option, option[2:])
            if key in weights: weights[key] = float(value if equals else switches[i+1])
        actual = re.search(r'\[mapper\] GAMA=(\S+) THETA=(\S+) LAMBDA=(\S+) route_barrier_eta=(\S+)', log)
        if not actual or any(float(actual[i+1]) != weights[key] for i, key in enumerate(weights)):
            raise RuntimeError('Runtime weight mismatch: ' + label)
        result['weights'] = weights
        if '[mapper] backtrack={}'.format(backtrack or 0) not in log:
            raise RuntimeError('Backtrack depth mismatch: ' + label)
        expected_mode = 'off' if not backtrack else ('stridedback' if (stride or 1) > 1 else 'backtrack')
        if '[mapper] stride={} '.format(stride or 1) not in log or '[mapper] backtrack-mode=' + expected_mode not in log:
            raise RuntimeError('Backtrack stride/mode mismatch: ' + label)
        if backtrack:
            found = re.search(r'\[backtrack\] limit=(\d+) saved=(\d+) restores=(\d+) skipped_exhausted=(\d+) evicted=(\d+) peak_snapshots=(\d+) max_rewind=(\d+) peak_container_bytes=(\d+) stride=(\d+) mode=(backtrack|stridedback) skipped_commits=(\d+)', log)
            if not found or int(found[1]) != backtrack or int(found[6]) > backtrack or int(found[9]) != (stride or 1) or found[10] != expected_mode:
                raise RuntimeError('Snapshot limit/statistics incorrect: ' + label)
            result['backtrack_stats'] = {key: int(found[i + 1]) for i, key in enumerate(('limit', 'saved', 'restores', 'skipped_exhausted', 'evicted', 'peak_snapshots', 'max_rewind', 'peak_container_bytes'))}
            result['backtrack_stats'].update(stride=int(found[9]), mode=found[10], skipped_commits=int(found[11]))
        automatic = re.findall(r'\[autoB\] engine=(serial|parallel) HIGHQ=(\d+) nodes=(\d+) groups=(\d+) lower=([\d.eE+-]+) upper=([\d.eE+-]+) B=([\d.eE+-]+) scale=([\d.eE+-]+) scalar=([\d.eE+-]+)', log)
        if '--autoB' in switches:
            if not automatic: raise RuntimeError('autoB not configured: ' + label)
            for engine, quality, nodes, groups, lower, upper, width, scale, scalar in automatic:
                if engine != ('serial' if threads == 1 else 'parallel') or float(scale) != 1.0 or float(scalar) != float(width):
                    raise RuntimeError('autoB coefficient/engine mismatch: ' + label)
                added = 1 if '--remainestimate' in switches else 0
                if int(quality) == 0 and (float(lower) != -added or float(width) != int(nodes) + added):
                    raise RuntimeError('LOWQ autoB must use progress-only bounds: ' + label)
                if int(quality):
                    c, p, g = 16, pes, int(groups)
                    penalty = weights['GAMA'] * (min(g,p)*c)**2 + weights['THETA'] * min(g*c*c/4, c*c*(p-1)/p) + weights['LAMBDA']*c*c + added
                    if float(width) != int(nodes) + math.ceil(penalty):
                        raise RuntimeError('autoB did not use runtime reward weights: ' + label)
            result['autoB'] = automatic
        elif automatic: raise RuntimeError('autoB enabled without flag: ' + label)
        if not cluster:
            side = int(pes ** 0.5)
            links = [[int(min(abs(a % side - b % side), side - abs(a % side - b % side)) <= 1 and
                          min(abs(a // side - b // side), side - abs(a // side - b // side)) <= 1)
                      for b in range(pes)] for a in range(pes)]
            matrix = [[int(n) for n in re.findall(r'-?\d+', line)] for line in
                      (directory / 'CGRA_shape.txt').read_text().splitlines() if re.search(r'\d', line)]
            if matrix != [[1 if linked else 655360 for linked in row] for row in links]:
                raise RuntimeError('Default topology changed: ' + label)
            result.update(audit_mapping(Path(str(dot) + '.map'), log, read_graph(dot), links, fanout, ls_count=2 * side))
        manifest['smoke'][label] = result
        print('PASS ' + label, flush=True)
        save()

    all_switches = ('--child-lookahead', '--commit-fallback', '--rollout-routing')
    fast_switches = all_switches[:2]
    for threads in (1, 2):
        smoke(mapper, 'mingw_serial_parallel_{}_default'.format(threads), threads)
        for flag in all_switches:
            smoke(mapper, 'mingw_threads{}_{}'.format(threads, flag[2:]), threads, switches=(flag,))
        smoke(mapper, 'mingw_threads{}_combined_max0'.format(threads), threads, fanout=0, switches=fast_switches)
        smoke(mapper, 'mingw_threads{}_all_switches'.format(threads), threads, switches=all_switches)
        smoke(mapper, 'mingw_threads{}_cluster'.format(threads), threads, cluster=1)
    smoke(mapper, 'mingw_serial_144pe', 1, 144, fanout=0, switches=fast_switches)
    smoke(mapper, 'mingw_parallel_144pe', 2, 144, fanout=0, switches=fast_switches)
    for threads in (1, 2):
        smoke(mapper, 'mingw_autoB_threads{}_smooth'.format(threads), threads, switches=('--autoB',))
        smoke(mapper, 'mingw_autoB_threads{}_lowq'.format(threads), threads, switches=('--autoB',), highq=False)
        smoke(mapper, 'mingw_autoB_threads{}_combined'.format(threads), threads, fanout=0, switches=fast_switches + ('--autoB',))
        smoke(mapper, 'mingw_autoB_threads{}_144pe'.format(threads), threads, 144, fanout=0, switches=fast_switches + ('--autoB',))
    smoke(mapper, 'mingw_autoB_parallel_all_switches', 2, switches=all_switches + ('--autoB',))
    for threads in (1, 2):
        guard_switches = fast_switches + ('--autoB', '--frontier-guard')
        smoke(mapper, 'mingw_frontier_threads{}_max0'.format(threads), threads, fanout=0, switches=guard_switches)
        smoke(mapper, 'mingw_frontier_threads{}_lowq'.format(threads), threads, fanout=0, switches=guard_switches, highq=False)
        smoke(mapper, 'mingw_frontier_threads{}_144pe'.format(threads), threads, pes=144, fanout=0, switches=guard_switches)
        smoke(mapper, 'mingw_backtrack_threads{}_16'.format(threads), threads, fanout=0, switches=guard_switches, backtrack=16)
        smoke(mapper, 'mingw_backtrack_threads{}_lowq'.format(threads), threads, fanout=0,
              switches=('--autoB', '--frontier-guard'), highq=False, backtrack=8)
        smoke(mapper, 'mingw_backtrack_threads{}_144pe'.format(threads), threads, pes=144, fanout=0, switches=guard_switches, backtrack=1)
    smoke(mapper, 'mingw_backtrack_explicit_zero', fanout=0, switches=guard_switches, backtrack=0)
    smoke(mapper, 'mingw_stridedback_serial_8x16', fanout=0, switches=guard_switches, backtrack=8, stride=16)
    smoke(mapper, 'mingw_stridedback_parallel_8x16', threads=2, fanout=0, switches=guard_switches, backtrack=8, stride=16)
    smoke(mapper, 'mingw_stridedback_parallel_144pe', threads=2, pes=144, fanout=0, switches=guard_switches, backtrack=8, stride=16)
    smoke(mapper, 'mingw_stridedback_lowq_equals', fanout=0, highq=False, backtrack=8, stride=16, stride_equals=True)
    smoke(mapper, 'mingw_stride_without_backtrack', fanout=0, stride=16)
    smoke(mapper, 'mingw_longcut_off_serial', fanout=0, switches=guard_switches + ('--remainestimate', '--longcut', '0'))
    smoke(mapper, 'mingw_longcut_off_parallel', threads=2, fanout=0, switches=guard_switches + ('--remainestimate', '--longcut=0'))
    for threads in (1, 2):
        smoke(mapper, 'mingw_remain_threads{}_implicit'.format(threads), threads, fanout=0, switches=('--remainestimate',))
        smoke(mapper, 'mingw_remain_threads{}_144pe'.format(threads), threads, pes=144, fanout=0, switches=guard_switches + ('--remainestimate',))
        smoke(mapper, 'mingw_remain_threads{}_lowq'.format(threads), threads, fanout=0, highq=False, switches=('--remainestimate', '--autoB'))
    smoke(mapper, 'mingw_remain_stridedback', fanout=0, switches=guard_switches + ('--remainestimate',), backtrack=8, stride=16)

    custom_weights = ('--GAMA', '0.25', '--THETA=2.5', '--LAMBDA', '1.4142135623730951', '--route_barrier_eta', '3')
    zero_weights = ('--GAMA=0', '--THETA=0', '--LAMBDA=0', '--route_barrier_eta=0')
    alias_weights = ('--gama=0.25', '--theta', '2.5', '--lambda=1.4142135623730951', '--route-barrier-eta', '3')
    for threads in (1, 2):
        smoke(mapper, 'mingw_parameters_threads{}_custom'.format(threads), threads, fanout=0,
              switches=('--autoB', '--remainestimate', '--longcut=0') + custom_weights, backtrack=4)
        smoke(mapper, 'mingw_parameters_threads{}_zero'.format(threads), threads, switches=('--autoB',) + zero_weights)
        smoke(mapper, 'mingw_parameters_threads{}_aliases'.format(threads), threads, switches=('--autoB',) + alias_weights, route_mode='piecewise')
        smoke(mapper, 'mingw_parameters_threads{}_cluster'.format(threads), threads, cluster=1, switches=custom_weights)
        smoke(mapper, 'mingw_parameters_threads{}_lowq'.format(threads), threads, highq=False, switches=('--autoB',) + custom_weights)

    # Exercise the actual makefile and its dependencies using the built objects.
    obj_relative = os.path.relpath(out / 'obj', ROOT).replace('\\', '/')
    bin_relative = os.path.relpath(out / 'bin', ROOT).replace('\\', '/')
    make_command = [args.make, '--no-print-directory', '-n', 'CXX=' + args.compiler,
                    'OBJDIR=' + obj_relative, 'OUTDIR=' + bin_relative,
                    'TARGET=' + bin_relative + '/mapRelease.exe', 'GUROBI_CPP_SRCS=', 'GUROBI_LIBS=']
    code, text = execute(make_command, 'make_dependencies_before')
    if code: raise RuntimeError('Makefile dependency parsing failed')
    header = ROOT / 'auto_b.h'
    stat = header.stat()
    try:
        future_ns = max(stat.st_mtime_ns, time.time_ns()) + 2000000000
        os.utime(header, ns=(stat.st_atime_ns, future_ns))
        code, text = execute(make_command, 'make_dependencies_header_changed')
        if code or not all('-c ' + name + '.cpp' in text for name in ('montecarlo', 'multithreading')):
            raise RuntimeError('Makefile did not rebuild both users of auto_b.h')
        manifest['makefile_header_dependencies'] = 'PASS'
    finally:
        os.utime(header, ns=(stat.st_atime_ns, stat.st_mtime_ns))
    header = ROOT / 'frontier_guard.h'
    stat = header.stat()
    try:
        future_ns = max(stat.st_mtime_ns, time.time_ns()) + 2000000000
        os.utime(header, ns=(stat.st_atime_ns, future_ns))
        code, text = execute(make_command, 'make_dependencies_frontier_header_changed')
        if code or not all('-c ' + name + '.cpp' in text for name in ('montecarlo', 'multithreading', 'RunMapper')):
            raise RuntimeError('Makefile did not rebuild all frontier_guard.h users')
        manifest['frontier_header_dependencies'] = 'PASS'
    finally:
        os.utime(header, ns=(stat.st_atime_ns, stat.st_mtime_ns))

    header = ROOT / 'backtrack.h'
    stat = header.stat()
    try:
        future_ns = max(stat.st_mtime_ns, time.time_ns()) + 2000000000
        os.utime(header, ns=(stat.st_atime_ns, future_ns))
        code, text = execute(make_command, 'make_dependencies_backtrack_header_changed')
        if code or not all('-c ' + name + '.cpp' in text for name in ('montecarlo', 'multithreading')):
            raise RuntimeError('Makefile did not rebuild backtrack.h users')
        manifest['backtrack_header_dependencies'] = 'PASS'
    finally:
        os.utime(header, ns=(stat.st_atime_ns, stat.st_mtime_ns))

    if not args.skip_msbuild:
        msvc_bin = out / 'msvc/bin'
        msvc_obj = out / 'msvc/obj'
        msvc_bin.mkdir(parents=True, exist_ok=args.resume)
        msvc_obj.mkdir(parents=True, exist_ok=args.resume)
        command = [args.msbuild, str(ROOT / 'mapperfirst.vcxproj'), '/t:Rebuild', '/m:2',
                   '/p:TrackFileAccess=false', '/p:MinimalRebuildFromTracking=false',
                   '/p:Configuration=Release', '/p:Platform=x64', '/p:OutDir=' + str(msvc_bin) + '\\',
                   '/p:IntDir=' + str(msvc_obj) + '\\', '/verbosity:minimal', '/nologo']
        code, text = execute(command, 'msvc_build', timeout=300)
        if code: raise RuntimeError('Visual Studio Release build failed')
        msvc_mapper = msvc_bin / 'mapRelease.exe'
        manifest['msvc_binary_sha256'] = digest(msvc_mapper)
        smoke(msvc_mapper, 'msvc_serial_combined_max0', fanout=0, switches=fast_switches)
        smoke(msvc_mapper, 'msvc_parallel_all_switches', threads=2, switches=all_switches)
        smoke(msvc_mapper, 'msvc_parallel_144pe_max0', threads=2, pes=144, fanout=0, switches=fast_switches)
        smoke(msvc_mapper, 'msvc_parallel_cluster', threads=2, cluster=1)
        smoke(msvc_mapper, 'msvc_autoB_serial_smooth', switches=('--autoB',))
        smoke(msvc_mapper, 'msvc_autoB_parallel_smooth', threads=2, switches=fast_switches + ('--autoB',))
        smoke(msvc_mapper, 'msvc_autoB_serial_lowq', switches=('--autoB',), highq=False)
        smoke(msvc_mapper, 'msvc_autoB_parallel_144pe', threads=2, pes=144, fanout=0, switches=fast_switches + ('--autoB',))
        smoke(msvc_mapper, 'msvc_frontier_serial_max0', fanout=0, switches=fast_switches + ('--autoB', '--frontier-guard'))
        smoke(msvc_mapper, 'msvc_frontier_parallel_144pe', threads=2, pes=144, fanout=0, switches=fast_switches + ('--autoB', '--frontier-guard'))
        smoke(msvc_mapper, 'msvc_backtrack_serial_16', fanout=0, switches=guard_switches, backtrack=16)
        smoke(msvc_mapper, 'msvc_backtrack_parallel_16', threads=2, fanout=0, switches=guard_switches, backtrack=16)
        smoke(msvc_mapper, 'msvc_backtrack_parallel_144pe', threads=2, pes=144, fanout=0, switches=guard_switches, backtrack=8)
        smoke(msvc_mapper, 'msvc_backtrack_serial_lowq_implicit_fallback', fanout=0, switches=('--frontier-guard',), highq=False, backtrack=1)
        smoke(msvc_mapper, 'msvc_stridedback_serial_8x16', fanout=0, switches=guard_switches, backtrack=8, stride=16)
        smoke(msvc_mapper, 'msvc_stridedback_parallel_8x16', threads=2, fanout=0, switches=guard_switches, backtrack=8, stride=16)
        smoke(msvc_mapper, 'msvc_stridedback_parallel_144pe', threads=2, pes=144, fanout=0, switches=guard_switches, backtrack=8, stride=16)
        smoke(msvc_mapper, 'msvc_stridedback_lowq_equals', fanout=0, highq=False, backtrack=8, stride=16, stride_equals=True)
        smoke(msvc_mapper, 'msvc_stride_without_backtrack', fanout=0, stride=16)
        smoke(msvc_mapper, 'msvc_remain_serial', fanout=0, switches=('--remainestimate', '--autoB'))
        smoke(msvc_mapper, 'msvc_remain_parallel_144pe', threads=2, pes=144, fanout=0, switches=guard_switches + ('--remainestimate',))
        smoke(msvc_mapper, 'msvc_remain_lowq', highq=False, switches=('--remainestimate', '--autoB'))
        for threads in (1, 2):
            smoke(msvc_mapper, 'msvc_parameters_threads{}_custom'.format(threads), threads, fanout=0,
                  switches=('--autoB', '--remainestimate', '--longcut=0') + custom_weights, backtrack=4)
            smoke(msvc_mapper, 'msvc_parameters_threads{}_zero'.format(threads), threads, switches=('--autoB',) + zero_weights)
            smoke(msvc_mapper, 'msvc_parameters_threads{}_cluster'.format(threads), threads, cluster=1, switches=alias_weights)

    for name, value in manifest['source_hashes'].items():
        if digest(ROOT / name) != value: raise RuntimeError('Source changed during checks: ' + name)
    manifest.update(status='PASS', finished_at=dt.datetime.now(dt.timezone(dt.timedelta(hours=8))).isoformat())
    save()
    print('PASS all MCTS migration checks; artifacts=' + str(out), flush=True)
except BaseException as error:
    manifest.update(status='FAILED', error=str(error))
    save()
    raise
