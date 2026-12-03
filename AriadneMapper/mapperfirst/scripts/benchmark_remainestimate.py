"""Run isolated 12x12x8, eight-neighbor NW/KMP checks for --remainestimate."""
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import datetime as dt
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import threading
import time

from audit_mcts import audit_mapping, digest, read_graph

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--run', type=Path, help='Validated run directory containing checks/manifest.json')
parser.add_argument('--out', type=Path, help='New output directory; existing results are never overwritten')
parser.add_argument('--inputs', type=Path, help='Directory containing nwno.ll.dot and kmp.ll.dot')
parser.add_argument('--topology', type=Path, help='144x144, eight-neighbor plus local topology text')
args = parser.parse_args()
RUN = (args.run or Path((ROOT / 'build/mcts_remainestimate/current.txt').read_text().strip())).resolve()
OUT = (args.out or RUN / 'experiment').resolve()
CHECKS = json.loads((RUN / 'checks/manifest.json').read_text(encoding='utf-8'))
assert CHECKS['status'] == 'PASS'
OUT.mkdir()
for folder in ('bin', 'source', 'runs'):
    (OUT / folder).mkdir()
binary = OUT / 'bin/mapRelease.exe'
shutil.copy2(RUN / 'checks/bin/mapRelease.exe', binary)
assert digest(binary) == CHECKS['mingw_binary_sha256']
for name, value in CHECKS['source_hashes'].items():
    assert digest(ROOT / name) == value
    shutil.copy2(ROOT / name, OUT / 'source' / name)
shutil.copy2(Path(__file__), OUT / 'benchmark.py')
shutil.copy2(ROOT / 'scripts/audit_mcts.py', OUT / 'audit_mcts.py')
sat = ROOT / 'build/topology_experiments/sat_noroute_12x12x8_8neighbor_20261007_122632_760072'
inputs = (args.inputs or sat / 'inputs').resolve()
topology = (args.topology or sat / 'topology_8neigh.txt').resolve()
links = [list(map(int, line.split())) for line in topology.read_text().splitlines()]
assert len(links) == 144 and all(sum(row) == 9 for row in links)
ZONE = dt.timezone(dt.timedelta(hours=8))
now = lambda: dt.datetime.now(ZONE).isoformat()
rows = [dict(benchmark=name, status='PENDING') for name in ('nwno', 'kmp')]
manifest = dict(status='RUNNING', started_at=now(), controller_pid=os.getpid(),
    binary_sha256=digest(binary), checks=str(RUN / 'checks/manifest.json'),
    timeout_seconds=1000, jobs=2, repeats_per_case=1,
    rng='production random_device; no fixed seeds or ARIADNE_MCTS overrides',
    timing='process start through exit, including parser, preprocessing, MCTS, routing, validation and output',
    config=dict(pe_count=144, upper=8, ls_count=24, neighbors=8, II=1, sim_num=1600,
        max_fanout=0, threads=1, highq_only=True, smooth=True, child_lookahead=True,
        autoB=True, remainestimate=True, frontier_guard=True, commit_fallback=True,
        rollout_routing=False, backtrack=0))
lock = threading.Lock()
def checkpoint():
    (OUT / 'results.json').write_text(json.dumps(rows, indent=2), encoding='utf-8')
    (OUT / 'manifest.json').write_text(json.dumps(manifest, indent=2), encoding='utf-8')
def one(row):
    name = row['benchmark']; directory = OUT / 'runs' / name; directory.mkdir()
    dot = directory / (name + '.ll.dot'); shutil.copy2(inputs / dot.name, dot)
    graph = read_graph(dot)
    command = [str(binary), '--infile', dot.as_posix(), '--threads', '1', '--sim_num', '1600',
        '--cgra_len', '144', '--upper', '8', '--II', '1', '--max', '0', '--rangesNum', '1',
        '--cluster', '0', '--highq-only', '--route-cost-mode', 'smooth', '--child-lookahead',
        '--autoB', '--remainestimate', '--backtrack', '0']
    environment = {key:value for key,value in os.environ.items() if not key.startswith('ARIADNE_MCTS_')}
    with lock:
        row.update(status='RUNNING', started_at=now(), command=command, input_sha256=digest(dot)); checkpoint()
    print('START ' + name, flush=True)
    process = None
    try:
        started = time.perf_counter()
        with (directory / 'mapper.log').open('wb') as log:
            process = subprocess.Popen(command, cwd=str(directory), env=environment, stdout=log, stderr=subprocess.STDOUT)
            with lock: row['pid'] = process.pid; checkpoint()
            try:
                code = process.wait(timeout=max(0, 1000-(time.perf_counter()-started)))
                status = 'PASS' if code == 0 else 'FAIL'
            except subprocess.TimeoutExpired:
                process.kill(); code = process.wait(); status = 'TIMEOUT'
        result = dict(status=status, exit_code=code, wall_seconds=time.perf_counter()-started, finished_at=now())
        text = (directory / 'mapper.log').read_text(encoding='utf-8', errors='replace')
        shape = [[int(n) for n in re.findall(r'-?\d+', line)] for line in
            (directory / 'CGRA_shape.txt').read_text().splitlines() if re.search(r'\d',line)]
        assert shape == [[1 if linked else 655360 for linked in row] for row in links]
        for flag in ('remainestimate','frontier-guard','commit-fallback','autoB'):
            assert '[mapper] ' + flag + '=1' in text
        automatic = re.search(r'\[autoB\].*?nodes=(\d+).*? B=([\d.eE+-]+)',text)
        result.update(processed_nodes=int(automatic[1]), B=float(automatic[2]))
        exhausted = re.findall(r'\[commit-fallback\] node=(\d+) all legal candidates exhausted',text)
        result['committed_nodes'] = result['processed_nodes'] if status=='PASS' else int(exhausted[-1]) if exhausted else None
        result['bottleneck_capacity_rejections'] = len(re.findall(r'reason=bottleneck-capacity ',text))
        if status=='PASS':
            assert 'validation success!' in text and 'Successfully mapped!' in text
            result.update(audit_mapping(Path(str(dot)+'.map'),text,graph,links,max_fanout=0,upper=8,ls_count=24))
        elif status=='FAIL':
            assert code==1 and 'Failed mapped!' in text
        with lock: row.update(result)
    except BaseException as error:
        if process is not None and process.poll() is None: process.kill(); process.wait()
        with lock: row.update(status='ERROR', error=str(error), finished_at=now())
    with lock:
        (directory / 'result.json').write_text(json.dumps(row,indent=2),encoding='utf-8'); checkpoint()
    print('{} {} wall={:.6f}s committed={} bottleneck_rejections={}'.format(name,row['status'],
        row.get('wall_seconds',0),row.get('committed_nodes'),row.get('bottleneck_capacity_rejections')),flush=True)
checkpoint()
with ThreadPoolExecutor(max_workers=2) as pool:
    for future in as_completed([pool.submit(one,row) for row in rows]): future.result()
manifest.update(status='COMPLETE' if all(row['status']!='ERROR' for row in rows) else 'COMPLETE_WITH_ERRORS',finished_at=now())
checkpoint()
print('COMPLETE ' + str(OUT),flush=True)
