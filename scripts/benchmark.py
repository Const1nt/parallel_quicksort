#!/usr/bin/env python3
import os
from pathlib import Path
import subprocess

RUNS = 5
BASE_SEED = 42521167

bench = Path(__file__).resolve().parents[1] / 'build/release/bench'
times = {'seq': [], 'par': []}

for run in range(RUNS):
    for mode in (['seq', 'par'] if run % 2 == 0 else ['par', 'seq']):
        env = {**os.environ, 'PARLAY_NUM_THREADS': '1' if mode == 'seq' else '4'}
        row = subprocess.check_output(
            [str(bench), mode, str(BASE_SEED + run)], env=env, text=True).strip().split(',')
        times[mode].append(float(row[4]))
        print(f'{run + 1} {mode}: {row[4]} s', flush=True)

seq = sum(times['seq']) / RUNS
par = sum(times['par']) / RUNS
print(f'seq: {seq:.6f} s, par: {par:.6f} s, speedup: {seq / par:.2f}x')
