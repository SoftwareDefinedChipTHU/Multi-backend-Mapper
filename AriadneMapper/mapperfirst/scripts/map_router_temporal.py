"""Generate and independently audit all temporal-array fixture maps for routers."""
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

from audit_mcts import audit_mapping, read_graph
from check_router import topology

ROOT = Path(__file__).resolve().parents[1]
SIMULATOR = ['ataxno', 'gemmno', 'spmvno', 'k2mmno', 'k3mmno', 'fftno', 'mno', 'kmpno', 'nwno']
CSOURCE = ['autodecoder', 'covariance', 'get_tanh', 'histogram', 'robot', 'schedule', 'triangular', 'viterbi']
SUCCESS = ['bm25', 'enns_flat', 'hybrid_topk', 'lexrank']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mapper', type=Path, default=ROOT/'x64/Release/mapRelease.exe')
    parser.add_argument('--hardware', type=Path, default=ROOT/'build/router_support/hardware')
    parser.add_argument('--out', type=Path, default=ROOT/'build/router_support/temporal_maps')
    parser.add_argument('--resume', action='store_true', help='Keep previously audited successful maps')
    parser.add_argument('--sim-num', type=int, default=1200)
    args = parser.parse_args()
    mapper, hardware, out = args.mapper.resolve(), args.hardware.resolve(), args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    previous = json.loads((out/'report.json').read_text()) if args.resume and (out/'report.json').exists() else {}
    report = {'status': 'RUNNING', 'mapper_sha256': hashlib.sha256(mapper.read_bytes()).hexdigest(), 'cases': {}}
    jobs = [(k, b, hardware/d) for k in (1, 2) for names, d in
            ((SIMULATOR, 'simulator/benchmark'), (CSOURCE, 'CsourceTest/result/nomerge'), (SUCCESS, 'successMap'))
            for b in names]

    def run(job):
        kind, benchmark, source = job
        label = 'topology{}_{}'.format(kind, benchmark)
        folder = out/('topology'+str(kind))/benchmark
        folder.mkdir(parents=True, exist_ok=True)
        dot = folder/(benchmark+'.ll.dot')
        prior = previous.get('cases',{}).get(label,{})
        if prior.get('status') == 'PASS' and dot.with_name(dot.name+'.map').exists() and \
                prior.get('dot_sha256') == hashlib.sha256((source/dot.name).read_bytes()).hexdigest() and \
                prior.get('map_sha256') == hashlib.sha256(dot.with_name(dot.name+'.map').read_bytes()).hexdigest():
            return label, prior
        shutil.copy2(source/dot.name, dot)
        graph = read_graph(dot)
        result = {'status': 'FAILED', 'attempts': [], 'dot_sha256': hashlib.sha256(dot.read_bytes()).hexdigest()}
        for attempt, simulations in enumerate((args.sim_num,)):
            environment = dict(os.environ)
            for key in list(environment):
                if key.startswith('ARIADNE_MCTS_'): environment.pop(key)
            environment['ARIADNE_MCTS_SEED'] = str(20261006+attempt)
            flags = ['--infile', dot.name, '--II', '1', '--cluster', '0', '--cgra_len', '36',
                     '--upper', '16', '--router', '1', '--router-slots', '16', '--router-like', str(kind),
                     '--threads', '2', '--sim_num', str(simulations), '--rangesNum', '1',
                     '--max', '0', '--longcut', '0', '--remainestimate', '--rollout-routing',
                     '--backtrack', '0']
            log_path = folder/('sim'+str(simulations)+'_no_backtrack.log')
            with log_path.open('wb') as output:
                completed = subprocess.run([str(mapper)]+flags, cwd=str(folder), env=environment,
                                           stdout=output, stderr=subprocess.STDOUT)
            log = log_path.read_text(encoding='utf-8',errors='replace')
            result['attempts'].append({'simulations': simulations, 'exit_code': completed.returncode,
                                       'flags': flags,'log':str(log_path)})
            if completed.returncode or 'validation success!' not in log: continue
            result['audit'] = audit_mapping(dot.with_name(dot.name+'.map'), log, graph,
                                            topology(6, kind), 0, 16, 12, router_slots=16)
            result['status'] = 'PASS'
            result['map_sha256'] = hashlib.sha256(dot.with_name(dot.name+'.map').read_bytes()).hexdigest()
            break
        return label, result

    with ThreadPoolExecutor(max_workers=2) as pool:
        futures = {pool.submit(run, job): job for job in jobs}
        for future in as_completed(futures):
            job = futures[future]
            try: label, result = future.result()
            except Exception as error:
                label = 'topology{}_{}'.format(job[0], job[1])
                result = {'status': 'FAILED', 'error': str(error)}
            report['cases'][label] = result
            (out/'report.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
            print(result['status']+' '+label, flush=True)
    report['status'] = 'PASS' if all(c['status']=='PASS' for c in report['cases'].values()) else 'FAILED'
    (out/'report.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    if report['status'] != 'PASS': raise SystemExit(1)


if __name__ == '__main__': main()
