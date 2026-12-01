"""Own shiny models of the Gen 4 species (0.8.12, converter 0.2.14; docs/GEN4_USUM.md "Own shiny models"): draws Gen 4 models normal and shiny with the game's
own loader (XD_RENDER_ICON=pokemon:<model row>[:shiny], as the summary screen loads them) from an Ultra Sun / Ultra Moon models layer and a Gen 4 pack, checks
that the game took every own shiny archive of the layer (log lines of mods_boot.cpp AddLooksShinyArchives / gen57_pack.cpp ApplyLooksShinyModels) and that each
species with one looks different shiny, and puts normal | shiny side by side in a sheet. Game data: the pictures stay under build\\.

  python tools/n3ds/gen4_shiny_check.py --exe <xd.exe> --usum <extra_assets\\usum> --gen4 <extra_assets\\usum_gen4 or pbr_gen4> --out <folder> [--disc <iso>]
         [--compare <another usum layer: a third column, e.g. one made by 0.8.11>]
Exit 0 = all good. Every run is muted, off screen, with its own settings / card / cache / APPDATA (copies of the two packs in <out>)."""
import argparse, os, re, shutil, subprocess, sys

ap = argparse.ArgumentParser()
ap.add_argument('--exe', required=True)
ap.add_argument('--usum', required=True)
ap.add_argument('--gen4', required=True)
ap.add_argument('--out', required=True)
ap.add_argument('--compare')
ap.add_argument('--disc', default='')
a = ap.parse_args()


def be32(d, o):
    return int.from_bytes(d[o:o + 4], 'big')



toc = open(os.path.join(a.gen4, 'files', 'GSfsys.toc'), 'rb').read()
n, g = be32(toc, 8), be32(toc, 0x10)
group_of = {}
for i in range(n):
    at = be32(toc, g + 16 * i + 4)
    group_of[toc[at:toc.index(b'\0', at)].decode().lower()] = be32(toc, g + 16 * i)
row_of = {}
for line in open(os.path.join(a.gen4, 'tables.txt')):
    p = line.split()
    if len(p) == 4 and p[0] == 'pkx':
        row_of[int(p[2])] = int(p[1])
models = []
for f in sorted(os.listdir(os.path.join(a.usum, 'files'))) if os.path.isdir(os.path.join(a.usum, 'files')) else []:
    m = re.match(r'pkx_g4_(.+)_s\.fsys$', f.lower())
    if m and group_of.get('pkx_g4_' + m.group(1)) in row_of:
        models.append((m.group(1), row_of[group_of['pkx_g4_' + m.group(1)]]))
if not models:
    print('FAILED: the layer has no own shiny archives of Gen 4 species (files/pkx_g4_*_s.fsys): made by a converter before 0.2.14?')
    sys.exit(1)


