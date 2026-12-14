from art_common import *

CW = 96
CX = 48

BODIES = {
    0: dict(sw=21.5, hw=19.0, ty=33, by=76, rs=9, rb=7, waist=0.0, bulge=0.0),
    1: dict(sw=18.0, hw=20.0, ty=35, by=75, rs=8, rb=7, waist=2.2, bulge=0.0),
    2: dict(sw=17.0, hw=15.0, ty=34, by=76, rs=7, rb=6, waist=0.5, bulge=0.0),
    3: dict(sw=24.0, hw=26.5, ty=34, by=77, rs=12, rb=12, waist=-3.5, bulge=0.0),
    4: dict(sw=28.0, hw=21.0, ty=31, by=77, rs=11, rb=8, waist=1.0, bulge=0.0),
}
HEAD_CY = 30.0
HEADS = [
    dict(rx=15.5, ry=16.5, jw=12.5, chin=0.62),
    dict(rx=17.2, ry=16.0, jw=15.0, chin=0.7),
    dict(rx=13.8, ry=17.0, jw=11.0, chin=0.58),
    dict(rx=14.0, ry=17.0, jw=10.0, chin=0.38),
    dict(rx=16.5, ry=15.5, jw=14.5, chin=0.78),
    dict(rx=15.5, ry=16.5, jw=11.5, chin=0.42),
]


def body_geom(bt, view, grow=0.0, lower=0.0):
    g = dict(BODIES[bt])
    if view == 1:
        g['sw'] *= 0.66
        g['hw'] *= 0.7
        g['rs'] *= 0.8
    g['sw'] += grow
    g['hw'] += grow
    g['ty'] -= grow * 0.6
    g['by'] += grow * 0.5 + lower
    return g


def body_path(c, g, view, flare=0.0):
    cx = CX - (1.5 if view == 1 else 0)
    sw, hw, ty, by, rs, rb, waist = g['sw'], g['hw'] + flare, g['ty'], g['by'], g['rs'], g['rb'], g['waist']
    my = (ty + by) * 0.55
    front = 2.5 if (view == 1 and g.get('bulge', 0) == 0) else 0
    c.move_to(cx - hw, by - rb)
    c.curve_to(cx - hw - 0.5, my + 6, cx - sw + waist, my - 6, cx - sw, ty + rs)
    c.curve_to(cx - sw, ty + rs * 0.35, cx - sw + rs * 0.35, ty, cx - sw + rs, ty)
    c.line_to(cx + sw - rs, ty)
    c.curve_to(cx + sw - rs * 0.35, ty, cx + sw, ty + rs * 0.35, cx + sw, ty + rs)
    c.curve_to(cx + sw - waist + front, my - 6, cx + hw + 0.5 + front * 0.6, my + 6, cx + hw, by - rb)
    c.curve_to(cx + hw, by - rb * 0.4, cx + hw - rb * 0.4, by, cx + hw - rb, by)
    c.line_to(cx - hw + rb, by)
    c.curve_to(cx - hw + rb * 0.4, by, cx - hw, by - rb * 0.4, cx - hw, by - rb)
    c.close_path()


def draw_body(bt, view):
    s, c = surf(CW, CW)
    g = body_geom(bt, view)
    body_path(c, g, view)
    rgrad(c, CX - 7, g['ty'] + 10, 2, 46, [(0, gray(252), 1), (0.55, gray(232), 1), (1, gray(188), 1)])
    c.fill_preserve()
    outline(c, 2.0)
    return s


def head_path(c, h, view):
    cx, cy = CX, HEAD_CY
    rx, ry, jw, chin = h['rx'], h['ry'], h['jw'], h['chin']
    if view == 1:
        cx += 2.0
        rxe = rx * 0.98
        c.move_to(cx - rxe, cy + 1)
        c.curve_to(cx - rxe, cy - ry * 0.6, cx - rxe * 0.5, cy - ry, cx + 1, cy - ry)
        c.curve_to(cx + rxe * 0.6, cy - ry, cx + rxe * 0.95, cy - ry * 0.55, cx + rxe * 0.98, cy - ry * 0.12)
        c.curve_to(cx + rxe * 1.02, cy + ry * 0.08, cx + rxe * 1.0, cy + ry * 0.32, cx + rxe * 0.94, cy + ry * 0.48)
        c.curve_to(cx + rxe * 0.98, cy + ry * 0.62, cx + rxe * (0.72 + chin * 0.2), cy + ry * 0.92, cx + rxe * 0.35, cy + ry * 0.96)
        c.curve_to(cx - rxe * 0.1, cy + ry * 1.0, cx - rxe * 0.6, cy + ry * 0.85, cx - rxe * 0.85, cy + ry * 0.5)
        c.curve_to(cx - rxe * 0.98, cy + ry * 0.35, cx - rxe, cy + ry * 0.2, cx - rxe, cy + 1)
        c.close_path()
        return
    c.move_to(cx - rx, cy)
    c.curve_to(cx - rx, cy - ry * 0.56, cx - rx * 0.56, cy - ry, cx, cy - ry)
    c.curve_to(cx + rx * 0.56, cy - ry, cx + rx, cy - ry * 0.56, cx + rx, cy)
    if view == 2:
        c.curve_to(cx + rx, cy + ry * 0.55, cx + rx * 0.6, cy + ry * 0.95, cx, cy + ry * 0.97)
        c.curve_to(cx - rx * 0.6, cy + ry * 0.95, cx - rx, cy + ry * 0.55, cx - rx, cy)
    else:
        c.curve_to(cx + rx, cy + ry * 0.38, cx + jw, cy + ry * 0.62, cx + jw * chin + 1.5, cy + ry * 0.9)
        c.curve_to(cx + jw * chin * 0.45, cy + ry * 1.02, cx - jw * chin * 0.45, cy + ry * 1.02, cx - jw * chin - 1.5, cy + ry * 0.9)
        c.curve_to(cx - jw, cy + ry * 0.62, cx - rx, cy + ry * 0.38, cx - rx, cy)
    c.close_path()


def draw_head(hi, view):
    s, c = surf(CW, CW)
    h = HEADS[hi]
    head_path(c, h, view)
    off = 2 if view == 1 else 0
    rgrad(c, CX - 5 + off, HEAD_CY - 7, 1, 24, [(0, gray(255), 1), (0.6, gray(236), 1), (1, gray(196), 1)])
    c.fill_preserve()
    outline(c, 2.0)
    return s


def cap_outer(c, cx, cy, rx, ry, grow, lowy):
    c.move_to(cx - rx - grow, lowy)
    c.curve_to(cx - rx - grow, cy - ry * 0.6 - grow, cx - rx * 0.56, cy - ry - grow * 1.3, cx, cy - ry - grow * 1.3)
    c.curve_to(cx + rx * 0.56, cy - ry - grow * 1.3, cx + rx + grow, cy - ry * 0.6 - grow, cx + rx + grow, lowy)


HAIRS = ['buzz', 'short', 'crop', 'mop', 'bob', 'long', 'ponytail', 'bun', 'afro', 'mohawk', 'spiky', 'braids', 'curly', 'slick']


