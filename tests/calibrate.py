#!/usr/bin/env python3
"""FAKE5 against a Take 5 measured with C0PYC4T: the envelope times and the cutoff curve (dsp/EnvCal.h) moved,
round after round, until C0PYC4T measures the plugin as it measured the Take 5.
  tests/calibrate.py <take5 profile.json (envelopes)> <take5 profile.json (filter)> <c0pyc4t/core> [rounds]"""
import json, math, os, re, subprocess, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
ENVP, FILTP, CORE = sys.argv[1], sys.argv[2], sys.argv[3]
ROUNDS = int(sys.argv[4]) if len(sys.argv) > 4 else 4
KNOB = [0, 8, 17, 25, 33, 42, 50, 58, 67, 75, 83, 92, 100]   # (the plan's names for k/12)


def value(s):
    a = s.get('analysis') or {}
    g = lambda k: a.get(k) or 0
    t = s['test']
    if t == 'filter': return 0 if a.get('cutoffBeyond') else g('cutoffHz')
    if t == 'amp_attack': return g('riseMs')
    if t == 'amp_decay': return g('decay60Ms') or g('decayMs') * 3
    if t == 'amp_release': return g('release60Ms') or g('releaseMs') * 3
    return None


def profile(p):
    return {s['name'].strip(): value(s) for s in json.load(open(p))['steps']}


def read_header():
    t = open(os.path.join(ROOT, 'dsp/EnvCal.h')).read()
    rows = [[float(v) for v in re.findall(r'(-?\d+\.\d+)f', r)] for r in re.findall(r'\{([^{}]*)\}', t.split('ENV_CAL')[1].split(';')[0])]
    cut = [float(v) for v in re.findall(r'(-?\d+\.\d+)f', t.split('CUT_CAL')[1].split(';')[0])]
    return rows, cut


def write_header(rows, cut):
    head = open(os.path.join(ROOT, 'dsp/EnvCal.h')).read().split('static const float ENV_CAL')[0]
    t = head + 'static const float ENV_CAL[3][13] = {\n' + ',\n'.join('    {' + ', '.join(f'{v:.4f}f' for v in r) + '}' for r in rows) + '};\n'
    t += 'static const float CUT_CAL[4] = {' + ', '.join(f'{v:.6f}f' for v in cut) + '};\n'
    open(os.path.join(ROOT, 'dsp/EnvCal.h'), 'w').write(t)


def measure():
    exe = '/tmp/f5measure'
    src = ['tests/measure.cpp', 'dsp/Engine.cpp', 'dsp/Params.cpp', 'dsp/Presets.cpp', 'dsp/SyxImport.cpp', CORE + '/Copycat.cpp']
    subprocess.run(['g++', '-O2', '-std=c++17', '-D_USE_MATH_DEFINES', '-Idsp', '-I' + CORE, *src, '-o', exe], cwd=ROOT, check=True)
    out = subprocess.run([exe], capture_output=True, text=True, check=True).stdout
    return {l.split('\t')[0].strip(): float(l.split('\t')[1]) for l in out.splitlines() if '\t' in l}


hw_env, hw_cut = profile(ENVP), profile(FILTP)
STAGES = ['AMP ATTACK', 'AMP DECAY', 'AMP RELEASE']
for rnd in range(ROUNDS + 1):
    pl = measure()
    rows, cut = read_header()
    err = []
    for si, st in enumerate(STAGES):
        for k, kn in enumerate(KNOB):
            n = f'{st} {kn} %'
            h, p = hw_env.get(n), pl.get(n)
            if not h or not p or h < 15 or p < 15:   # (under 15 ms: the measurement's own floor)
                continue
            r = math.log2(h / p)
            err.append(abs(r))
            if rnd < ROUNDS:
                rows[si][k] += 0.85 * r
    # the cutoff: where both are measured, the curve moved by their ratio and fitted again
    xs, ys = [], []
    for n, h in hw_cut.items():
        m = re.match(r'CUTOFF (\d+) %  RESO 0 %$', n)
        if not m or not h or not pl.get(n): continue
        x = round(int(m.group(1)) / 100 * 32) / 32
        if x < 0.12 or x > 0.92: continue
        c0 = np.polyval(cut, x)
        xs.append(x); ys.append(c0 + math.log2(h / pl[n]))
        err.append(abs(math.log2(h / pl[n])))
    print(f'round {rnd}: mean |error| {np.mean(err):.3f} octaves, worst {np.max(err):.3f}')
    if rnd < ROUNDS:
        cut = list(np.polyfit(xs, ys, 3))
        # (smooth and monotonic: each stage's table never falls)
        for r in rows:
            for k in range(1, 13):
                r[k] = max(r[k], r[k - 1] + 0.05)
        write_header(rows, cut)
for st in STAGES:
    print(st, ' '.join(f'{kn}%:{hw_env.get(f"{st} {kn} %") or 0:.0f}/{pl.get(f"{st} {kn} %") or 0:.0f}' for kn in KNOB))
print('CUTOFF', ' '.join(f'{n.split()[1]}:{h:.0f}/{pl.get(n, 0):.0f}' for n, h in hw_cut.items() if re.match(r'CUTOFF (\d+) %  RESO 0 %$', n) and h)[:900])
