import zlib
import math, random
import numpy as np
import cairocffi as cairo

PX = 64
OUT = (32, 27, 24)
TAU = math.pi * 2

SPRITES = []
GROUPS = []


def surf(w, h):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, int(w), int(h))
    c = cairo.Context(s)
    c.set_antialias(cairo.ANTIALIAS_BEST)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    return s, c


def to_rgba(s):
    w, h = s.get_width(), s.get_height()
    s.flush()
    a = np.frombuffer(s.get_data(), np.uint8).reshape(h, s.get_stride() // 4, 4)[:, :w].astype(np.float32)
    b, g, r, al = a[..., 0], a[..., 1], a[..., 2], a[..., 3]
    m = np.where(al > 0, 255.0 / np.maximum(al, 1), 0)
    out = np.zeros((h, w, 4), np.uint8)
    out[..., 0] = np.clip(r * m, 0, 255)
    out[..., 1] = np.clip(g * m, 0, 255)
    out[..., 2] = np.clip(b * m, 0, 255)
    out[..., 3] = al
    return out


def add(name, s, cx=None, cy=None):
    img = to_rgba(s) if not isinstance(s, np.ndarray) else s
    SPRITES.append((name, img))


def group(name, items):
    start = len(SPRITES)
    for nm, s in items:
        add(nm, s)
    GROUPS.append((name, start, len(SPRITES) - start))


def col(c, rgb, a=1.0):
    c.set_source_rgba(rgb[0] / 255.0, rgb[1] / 255.0, rgb[2] / 255.0, a)


def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def shade(rgb, f):
    if f >= 1:
        return mix(rgb, (255, 255, 255), min(1, f - 1))
    return tuple(int(v * f) for v in rgb)


def gray(v):
    return (v, v, v)


def rrect(c, x, y, w, h, r):
    r = min(r, w / 2, h / 2)
    c.new_sub_path()
    c.arc(x + w - r, y + r, r, -math.pi / 2, 0)
    c.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
    c.arc(x + r, y + h - r, r, math.pi / 2, math.pi)
    c.arc(x + r, y + r, r, math.pi, 1.5 * math.pi)
    c.close_path()


def ellipse(c, cx, cy, rx, ry):
    c.save()
    c.translate(cx, cy)
    c.scale(max(rx, 0.01), max(ry, 0.01))
    c.new_sub_path()
    c.arc(0, 0, 1, 0, TAU)
    c.restore()


def poly(c, pts, close=True):
    c.move_to(*pts[0])
    for p in pts[1:]:
        c.line_to(*p)
    if close:
        c.close_path()


def smooth_poly(c, pts, close=True, k=0.5):
    n = len(pts)
    if n < 3:
        poly(c, pts, close)
        return
    mids = [((pts[i][0] + pts[(i + 1) % n][0]) / 2, (pts[i][1] + pts[(i + 1) % n][1]) / 2) for i in range(n)]
    c.move_to(*mids[-1])
    for i in range(n):
        p = pts[i]
        m0 = mids[i - 1]
        m1 = mids[i]
        c1 = (m0[0] + (p[0] - m0[0]) * (1 - k) * 2 * 0.5 + (p[0] - m0[0]) * k, m0[1] + (p[1] - m0[1]) * k * 1.0 + (p[1] - m0[1]) * (1 - k) * 0.0)
        c.curve_to(m0[0] + (p[0] - m0[0]) * 0.66, m0[1] + (p[1] - m0[1]) * 0.66,
                   m1[0] + (p[0] - m1[0]) * 0.66, m1[1] + (p[1] - m1[1]) * 0.66, m1[0], m1[1])
    c.close_path()


def lgrad(c, x0, y0, x1, y1, stops):
    g = cairo.LinearGradient(x0, y0, x1, y1)
    for t, rgb, a in stops:
        g.add_color_stop_rgba(t, rgb[0] / 255.0, rgb[1] / 255.0, rgb[2] / 255.0, a)
    c.set_source(g)


def rgrad(c, cx, cy, r0, r1, stops, fx=None, fy=None):
    g = cairo.RadialGradient(fx if fx is not None else cx, fy if fy is not None else cy, r0, cx, cy, r1)
    for t, rgb, a in stops:
        g.add_color_stop_rgba(t, rgb[0] / 255.0, rgb[1] / 255.0, rgb[2] / 255.0, a)
    c.set_source(g)


def fs(c, fill, lw=2.0, stroke=OUT, a=1.0, sa=0.92):
    if fill is not None:
        if isinstance(fill, tuple):
            col(c, fill, a)
        else:
            fill(c)
        c.fill_preserve()
    if lw > 0:
        col(c, stroke, sa)
        c.set_line_width(lw)
        c.stroke()
    else:
        c.new_path()


def shaded_fill(c, base, x0, y0, x1, y1, lo=0.78, hi=1.12, a=1.0):
    lgrad(c, x0, y0, x1, y1, [(0, shade(base, hi), a), (1, shade(base, lo), a)])
    c.fill_preserve()


def outline(c, lw=2.0, rgb=OUT, a=0.92):
    col(c, rgb, a)
    c.set_line_width(lw)
    c.stroke()


def noise_dots(c, rnd, x, y, w, h, n, rgb, a, r0=0.6, r1=1.6, clip=None):
    for _ in range(n):
        px = x + rnd.random() * w
        py = y + rnd.random() * h
        col(c, rgb, a * (0.5 + rnd.random() * 0.5))
        c.arc(px, py, r0 + rnd.random() * (r1 - r0), 0, TAU)
        c.fill()


def flip_h(img):
    return img[:, ::-1].copy()


def shash(v):
    return zlib.crc32(repr(v).encode()) & 0x7fffffff
