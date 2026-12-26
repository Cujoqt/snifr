#!/usr/bin/env python3
"""Makes the reported camera list that Snifr shows, and loads it onto the main board.

  python3 tools/camera_list.py download            download US plate readers, write cameras.bin
  python3 tools/camera_list.py pack export.json    or pack a JSON file exported from overpass-turbo.eu
  python3 tools/camera_list.py load --port COM5    copy cameras.bin to the main board over USB

Run it by hand now and then, not on a schedule: the map server is shared and run by volunteers.
Data (c) OpenStreetMap contributors, ODbL (openstreetmap.org/copyright). If you share cameras.bin, it keeps that licence.
Many of these cameras were mapped by people using DeFlock (deflock.org). A reported camera may be gone, and many are missing.
"""
import argparse, datetime, json, math, pathlib, re, struct, subprocess, sys, urllib.parse, urllib.request, zlib

SERVER = 'https://overpass-api.de/api/interpreter'
QUERY = '''[out:json][timeout:600];
area["ISO3166-1"="{country}"]["boundary"="administrative"]["admin_level"="2"]->.a;
node["man_made"="surveillance"]["surveillance:type"="ALPR"](area.a);
out body qt;'''
CREDIT = b'(c) OpenStreetMap contributors, ODbL'
WORDS = {w: i * 22.5 for i, w in enumerate('N NNE NE ENE E ESE SE SSE S SSW SW WSW W WNW NW NNW'.split())}
PARTITION_AT, PARTITION_SIZE = 0x310000, 0x400000  # "cameras" in partitions.csv


def facing(tags):
    """First direction as degrees, or None."""
    v = (tags.get('camera:direction') or tags.get('direction') or '').split(';')[0].strip().upper()
    if v in WORDS: return WORDS[v]
    m = re.fullmatch(r'(\d+(?:\.\d+)?)(?:\s*-\s*(\d+(?:\.\d+)?))?\s*°?', v)
    if not m: return None
    a = float(m[1])
    if m[2]: a += (float(m[2]) - a) % 360 / 2  # a range such as 45-90: its middle
    return a % 360


def kind(tags):
    """0 unknown brand, 1 tagged Flock, 2 tagged as another brand."""
    v = ' '.join(tags.get(k, '') for k in ('manufacturer', 'brand', 'surveillance:brand', 'model')).strip().lower()
    return 0 if not v or v in ('unknown', 'yes') else 1 if 'flock' in v else 2


def pack(elements, date):
    cams, seen = [], set()
    for e in elements:
        t = e.get('tags', {})
        if e.get('type') != 'node' or 'lat' not in e or t.get('surveillance:type', '').upper() != 'ALPR' or e['id'] in seen: continue
        seen.add(e['id'])
        d = facing(t)
        lat, lon = round(e['lat'] * 1e6), round(e['lon'] * 1e6)
        cams.append((lat // 100000, lon, lat, 255 if d is None else int(d / 2), kind(t)))
    cams.sort()
    first = cams[0][0] if cams else 0
    rows = cams[-1][0] - first + 1 if cams else 0
    starts = [0] * (rows + 1)
    for c in cams: starts[c[0] - first + 1] += 1
    for i in range(rows): starts[i + 1] += starts[i]
    body = struct.pack('<%dI' % len(starts), *starts) + b''.join(struct.pack('<iiBB', la, lo, d, k) for _, lo, la, d, k in cams)
    head = struct.pack('<8sHHIIhH', b'SNIFRCAM', 1, 10, len(cams), date, first, rows)
    return head + struct.pack('<I36s', zlib.crc32(body, zlib.crc32(head)), CREDIT) + body, cams


def download(country):
    print('Asking the OpenStreetMap server. This can take a few minutes.')
    body = urllib.parse.urlencode({'data': QUERY.format(country=country)}).encode()
    q = urllib.request.Request(SERVER, body, {'User-Agent': 'camera-list-script/1.0 (run by hand)'})
    with urllib.request.urlopen(q, timeout=900) as r: return json.load(r)


def save(data, out):
    if data.get('remark'): sys.exit('The server did not finish: ' + data['remark'] + '\nTry again later. Nothing was written.')
    stamp = data.get('osm3s', {}).get('timestamp_osm_base', '')[:10] or datetime.date.today().isoformat()
    blob, cams = pack(data.get('elements', []), int(stamp.replace('-', '')))
    if not cams: sys.exit('No plate readers in that answer. Nothing was written.')
    if len(blob) > PARTITION_SIZE: sys.exit('The list is too big for the space kept for it on the board. Nothing was written.')
    pathlib.Path(out).write_bytes(blob)
    n = [sum(c[4] == k for c in cams) for k in range(3)]
    print(f'{out}: {len(cams)} cameras as of {stamp} ({n[1]} tagged Flock, {n[2]} another brand, {n[0]} no brand), {len(blob) / 1e6:.2f} MB')
    print('Data (c) OpenStreetMap contributors, ODbL')


def load(path, port):
    blob = pathlib.Path(path).read_bytes()
    if blob[:8] != b'SNIFRCAM': sys.exit(path + ' is not a camera list.')
    cmd = [sys.executable, '-m', 'esptool', '--chip', 'esp32s3'] + (['--port', port] if port else []) + ['write_flash', hex(PARTITION_AT), path]
    print(' '.join(cmd))
    if subprocess.run(cmd).returncode: sys.exit('Loading failed. If esptool is missing, run: pip install esptool')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = p.add_subparsers(dest='do', required=True)
    a = s.add_parser('download'); a.add_argument('--country', default='US', help='two-letter country code'); a.add_argument('--out', default='cameras.bin')
    a = s.add_parser('pack'); a.add_argument('json'); a.add_argument('--out', default='cameras.bin')
    a = s.add_parser('load'); a.add_argument('file', nargs='?', default='cameras.bin'); a.add_argument('--port')
    o = p.parse_args()
    if o.do == 'download':
        if not re.fullmatch('[A-Z]{2}', o.country): sys.exit('Use a two-letter country code such as US.')
        save(download(o.country), o.out)
    elif o.do == 'pack': save(json.loads(pathlib.Path(o.json).read_text(encoding='utf-8')), o.out)
    else: load(o.file, o.port)


if __name__ == '__main__': main()
