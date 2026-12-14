import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
from art_common import SPRITES, GROUPS
import art_pawns, art_animals, art_plants, art_items, art_buildings, art_icons, art_terrain

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def bleed(img, iters=6):
    rgb = img[..., :3].astype(np.float32)
    a = img[..., 3] > 0
    known = a.copy()
    for _ in range(iters):
        acc = np.zeros_like(rgb)
        cnt = np.zeros(known.shape, np.float32)
        for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            k = np.roll(known, (dy, dx), (0, 1))
            acc += np.roll(rgb, (dy, dx), (0, 1)) * k[..., None]
            cnt += k
        fill = (~known) & (cnt > 0)
        rgb[fill] = acc[fill] / cnt[fill][..., None]
        known = known | fill
    out = img.copy()
    out[..., :3] = np.clip(rgb, 0, 255).astype(np.uint8)
    return out


def pack(W=4096, pad=4):
    order = sorted(range(len(SPRITES)), key=lambda i: -SPRITES[i][1].shape[0])
    x = y = rowh = 0
    pos = [None] * len(SPRITES)
    for i in order:
        h, w = SPRITES[i][1].shape[:2]
        if x + w + pad > W:
            x = 0
            y += rowh + pad
            rowh = 0
        pos[i] = (x + pad, y + pad)
        x += w + pad
        rowh = max(rowh, h)
    H = y + rowh + pad * 2
    H2 = 1
    while H2 < H:
        H2 *= 2
    return pos, W, H2


def main():
    art_icons.build_icon_groups()
    art_pawns.build_pawn_groups()
    art_animals.build_animal_groups()
    art_plants.build_plant_groups()
    art_items.build_item_groups()
    art_buildings.build_building_groups()
    pos, W, H = pack()
    atlas = np.zeros((H, W, 4), np.uint8)
    for (name, img), (x, y) in zip(SPRITES, pos):
        h, w = img.shape[:2]
        atlas[y:y + h, x:x + w] = img
    atlas = bleed(atlas)
    os.makedirs(os.path.join(ROOT, 'res'), exist_ok=True)
    Image.fromarray(atlas, 'RGBA').save(os.path.join(ROOT, 'res', 'atlas.png'))
    tc, tr = art_terrain.build_terrain_atlas(os.path.join(ROOT, 'res', 'terrain.png'))
    lines = ['#ifndef ATLAS_H', '#define ATLAS_H', '#define ATLAS_W %d' % W, '#define ATLAS_H_PX %d' % H,
             '#define TERR_COLS %d' % tc, '#define TERR_ROWS %d' % tr, '#define TERR_CELL %d' % art_terrain.CELL, '#define TERR_PAD %d' % art_terrain.PAD]
    for i, t in enumerate(art_terrain.TERRAINS):
        lines.append('#define TT_%s %d' % (t.upper(), i))
    lines.append('#define TT_COUNT %d' % len(art_terrain.TERRAINS))
    for gname, start, n in GROUPS:
        lines.append('#define SPG_%s %d' % (gname, start))
        lines.append('#define SPN_%s %d' % (gname, n))
    for i, (name, img) in enumerate(SPRITES):
        lines.append('#define SP_%s %d' % (name, i))
    lines.append('#define SP_COUNT %d' % len(SPRITES))
    lines.append('static const unsigned short SPR[SP_COUNT][4] = {')
    for (name, img), (x, y) in zip(SPRITES, pos):
        h, w = img.shape[:2]
        lines.append('    {%d, %d, %d, %d},' % (x, y, w, h))
    lines.append('};')
    lines.append('#endif')
    with open(os.path.join(ROOT, 'src', 'atlas.h'), 'w') as f:
        f.write('\n'.join(lines) + '\n')
    print('sprites', len(SPRITES), 'atlas', W, H)


if __name__ == '__main__':
    main()
