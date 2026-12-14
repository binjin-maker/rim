from art_common import *

SPECIES = [
    dict(n='deer', ds=1.7, bl=0.27, bh=0.15, ll=0.25, lt=0.035, hr=0.075, sl=0.06, nx=0.06, ny=0.18, ears='side', horns='antlers', tail='short',
         c=(152, 108, 70), b=(222, 196, 156), d=(62, 46, 34), hc=(222, 206, 172)),
    dict(n='woolox', ds=2.6, bl=0.3, bh=0.2, ll=0.15, lt=0.05, hr=0.09, sl=0.05, nx=0.02, ny=0.04, ears='side', horns='curl', tail='short', fluffy=True,
         c=(124, 100, 76), b=(150, 126, 100), d=(56, 44, 34), hc=(208, 198, 168)),
    dict(n='boar', ds=1.5, bl=0.28, bh=0.17, ll=0.12, lt=0.045, hr=0.1, sl=0.08, nx=0.0, ny=0.02, ears='tri', horns='tusk', tail='thin',
         c=(98, 78, 62), b=(130, 108, 88), d=(52, 42, 32), hc=(240, 236, 220), bristle=True),
    dict(n='hare', ds=0.9, bl=0.23, bh=0.15, ll=0.12, lt=0.04, hr=0.1, sl=0.04, nx=0.04, ny=0.1, ears='long', horns='none', tail='puff',
         c=(168, 142, 116), b=(232, 222, 204), d=(96, 76, 60)),
    dict(n='squirrel', ds=0.75, bl=0.2, bh=0.14, ll=0.1, lt=0.04, hr=0.1, sl=0.04, nx=0.06, ny=0.1, ears='tri', horns='none', tail='squirrel',
         c=(176, 98, 52), b=(232, 194, 154), d=(92, 52, 32)),
    dict(n='ibex', ds=1.6, bl=0.26, bh=0.15, ll=0.22, lt=0.035, hr=0.075, sl=0.055, nx=0.05, ny=0.15, ears='side', horns='ibex', tail='short',
         c=(160, 132, 96), b=(222, 202, 170), d=(72, 56, 40), hc=(112, 96, 76)),
    dict(n='alpaca', ds=1.9, bl=0.24, bh=0.17, ll=0.2, lt=0.045, hr=0.07, sl=0.05, nx=0.08, ny=0.3, ears='tall', horns='none', tail='short', fluffy=True,
         c=(236, 226, 206), b=(246, 240, 228), d=(120, 104, 88)),
    dict(n='camel', ds=2.5, bl=0.27, bh=0.15, ll=0.27, lt=0.035, hr=0.065, sl=0.07, nx=0.1, ny=0.2, ears='side', horns='none', tail='thin', humps=True,
         c=(204, 164, 112), b=(226, 196, 150), d=(110, 84, 56)),
    dict(n='caribou', ds=2.0, bl=0.28, bh=0.16, ll=0.22, lt=0.04, hr=0.075, sl=0.06, nx=0.05, ny=0.16, ears='side', horns='antlers', tail='short', mane=True,
         c=(142, 122, 100), b=(232, 228, 218), d=(66, 56, 46), hc=(214, 200, 170)),
    dict(n='wolf', ds=1.5, bl=0.27, bh=0.14, ll=0.2, lt=0.035, hr=0.085, sl=0.07, nx=0.04, ny=0.08, ears='tri', horns='none', tail='bushy',
         c=(132, 130, 126), b=(214, 208, 202), d=(62, 60, 58)),
    dict(n='bear', ds=2.2, bl=0.3, bh=0.19, ll=0.15, lt=0.06, hr=0.1, sl=0.06, nx=0.02, ny=0.03, ears='round', horns='none', tail='none',
         c=(108, 78, 52), b=(134, 98, 68), d=(52, 38, 26)),
    dict(n='polarbear', ds=2.3, bl=0.3, bh=0.19, ll=0.15, lt=0.06, hr=0.1, sl=0.07, nx=0.03, ny=0.03, ears='round', horns='none', tail='none',
         c=(238, 236, 226), b=(246, 244, 236), d=(60, 58, 56)),
    dict(n='cougar', ds=1.6, bl=0.28, bh=0.13, ll=0.18, lt=0.04, hr=0.08, sl=0.04, nx=0.03, ny=0.06, ears='tri', horns='none', tail='long',
         c=(192, 152, 102), b=(236, 216, 186), d=(92, 72, 48)),
    dict(n='fox', ds=1.1, bl=0.25, bh=0.13, ll=0.16, lt=0.035, hr=0.085, sl=0.08, nx=0.03, ny=0.07, ears='tri', horns='none', tail='fox',
         c=(206, 112, 52), b=(246, 240, 230), d=(62, 42, 32)),
    dict(n='arcticfox', ds=1.0, bl=0.25, bh=0.13, ll=0.15, lt=0.035, hr=0.085, sl=0.07, nx=0.03, ny=0.07, ears='tri', horns='none', tail='fox',
         c=(240, 240, 236), b=(250, 250, 248), d=(70, 66, 64)),
    dict(n='cow', ds=2.2, bl=0.3, bh=0.17, ll=0.18, lt=0.045, hr=0.085, sl=0.06, nx=0.03, ny=0.05, ears='side', horns='short', tail='thin', spots=True,
         c=(242, 238, 228), b=(250, 248, 242), d=(70, 62, 58), hc=(230, 222, 200)),
    dict(n='pig', ds=1.6, bl=0.28, bh=0.17, ll=0.11, lt=0.045, hr=0.1, sl=0.07, nx=0.0, ny=0.02, ears='flop', horns='none', tail='curl',
         c=(238, 184, 172), b=(244, 204, 194), d=(170, 112, 104)),
    dict(n='dog', ds=1.3, bl=0.25, bh=0.14, ll=0.18, lt=0.04, hr=0.09, sl=0.07, nx=0.04, ny=0.1, ears='flop', horns='none', tail='long',
         c=(178, 132, 82), b=(232, 212, 172), d=(80, 58, 38)),
    dict(n='cat', ds=0.95, bl=0.24, bh=0.13, ll=0.15, lt=0.035, hr=0.095, sl=0.03, nx=0.04, ny=0.09, ears='tri', horns='none', tail='cat',
         c=(124, 124, 130), b=(214, 214, 218), d=(62, 62, 68), stripes=True),
    dict(n='glimmerhorn', ds=3.0, bl=0.3, bh=0.19, ll=0.17, lt=0.05, hr=0.085, sl=0.05, nx=0.04, ny=0.1, ears='side', horns='unicorn', tail='bushy', fluffy=True,
         c=(214, 226, 242), b=(236, 242, 250), d=(110, 120, 150), hc=(170, 225, 255)),
    dict(n='blastback', ds=1.9, bl=0.27, bh=0.16, ll=0.17, lt=0.04, hr=0.075, sl=0.05, nx=0.05, ny=0.12, ears='side', horns='short', tail='short', sac=True,
         c=(146, 124, 94), b=(196, 176, 142), d=(70, 56, 40), hc=(200, 190, 160)),
    dict(n='rat', ds=0.65, bl=0.22, bh=0.12, ll=0.08, lt=0.035, hr=0.08, sl=0.06, nx=0.03, ny=0.03, ears='round', horns='none', tail='rat',
         c=(112, 102, 96), b=(170, 160, 152), d=(60, 54, 50)),
    dict(n='horse', ds=2.3, bl=0.28, bh=0.16, ll=0.25, lt=0.04, hr=0.07, sl=0.07, nx=0.08, ny=0.2, ears='tall', horns='none', tail='horse', mane=True,
         c=(132, 88, 56), b=(150, 104, 68), d=(46, 34, 26)),
]
SPECIAL = ['chicken', 'tortoise']


