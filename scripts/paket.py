#!/usr/bin/env python3
"""STL -> komplettes Paket fuer den Bambu Lab X2D: 3MF, drei Bilder, Beschreibung, Pruefbericht.
Aufruf: python3 paket.py teil.stl --name "Teilname" --studio <squashfs-root> --aus <ordner> [--brim 5] [--platte "Textured PEI Plate"] [--farbe R G B]
"""
import argparse, io, json, os, re, shutil, struct, subprocess, sys, tempfile, zipfile
from PIL import Image

a = argparse.ArgumentParser()
a.add_argument('stl'); a.add_argument('--name', required=True)
a.add_argument('--studio', required=True); a.add_argument('--aus', required=True)
a.add_argument('--brim', type=float, default=5); a.add_argument('--platte', default='Textured PEI Plate')
a.add_argument('--farbe', nargs=3, default=['0.93', '0.27', '0.045'])
o = a.parse_args()
here = os.path.dirname(os.path.abspath(__file__))
studio, aus, stl = map(os.path.abspath, (o.studio, o.aus, o.stl))
os.makedirs(aus, exist_ok=True)
w = tempfile.mkdtemp()

# 1. STL pruefen: Masse und geschlossene Oberflaeche
b = open(stl, 'rb').read()
n = struct.unpack('<I', b[80:84])[0] if len(b) >= 84 else 0
if len(b) == 84 + 50 * n:
    v = [struct.unpack_from('<3f', b, 84 + 50 * i + 12 + 12 * k) for i in range(n) for k in range(3)]
else:
    v = [tuple(map(float, m)) for m in re.findall(r'vertex\s+(\S+)\s+(\S+)\s+(\S+)', b.decode('ascii', 'ignore'))]
if not v: sys.exit('STL ist leer oder unlesbar')
masse = [max(p[i] for p in v) - min(p[i] for p in v) for i in range(3)]
kanten = {}
for i in range(0, len(v), 3):
    t = [tuple(round(c, 4) for c in p) for p in v[i:i + 3]]
    for k in range(3):
        e = frozenset((t[k], t[(k + 1) % 3])); kanten[e] = kanten.get(e, 0) + 1
offen = sum(c != 2 for c in kanten.values())
if offen: sys.exit(f'STL ist nicht geschlossen: {offen} fehlerhafte Kanten')
if max(masse[0], masse[1]) + 2 * o.brim > 235 or masse[2] > 250:
    sys.exit(f'Teil evtl. zu gross fuer den X2D, bitte pruefen: {masse}')

# 2. X2D-Profile zusammenfuehren
P = os.path.join(studio, 'resources/profiles/BBL'); idx = {}
for d in ('machine', 'process', 'filament'):
    for r, _, fs in os.walk(os.path.join(P, d)):
        for f in fs:
            if f.endswith('.json'):
                j = json.load(open(os.path.join(r, f)))
                if 'name' in j: idx[(d, j['name'])] = j
def flat(d, name):
    j = dict(idx[(d, name)])
    res = flat(d, j['inherits']) if j.get('inherits') else {}
    for i in j.get('include', []):
        res.update({k: x for k, x in flat(d, i).items() if k not in ('name', 'type', 'inherits', 'instantiation', 'from', 'setting_id', 'include')})
    res.update(j); return res
for d, name, out in (('machine', 'Bambu Lab X2D 0.4 nozzle', 'm'), ('process', '0.20mm Standard @BBL X2D', 'p'), ('filament', 'Bambu PLA Basic @BBL X2D 0.4 nozzle', 'f')):
    j = flat(d, name); j['from'] = 'system'; j.pop('inherits', None); j.pop('include', None)
    if out == 'p':
        j['curr_bed_type'] = o.platte
        j['brim_type'] = 'outer_only' if o.brim else 'no_brim'; j['brim_width'] = str(o.brim)
    json.dump(j, open(f'{w}/{out}.json', 'w'))