def hair_shape(c, style, view, rnd):
    cx, cy = CX, HEAD_CY
    rx, ry = 15.5, 16.5
    if view == 1:
        cx += 2
    strands = []
    if style == 'buzz':
        g = 1.0
        if view == 0:
            cap_outer(c, cx, cy, rx, ry, g, cy - 1)
            c.curve_to(cx + rx * 0.6, cy - ry * 0.45, cx - rx * 0.6, cy - ry * 0.45, cx - rx - g, cy - 1)
        elif view == 2:
            cap_outer(c, cx, cy, rx, ry, g, cy + ry * 0.55)
            c.curve_to(cx + rx * 0.5, cy + ry * 0.7, cx - rx * 0.5, cy + ry * 0.7, cx - rx - g, cy + ry * 0.55)
        else:
            c.move_to(cx - rx - g, cy + ry * 0.5)
            c.curve_to(cx - rx - g, cy - ry * 0.7, cx - rx * 0.4, cy - ry - g, cx + 2, cy - ry - g)
            c.curve_to(cx + rx * 0.6, cy - ry - g, cx + rx * 0.9, cy - ry * 0.7, cx + rx * 0.7, cy - ry * 0.35)
            c.curve_to(cx + rx * 0.2, cy - ry * 0.25, cx - rx * 0.1, cy - ry * 0.1, cx - rx * 0.25, cy + ry * 0.3)
            c.curve_to(cx - rx * 0.5, cy + ry * 0.55, cx - rx * 0.8, cy + ry * 0.6, cx - rx - g, cy + ry * 0.5)
        c.close_path()
        return 'buzz'
    vol = {'short': 2.2, 'crop': 2.0, 'mop': 3.4, 'bob': 3.0, 'long': 3.0, 'ponytail': 2.4, 'bun': 2.4, 'afro': 8.5,
           'mohawk': 0, 'spiky': 3.0, 'braids': 2.6, 'curly': 4.0, 'slick': 1.8}[style]
    if style == 'mohawk':
        if view == 1:
            pts = [(cx - rx * 0.9, cy + ry * 0.1)]
            for i in range(7):
                a = math.pi * (1.0 - i / 6.0) * 0.95 + 0.05
                r1 = ry + (6 if i % 2 == 0 else 2.5)
                pts.append((cx - 1 + math.cos(a) * r1 * 0.95, cy - math.sin(a) * r1))
            pts.append((cx + rx * 0.6, cy - ry * 0.55))
            pts.append((cx - rx * 0.5, cy - ry * 0.4))
            poly(c, pts)
        else:
            w = 4.5
            top = cy - ry - 6
            c.move_to(cx - w, cy - ry * 0.35 if view == 0 else cy + ry * 0.4)
            c.curve_to(cx - w - 1, cy - ry * 0.8, cx - w, top, cx, top - 1)
            c.curve_to(cx + w, top, cx + w + 1, cy - ry * 0.8, cx + w, cy - ry * 0.35 if view == 0 else cy + ry * 0.4)
            c.close_path()
        return 'mohawk'
    if view == 0:
        lowy = cy + ry * (0.15 if style not in ('bob', 'long', 'braids', 'afro', 'curly', 'mop') else 0.5)
        if style in ('long', 'braids'):
            lowy = cy + ry * 0.9
        if style == 'afro':
            lowy = cy + ry * 0.45
        cap_outer(c, cx, cy, rx, ry, vol, lowy)
        if style == 'long':
            c.curve_to(cx + rx + vol + 1, cy + ry * 1.3, cx + rx + 1, cy + ry * 1.6, cx + rx - 3, cy + ry * 1.55)
            c.curve_to(cx + rx - 4, cy + ry * 0.9, cx + rx - 2, cy + ry * 0.3, cx + rx - 3, cy - ry * 0.05)
        elif style == 'braids':
            c.line_to(cx + rx + 2, cy + ry * 1.5)
            c.line_to(cx + rx - 3, cy + ry * 1.5)
            c.line_to(cx + rx - 2.5, cy - ry * 0.05)
        elif style in ('bob', 'mop', 'curly', 'afro'):
            c.curve_to(cx + rx + vol * 0.6, cy + ry * 0.75, cx + rx - 1, cy + ry * 0.75, cx + rx - 2, cy + ry * 0.2)
        if style in ('mop', 'curly'):
            c.curve_to(cx + rx * 0.5, cy - ry * 0.1, cx + rx * 0.1, cy - ry * 0.32, cx - rx * 0.1, cy - ry * 0.22)
            c.curve_to(cx - rx * 0.4, cy - ry * 0.12, cx - rx * 0.7, cy - ry * 0.25, cx - rx + 2, cy + ry * 0.2)
        elif style == 'slick':
            c.curve_to(cx + rx * 0.6, cy - ry * 0.48, cx - rx * 0.2, cy - ry * 0.62, cx - rx * 0.5, cy - ry * 0.4)
            c.curve_to(cx - rx * 0.8, cy - ry * 0.3, cx - rx - 1, cy - ry * 0.1, cx - rx - 1, lowy)
        elif style == 'spiky':
            c.curve_to(cx + rx * 0.5, cy - ry * 0.42, cx - rx * 0.5, cy - ry * 0.42, cx - rx + 1, cy + ry * 0.05)
        elif style == 'afro':
            c.curve_to(cx + rx * 0.4, cy - ry * 0.35, cx - rx * 0.4, cy - ry * 0.35, cx - rx + 2, cy + ry * 0.2)
        else:
            c.curve_to(cx + rx * 0.62, cy - ry * 0.38, cx + rx * 0.1, cy - ry * 0.5, cx - rx * 0.2, cy - ry * 0.42)
            c.curve_to(cx - rx * 0.6, cy - ry * 0.35, cx - rx * 0.9, cy - ry * 0.15, cx - rx + 2.5, cy - ry * 0.05)
        if style == 'long':
            c.line_to(cx - rx + 3, cy + ry * 0.0)
            c.curve_to(cx - rx + 2, cy + ry * 0.3, cx - rx + 4, cy + ry * 0.9, cx - rx + 3, cy + ry * 1.55)
            c.curve_to(cx - rx - 1, cy + ry * 1.6, cx - rx - vol - 1, cy + ry * 1.3, cx - rx - vol, lowy)
        elif style == 'braids':
            c.line_to(cx - rx + 2.5, cy - ry * 0.05)
            c.line_to(cx - rx + 3, cy + ry * 1.5)
            c.line_to(cx - rx - 2, cy + ry * 1.5)
        elif style in ('bob', 'mop', 'curly', 'afro'):
            c.curve_to(cx - rx + 1, cy + ry * 0.75, cx - rx - vol * 0.6, cy + ry * 0.75, cx - rx - vol, lowy)
        c.close_path()
    elif view == 2:
        lowy = cy + ry * 0.62
        cap_outer(c, cx, cy, rx, ry, vol, cy)
        if style in ('long', 'braids'):
            c.curve_to(cx + rx + vol, cy + ry * 1.0, cx + rx + 1, cy + ry * 1.6, cx + rx - 2, cy + ry * 1.7)
            c.curve_to(cx + 4, cy + ry * 1.82, cx - 4, cy + ry * 1.82, cx - rx + 2, cy + ry * 1.7)
            c.curve_to(cx - rx - 1, cy + ry * 1.6, cx - rx - vol, cy + ry * 1.0, cx - rx - vol, cy)
        elif style in ('bob', 'mop', 'curly', 'afro'):
            d = 0.95 if style != 'afro' else 0.75
            c.curve_to(cx + rx + vol, cy + ry * d, cx + rx * 0.5, cy + ry * (d + 0.15), cx, cy + ry * (d + 0.12))
            c.curve_to(cx - rx * 0.5, cy + ry * (d + 0.15), cx - rx - vol, cy + ry * d, cx - rx - vol, cy)
        else:
            c.curve_to(cx + rx + vol * 0.6, lowy, cx + rx * 0.4, cy + ry * 0.75, cx, cy + ry * 0.74)
            c.curve_to(cx - rx * 0.4, cy + ry * 0.75, cx - rx - vol * 0.6, lowy, cx - rx - vol, cy)
        c.close_path()
    else:
        front = cx + rx * 0.62
        c.move_to(front, cy - ry * 0.2)
        c.curve_to(cx + rx * 0.9 + vol * 0.3, cy - ry * 0.55, cx + rx * 0.7 + vol * 0.3, cy - ry - vol, cx, cy - ry - vol * 1.2)
        c.curve_to(cx - rx * 0.7, cy - ry - vol, cx - rx - vol, cy - ry * 0.6, cx - rx - vol, cy + ry * 0.1)
        if style in ('long', 'braids'):
            c.curve_to(cx - rx - vol, cy + ry * 0.9, cx - rx - 1, cy + ry * 1.5, cx - rx * 0.4, cy + ry * 1.6)
            c.curve_to(cx - rx * 0.2, cy + ry * 1.0, cx - rx * 0.1, cy + ry * 0.6, cx - rx * 0.05, cy + ry * 0.15)
        elif style in ('bob', 'mop', 'curly', 'afro'):
            c.curve_to(cx - rx - vol, cy + ry * 0.8, cx - rx * 0.6, cy + ry * 0.95, cx - rx * 0.15, cy + ry * 0.75)
            c.curve_to(cx - rx * 0.05, cy + ry * 0.4, cx + rx * 0.05, cy + ry * 0.1, cx + rx * 0.1, cy - ry * 0.1)
        else:
            c.curve_to(cx - rx - vol * 0.6, cy + ry * 0.55, cx - rx * 0.6, cy + ry * 0.6, cx - rx * 0.3, cy + ry * 0.45)
            c.curve_to(cx - rx * 0.15, cy + ry * 0.1, cx + rx * 0.1, cy - ry * 0.05, cx + rx * 0.3, cy - ry * 0.12)
        c.close_path()
    return style


