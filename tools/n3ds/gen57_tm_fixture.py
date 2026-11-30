"""A Gen 5-7 test pack with the TM / tutor bits of pack make 16 (0.8.11), made from an existing pack without making the models again.

  python tools/n3ds/gen57_tm_fixture.py --pack <Gen 5-7 pack, make 15> --data <data-only run of usum_models_cpp (make 16)> --out <folder>

The data-only run (usum_models_cpp --data-only --no-models) gives the new wazaMcn / teachWaza of every species and form and the new
machines.txt, but its rows keep stand-in models. This script makes <out> = the old pack (every folder a junction / every file a copy, nothing
of it changed) with only the data files' wazaMcn and teachWaza replaced by the new run's, machines.txt and taught.txt added and gen57.json's "make" set to 16.
It also checks that the two runs' rows differ ONLY in those two fields. Game data: <out> belongs under build\\test_fixtures, never in the repository.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys

FIELDS = ('wazaMcn', 'teachWaza')


def load(p):
    with open(p, encoding='utf-8') as f:
        return json.load(f)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--pack', required=True)
    ap.add_argument('--data', required=True)
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    a.pack, a.data, a.out = (os.path.normpath(os.path.abspath(x)) for x in (a.pack, a.data, a.out))
    if os.path.exists(a.out):
        print('remove', a.out, 'first (unlink its junctions: cmd rmdir)')
        return 2
    os.makedirs(a.out)
    data_dirs = [d for d in os.listdir(a.pack) if d == 'data' or d.startswith('data_')]
    for name in os.listdir(a.pack):
        src = os.path.join(a.pack, name)
        dst = os.path.join(a.out, name)
        if name in data_dirs:
            os.makedirs(dst)
            for f in os.listdir(src):
                shutil.copyfile(os.path.join(src, f), os.path.join(dst, f))
        elif os.path.isdir(src):
            if os.name == 'nt':
                subprocess.check_call(['cmd', '/c', 'mklink', '/J', dst, src], stdout=subprocess.DEVNULL)
            else:
                os.symlink(src, dst)
        elif name != 'gen57.json':
            shutil.copyfile(src, dst)
    g = load(os.path.join(a.pack, 'gen57.json'))
    g['make'] = 16
    with open(os.path.join(a.out, 'gen57.json'), 'w', encoding='utf-8', newline='') as f:
        json.dump(g, f, indent=1)
    shutil.copyfile(os.path.join(a.data, 'machines.txt'), os.path.join(a.out, 'machines.txt'))
    if os.path.exists(os.path.join(a.data, 'taught.txt')):
        shutil.copyfile(os.path.join(a.data, 'taught.txt'), os.path.join(a.out, 'taught.txt'))
    changed = other = rows = 0
    for d in data_dirs:
        for fn in ('02_species.json', '03_forms.json'):
            old_p, new_p = os.path.join(a.out, d, fn), os.path.join(a.data, d, fn)
            if not os.path.exists(old_p) or not os.path.exists(new_p):
                continue
            old, new = load(old_p), load(new_p)
            po, pn = old['add']['pokemon'], new['add']['pokemon']
            for k, row in po.items():
                nrow = pn.get(k)
                if nrow is None:
                    print('missing in the new run:', d, fn, k)
                    other += 1
                    continue
                rows += 1
                for fld in FIELDS:
                    if fld in row and fld in nrow and row[fld] != nrow[fld]:
                        row[fld] = nrow[fld]
                        changed += 1
                for fld in set(row) | set(nrow):
                    if fld in FIELDS or fld in ('pkxDataId', 'face', 'icon'):
                        continue
                    if row.get(fld) != nrow.get(fld):
                        other += 1
                        if other <= 20:
                            print('other difference:', d, fn, k, fld)
            with open(old_p, 'w', encoding='utf-8', newline='') as f:
                json.dump(old, f, indent=1, ensure_ascii=False)
    print('rows %d, fields replaced %d, other differences %d' % (rows, changed, other))
    return 0 if other == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
