"""Loads the design's own drawing code (design/snifr.py, design/scope.py), so tests can compare against it."""
import pathlib, sys, types
D = pathlib.Path(__file__).resolve().parent.parent / 'design'
def flick(i, k):  # same as flicker() in boot.cpp, in place of Python's random numbers
    x = (i * 2654435761 ^ k * 2654462209) & 0xffffffff; x ^= x >> 15; x = x * 0x2c1b3c6d & 0xffffffff; return x ^ x >> 12
def load():
    s = (D / 'snifr.py').read_text()
    s = s.replace("open(S+'a8.h')", "open(%r)" % str(D / 'AsciiFont8x16-from-LovyanGFX.h'))
    old = "if random.Random(i*991+int(t*7.5)).random()<.12: c=random.Random(i+int(t*7.5)).choice(CH)"
    assert old in s, 'the boot animation changed: check tools/design.py'
    s = s.replace(old, "f=flick(i,int(t*7.5)); c=CH[(f>>8)%len(CH)] if f%100<12 else c")
    m = types.ModuleType('snifr'); m.flick = flick; exec(compile(s, 'snifr.py', 'exec'), m.__dict__); sys.modules['snifr'] = m
    return m.__dict__
def load_scope():
    load(); m = types.ModuleType('scope'); exec(compile((D / 'scope.py').read_text(), 'scope.py', 'exec'), m.__dict__); return m.__dict__