def draw_hair(style, view):
    rnd = random.Random(shash((style, view)) & 0xffff)
    s, c = surf(CW, CW)
    cx, cy = CX + (2 if view == 1 else 0), HEAD_CY
    if style == 'ponytail' or style == 'bun':
        if view == 2:
            if style == 'ponytail':
                ellipse(c, cx, cy + 19, 5, 11)
            else:
                ellipse(c, cx, cy - 4, 7.5, 7)
            rgrad(c, cx - 2, cy, 1, 14, [(0, gray(245), 1), (1, gray(190), 1)])
            c.fill_preserve()
            outline(c, 1.8)
        elif view == 1:
            if style == 'ponytail':
                c.move_to(cx - 13, cy - 6)
                c.curve_to(cx - 26, cy - 2, cx - 24, cy + 14, cx - 20, cy + 22)
                c.curve_to(cx - 17, cy + 14, cx - 17, cy + 2, cx - 11, cy - 1)
                c.close_path()
            else:
                ellipse(c, cx - 15, cy - 9, 7, 7)
            rgrad(c, cx - 16, cy, 1, 16, [(0, gray(245), 1), (1, gray(190), 1)])
            c.fill_preserve()
            outline(c, 1.8)
        elif style == 'bun':
            ellipse(c, cx, cy - 18, 7, 6)
            rgrad(c, cx - 2, cy - 20, 1, 9, [(0, gray(245), 1), (1, gray(190), 1)])
            c.fill_preserve()
            outline(c, 1.8)
    kind = hair_shape(c, style, view, rnd)
    if kind == 'buzz':
        col(c, gray(210), 0.92)
        c.fill_preserve()
        outline(c, 1.2, OUT, 0.55)
        return s
    rgrad(c, cx - 5, cy - 14, 1, 26, [(0, gray(250), 1), (0.6, gray(222), 1), (1, gray(176), 1)])
    c.fill_preserve()
    c.save()
    c.clip_preserve()
    c.set_line_width(1.0)
    for i in range(16 if style != 'afro' else 40):
        if style in ('afro', 'curly'):
            px = cx + rnd.uniform(-22, 22)
            py = cy + rnd.uniform(-24, 14)
            col(c, gray(150), 0.35)
            c.arc(px, py, rnd.uniform(1.5, 3.2), 0, TAU)
            c.stroke()
            continue
        x0 = cx + rnd.uniform(-14, 14)
        y0 = cy - 17 + rnd.uniform(-3, 3)
        col(c, gray(140), 0.35)
        c.move_to(x0, y0)
        c.curve_to(x0 + rnd.uniform(-5, 5), y0 + 7, x0 + rnd.uniform(-6, 6), y0 + 12, x0 + rnd.uniform(-7, 7), y0 + rnd.uniform(10, 34 if style in ('long', 'braids') else 16))
        c.stroke()
    c.restore()
    outline(c, 2.0)
    if style == 'braids' and view == 0:
        for sx in (-1, 1):
            for k in range(5):
                ellipse(c, cx + sx * 15.5, cy + 8 + k * 4.2, 2.4, 2.3)
                col(c, gray(160), 0.5)
                c.set_line_width(0.8)
                c.stroke()
    return s