def body_fill(c, sp, x0, y0, r):
    rgrad(c, x0 - r * 0.3, y0 - r * 0.45, r * 0.1, r * 1.3, [(0, shade(sp['c'], 1.18), 1), (0.6, sp['c'], 1), (1, shade(sp['c'], 0.72), 1)])


def fluffy_ellipse(c, cx, cy, rx, ry, n=18, bump=0.1):
    pts = []
    for i in range(n):
        a = i * TAU / n
        pts.append((cx + math.cos(a) * rx, cy + math.sin(a) * ry))
    c.move_to(*pts[0])
    for i in range(n):
        p0 = pts[i]
        p1 = pts[(i + 1) % n]
        mx, my = (p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2
        dx, dy = mx - cx, my - cy
        l = math.hypot(dx, dy) or 1
        k = 1 + bump
        c.curve_to(p0[0] + dx / l * rx * bump, p0[1] + dy / l * ry * bump, p1[0] + dx / l * rx * bump, p1[1] + dy / l * ry * bump, p1[0], p1[1])
    c.close_path()


def leg(c, x, y0, y1, w, colr, far=False):
    k = 0.78 if far else 1.0
    rrect(c, x - w / 2, y0, w, y1 - y0, w * 0.45)
    lgrad(c, x - w / 2, 0, x + w / 2, 0, [(0, shade(colr, 1.05 * k), 1), (1, shade(colr, 0.75 * k), 1)])
    c.fill_preserve()
    outline(c, 1.6)


def ears_side(c, sp, hx, hy, hr, S, view):
    e = sp['ears']
    ec = shade(sp['c'], 0.95)
    if e == 'none':
        return
    if view == 1:
        ex, ey = hx - hr * 0.35, hy - hr * 0.75
        if e == 'tri':
            poly(c, [(ex - hr * 0.35, ey + hr * 0.3), (ex - hr * 0.1, ey - hr * 0.75), (ex + hr * 0.3, ey + hr * 0.2)])
        elif e == 'long':
            ellipse(c, ex - hr * 0.2, ey - hr * 0.9, hr * 0.28, hr * 1.0)
        elif e == 'tall':
            ellipse(c, ex, ey - hr * 0.35, hr * 0.2, hr * 0.55)
        elif e == 'round':
            ellipse(c, ex, ey + hr * 0.1, hr * 0.3, hr * 0.28)
        elif e == 'flop':
            ellipse(c, ex - hr * 0.1, ey + hr * 0.55, hr * 0.28, hr * 0.55)
        elif e == 'side':
            ellipse(c, ex - hr * 0.35, ey + hr * 0.15, hr * 0.48, hr * 0.22)
        fs(c, lambda cc: rgrad(cc, ex, ey, 1, hr, [(0, shade(ec, 1.1), 1), (1, shade(ec, 0.75), 1)]), 1.6)
        return
    for sx in (-1, 1):
        ex, ey = hx + sx * hr * 0.62, hy - hr * 0.7
        if e == 'tri':
            poly(c, [(ex - sx * hr * 0.3, ey + hr * 0.25), (ex + sx * hr * 0.15, ey - hr * 0.7), (ex + sx * hr * 0.4, ey + hr * 0.3)])
        elif e == 'long':
            ellipse(c, ex - sx * hr * 0.15, ey - hr * 0.85, hr * 0.24, hr * 0.95)
        elif e == 'tall':
            ellipse(c, ex, ey - hr * 0.3, hr * 0.18, hr * 0.5)
        elif e == 'round':
            ellipse(c, ex, ey + hr * 0.05, hr * 0.28, hr * 0.26)
        elif e == 'flop':
            ellipse(c, ex + sx * hr * 0.25, ey + hr * 0.55, hr * 0.25, hr * 0.5)
        elif e == 'side':
            ellipse(c, ex + sx * hr * 0.35, ey + hr * 0.3, hr * 0.45, hr * 0.2)
        fs(c, lambda cc: rgrad(cc, ex, ey, 1, hr, [(0, shade(ec, 1.1), 1), (1, shade(ec, 0.75), 1)]), 1.6)


def horns(c, sp, hx, hy, hr, view, front=True):
    h = sp['horns']
    if h == 'none':
        return
    hc = sp.get('hc', (220, 210, 180))
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    sides = (1,) if view == 1 else (-1, 1)
    for sx in sides:
        bx = hx + (sx * hr * 0.45 if view != 1 else -hr * 0.05)
        by = hy - hr * 0.8
        if h == 'antlers':
            pts = [(bx, by)]
            dx = sx * hr * 0.4 if view != 1 else -hr * 0.3
            main = [(bx, by), (bx + dx * 1.2, by - hr * 0.9), (bx + dx * 2.0, by - hr * 1.7), (bx + dx * 2.4, by - hr * 2.4)]
            branches = [(1, (bx + dx * 2.2, by - hr * 0.9)), (2, (bx + dx * 1.2, by - hr * 2.2)), (2, (bx + dx * 3.1, by - hr * 2.0))]
            for w, cc in ((4.0, OUT), (2.4, hc)):
                c.set_line_width(w)
                col(c, cc, 0.95)
                c.move_to(*main[0])
                for p in main[1:]:
                    c.line_to(*p)
                c.stroke()
                for i, tgt in branches:
                    c.move_to(*main[i])
                    c.line_to(*tgt)
                    c.stroke()
        elif h in ('curl', 'ibex'):
            big = 1.6 if h == 'ibex' else 1.0
            for w, cc in ((5.0 * big, OUT), (3.2 * big, hc)):
                c.set_line_width(w)
                col(c, cc, 0.95)
                if view == 1:
                    c.move_to(bx, by + hr * 0.2)
                    if h == 'ibex':
                        c.curve_to(bx - hr * 0.3, by - hr * 1.5, bx - hr * 1.6, by - hr * 1.6, bx - hr * 1.9, by - hr * 0.2)
                    else:
                        c.curve_to(bx - hr * 0.6, by - hr * 0.6, bx - hr * 1.2, by + hr * 0.2, bx - hr * 0.6, by + hr * 0.8)
                else:
                    c.move_to(bx, by + hr * 0.2)
                    if h == 'ibex':
                        c.curve_to(bx + sx * hr * 0.2, by - hr * 1.6, bx + sx * hr * 1.2, by - hr * 1.8, bx + sx * hr * 1.5, by - hr * 0.6)
                    else:
                        c.curve_to(bx + sx * hr * 0.9, by - hr * 0.7, bx + sx * hr * 1.4, by + hr * 0.1, bx + sx * hr * 0.9, by + hr * 0.7)
                c.stroke()
        elif h == 'short':
            for w, cc in ((4.0, OUT), (2.4, hc)):
                c.set_line_width(w)
                col(c, cc, 0.95)
                c.move_to(bx, by + hr * 0.25)
                c.line_to(bx + (sx * hr * 0.45 if view != 1 else -hr * 0.2), by - hr * 0.35)
                c.stroke()
        elif h == 'tusk' and front:
            if view == 1:
                tx, ty = hx + hr * 1.5, hy + hr * 0.4
                for w, cc in ((3.6, OUT), (2.2, hc)):
                    c.set_line_width(w)
                    col(c, cc, 1)
                    c.move_to(tx - hr * 0.3, ty)
                    c.curve_to(tx, ty, tx + hr * 0.1, ty - hr * 0.3, tx, ty - hr * 0.5)
                    c.stroke()
            else:
                for w, cc in ((3.6, OUT), (2.2, hc)):
                    c.set_line_width(w)
                    col(c, cc, 1)
                    c.move_to(hx + sx * hr * 0.3, hy + hr * 0.55)
                    c.curve_to(hx + sx * hr * 0.6, hy + hr * 0.6, hx + sx * hr * 0.7, hy + hr * 0.3, hx + sx * hr * 0.65, hy + hr * 0.1)
                    c.stroke()
        elif h == 'unicorn' and sx == sides[0]:
            ux = hx + (hr * 0.3 if view == 1 else 0)
            uy = hy - hr * 0.7
            tip = (ux + (hr * 1.4 if view == 1 else 0), uy - hr * 2.4)
            poly(c, [(ux - hr * 0.22, uy), tip, (ux + hr * 0.22, uy)])
            lgrad(c, ux, uy, tip[0], tip[1], [(0, hc, 1), (1, (240, 250, 255), 1)])
            c.fill_preserve()
            outline(c, 1.6)


def tail(c, sp, x, y, hr, S, view):
    t = sp['tail']
    tc = sp['c']
    if t == 'none':
        return
    dirx = -1 if view == 1 else 0
    if t == 'short' or t == 'puff':
        r = S * (0.04 if t == 'short' else 0.05)
        ellipse(c, x + dirx * r * 0.5, y - r * 0.5, r, r * 0.9)
        fs(c, sp['b'] if t == 'puff' else tc, 1.5)
    elif t in ('thin', 'rat', 'horse'):
        w = 2.5 if t != 'horse' else 6
        for lw, cc in ((w + 2, OUT), (w, sp['d'] if t != 'rat' else (220, 160, 160))):
            c.set_line_width(lw)
            col(c, cc, 1)
            c.move_to(x, y)
            if view == 1:
                c.curve_to(x - S * 0.06, y + S * 0.02, x - S * 0.08, y + S * 0.1, x - S * 0.07, y + S * 0.18)
            else:
                c.curve_to(x + S * 0.01, y + S * 0.05, x - S * 0.01, y + S * 0.1, x, y + S * 0.16)
            c.stroke()
        if t == 'thin':
            ellipse(c, x - (S * 0.07 if view == 1 else 0), y + S * 0.18, 3, 4)
            fs(c, sp['d'], 1.2)
    elif t == 'curl':
        c.set_line_width(2.6)
        col(c, shade(tc, 0.8), 1)
        c.arc(x + dirx * S * 0.02, y, S * 0.025, 0, TAU * 0.8)
        c.stroke()
    elif t in ('long', 'cat'):
        for lw, cc in ((S * 0.05 + 2, OUT), (S * 0.05, tc)):
            c.set_line_width(lw)
            col(c, cc, 1)
            c.move_to(x, y)
            if view == 1:
                c.curve_to(x - S * 0.12, y + S * 0.02, x - S * 0.2, y - S * 0.05, x - S * 0.2, y - S * 0.15 if t == 'cat' else y + S * 0.1)
            else:
                c.curve_to(x + S * 0.08, y + S * 0.05, x + S * 0.1, y + S * 0.1, x + S * 0.06, y + S * 0.2)
            c.stroke()
    elif t in ('bushy', 'fox', 'squirrel'):
        if view == 1:
            if t == 'squirrel':
                cx2, cy2 = x - S * 0.1, y - S * 0.16
                ellipse(c, cx2, cy2, S * 0.08, S * 0.18)
            else:
                cx2, cy2 = x - S * 0.12, y + S * 0.03
                ellipse(c, cx2, cy2, S * 0.13, S * 0.055)
        else:
            cx2, cy2 = x, y + S * 0.08
            ellipse(c, cx2, cy2, S * 0.06, S * 0.12)
        fs(c, lambda cc: rgrad(cc, cx2, cy2, 1, S * 0.15, [(0, shade(tc, 1.15), 1), (1, shade(tc, 0.75), 1)]), 1.6)
        if t == 'fox':
            if view == 1:
                ellipse(c, cx2 - S * 0.1, cy2, S * 0.04, S * 0.035)
            else:
                ellipse(c, cx2, cy2 + S * 0.09, S * 0.035, S * 0.035)
            fs(c, (250, 250, 248), 1.2)


PADK = 1.3


def padded(S):
    CS = int(round(S * PADK))
    s, c = surf(CS, CS)
    c.translate((CS - S) / 2.0, (CS - S) / 2.0)
    return s, c


def draw_animal(sp, view):
    S = int(sp['ds'] * PX)
    s, c = padded(S)
    rnd = random.Random(shash(sp['n']) & 0xfff)
    bx, by = S * 0.47, S * 0.5
    rx, ry = S * sp['bl'], S * sp['bh']
    legl = S * sp['ll']
    lw = S * sp['lt']
    hr = S * sp['hr']
    ground = by + ry * 0.5 + legl
    if ground > S * 0.94:
        shift = ground - S * 0.94
        by -= shift
        ground -= shift
    fl = sp.get('fluffy', False)
    if view == 1:
        hx = bx + rx + S * sp['nx']
        hy = by - ry * 0.55 - S * sp['ny']
        for x, far in ((bx + rx * 0.5 - lw * 0.6, True), (bx - rx * 0.6 - lw * 0.6, True)):
            leg(c, x, by + ry * 0.2, ground - 1, lw, sp['d'] if fl else shade(sp['c'], 0.85), far)
        tail(c, sp, bx - rx * 0.92, by - ry * 0.25, hr, S, 1)
        if sp.get('humps'):
            for k in (-0.35, 0.2):
                ellipse(c, bx + rx * k, by - ry * 0.85, rx * 0.28, ry * 0.5)
                fs(c, lambda cc: body_fill(cc, sp, bx, by, rx), 1.8)
        nx0, ny0 = bx + rx * 0.62, by - ry * 0.2
        c.move_to(nx0 - lw, ny0 + ry * 0.3)
        c.curve_to(nx0, ny0 - ry * 0.4, hx - hr * 0.6, hy, hx - hr * 0.2, hy + hr * 0.1)
        c.line_to(hx + hr * 0.2, hy + hr * 0.6)
        c.curve_to(hx - hr * 0.3, hy + hr * 0.9, nx0 + rx * 0.2, ny0 + ry * 0.3, nx0 + rx * 0.3, ny0 + ry * 0.6)
        c.close_path()
        fs(c, lambda cc: body_fill(cc, sp, hx, hy, hr * 2), 1.8)
        if fl:
            fluffy_ellipse(c, bx, by, rx, ry, 22, 0.12)
        else:
            ellipse(c, bx, by, rx, ry)
        fs(c, lambda cc: body_fill(cc, sp, bx, by, max(rx, ry)), 2.0)
        if sp.get('spots'):
            c.save()
            ellipse(c, bx, by, rx, ry)
            c.clip()
            for _ in range(6):
                ellipse(c, bx + rnd.uniform(-rx, rx) * 0.8, by + rnd.uniform(-ry, ry) * 0.7, rnd.uniform(rx * 0.15, rx * 0.3), rnd.uniform(ry * 0.2, ry * 0.4))
                col(c, (48, 44, 42), 0.95)
                c.fill()
            c.restore()
        if sp.get('stripes'):
            c.save()
            ellipse(c, bx, by, rx, ry)
            c.clip()
            c.set_line_width(2.4)
            for k in range(6):
                x = bx - rx * 0.7 + k * rx * 0.28
                col(c, shade(sp['c'], 0.6), 0.6)
                c.move_to(x, by - ry)
                c.line_to(x - 3, by + ry * 0.2)
                c.stroke()
            c.restore()
        if sp.get('sac'):
            ellipse(c, bx - rx * 0.1, by - ry * 0.7, rx * 0.5, ry * 0.55)
            fs(c, lambda cc: rgrad(cc, bx - rx * 0.25, by - ry, 1, rx * 0.6, [(0, (255, 200, 110), 1), (1, (210, 110, 30), 1)]), 1.8)
        if sp.get('mane'):
            ellipse(c, bx + rx * 0.75, by - ry * 0.15, rx * 0.28, ry * 0.65)
            fs(c, sp['b'] if sp['n'] == 'caribou' else shade(sp['c'], 0.55), 1.5)
        lgrad(c, 0, by, 0, by + ry, [(0, sp['b'], 0.0), (1, sp['b'], 0.55)])
        c.save()
        ellipse(c, bx, by, rx * 0.96, ry * 0.96)
        c.clip()
        c.rectangle(bx - rx, by + ry * 0.2, rx * 2, ry)
        c.fill()
        c.restore()
        for x in (bx + rx * 0.55, bx - rx * 0.55):
            leg(c, x, by + ry * 0.35, ground, lw, sp['d'] if fl else shade(sp['c'], 0.95))
            ellipse(c, x, ground - lw * 0.3, lw * 0.55, lw * 0.35)
            fs(c, sp['d'], 1.2)
        ears_side(c, sp, hx, hy, hr, S, 1)
        ellipse(c, hx, hy, hr * 1.1, hr)
        fs(c, lambda cc: body_fill(cc, sp, hx, hy, hr * 1.4), 1.8)
        sx2, sy2 = hx + hr * 0.85, hy + hr * 0.3
        ellipse(c, sx2, sy2, S * sp['sl'] + hr * 0.25, hr * 0.5)
        fs(c, lambda cc: rgrad(cc, sx2, sy2 - hr * 0.2, 1, hr, [(0, shade(sp['b'], 1.05), 1), (1, shade(sp['c'], 0.85), 1)]), 1.6)
        ellipse(c, sx2 + S * sp['sl'] + hr * 0.12, sy2 - hr * 0.05, hr * 0.14, hr * 0.12)
        col(c, sp['d'], 1)
        c.fill()
        ellipse(c, hx + hr * 0.25, hy - hr * 0.2, hr * 0.13, hr * 0.15)
        col(c, (20, 16, 14), 1)
        c.fill()
        horns(c, sp, hx, hy, hr, 1)
    else:
        bw = ry * (1.05 if not fl else 1.15)
        hx = bx + S * 0.03
        hy = by - ry * 0.35 - S * sp['ny'] * 0.6
        if view == 2:
            ears_side(c, sp, hx, hy - ry * 0.25, hr, S, 0)
            horns(c, sp, hx, hy - ry * 0.25, hr, 0, False)
            ellipse(c, hx, hy - ry * 0.25, hr * 0.95, hr)
            fs(c, lambda cc: body_fill(cc, sp, hx, hy, hr * 1.4), 1.8)
        for sx in (-1, 1):
            leg(c, hx + sx * bw * 0.48, by, ground, lw * 1.1, sp['d'] if fl else shade(sp['c'], 0.9))
            ellipse(c, hx + sx * bw * 0.48, ground - lw * 0.3, lw * 0.6, lw * 0.35)
            fs(c, sp['d'], 1.2)
        if sp.get('humps') and view == 2:
            ellipse(c, hx, by - ry * 0.9, bw * 0.5, ry * 0.55)
            fs(c, lambda cc: body_fill(cc, sp, hx, by, bw), 1.8)
        if fl:
            fluffy_ellipse(c, hx, by, bw, ry * 1.05, 18, 0.12)
        else:
            ellipse(c, hx, by, bw, ry * 1.05)
        fs(c, lambda cc: body_fill(cc, sp, hx, by, max(bw, ry)), 2.0)
        if sp.get('sac'):
            ellipse(c, hx, by - ry * (0.5 if view == 2 else 0.85), bw * 0.65, ry * 0.5)
            fs(c, lambda cc: rgrad(cc, hx - bw * 0.2, by - ry, 1, bw * 0.7, [(0, (255, 200, 110), 1), (1, (210, 110, 30), 1)]), 1.8)
        if sp.get('spots'):
            c.save()
            ellipse(c, hx, by, bw, ry * 1.05)
            c.clip()
            for _ in range(4):
                ellipse(c, hx + rnd.uniform(-bw, bw) * 0.7, by + rnd.uniform(-ry, ry) * 0.6, rnd.uniform(bw * 0.2, bw * 0.35), rnd.uniform(ry * 0.2, ry * 0.35))
                col(c, (48, 44, 42), 0.95)
                c.fill()
            c.restore()
        if view == 2:
            tail(c, sp, hx, by + ry * 0.1, hr, S, 2)
        else:
            if sp.get('mane'):
                ellipse(c, hx, hy + hr * 0.9, hr * 0.9, hr * 0.9)
                fs(c, sp['b'] if sp['n'] == 'caribou' else shade(sp['c'], 0.55), 1.5)
            ears_side(c, sp, hx, hy, hr, S, 0)
            ellipse(c, hx, hy, hr * 0.98, hr * 1.02)
            fs(c, lambda cc: body_fill(cc, sp, hx, hy, hr * 1.4), 1.8)
            ellipse(c, hx, hy + hr * 0.45, hr * 0.5 + S * sp['sl'] * 0.3, hr * 0.42)
            fs(c, lambda cc: rgrad(cc, hx, hy + hr * 0.3, 1, hr, [(0, shade(sp['b'], 1.05), 1), (1, shade(sp['c'], 0.85), 1)]), 1.5)
            ellipse(c, hx, hy + hr * 0.4, hr * 0.2, hr * 0.13)
            col(c, sp['d'], 1)
            c.fill()
            for sx in (-1, 1):
                ellipse(c, hx + sx * hr * 0.42, hy - hr * 0.15, hr * 0.12, hr * 0.14)
                col(c, (20, 16, 14), 1)
                c.fill()
            horns(c, sp, hx, hy, hr, 0)
    return s


def draw_chicken(view):
    S = 52
    s, c = padded(S)
    cx, cy = S * 0.5, S * 0.55
    wc = (242, 238, 228)
    for sx in (-1, 1) if view != 1 else (0,):
        c.set_line_width(2.2)
        col(c, (230, 170, 50), 1)
        c.move_to(cx + sx * 4, cy + 8)
        c.line_to(cx + sx * 4 + (2 if view == 1 else 0), cy + 17)
        c.stroke()
    if view == 1:
        poly(c, [(cx - 8, cy - 2), (cx - 18, cy - 12), (cx - 15, cy + 2)])
        fs(c, shade(wc, 0.9), 1.5)
        ellipse(c, cx, cy, 13, 10)
        fs(c, lambda cc: rgrad(cc, cx - 3, cy - 4, 1, 14, [(0, wc, 1), (1, shade(wc, 0.75), 1)]), 1.8)
        ellipse(c, cx + 9, cy - 9, 6, 6)
        fs(c, wc, 1.6)
        poly(c, [(cx + 14, cy - 10), (cx + 19, cy - 8), (cx + 14, cy - 6)])
        fs(c, (240, 180, 50), 1.2)
        ellipse(c, cx + 9, cy - 16, 3.5, 3)
        fs(c, (220, 50, 40), 1.2)
        ellipse(c, cx + 11, cy - 10, 1.1, 1.1)
        col(c, (20, 16, 14), 1)
        c.fill()
    else:
        ellipse(c, cx, cy, 11, 10.5)
        fs(c, lambda cc: rgrad(cc, cx - 3, cy - 4, 1, 14, [(0, wc, 1), (1, shade(wc, 0.75), 1)]), 1.8)
        if view == 0:
            ellipse(c, cx, cy - 9, 6.5, 6.5)
            fs(c, wc, 1.6)
            ellipse(c, cx, cy - 16, 3, 3.5)
            fs(c, (220, 50, 40), 1.2)
            poly(c, [(cx - 2, cy - 8), (cx, cy - 4), (cx + 2, cy - 8)])
            fs(c, (240, 180, 50), 1.0)
            for sx in (-1, 1):
                ellipse(c, cx + sx * 2.8, cy - 10.5, 1.0, 1.0)
                col(c, (20, 16, 14), 1)
                c.fill()
        else:
            poly(c, [(cx - 6, cy - 4), (cx, cy - 16), (cx + 6, cy - 4)])
            fs(c, shade(wc, 0.9), 1.5)
    return s


def draw_tortoise(view):
    S = 64
    s, c = padded(S)
    cx, cy = S * 0.5, S * 0.56
    sk = (130, 120, 84)
    sh = (110, 118, 70)
    if view == 1:
        for x in (cx - 10, cx + 10):
            leg(c, x, cy + 2, cy + 13, 6, sk)
        ellipse(c, cx + 19, cy + 1, 7, 5.5)
        fs(c, sk, 1.6)
        ellipse(c, cx + 22, cy - 0.5, 1.2, 1.2)
        col(c, (20, 16, 14), 1)
        c.fill()
        c.move_to(cx - 18, cy + 4)
        c.curve_to(cx - 18, cy - 16, cx + 18, cy - 16, cx + 18, cy + 4)
        c.close_path()
    else:
        for sx in (-1, 1):
            leg(c, cx + sx * 12, cy + 2, cy + 13, 6, sk)
        if view == 0:
            ellipse(c, cx, cy + 6, 6, 6)
            fs(c, sk, 1.6)
        ellipse(c, cx, cy - 2, 17, 12)
    fs(c, lambda cc: rgrad(cc, cx - 5, cy - 10, 1, 20, [(0, shade(sh, 1.3), 1), (1, shade(sh, 0.7), 1)]), 2)
    c.set_line_width(1.2)
    col(c, shade(sh, 0.55), 0.8)
    for k in (-8, 0, 8):
        c.move_to(cx + k, cy - 11)
        c.line_to(cx + k * 1.2, cy + 3)
        c.stroke()
    if view == 0:
        for sx in (-1, 1):
            ellipse(c, cx + sx * 2.2, cy + 5, 1.0, 1.0)
            col(c, (20, 16, 14), 1)
            c.fill()
    return s


def build_animal_groups():
    items = []
    for sp in SPECIES:
        for v in range(3):
            items.append(('ani_%s_%d' % (sp['n'], v), draw_animal(sp, v)))
    for v in range(3):
        items.append(('ani_chicken_%d' % v, draw_chicken(v)))
    for v in range(3):
        items.append(('ani_tortoise_%d' % v, draw_tortoise(v)))
    group('ANIMAL', items)
