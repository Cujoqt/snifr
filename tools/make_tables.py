"""Turns the design's font and boot animation data into C++ tables. Run from the repo root after a design change."""
import re, random, math, pathlib
import sys; sys.path.insert(0, 'tools')
from design import load
d = load()
F = d['FONT']; CH = d['CH']
out = ['// Made by tools/make_tables.py from the design files. Do not edit by hand.', '#pragma once', '#include <stdint.h>', 'namespace snifr {',
       '// AsciiFont8x16 from LovyanGFX, characters 32 to 126. See THIRD_PARTY.md.', 'static const uint8_t FONT8X16[95][16] = {']
for c in range(32, 127): out.append('  {' + ','.join('0x%02x' % v for v in F[c*16:c*16+16]) + '},')
out += ['};', 'static const char BOOT_CHARS[] = "%s";' % CH.replace('?', '\\?'),
        '// The characters the hound sniffs up: column, row, which sniff takes it, character, timing.',
        'struct Crumb { uint8_t x, y, wave; char ch; double j; };', 'static const Crumb CRUMBS[] = {']
for x, y, w, c, j in d['P']: out.append("  {%d,%d,%d,'%s',%r}," % (x, y, w, c, j))
out += ['};', '// The sneeze: angle, speed, delay, color (1 = Wi-Fi), character.', 'struct Drop { double a, v, wait; uint8_t wifi; char ch; };', 'static const Drop DROPS[] = {']
for i in range(70):
    r = random.Random(i*31); a = r.uniform(-1.25, .12); v = r.uniform(14, 34); w = r.random()*.15; p = r.random() < .5
    out.append("  {%r,%r,%r,%d,'%s'}," % (a, v, w, p, r.choice(CH)))
out += ['};', '}  // namespace snifr', '']
p = pathlib.Path('lib/snifr_core/src/tables.h'); s = '\n'.join(out)
if '--check' in sys.argv: sys.exit(0 if p.read_text() == s else 'tables.h is out of date: run python3 tools/make_tables.py')
p.write_text(s)