def draw_hat(kind, view):
    s, c = surf(CW, CW)
    cx, cy = CX + (2 if view == 1 else 0), HEAD_CY
    rx, ry = 15.5, 16.5
    if kind == 'tuque':
        c.move_to(cx - rx - 2.5, cy - ry * 0.22)
        c.curve_to(cx - rx - 2.5, cy - ry * 1.05, cx - rx * 0.5, cy - ry - 5, cx, cy - ry - 5)
        c.curve_to(cx + rx * 0.5, cy - ry - 5, cx + rx + 2.5, cy - ry * 1.05, cx + rx + 2.5, cy - ry * 0.22)
        c.close_path()
        rgrad(c, cx - 5, cy - 20, 1, 24, [(0, gray(250), 1), (1, gray(185), 1)])
        c.fill_preserve()
        c.save()
        c.clip_preserve()
        c.set_line_width(1.0)
        for i in range(-14, 16, 4):
            col(c, gray(150), 0.35)
            c.move_to(cx + i, cy - ry - 6)
            c.line_to(cx + i * 1.15, cy - 2)
            c.stroke()
        c.restore()
        outline(c, 2)
        rrect(c, cx - rx - 3.5, cy - ry * 0.52, 2 * rx + 7, 8, 3.5)
        lgrad(c, 0, cy - ry * 0.52, 0, cy - ry * 0.52 + 8, [(0, gray(235), 1), (1, gray(175), 1)])
        c.fill_preserve()
        outline(c, 1.8)
        if view != 2:
            ellipse(c, cx + (3 if view == 1 else 0), cy - ry - 6, 5, 5)
            rgrad(c, cx - 1, cy - ry - 8, 0.5, 6, [(0, gray(255), 1), (1, gray(200), 1)])
            c.fill_preserve()
            outline(c, 1.5)
    elif kind == 'widehat':
        brw = rx * 1.95 if view != 1 else rx * 2.1
        bry = 6.5
        by = cy - ry * 0.42
        ellipse(c, cx + (2 if view == 1 else 0), by, brw, bry)
        lgrad(c, 0, by - bry, 0, by + bry, [(0, gray(230), 1), (1, gray(160), 1)])
        c.fill_preserve()
        outline(c, 2)
        c.move_to(cx - rx * 0.85, by + 1)
        c.curve_to(cx - rx * 0.95, by - 14, cx - rx * 0.5, by - 18, cx, by - 15)
        c.curve_to(cx + rx * 0.5, by - 18, cx + rx * 0.95, by - 14, cx + rx * 0.85, by + 1)
        c.close_path()
        rgrad(c, cx - 4, by - 14, 1, 18, [(0, gray(250), 1), (1, gray(178), 1)])
        c.fill_preserve()
        outline(c, 2)
        rrect(c, cx - rx * 0.86, by - 4.5, rx * 1.72, 4, 1.5)
        col(c, gray(120), 1)
        c.fill()
    elif kind in ('helmet', 'flakhelm'):
        g = 3.0 if kind == 'helmet' else 3.8
        c.move_to(cx - rx - g, cy - ry * 0.05)
        c.curve_to(cx - rx - g, cy - ry * 1.05, cx - rx * 0.55, cy - ry - g * 1.3, cx, cy - ry - g * 1.3)
        c.curve_to(cx + rx * 0.55, cy - ry - g * 1.3, cx + rx + g, cy - ry * 1.05, cx + rx + g, cy - ry * 0.05)
        if view == 2:
            c.curve_to(cx + rx + g, cy + ry * 0.4, cx - rx - g, cy + ry * 0.4, cx - rx - g, cy - ry * 0.05)
        else:
            c.curve_to(cx + rx * 0.5, cy - ry * 0.25, cx - rx * 0.5, cy - ry * 0.25, cx - rx - g, cy - ry * 0.05)
        c.close_path()
        rgrad(c, cx - 6, cy - 22, 1, 26, [(0, gray(255), 1), (0.5, gray(215), 1), (1, gray(150), 1)])
        c.fill_preserve()
        outline(c, 2)
        if kind == 'flakhelm':
            c.set_line_width(1.0)
            col(c, gray(120), 0.6)
            for dy in (-8, -2):
                c.move_to(cx - rx, cy - ry * 0.5 + dy)
                c.curve_to(cx - rx * 0.4, cy - ry * 0.75 + dy, cx + rx * 0.4, cy - ry * 0.75 + dy, cx + rx, cy - ry * 0.5 + dy)
                c.stroke()
        ellipse(c, cx - 5, cy - ry - 0.5, 4, 2.2)
        col(c, gray(255), 0.6)
        c.fill()
    elif kind == 'hood':
        c.move_to(cx - rx - 4, cy + ry * 0.3)
        c.curve_to(cx - rx - 5, cy - ry * 1.1, cx - rx * 0.5, cy - ry - 6, cx, cy - ry - 6)
        c.curve_to(cx + rx * 0.5, cy - ry - 6, cx + rx + 5, cy - ry * 1.1, cx + rx + 4, cy + ry * 0.3)
        if view == 2:
            c.curve_to(cx + rx, cy + ry * 1.0, cx - rx, cy + ry * 1.0, cx - rx - 4, cy + ry * 0.3)
        else:
            c.curve_to(cx + rx * 0.9, cy - ry * 0.6, cx - rx * 0.9, cy - ry * 0.6, cx - rx - 4, cy + ry * 0.3)
        c.close_path()
        rgrad(c, cx - 5, cy - 18, 1, 28, [(0, gray(245), 1), (1, gray(170), 1)])
        c.fill_preserve()
        outline(c, 2)
    return s


