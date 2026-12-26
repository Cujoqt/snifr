"""Packs a made-up map export and has the board's own code read it back."""
import json, pathlib, subprocess, sys, tempfile
sys.path.insert(0, 'tools')
import camera_list as c
def node(i, la, lo, **t): return {'type': 'node', 'id': i, 'lat': la, 'lon': lo, 'tags': {'man_made': 'surveillance', 'surveillance:type': 'ALPR', **{k.replace('__', ':'): v for k, v in t.items()}}}
assert c.facing({'direction': 'NE'}) == 45 and c.facing({'camera:direction': '90;270'}) == 90 and c.facing({'direction': '350-10'}) == 0 and c.facing({'direction': '45-90'}) == 67.5
assert c.facing({}) is None and c.facing({'direction': 'forward'}) is None and c.facing({'direction': '360'}) == 0
assert c.kind({'manufacturer': 'Flock Safety'}) == 1 and c.kind({'brand': 'Motorola'}) == 2 and c.kind({}) == 0
els = [node(1, 40.01, -100, manufacturer='Flock Safety', direction='90'), node(2, 39.9899, -100, brand='Motorola'), node(3, 40, -99.98), node(3, 40, -99.98), node(4, -33.5, 151.2),
       {'type': 'node', 'id': 5, 'lat': 40, 'lon': -100, 'tags': {'surveillance:type': 'camera'}}, {'type': 'way', 'id': 6}]
with tempfile.TemporaryDirectory() as d:
    d = pathlib.Path(d); (d / 'x.json').write_text(json.dumps({'osm3s': {'timestamp_osm_base': '2026-12-20T01:02:03Z'}, 'elements': els}))
    subprocess.run([sys.executable, 'tools/camera_list.py', 'pack', str(d / 'x.json'), '--out', str(d / 'c.bin')], check=True, stdout=subprocess.DEVNULL)
    out = subprocess.run(['build/show_nearest', str(d / 'c.bin'), '40', '-100'], check=True, capture_output=True, text=True).stdout.split('\n')
    bad = d / 'bad.json'; bad.write_text(json.dumps({'remark': 'runtime error: timed out', 'elements': els}))
    assert subprocess.run([sys.executable, 'tools/camera_list.py', 'pack', str(bad), '--out', str(d / 'no.bin')], capture_output=True).returncode and not (d / 'no.bin').exists()
assert out[0] == '4 cameras, 20261220', out
assert out[1:4] == ['1112 m N kind 1 faces 90', '1123 m S kind 2 faces -1', '1704 m E kind 0 faces -1'], out
print('camera list script: ok')
