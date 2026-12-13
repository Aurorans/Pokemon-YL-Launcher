"""Labelled picture strips of battle captures, one row per run (branim, 0.9.5): the same game frames side by side,
"frame N" on each picture and the run's name at the start of its row.

  python tools/pbr_convert/anim_strip.py --out strip.png --frames 8100-8240/6 --crop x0,y0,x1,y1 [--scale 0.5]
         "XD model=<shot folder>" "BR model (before)=<shot folder>" ...

Shot folders are what XD_SHOT_FRAMES / XD_SHOT_DIR write (f<frame>.png). A frame a folder lacks is left grey.
The pictures are game footage: keep the output under build/.
"""
import argparse
import os
import sys

from PIL import Image, ImageDraw, ImageFont


def frames_of(spec):
    out = []
    for part in spec.split(','):
        step = 1
        if '/' in part:
            part, s = part.split('/')
            step = int(s)
        if '-' in part:
            a, b = part.split('-')
            out += list(range(int(a), int(b) + 1, step))
        else:
            out.append(int(part))
    return out


def font(size):
    for name in ('arialbd.ttf', 'arial.ttf', 'DejaVuSans-Bold.ttf'):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', required=True)
    ap.add_argument('--frames', required=True)
    ap.add_argument('--crop', help='x0,y0,x1,y1 of each picture (default: whole)')
    ap.add_argument('--scale', type=float, default=1.0)
    ap.add_argument('--title', default='')
    ap.add_argument('rows', nargs='+', help='label=folder')
    a = ap.parse_args()
    frames = frames_of(a.frames)
    rows = [r.split('=', 1) for r in a.rows]
    crop = tuple(int(x) for x in a.crop.split(',')) if a.crop else None
    sample = None
    for _, folder in rows:
        for f in frames:
            p = os.path.join(folder, 'f%d.png' % f)
            if os.path.exists(p):
                sample = Image.open(p)
                break
        if sample:
            break
    if sample is None:
        sys.exit('no pictures found')
    w, h = (crop[2] - crop[0], crop[3] - crop[1]) if crop else sample.size
    w, h = int(w * a.scale), int(h * a.scale)
    label_w, head = 230, 40 if a.title else 0
    sheet = Image.new('RGB', (label_w + w * len(frames), head + h * len(rows)), (40, 40, 40))
    d = ImageDraw.Draw(sheet)
    big, small = font(22), font(16)
    if a.title:
        d.text((10, 8), a.title, fill=(255, 255, 255), font=big)
    for r, (label, folder) in enumerate(rows):
        y = head + r * h
        d.text((10, y + h // 2 - 12), label, fill=(255, 230, 120), font=big)
        for c, f in enumerate(frames):
            x = label_w + c * w
            p = os.path.join(folder, 'f%d.png' % f)
            if os.path.exists(p):
                im = Image.open(p).convert('RGB')
                if crop:
                    im = im.crop(crop)
                sheet.paste(im.resize((w, h)), (x, y))
            else:
                d.rectangle((x, y, x + w - 1, y + h - 1), fill=(90, 90, 90))
            d.rectangle((x, y, x + w - 1, y + h - 1), outline=(0, 0, 0))
            d.rectangle((x + 2, y + 2, x + 92, y + 22), fill=(0, 0, 0))
            d.text((x + 6, y + 3), 'frame %d' % f, fill=(255, 255, 255), font=small)
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    sheet.save(a.out)
    print('written', a.out, sheet.size)


if __name__ == '__main__':
    main()