def run(label, layer):
    w = os.path.join(a.out, label)
    shutil.rmtree(w, ignore_errors=True)
    for d in ('settings/extra_assets', 'card', 'cache', 'pics', 'appdata'):
        os.makedirs(os.path.join(w, d))
    shutil.copytree(layer, os.path.join(w, 'settings', 'extra_assets', 'usum'))
    kind = 'usum_gen4' if '"usum-gen4"' in open(os.path.join(a.gen4, 'gen4.json'), encoding='utf-8').read() else 'pbr_gen4'
    shutil.copytree(a.gen4, os.path.join(w, 'settings', 'extra_assets', kind))
    open(os.path.join(w, 'settings', 'settings.ini'), 'w').write('format = 1\npreset = original\n')
    env = {k: v for k, v in os.environ.items() if not k.startswith('XD_')}
    env.update({'APPDATA': os.path.join(w, 'appdata'), 'XD_SETTINGS_DIR': os.path.join(w, 'settings'), 'XD_CARD_DIR': os.path.join(w, 'card'),
                'XD_CACHE_DIR': os.path.join(w, 'cache'), 'XD_WINDOW_OFFSCREEN': '1', 'SDL_WINDOW_ACTIVATE_WHEN_SHOWN': '0', 'SDL_AUDIODRIVER': 'dummy',
                'SDL_AUDIO_DRIVER': 'dummy', 'XD_NO_MESSAGE_BOXES': '1', 'XD_SKIP_DISC_HASH': '1', 'XD_RECORD': '0', 'XD_LOOKS': 'usum',
                'XD_CHALLENGES': 'gen4_pokemon', 'XD_RENDER_ICON_DIR': os.path.join(w, 'pics'), 'XD_RENDER_ICON_SIZE': '512',
                'XD_RENDER_ICON': ','.join('pokemon:%d:m%d,pokemon:%d:shiny:s%d' % (r, r, r, r) for _, r in models)})
    with open(os.path.join(w, 'log.txt'), 'w') as log:
        subprocess.run([a.exe, a.disc], env=env, stdout=log, stderr=subprocess.STDOUT, timeout=900, creationflags=0x00004000 if os.name == 'nt' else 0)
    for d in ('settings', 'cache', 'card'):
        shutil.rmtree(os.path.join(w, d), ignore_errors=True)
    return w


ok = True
w = run('new', a.usum)
log = open(os.path.join(w, 'log.txt'), encoding='utf-8', errors='replace').read()
m = re.search(r'rare_pokemon_pkx_data (\d+) -> (\d+) rows \((\d+) left out\)', log)
if not m or int(m.group(2)) - int(m.group(1)) != len(models) or m.group(3) != '0':
    print('FAILED: the game did not take every own shiny model (%d in the layer): %s' % (len(models), m.group(0) if m else 'no line'))
    ok = False
else:
    print('ok   the game took the %d own shiny models: %s' % (len(models), m.group(0)))
try:
    from PIL import Image, ImageChops, ImageDraw
except ImportError:
    print('(no Pillow: pictures not compared)')
    sys.exit(0 if ok else 1)
cmp_dir = run('compare', a.compare) if a.compare else None
cols = [('normal', w, 'm'), ('shiny', w, 's')] + ([('shiny, other layer', cmp_dir, 's')] if cmp_dir else [])
S = 220
sheet = Image.new('RGB', (S * len(cols) + 20, S * len(models) + 30), (40, 40, 48))
dr = ImageDraw.Draw(sheet)
for j, (t, _, _) in enumerate(cols):
    dr.text((10 + S * j, 8), t, fill=(255, 255, 255))
for i, (name, r) in enumerate(models):
    pics = []
    for j, (_, d, p) in enumerate(cols):
        f = os.path.join(d, 'pics', '%s%d.png' % (p, r))
        if not os.path.isfile(f):
            print('FAILED: %s (model row %d): no picture %s' % (name, r, os.path.basename(f)))
            ok = False
            continue
        im = Image.open(f).convert('RGBA')
        pics.append(im)
        bg = Image.new('RGBA', (S, S), (90, 90, 100, 255))
        bg.alpha_composite(im.resize((S, S)))
        sheet.paste(bg.convert('RGB'), (10 + S * j, 25 + S * i))
    dr.text((14, 28 + S * i), name, fill=(255, 255, 0))
    if len(pics) >= 2:
        diff = ImageChops.difference(pics[0].convert('RGB'), pics[1].convert('RGB')).getbbox()
        print(('ok   ' if diff else 'FAILED: ') + '%s (model row %d): shiny %s the normal look' % (name, r, 'differs from' if diff else 'is the same as'))
        ok = ok and diff is not None
sheet.save(os.path.join(a.out, 'gen4_shiny_sheet.png'))
print('sheet: %s' % os.path.join(a.out, 'gen4_shiny_sheet.png'))
print('ALL PASSED' if ok else 'FAILED')
sys.exit(0 if ok else 1)