# 3. Slicen
shutil.copy(stl, f'{w}/model.stl')
log = subprocess.run([f'{studio}/AppRun', '--load-settings', 'm.json;p.json', '--load-filaments', 'f.json', '--curr-bed-type', o.platte,
    '--arrange', '1', '--orient', '0', '--slice', '0', '--export-3mf', 'out.gcode.3mf', 'model.stl'], cwd=w, capture_output=True, text=True)
if not os.path.exists(f'{w}/result.json'): sys.exit('Slicen fehlgeschlagen:\n' + (log.stdout + log.stderr)[-1500:])
res = json.load(open(f'{w}/result.json'))
if res['return_code'] != 0: sys.exit('Slicen fehlgeschlagen: ' + res['error_string'])
src = zipfile.ZipFile(f'{w}/out.gcode.3mf')
g = src.read('Metadata/plate_1.gcode').decode('utf-8', 'ignore')
if not re.search(r'^M141 S0\b', g, re.M) or re.search(r'^M1[49]1 S[1-9]', g, re.M):
    sys.exit('Bauraumheizung ist bei PLA nicht sicher aus, G-Code pruefen')
zeit = re.search(r'total estimated time: ([^\n;]+)', g).group(1).strip()
gramm = float(re.search(r'total filament weight \[g\] : ([\d.]+)', g).group(1))

# 4. Bilder
subprocess.run(['gcc', '-O3', '-march=native', '-ffast-math', '-fopenmp', f'{here}/titelbild.c', '-o', f'{w}/tb', '-lm'], check=True)
bilder = {}
for titel, az, el in (('Titelbild', 32, 34), ('Draufsicht', 0, 80), ('Seitenansicht', 0, 8)):
    subprocess.run([f'{w}/tb', stl, f'{w}/{titel}.ppm', *o.farbe, str(az), str(el)], check=True)
    bilder[titel] = Image.open(f'{w}/{titel}.ppm'); bilder[titel].save(f'{aus}/{o.name} {titel}.png')

# 5. Titelbild in die 3MF einbauen
out = zipfile.ZipFile(f'{aus}/{o.name} X2D.3mf', 'w', zipfile.ZIP_DEFLATED)
for i in src.namelist():
    data = src.read(i)
    if i == 'Metadata/model_settings.config' and b'thumbnail_file' not in data:
        data = data.replace(b'<plate>', b'<plate>\n    <metadata key="thumbnail_file" value="Metadata/plate_1.png"/>', 1)
    if i == '[Content_Types].xml' and b'Extension="png"' not in data:
        data = data.replace(b'</Types>', b' <Default Extension="png" ContentType="image/png"/>\n</Types>')
    if not i.endswith(('plate_1.png', 'plate_1_small.png')): out.writestr(i, data)
for name, size in (('plate_1.png', (512, 384)), ('plate_1_small.png', (128, 96))):
    f = io.BytesIO(); bilder['Titelbild'].resize(size, Image.LANCZOS).save(f, 'PNG'); out.writestr('Metadata/' + name, f.getvalue())
out.close()
shutil.copy(stl, f'{aus}/{o.name}.stl')

# 6. Beschreibung
m = ' x '.join(f'{x:.1f}'.replace('.', ',') for x in masse)
brim = f'{o.brim:g} mm Brim' if o.brim else 'kein Brim'
open(f'{aus}/{o.name} Beschreibung.md', 'w').write(f"""# Titel
{o.name}

# Beschreibung
TODO: zwei bis drei Saetze zu Zweck und Entstehung.

Aussenmasse: {m} mm. Die Bilder sind gerenderte Ansichten.

# Druckanleitung
- Drucker: Bambu Lab X2D, 0,4-mm-Duese
- Material: Bambu PLA Basic, einfarbig
- Schichthoehe 0,20 mm, {res['wall_loops']} Waende, {res['sparse_infill_density']:g} % Fuellung
- {brim}, {o.platte}, Bauraumheizung aus
- Dauer: {zeit}, ca. {gramm:.0f} g
""")
print(json.dumps({'masse_mm': masse, 'zeit': zeit, 'gramm': gramm, 'geschlossen': True, 'bauraumheizung': 'aus'}))
