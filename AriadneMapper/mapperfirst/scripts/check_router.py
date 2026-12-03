"""Router CLI, feature parity, independent map audit and mesh compatibility checks.

python scripts/check_router.py --mapper build/router_support/checks/bin/mapRelease.exe
"""
import argparse
import ast
import json
import os
from pathlib import Path
import shutil
import subprocess

from audit_mcts import audit_mapping, read_graph

ROOT = Path(__file__).resolve().parents[1]


def topology(width, kind):
    offsets = [(0,0),(1,0),(-1,0),(0,1),(0,-1)]
    if kind != 2:
        offsets += [(1,1),(1,-1),(-1,1),(-1,-1)]
    if kind == 0:
        offsets += [(2,0),(-2,0),(0,2),(0,-2)]
    matrix = [[0]*(width*width) for _ in range(width*width)]
    for r in range(width*width):
        for dx,dy in offsets:
            matrix[r][((r//width+dy)%width)*width+(r%width+dx)%width] = 1
    return matrix


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mapper', type=Path, required=True)
    parser.add_argument('--baseline', type=Path)
    parser.add_argument('--out', type=Path, default=ROOT/'build/router_support/router_checks')
    args = parser.parse_args()
    mapper, out = args.mapper.resolve(), args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    environment = dict(os.environ, ARIADNE_MCTS_SEED='20261006')
    for key in list(environment):
        if key.startswith('ARIADNE_MCTS_') and key != 'ARIADNE_MCTS_SEED': environment.pop(key)
    results = {'cli': [], 'mappings': {}, 'mesh_compatibility': {}}

    def run(binary, flags, cwd, name):
        answer = subprocess.run([str(binary)]+flags, cwd=str(cwd), env=environment,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=180)
        text = answer.stdout.decode('utf-8', errors='replace')
        (out/(name+'.log')).write_text(text, encoding='utf-8')
        return answer.returncode, text

    invalid = [(['--router', value], 'router_'+value) for value in ('-1','2','1.5','yes')]
    invalid += [(['--router-slots', value], 'slots_'+value) for value in ('0','1','3','-2','2147483648')]
    invalid += [(['--router-like', value], 'topology_'+value) for value in ('-1','3','0.5')]
    invalid += [(['--router','1','--cluster','1'], 'cluster'), (['--router','1','--II','2'], 'ii')]
    for option in ('--router','--router-slots','--router-like'):
        invalid += [([option], option[2:]+'_missing'), ([option+'='], option[2:]+'_empty'),
                    ([option,'1',option,'1'], option[2:]+'_duplicate')]
    for flags, name in invalid:
        code, log = run(mapper, flags+['--infile','unused.dot'], out, 'cli_'+name)
        if code != 1 or 'Cannot Open File' in log: raise RuntimeError('Invalid router CLI accepted: '+name)
        results['cli'].append(name)

    cases = [
        ('default', []), ('rollout', ['--rollout-routing']), ('lookahead', ['--child-lookahead']),
        ('fallback', ['--commit-fallback']), ('autob', ['--autoB']),
        ('frontier', ['--commit-fallback','--frontier-guard']), ('remain', ['--remainestimate']),
        ('backtrack', ['--backtrack','4']), ('stridedback', ['--backtrack','4','--stride','2']),
        ('piecewise', ['--route-cost-mode','piecewise']), ('max0', ['--max','0']),
        ('longcut0', ['--longcut','0','--remainestimate']),
        ('weights', ['--GAMA','0.25','--THETA','2.5','--LAMBDA','1.4','--route_barrier_eta','3']),
        ('all', ['--rollout-routing','--child-lookahead','--autoB','--remainestimate','--backtrack','4','--stride','2','--longcut','0','--max','0']),
        ('highq', ['--highq-only','--remainestimate','--autoB']),
        ('slots2', ['--router-slots','2','--remainestimate']),
        ('smooth', ['--route-cost-mode','smooth','--autoB','--remainestimate','--route_barrier_eta','3']),
    ]
    for kind, threads in ((k,t) for k in (1,2) for t in (1,2)):
        for name, switches in cases:
            label = ('router' if kind == 1 else 'router4') + '_t{}_{}'.format(threads,name)
            folder = out/label; folder.mkdir(exist_ok=True)
            fixture = 'router_small.dot' if name == 'slots2' else 'atax.ll.dot'
            shutil.copy2(ROOT/'tests/fixtures'/fixture,folder/'atax.ll.dot')
            flags = ['--infile','atax.ll.dot','--threads',str(threads),'--sim_num','30','--II','1',
                     '--cluster','0','--upper','16','--cgra_len','36','--rangesNum','1',
                     '--router','1','--router-like',str(kind)] + switches
            code, log = run(mapper, flags, folder, label)
            if code or 'validation success!' not in log: raise RuntimeError('Router feature failed: '+label)
            graph = read_graph(folder/'atax.ll.dot')
            max_fanout = int(switches[switches.index('--max')+1]) if '--max' in switches else 4
            slots = int(switches[switches.index('--router-slots')+1]) if '--router-slots' in switches else 16
            results['mappings'][label] = audit_mapping(folder/'atax.ll.dot.map',log,graph,
                topology(6,kind),max_fanout,16,12,router_slots=slots)
            print('PASS '+label,flush=True)

    for threads in (1,2):
        for capacity in (1,16):
            label='router_144pe_t{}_upper{}'.format(threads,capacity)
            folder=out/label;folder.mkdir(exist_ok=True)
            shutil.copy2(ROOT/'tests/fixtures/atax.ll.dot',folder/'atax.ll.dot')
            flags=['--infile','atax.ll.dot','--threads',str(threads),'--sim_num','60','--upper',str(capacity),
                   '--cgra_len','144','--rangesNum','1','--II','1','--cluster','0','--router','1',
                   '--remainestimate','--backtrack','4','--rollout-routing','--max','0']
            code,log=run(mapper,flags,folder,label)
            if code or 'validation success!' not in log: raise RuntimeError('Large/single-slot router array failed: '+label)
            results['mappings'][label]=audit_mapping(folder/'atax.ll.dot.map',log,read_graph(folder/'atax.ll.dot'),
                topology(12,1),0,capacity,144 if capacity==1 else 24,router_slots=16)
            print('PASS '+label,flush=True)

    for kind in (0,1,2):
        label='histogram_topology{}'.format(kind); folder=out/label; folder.mkdir(exist_ok=True)
        shutil.copy2(ROOT/'CsourceTest/result/nomerge/histogram.ll.dot',folder/'histogram.ll.dot')
        flags=['--infile','histogram.ll.dot','--threads','2','--sim_num','120','--upper','16',
               '--cgra_len','36','--rangesNum','1','--II','1','--cluster','0','--router','1',
               '--router-like',str(kind),'--remainestimate','--rollout-routing','--max','0','--longcut','0','--backtrack','8']
        code,log=run(mapper,flags,folder,label)
        if code or 'validation success!' not in log: raise RuntimeError('Histogram failed: '+label)
        results['mappings'][label]=audit_mapping(folder/'histogram.ll.dot.map',log,read_graph(folder/'histogram.ll.dot'),
            topology(6,kind),0,16,12,router_slots=16)
        print('PASS '+label,flush=True)

    if args.baseline:
        baseline=args.baseline.resolve()
        for threads in (1,2):
            for name,switches in (cases[0],cases[3],cases[6],cases[13]):
                label='mesh_t{}_{}'.format(threads,name); saved=[]
                for binary,suffix in ((baseline,'before'),(mapper,'after')):
                    folder=out/(label+'_'+suffix); folder.mkdir(exist_ok=True)
                    shutil.copy2(ROOT/'tests/fixtures/atax.ll.dot',folder/'atax.ll.dot')
                    flags=['--infile','atax.ll.dot','--threads',str(threads),'--sim_num','30','--highq-only']+switches
                    if suffix=='after': flags+=['--router','0']
                    code,log=run(binary,flags,folder,label+'_'+suffix)
                    if code or 'validation success!' not in log: raise RuntimeError('Mesh compatibility mapping failed')
                    saved.append((folder/'atax.ll.dot.map').read_bytes())
                if threads > 1 and saved[0]!=saved[1]: raise RuntimeError('Seeded parallel mesh mapping bytes changed: '+label)
                results['mesh_compatibility'][label] = ('identical mapping bytes' if threads > 1 else
                    'both maps validated; legacy serial RNG uses random_device')
                print('PASS '+label+' '+results['mesh_compatibility'][label],flush=True)
    (out/'report.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
    print('PASS router checks: '+str(out),flush=True)


if __name__ == '__main__': main()
