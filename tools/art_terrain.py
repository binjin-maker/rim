import numpy as np
from PIL import Image, ImageDraw
import random

N = 256
PAD = 16
CELL = N + PAD * 2

TERRAINS = ['soil', 'richsoil', 'gravel', 'sand', 'marsh', 'mud', 'shallow', 'deep', 'ice', 'stony', 'roughstone', 'smoothstone',
            'rockwall', 'snow', 'woodfloor', 'straw', 'concrete', 'steel', 'carpet', 'stonetile', 'flagstone', 'sterile', 'bridge', 'hardpan']


def tnoise(sigma, seed, n=N):
    rng = np.random.default_rng(seed)
    w = rng.standard_normal((n, n))
    f = np.fft.fft2(w)
    kx = np.fft.fftfreq(n)[:, None]
    ky = np.fft.fftfreq(n)[None, :]
    g = np.exp(-(kx ** 2 + ky ** 2) * (sigma ** 2) * 2 * np.pi ** 2)
    r = np.real(np.fft.ifft2(f * g))
    return (r - r.mean()) / (r.std() + 1e-9)


def aniso(sx, sy, seed, n=N):
    rng = np.random.default_rng(seed)
    w = rng.standard_normal((n, n))
    f = np.fft.fft2(w)
    ky = np.fft.fftfreq(n)[:, None]
    kx = np.fft.fftfreq(n)[None, :]
    g = np.exp(-((kx * sx) ** 2 + (ky * sy) ** 2) * 2 * np.pi ** 2)
    r = np.real(np.fft.ifft2(f * g))
    return (r - r.mean()) / (r.std() + 1e-9)


def colorize(base, *layers):
    img = np.ones((N, N, 3), np.float32) * np.array(base, np.float32)
    for amt, lay in layers:
        img *= (1 + amt * lay)[..., None]
    return np.clip(img, 0, 255)


def pebbles(img, n, rmin, rmax, cols, seed, outline=0.0):
    pil = Image.fromarray(img.astype(np.uint8))
    d = ImageDraw.Draw(pil, 'RGBA')
    rnd = random.Random(seed)
    for _ in range(n):
        x, y = rnd.uniform(0, N), rnd.uniform(0, N)
        r = rnd.uniform(rmin, rmax)
        ry = r * rnd.uniform(0.6, 1.0)
        cc = rnd.choice(cols)
        for ox in (-N, 0, N):
            for oy in (-N, 0, N):
                bx, by = x + ox, y + oy
                if outline > 0:
                    d.ellipse([bx - r - 1, by - ry - 1, bx + r + 1, by + ry + 1], fill=(30, 26, 22, int(255 * outline)))
                d.ellipse([bx - r, by - ry, bx + r, by + ry], fill=cc + (255,))
                d.ellipse([bx - r * 0.5, by - ry * 0.7, bx + r * 0.2, by - ry * 0.1], fill=tuple(min(255, int(v * 1.15)) for v in cc) + (140,))
    return np.asarray(pil).astype(np.float32)