def apparel_overlay(kind, bt, view):
    s, c = surf(CW, CW)
    g0 = body_geom(bt, view)
    cx = CX - (1.5 if view == 1 else 0)
    ty, by = g0['ty'], g0['by']
    H = by - ty
    rnd = random.Random(bt * 31 + view * 7 + len(kind))
    if kind in ('tshirt', 'shirt', 'jacket', 'vest'):
        cut = {'tshirt': 0.6, 'shirt': 0.74, 'jacket': 0.86, 'vest': 0.7}[kind]
        grow = {'tshirt': 0.8, 'shirt': 1.0, 'jacket': 1.8, 'vest': 1.6}[kind]
        g = body_geom(bt, view, grow)
        c.save()
        c.rectangle(0, 0, CW, ty + H * cut)
        c.clip()
        body_path(c, g, view)
        rgrad(c, cx - 6, ty + 10, 2, 44, [(0, gray(250), 1), (0.6, gray(228), 1), (1, gray(178), 1)])
        c.fill_preserve()
        outline(c, 2)
        if kind == 'vest':
            c.set_line_width(1.2)
            for k in range(1, 4):
                yy = ty + H * cut * k / 4.0 + 2
                col(c, gray(110), 0.55)
                c.move_to(cx - g['sw'] - 3, yy)
                c.line_to(cx + g['sw'] + 3, yy)
                c.stroke()
            if view != 1:
                for sx in (-1, 1):
                    rrect(c, cx + sx * (g['sw'] * 0.55) - 3, ty - 1, 6, H * cut * 0.55, 2)
                    col(c, gray(120), 0.9)
                    c.fill_preserve()
                    outline(c, 1.2)
        c.restore()
        yb = ty + H * cut
        c.save()
        body_path(c, g, view)
        c.clip()
        c.set_line_width(2.2)
        col(c, OUT, 0.9)
        c.move_to(0, yb)
        c.line_to(CW, yb)
        c.stroke()
        if kind == 'shirt' and view == 0:
            col(c, gray(150), 0.8)
            c.set_line_width(1.2)
            c.move_to(cx, ty + 8)
            c.line_to(cx, yb)
            c.stroke()
            for k in range(4):
                c.arc(cx + 2.2, ty + 16 + k * (H * cut - 18) / 4.0, 1.1, 0, TAU)
                col(c, gray(110), 1)
                c.fill()
        if kind == 'jacket':
            if view == 0:
                col(c, OUT, 0.8)
                c.set_line_width(1.6)
                c.move_to(cx, ty + 8)
                c.line_to(cx, yb)
                c.stroke()
                for sx in (-1, 1):
                    rrect(c, cx + sx * 9 - 4, ty + H * 0.55, 8, 6, 1.5)
                    col(c, gray(160), 1)
                    c.fill_preserve()
                    outline(c, 1.1)
            elif view == 2:
                col(c, gray(150), 0.8)
                c.set_line_width(1.2)
                c.move_to(cx, ty + 6)
                c.line_to(cx, yb)
                c.stroke()
            else:
                col(c, OUT, 0.7)
                c.set_line_width(1.4)
                c.move_to(cx + g['sw'] * 0.6, ty + 6)
                c.curve_to(cx + g['sw'] * 0.8, ty + 20, cx + g['hw'] * 0.8, yb - 10, cx + g['hw'] * 0.75, yb)
                c.stroke()
        c.restore()
        if kind in ('tshirt', 'shirt') and view != 1:
            c.save()
            body_path(c, g, view)
            c.clip()
            col(c, gray(140), 0.35)
            c.set_line_width(1.0)
            for sx in (-1, 1):
                c.move_to(cx + sx * (g['sw'] - 5), ty + 6)
                c.curve_to(cx + sx * (g['sw'] - 7), ty + 14, cx + sx * (g['sw'] - 6), ty + 20, cx + sx * (g['sw'] - 4), yb - 2)
                c.stroke()
            c.restore()
    elif kind in ('duster', 'parka', 'tribal'):
        grow = {'duster': 2.4, 'parka': 3.6, 'tribal': 1.4}[kind]
        lower = {'duster': 6, 'parka': 2, 'tribal': 0}[kind]
        g = body_geom(bt, view, grow, lower)
        flare = 4 if kind == 'duster' else 0
        if kind == 'tribal':
            c.save()
            c.rectangle(0, 0, CW, ty + H * 0.93)
            c.clip()
        body_path(c, g, view, flare)
        rgrad(c, cx - 6, ty + 10, 2, 48, [(0, gray(250), 1), (0.6, gray(226), 1), (1, gray(172), 1)])
        c.fill_preserve()
        if kind == 'tribal':
            c.restore()
            c.new_path()
            c.save()
            body_path(c, g, view, flare)
            c.clip()
            c.rectangle(0, 0, CW, ty + H * 0.93)
            c.clip()
            body_path(c, g, view, flare)
            rgrad(c, cx - 6, ty + 10, 2, 48, [(0, gray(250), 1), (0.6, gray(226), 1), (1, gray(172), 1)])
            c.fill()
            yy = ty + H * 0.93
            pts = []
            for i in range(13):
                x = cx - g['hw'] - 4 + i * (2 * g['hw'] + 8) / 12.0
                pts.append((x, yy + (3.5 if i % 2 else -0.5)))
            col(c, gray(200), 1)
            c.move_to(pts[0][0], yy - 2)
            for p in pts:
                c.line_to(*p)
            c.line_to(pts[-1][0], yy - 2)
            c.close_path()
            c.fill()
            col(c, gray(120), 0.8)
            for k in range(7):
                x = cx - g['sw'] * 0.6 + k * g['sw'] * 0.2
                c.arc(x, ty + H * 0.45, 1.3, 0, TAU)
                c.fill()
            c.restore()
            body_path(c, g, view, flare)
            c.save()
            c.rectangle(0, 0, CW, ty + H * 0.93 + 3.5)
            c.clip()
            outline(c, 2)
            c.restore()
            c.new_path()
        else:
            outline(c, 2)
        c.save()
        body_path(c, g, view, flare)
        c.clip()
        if kind == 'parka':
            col(c, gray(140), 0.45)
            c.set_line_width(1.2)
            for k in range(1, 5):
                yy = ty + (g['by'] - ty) * k / 5.0
                c.move_to(0, yy)
                c.curve_to(CW * 0.3, yy + 2, CW * 0.7, yy + 2, CW, yy)
                c.stroke()
            if view == 0:
                col(c, OUT, 0.7)
                c.set_line_width(1.5)
                c.move_to(cx, ty + 6)
                c.line_to(cx, g['by'])
                c.stroke()
        if kind == 'duster':
            col(c, OUT, 0.75)
            c.set_line_width(1.6)
            if view == 0:
                c.move_to(cx, ty + 8)
                c.line_to(cx, g['by'])
                c.stroke()
                col(c, gray(110), 1)
                rrect(c, cx - g['sw'] + 1, ty + H * 0.56, 2 * g['sw'] - 2, 3.5, 1)
                c.fill()
            elif view == 2:
                c.move_to(cx, ty + H * 0.62)
                c.line_to(cx, g['by'])
                c.stroke()
            else:
                c.move_to(cx + g['sw'] * 0.55, ty + 6)
                c.curve_to(cx + g['sw'] * 0.8, ty + 22, cx + g['hw'] * 0.9, g['by'] - 14, cx + g['hw'] + 2, g['by'])
                c.stroke()
        c.restore()
        if kind == 'parka' and view != 1:
            yy = ty + 1
            for i in range(14):
                a = math.pi + i * math.pi / 13.0
                px = cx + math.cos(a) * g['sw'] * 0.82
                py = yy + 2 + math.sin(a) * 4 + (7 if view == 2 else 0)
                ellipse(c, px, py + 3, 3.4, 3.0)
                col(c, gray(238), 1)
                c.fill_preserve()
                outline(c, 1.0, OUT, 0.6)
    return s


APPARELS = ['tshirt', 'shirt', 'jacket', 'duster', 'parka', 'vest', 'tribal']
HATS = ['tuque', 'widehat', 'helmet', 'flakhelm', 'hood']


