"""Compares the screens drawn by the C++ code with the approved design. Usage: python3 tools/compare.py <folder of .565 files>"""
import sys, pathlib; sys.path.insert(0, 'tools')
import numpy as np
from design import load, load_scope
d = load(); s = load_scope(); O = pathlib.Path(sys.argv[1])
def mine(n):
    v = np.fromfile(O / (n + '.565'), '<u2').reshape(320, 240).astype(int); r, g, b = v >> 11, v >> 5 & 63, v & 31
    return np.stack([r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2], -1)
def diff(n, im): return int((mine(n) != np.asarray(im.convert('RGB')).astype(int)).any(-1).sum())
bad = 0
def check(n, im, allow=0):
    global bad
    k = diff(n, im)
    if k > allow: bad += 1; print('DIFFERENT', n, k, 'pixels')
    return k
n = 0
for f, _, g in d['SCREENS'] + d['WARN']: check(f, g.img(1)); n += 1
for i in range(180): check('boot%03d' % i, d['boot'](i / 15).img(1)); n += 1
worst = max(check('scope%03d' % i, s['scope'](i / 15), 77) for i in range(0, 270, 3)); n += 90  # 0.1% for rounding on the sweep
print(n, 'pictures compared,', bad, 'different, worst radar rounding', worst, 'of 76800 pixels'); sys.exit(bad > 0)