def grid_lines(img, step, w, colr, alpha, offx=0, offy=0, stagger=False):
    out = img.copy()
    yy, xx = np.mgrid[0:N, 0:N]
    if stagger:
        row = (yy // step) % 2
        xs = (xx + row * (step // 2)) % step
    else:
        xs = (xx + offx) % step
    ys = (yy + offy) % step
    m = (xs < w) | (ys < w)
    out[m] = out[m] * (1 - alpha) + np.array(colr, np.float32) * alpha
    return out


def gen(name):
    if name == 'soil':
        img = colorize((116, 90, 62), (0.09, tnoise(14, 1)), (0.06, tnoise(3, 2)), (0.05, tnoise(1.2, 3)))
        img = pebbles(img, 70, 1.2, 2.6, [(140, 116, 88), (92, 70, 48), (150, 130, 104)], 4)
    elif name == 'richsoil':
        img = colorize((84, 62, 42), (0.1, tnoise(12, 5)), (0.07, tnoise(3, 6)), (0.06, tnoise(1.0, 7)))
        img = pebbles(img, 40, 1.0, 2.0, [(64, 46, 30), (104, 80, 56)], 8)
    elif name == 'gravel':
        img = colorize((126, 116, 102), (0.08, tnoise(10, 9)), (0.06, tnoise(2, 10)))
        img = pebbles(img, 420, 2.0, 5.0, [(150, 142, 130), (112, 104, 94), (168, 160, 148), (96, 90, 82)], 11, 0.35)
    elif name == 'sand':
        rip = np.sin((np.mgrid[0:N, 0:N][0] / N * 2 * np.pi * 10) + tnoise(20, 12) * 1.4)
        img = colorize((216, 194, 144), (0.05, tnoise(16, 13)), (0.03, rip), (0.04, tnoise(0.8, 14)))
    elif name == 'marsh':
        n = tnoise(10, 15)
        img = colorize((90, 92, 58), (0.12, tnoise(4, 16)), (0.06, tnoise(1.2, 17)))
        water = np.clip((n - 0.4) * 2.5, 0, 1)[..., None]
        img = img * (1 - water * 0.65) + np.array((70, 96, 96), np.float32) * water * 0.65
    elif name == 'mud':
        img = colorize((98, 74, 52), (0.1, tnoise(8, 18)), (0.08, tnoise(2.5, 19)))
        wet = np.clip((tnoise(6, 20) - 0.6) * 2, 0, 1)[..., None]
        img = img * (1 - wet * 0.3) + np.array((140, 116, 92), np.float32) * wet * 0.3
    elif name == 'shallow':
        img = colorize((78, 130, 138), (0.06, tnoise(12, 21)), (0.05, aniso(3, 18, 22)))
    elif name == 'deep':
        img = colorize((38, 72, 102), (0.07, tnoise(14, 23)), (0.05, aniso(3, 20, 24)))
    elif name == 'ice':
        img = colorize((204, 224, 236), (0.04, tnoise(16, 25)), (0.04, aniso(2, 30, 26)))
        pil = Image.fromarray(img.astype(np.uint8))
        d = ImageDraw.Draw(pil, 'RGBA')
        rnd = random.Random(27)
        for _ in range(14):
            x, y = rnd.uniform(0, N), rnd.uniform(0, N)
            pts = [(x, y)]
            for k in range(5):
                x += rnd.uniform(-22, 22)
                y += rnd.uniform(-22, 22)
                pts.append((x, y))
            for ox in (-N, 0, N):
                for oy in (-N, 0, N):
                    d.line([(p[0] + ox, p[1] + oy) for p in pts], fill=(255, 255, 255, 150), width=2)
        img = np.asarray(pil).astype(np.float32)
    elif name == 'stony':
        img = colorize((118, 110, 96), (0.08, tnoise(10, 28)), (0.06, tnoise(2, 29)))
        img = pebbles(img, 120, 2.0, 6.0, [(140, 136, 128), (104, 98, 90), (124, 132, 104)], 30, 0.3)
        lich = np.clip((tnoise(5, 31) - 0.8) * 2, 0, 1)[..., None]
        img = img * (1 - lich * 0.5) + np.array((130, 150, 90), np.float32) * lich * 0.5
    elif name == 'roughstone':
        img = colorize((176, 176, 176), (0.1, tnoise(8, 32)), (0.07, tnoise(2, 33)), (0.05, tnoise(0.8, 34)))
        img = pebbles(img, 80, 1.5, 4.0, [(196, 196, 196), (150, 150, 150)], 35)
    elif name == 'smoothstone':
        v = np.abs(np.sin(tnoise(30, 36) * 3.0 + aniso(40, 6, 37)))
        img = colorize((196, 196, 196), (0.04, tnoise(10, 38)), (-0.06, v))
        img = grid_lines(img, 64, 1, (120, 120, 120), 0.35)
    elif name == 'rockwall':
        img = colorize((168, 168, 168), (0.14, tnoise(6, 39)), (0.1, tnoise(2, 40)), (0.06, tnoise(0.8, 41)))
        cr = np.abs(tnoise(4, 42))
        img = img * (1 - 0.3 * (cr < 0.08)[..., None])
    elif name == 'snow':
        img = colorize((240, 244, 250), (0.03, tnoise(10, 43)), (0.02, tnoise(2, 44)))
        img[..., 2] = np.clip(img[..., 2] + 4, 0, 255)
    elif name == 'woodfloor':
        img = colorize((156, 114, 72), (0.1, aniso(60, 2, 45)), (0.05, tnoise(6, 46)))
        yy, xx = np.mgrid[0:N, 0:N]
        row = yy // 16
        rnd = np.random.default_rng(47)
        rowshade = rnd.uniform(0.86, 1.1, N // 16)[row]
        img *= rowshade[..., None]
        joints = ((xx + (row * 37) % 128) % 128 < 2) | (yy % 16 < 1)
        img[joints] *= 0.62
    elif name == 'straw':
        yy, xx = np.mgrid[0:N, 0:N]
        cell = ((xx // 32) + (yy // 32)) % 2
        st = np.where(cell == 0, np.sin(xx * 1.3), np.sin(yy * 1.3))
        img = colorize((206, 184, 116), (0.08, st), (0.05, tnoise(4, 48)))
        img = grid_lines(img, 32, 1, (150, 130, 70), 0.5)
    elif name == 'concrete':
        img = colorize((172, 170, 166), (0.05, tnoise(12, 49)), (0.05, tnoise(1.0, 50)))
        img = grid_lines(img, 128, 2, (130, 128, 124), 0.5)
    elif name == 'steel':
        img = colorize((150, 156, 162), (0.04, tnoise(16, 51)), (0.03, aniso(30, 1, 52)))
        yy, xx = np.mgrid[0:N, 0:N]
        e = np.minimum(xx % 64, yy % 64)
        img[e < 2] *= 0.6
        img[(xx % 64 == 2) | (yy % 64 == 2)] *= 1.2
        b = ((xx % 64 - 8) ** 2 + (yy % 64 - 8) ** 2 < 6) | ((xx % 64 - 56) ** 2 + (yy % 64 - 56) ** 2 < 6) | ((xx % 64 - 56) ** 2 + (yy % 64 - 8) ** 2 < 6) | ((xx % 64 - 8) ** 2 + (yy % 64 - 56) ** 2 < 6)
        img[b] *= 0.7
    elif name == 'carpet':
        yy, xx = np.mgrid[0:N, 0:N]
        weave = np.sin(xx * 2.1) * np.sin(yy * 2.1)
        img = colorize((210, 210, 210), (0.05, weave), (0.05, tnoise(6, 53)), (0.04, tnoise(0.7, 54)))
    elif name == 'stonetile':
        img = colorize((196, 196, 196), (0.05, tnoise(6, 55)), (0.04, tnoise(1.2, 56)))
        yy, xx = np.mgrid[0:N, 0:N]
        tid = (yy // 64) * 4 + (xx // 64)
        rnd = np.random.default_rng(57)
        img *= rnd.uniform(0.9, 1.06, 16)[tid][..., None]
        img = grid_lines(img, 64, 3, (110, 110, 110), 0.8)
    elif name == 'flagstone':
        rnd = np.random.default_rng(58)
        pts = rnd.uniform(0, N, (40, 2))
        yy, xx = np.mgrid[0:N, 0:N]
        best = np.full((N, N), 1e9)
        second = np.full((N, N), 1e9)
        idx = np.zeros((N, N), int)
        for i, (px, py) in enumerate(pts):
            dx = np.abs(xx - px)
            dx = np.minimum(dx, N - dx)
            dy = np.abs(yy - py)
            dy = np.minimum(dy, N - dy)
            d = np.sqrt(dx * dx + dy * dy)
            m = d < best
            second = np.where(m, best, np.minimum(second, d))
            idx = np.where(m, i, idx)
            best = np.where(m, d, best)
        img = colorize((190, 190, 190), (0.06, tnoise(5, 59)), (0.04, tnoise(1.0, 60)))
        img *= rnd.uniform(0.85, 1.08, 40)[idx][..., None]
        edge = (second - best) < 2.5
        img[edge] = img[edge] * 0.5
    elif name == 'sterile':
        img = colorize((236, 238, 240), (0.02, tnoise(8, 61)))
        img = grid_lines(img, 32, 1, (170, 176, 180), 0.8)
    elif name == 'bridge':
        img = colorize((130, 96, 62), (0.1, aniso(2, 60, 62)), (0.05, tnoise(6, 63)))
        yy, xx = np.mgrid[0:N, 0:N]
        col_ = xx // 21
        rnd = np.random.default_rng(64)
        img *= rnd.uniform(0.85, 1.1, N // 21 + 2)[col_][..., None]
        img[(xx % 21) < 2] *= 0.35
    elif name == 'hardpan':
        img = colorize((176, 144, 108), (0.07, tnoise(12, 65)), (0.05, tnoise(2, 66)))
        cr = np.abs(tnoise(7, 67))
        img = img * (1 - 0.22 * (cr < 0.07)[..., None])
    return np.clip(img, 0, 255).astype(np.uint8)


def build_terrain_atlas(path):
    cols = 8
    rows = (len(TERRAINS) + cols - 1) // cols
    atlas = np.zeros((rows * CELL, cols * CELL, 4), np.uint8)
    for i, t in enumerate(TERRAINS):
        img = gen(t)
        tiled = np.tile(img, (3, 3, 1))
        cut = tiled[N - PAD:2 * N + PAD, N - PAD:2 * N + PAD]
        r, c_ = i // cols, i % cols
        atlas[r * CELL:(r + 1) * CELL, c_ * CELL:(c_ + 1) * CELL, :3] = cut
        atlas[r * CELL:(r + 1) * CELL, c_ * CELL:(c_ + 1) * CELL, 3] = 255
    Image.fromarray(atlas, 'RGBA').save(path)
    return cols, rows