def gen_weapon(kind):
    W, H = {'revolver': (64, 40), 'autopistol': (64, 40), 'knife': (64, 32)}.get(kind, (96, 40))
    s, c = surf(W, H)
    metal = (78, 80, 86)
    dark = (44, 45, 50)
    wood = (128, 84, 46)
    cy = H / 2

    def part(x, y, w, h, colr, r=1.5, lw=1.6):
        rrect(c, x, y, w, h, r)
        lgrad(c, 0, y, 0, y + h, [(0, shade(colr, 1.25), 1), (1, shade(colr, 0.8), 1)])
        c.fill_preserve()
        outline(c, lw)

    if kind == 'revolver':
        part(30, cy - 5, 26, 5, metal)
        part(20, cy - 8, 14, 10, metal, 2.5)
        ellipse(c, 27, cy - 2, 5, 4.5)
        col(c, dark, 1)
        c.fill_preserve()
        outline(c, 1.4)
        c.move_to(20, cy - 1)
        c.line_to(13, cy + 12)
        c.line_to(19, cy + 13)
        c.line_to(25, cy + 2)
        c.close_path()
        lgrad(c, 13, 0, 25, 0, [(0, shade(wood, 0.8), 1), (1, shade(wood, 1.2), 1)])
        c.fill_preserve()
        outline(c, 1.6)
    elif kind == 'autopistol':
        part(18, cy - 8, 36, 8, dark, 2)
        part(48, cy - 6, 9, 4, metal, 1)
        c.move_to(22, cy)
        c.line_to(17, cy + 13)
        c.line_to(24, cy + 14)
        c.line_to(29, cy)
        c.close_path()
        col(c, dark, 1)
        c.fill_preserve()
        outline(c, 1.6)
    elif kind in ('boltrifle', 'sniper'):
        part(8, cy - 2, 34, 8, wood, 3)
        c.move_to(8, cy - 1)
        c.line_to(2, cy + 8)
        c.line_to(12, cy + 9)
        c.line_to(20, cy + 5)
        c.close_path()
        col(c, wood, 1)
        c.fill_preserve()
        outline(c, 1.6)
        part(30, cy - 5, 60 if kind == 'sniper' else 54, 4.5, metal, 1)
        part(30, cy - 7, 22, 6, dark, 2)
        if kind == 'sniper':
            part(32, cy - 14, 22, 6, dark, 3)
            part(38, cy - 9, 3, 4, dark, 0.5)
        c.set_line_width(2.2)
        col(c, dark, 1)
        c.move_to(44, cy - 6)
        c.line_to(47, cy - 12)
        c.stroke()
    elif kind == 'shotgun':
        part(6, cy - 2, 30, 8, wood, 3)
        part(30, cy - 6, 50, 5, metal, 1)
        part(36, cy - 1, 30, 5, wood, 2)
        part(28, cy - 7, 14, 8, dark, 2)
    elif kind in ('assault', 'lmg', 'pulse'):
        body = (60, 64, 70) if kind != 'pulse' else (70, 92, 110)
        part(6, cy - 4, 18, 9, dark, 2)
        part(22, cy - 7, 34, 10, body, 2)
        part(54, cy - 5, 30 if kind != 'lmg' else 34, 4, metal, 1)
        if kind == 'assault':
            c.move_to(36, cy + 2)
            c.line_to(34, cy + 13)
            c.line_to(40, cy + 14)
            c.line_to(43, cy + 2)
            c.close_path()
            col(c, dark, 1)
            c.fill_preserve()
            outline(c, 1.5)
        if kind == 'lmg':
            part(30, cy + 2, 14, 9, dark, 3)
            c.set_line_width(1.6)
            col(c, dark, 1)
            c.move_to(80, cy - 2)
            c.line_to(76, cy + 10)
            c.move_to(80, cy - 2)
            c.line_to(85, cy + 10)
            c.stroke()
        if kind == 'pulse':
            for k in range(3):
                rrect(c, 28 + k * 8, cy - 4, 4, 4, 1)
                col(c, (120, 220, 255), 1)
                c.fill()
            part(80, cy - 6, 8, 6, (90, 120, 140), 2)
        part(30, cy - 11, 12, 4, dark, 1.5)
    elif kind in ('shortbow', 'recurve'):
        c.set_line_width(3.2)
        col(c, (98, 66, 36), 1)
        bend = 10 if kind == 'shortbow' else 14
        c.move_to(40, 3)
        if kind == 'recurve':
            c.curve_to(40 + bend, 8, 40 + bend, 32, 40, 37)
        else:
            c.curve_to(40 + bend, 10, 40 + bend, 30, 40, 37)
        c.stroke_preserve()
        col(c, OUT, 0.8)
        c.set_line_width(1)
        c.stroke()
        c.set_line_width(1.0)
        col(c, (220, 220, 210), 1)
        c.move_to(40, 3)
        c.line_to(40, 37)
        c.stroke()
        part(36, cy - 2, 12, 4, (90, 60, 34), 1.5)
    elif kind == 'knife':
        part(10, cy - 3, 16, 6, wood, 2)
        c.move_to(26, cy - 4)
        c.line_to(50, cy - 2)
        c.line_to(56, cy + 1)
        c.line_to(26, cy + 3)
        c.close_path()
        lgrad(c, 0, cy - 4, 0, cy + 3, [(0, (230, 232, 236), 1), (1, (140, 144, 150), 1)])
        c.fill_preserve()
        outline(c, 1.4)
    elif kind == 'club':
        c.move_to(10, cy - 2)
        c.line_to(70, cy - 7)
        c.curve_to(84, cy - 8, 84, cy + 8, 70, cy + 7)
        c.line_to(10, cy + 2)
        c.close_path()
        lgrad(c, 0, cy - 8, 0, cy + 8, [(0, shade(wood, 1.25), 1), (1, shade(wood, 0.75), 1)])
        c.fill_preserve()
        outline(c, 1.6)
    elif kind == 'spear':
        part(4, cy - 2, 72, 4, wood, 2)
        c.move_to(74, cy - 6)
        c.line_to(94, cy)
        c.line_to(74, cy + 6)
        c.close_path()
        lgrad(c, 0, cy - 6, 0, cy + 6, [(0, (225, 228, 232), 1), (1, (130, 134, 140), 1)])
        c.fill_preserve()
        outline(c, 1.4)
    elif kind == 'mace':
        part(8, cy - 2.5, 52, 5, wood, 2)
        ellipse(c, 66, cy, 11, 11)
        rgrad(c, 63, cy - 4, 1, 12, [(0, (210, 212, 216), 1), (1, (90, 92, 98), 1)])
        c.fill_preserve()
        outline(c, 1.6)
        for k in range(8):
            a = k * TAU / 8
            c.move_to(66 + math.cos(a) * 10, cy + math.sin(a) * 10)
            c.line_to(66 + math.cos(a) * 15, cy + math.sin(a) * 15)
            c.set_line_width(2.4)
            col(c, (100, 102, 108), 1)
            c.stroke()
    elif kind == 'longsword':
        part(6, cy - 3, 16, 6, (90, 55, 30), 2)
        part(20, cy - 9, 5, 18, (150, 130, 60), 1.5)
        c.move_to(25, cy - 3.5)
        c.line_to(84, cy - 2.5)
        c.line_to(92, cy)
        c.line_to(84, cy + 2.5)
        c.line_to(25, cy + 3.5)
        c.close_path()
        lgrad(c, 0, cy - 4, 0, cy + 4, [(0, (238, 240, 244), 1), (0.5, (190, 194, 200), 1), (1, (120, 124, 130), 1)])
        c.fill_preserve()
        outline(c, 1.4)
    elif kind == 'axe':
        part(6, cy - 2.5, 66, 5, wood, 2)
        c.move_to(62, cy - 3)
        c.curve_to(70, cy - 18, 84, cy - 18, 88, cy - 14)
        c.curve_to(84, cy - 4, 84, cy + 4, 88, cy + 14)
        c.curve_to(84, cy + 18, 70, cy + 18, 62, cy + 3)
        c.close_path()
        lgrad(c, 62, 0, 88, 0, [(0, (110, 112, 118), 1), (1, (226, 228, 232), 1)])
        c.fill_preserve()
        outline(c, 1.6)
    return s


WEAPONS = ['revolver', 'autopistol', 'boltrifle', 'shotgun', 'assault', 'lmg', 'sniper', 'shortbow', 'recurve', 'pulse',
           'knife', 'club', 'spear', 'mace', 'longsword', 'axe']


MPLATE = (136, 144, 156)
MDARK = (78, 84, 96)
MFRAME = (46, 50, 58)
MGLOW = (255, 84, 56)


def m_limb(c, p0, p1, w0, w1, colr, far=False):
    dx, dy = p1[0] - p0[0], p1[1] - p0[1]
    l = math.hypot(dx, dy) or 1
    nx, ny = -dy / l, dx / l
    poly(c, [(p0[0] + nx * w0 / 2, p0[1] + ny * w0 / 2), (p1[0] + nx * w1 / 2, p1[1] + ny * w1 / 2),
             (p1[0] - nx * w1 / 2, p1[1] - ny * w1 / 2), (p0[0] - nx * w0 / 2, p0[1] - ny * w0 / 2)])
    k = 0.72 if far else 1.0
    lgrad(c, p0[0] + nx * w0, p0[1] + ny * w0, p0[0] - nx * w0, p0[1] - ny * w0,
          [(0, shade(colr, 1.25 * k), 1), (1, shade(colr, 0.7 * k), 1)])
    c.fill_preserve()
    outline(c, 1.6)


def m_joint(c, p, r, far=False):
    ellipse(c, p[0], p[1], r, r)
    k = 0.72 if far else 1.0
    rgrad(c, p[0] - r * 0.3, p[1] - r * 0.3, 0.3, r * 1.2, [(0, shade(MFRAME, 2.2 * k), 1), (1, shade(MFRAME, 0.9 * k), 1)])
    c.fill_preserve()
    outline(c, 1.3)


def m_plate(c, pts, base, far=False, lw=1.8):
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    k = 0.72 if far else 1.0
    poly(c, pts)
    lgrad(c, min(xs), min(ys), max(xs), max(ys), [(0, shade(base, 1.32 * k), 1), (0.55, shade(base, 1.0 * k), 1), (1, shade(base, 0.62 * k), 1)])
    c.fill_preserve()
    outline(c, lw)
    c.save()
    poly(c, pts)
    c.clip()
    c.move_to(pts[0][0], pts[0][1] + 1.2)
    c.line_to(pts[1][0], pts[1][1] + 1.2)
    col(c, (255, 255, 255), 0.35 * k)
    c.set_line_width(1.4)
    c.stroke()
    c.restore()


def m_glow(c, x, y, r):
    rgrad(c, x, y, 0, r * 3.2, [(0, MGLOW, 0.55), (1, MGLOW, 0)])
    c.arc(x, y, r * 3.2, 0, TAU)
    c.fill()


def m_eye(c, x, y, w, h):
    m_glow(c, x + w / 2, y + h / 2, max(w, h) * 0.5)
    rrect(c, x, y, w, h, min(w, h) / 2)
    lgrad(c, 0, y, 0, y + h, [(0, (255, 210, 170), 1), (1, MGLOW, 1)])
    c.fill()


def m_blade(c, pts, far=False):
    k = 0.75 if far else 1.0
    c.move_to(*pts[0])
    c.curve_to(*pts[1], *pts[2], *pts[3])
    c.curve_to(*pts[4], *pts[5], *pts[6])
    c.close_path()
    lgrad(c, pts[0][0], pts[0][1], pts[3][0], pts[3][1], [(0, shade((176, 184, 198), k), 1), (1, shade((238, 242, 248), k), 1)])
    c.fill_preserve()
    outline(c, 1.5)
    c.move_to(*pts[0])
    c.curve_to(*pts[1], *pts[2], *pts[3])
    col(c, (255, 255, 255), 0.7 * k)
    c.set_line_width(1.1)
    c.stroke()


def m_leg_front(c, hip, knee, foot, far=False):
    m_limb(c, hip, knee, 8.5, 6.5, MDARK, far)
    m_limb(c, knee, foot, 6.5, 4.5, MPLATE, far)
    m_joint(c, knee, 3.8, far)
    m_plate(c, [(foot[0] - 6, foot[1] - 1), (foot[0] + 6, foot[1] - 1), (foot[0] + 4, foot[1] + 3), (foot[0] - 4, foot[1] + 3)], MDARK, far, 1.3)


def draw_mech_humanoid(kind, view):
    S = 112
    s, c = surf(S, S)
    cx = 56
    bulk = 1.0 if kind == 'reaper' else 1.18
    pl = MPLATE if kind == 'reaper' else (150, 146, 134)
    if view == 1:
        for far, ox in ((True, -5), (False, 0)):
            if not far:
                m_plate(c, [(cx - 9, 57), (cx + 5, 57), (cx + 3, 67), (cx - 7, 67)], MDARK)
            hip, knee, ankle, foot = (cx - 2 + ox, 63), (cx + 7 + ox, 78), (cx - 3 + ox, 90), (cx + 3 + ox, 99)
            m_limb(c, hip, knee, 8, 6, MDARK, far)
            m_limb(c, knee, ankle, 6, 5, pl, far)
            m_limb(c, ankle, foot, 5, 3.5, MDARK, far)
            m_joint(c, knee, 3.6, far)
            m_joint(c, ankle, 2.6, far)
        if kind == 'reaper':
            m_limb(c, (cx - 2, 40), (cx + 6, 52), 6, 5, MDARK, True)
            m_blade(c, [(cx + 4, 50), (cx + 18, 54), (cx + 30, 66), (cx + 34, 88), (cx + 24, 70), (cx + 14, 60), (cx + 4, 56)], True)
        m_plate(c, [(cx - 11, 36), (cx + 7, 31), (cx + 15, 39), (cx + 11, 53), (cx + 3, 61), (cx - 8, 60), (cx - 13, 48)], pl)
        c.move_to(cx - 9, 44)
        c.line_to(cx + 10, 40)
        col(c, OUT, 0.5)
        c.set_line_width(1.2)
        c.stroke()
        m_plate(c, [(cx - 8, 32), (cx + 4, 30), (cx + 7, 37), (cx - 2, 42), (cx - 9, 39)], MDARK)
        rrect(c, cx + 5, 24, 6, 8, 2)
        col(c, MFRAME, 1)
        c.fill()
        m_plate(c, [(cx + 6, 16), (cx + 19, 15), (cx + 26 * bulk - 2, 21), (cx + 22, 28), (cx + 9, 30), (cx + 5, 24)], pl)
        if kind == 'reaper':
            m_eye(c, cx + 17, 19.5, 6.5, 2.6)
        else:
            m_eye(c, cx + 19, 19.5, 4, 4)
        if kind == 'reaper':
            m_limb(c, (cx + 2, 40), (cx + 12, 50), 6.5, 5.5, MDARK)
            m_joint(c, (cx + 12, 50), 3)
            m_blade(c, [(cx + 10, 48), (cx + 26, 50), (cx + 40, 62), (cx + 46, 86), (cx + 34, 66), (cx + 22, 58), (cx + 11, 54)])
        else:
            m_limb(c, (cx + 1, 40), (cx + 9, 52), 7.5, 6.5, MDARK)
            m_limb(c, (cx + 9, 52), (cx + 18, 48), 6.5, 5.5, pl)
            m_joint(c, (cx + 9, 52), 3.4)
        return s
    back = view == 2
    hipy = 63
    for sx in (-1, 1):
        m_leg_front(c, (cx + sx * 8, hipy), (cx + sx * 12, 79), (cx + sx * 10, 98))
    m_plate(c, [(cx - 10, 57), (cx + 10, 57), (cx + 7, 68), (cx - 7, 68)], MDARK)
    if kind == 'reaper' and back:
        for sx in (-1, 1):
            m_blade(c, [(cx + sx * 24, 58), (cx + sx * 42, 66), (cx + sx * 46, 80), (cx + sx * 38, 98), (cx + sx * 38, 80), (cx + sx * 32, 70), (cx + sx * 26, 64)], True)
    tw = 17 * bulk
    m_plate(c, [(cx - tw, 34), (cx + tw, 34), (cx + tw * 0.78, 48), (cx + 8, 60), (cx - 8, 60), (cx - tw * 0.78, 48)], pl)
    c.set_line_width(1.2)
    col(c, OUT, 0.55)
    c.move_to(cx, 36)
    c.line_to(cx, 58)
    c.stroke()
    if back:
        for k in range(4):
            rrect(c, cx - 3, 38 + k * 5, 6, 3, 1)
            col(c, MDARK, 1)
            c.fill()
    else:
        for sx in (-1, 1):
            c.move_to(cx + sx * 4, 50)
            c.line_to(cx + sx * 11, 46)
            c.stroke()
        rgrad(c, cx, 44, 0, 5, [(0, (255, 170, 90), 0.9), (1, MGLOW, 0)])
        c.arc(cx, 44, 5, 0, TAU)
        c.fill()
    for sx in (-1, 1):
        if kind == 'reaper':
            sh, el, wr = (cx + sx * 21, 40), (cx + sx * 27, 54), (cx + sx * 26, 63)
        else:
            sh, el, wr = (cx + sx * 24, 40), (cx + sx * 27, 55), (cx + sx * 18, 64)
        m_limb(c, sh, el, 7 * bulk, 6, MDARK)
        m_limb(c, el, wr, 6, 5, pl)
        m_joint(c, el, 3.4)
        if kind == 'reaper' and not back:
            m_blade(c, [(wr[0] - sx * 2, wr[1] - 2), (wr[0] + sx * 16, wr[1] + 4), (wr[0] + sx * 20, wr[1] + 18), (wr[0] + sx * 12, wr[1] + 36),
                        (wr[0] + sx * 12, wr[1] + 18), (wr[0] + sx * 6, wr[1] + 8), (wr[0] - sx * 1, wr[1] + 3)])
        ps = 12 * bulk
        m_plate(c, [(cx + sx * 10, 31), (cx + sx * (12 + ps), 31), (cx + sx * (14 + ps), 39), (cx + sx * (10 + ps * 0.6), 44), (cx + sx * 11, 40)][::sx], MDARK)
    rrect(c, cx - 3.5, 27, 7, 8, 2)
    col(c, MFRAME, 1)
    c.fill()
    hw = 9 if kind == 'reaper' else 10
    m_plate(c, [(cx - hw + 1, 15), (cx + hw - 1, 15), (cx + hw + 2, 23), (cx + hw - 2, 31), (cx - hw + 2, 31), (cx - hw - 2, 23)], pl)
    if not back:
        if kind == 'reaper':
            m_eye(c, cx - 6.5, 21, 13, 3)
        else:
            m_eye(c, cx - 2.5, 20, 5, 5)
    return s


def draw_crawler(view):
    S = 160
    s, c = surf(S, S)
    cx, cy = S / 2, S / 2
    pl = (128, 134, 144)
    n = 5
    if view == 1:
        xs = [cx - 60 + i * 22 for i in range(n)]
        for i in range(n):
            x = xs[i]
            for far, ox in ((True, -3), (False, 3)):
                m_limb(c, (x + ox, cy + 12), (x + ox + 5, cy + 28), 4.5, 3.5, MDARK, far)
                m_joint(c, (x + ox + 5, cy + 28), 2.4, far)
        for i in range(n):
            x = xs[i]
            w = 28 - abs(i - 2) * 1.5
            h = 30 - abs(i - 1.5) * 2
            m_plate(c, [(x - w / 2, cy + 14), (x - w / 2 + 3, cy - h / 2), (x + w / 2 - 2, cy - h / 2 - 2), (x + w / 2 + 3, cy + 14)], pl)
            c.move_to(x - w / 2 + 4, cy - h / 2 + 7)
            c.line_to(x + w / 2, cy - h / 2 + 5)
            col(c, OUT, 0.45)
            c.set_line_width(1.1)
            c.stroke()
        hx = cx + 46
        rrect(c, hx + 6, cy - 4, 26, 6, 2)
        lgrad(c, 0, cy - 4, 0, cy + 2, [(0, (110, 114, 122), 1), (1, (50, 52, 58), 1)])
        c.fill_preserve()
        outline(c, 1.4)
        m_plate(c, [(hx - 12, cy + 14), (hx - 10, cy - 14), (hx + 8, cy - 16), (hx + 16, cy - 4), (hx + 12, cy + 14)], pl)
        m_eye(c, hx + 6, cy - 9, 5, 3)
        return s
    head_front = view == 0
    order = list(range(n))
    ys = [cy - 46 + i * 19 for i in range(n)] if head_front else [cy + 46 - i * 19 for i in range(n)]
    for i in range(n):
        y = ys[i]
        w = 40 - abs(i - 2) * 2.5
        for sx in (-1, 1):
            for k in (-5, 5):
                p0 = (cx + sx * (w / 2 - 3), y + k)
                p1 = (cx + sx * (w / 2 + 9), y + k + (4 if head_front else -4))
                m_limb(c, p0, p1, 4, 3, MDARK)
                m_joint(c, p1, 2.2)
    seq = order if head_front else order[::-1]
    for i in seq:
        y = ys[i]
        w = 40 - abs(i - 2) * 2.5
        h = 24
        m_plate(c, [(cx - w / 2 + 4, y - h / 2), (cx + w / 2 - 4, y - h / 2), (cx + w / 2, y - h / 2 + 6), (cx + w / 2 - 2, y + h / 2),
                    (cx - w / 2 + 2, y + h / 2), (cx - w / 2, y - h / 2 + 6)], pl)
        c.move_to(cx, y - h / 2 + 3)
        c.line_to(cx, y + h / 2 - 3)
        col(c, OUT, 0.4)
        c.set_line_width(1.1)
        c.stroke()
    hy = cy + 52 if head_front else cy - 52
    bdir = 1 if head_front else -1
    rrect(c, cx - 3.5, hy + (2 if head_front else -26), 7, 24, 2)
    lgrad(c, cx - 3.5, 0, cx + 3.5, 0, [(0, (110, 114, 122), 1), (1, (50, 52, 58), 1)])
    c.fill_preserve()
    outline(c, 1.4)
    m_plate(c, [(cx - 14, hy - 12 * bdir), (cx + 14, hy - 12 * bdir), (cx + 17, hy), (cx + 10, hy + 10 * bdir), (cx - 10, hy + 10 * bdir), (cx - 17, hy)][::bdir], pl)
    if head_front:
        for ex in (-7, 0, 7):
            m_eye(c, cx + ex - 2, hy - 2, 4, 3)
    return s


def draw_mech(kind, view):
    if kind == 'crawler':
        return draw_crawler(view)
    return draw_mech_humanoid(kind, view)


def build_pawn_groups():
    group('BODY', [('body_%d_%d' % (b, v), draw_body(b, v)) for b in range(5) for v in range(3)])
    group('HEAD', [('head_%d_%d' % (h, v), draw_head(h, v)) for h in range(len(HEADS)) for v in range(3)])
    group('HAIR', [('hair_%s_%d' % (h, v), draw_hair(h, v)) for h in HAIRS for v in range(3)])
    group('APPAREL', [('app_%s_%d_%d' % (a, b, v), apparel_overlay(a, b, v)) for a in APPARELS for b in range(5) for v in range(3)])
    group('HAT', [('hat_%s_%d' % (h, v), draw_hat(h, v)) for h in HATS for v in range(3)])
    group('WEAPON', [('wpn_%s' % w, gen_weapon(w)) for w in WEAPONS])
    group('MECH', [('mech_%s_%d' % (m, v), draw_mech(m, v)) for m in ('reaper', 'pikeman', 'crawler') for v in range(3)])
