from art_common import *


def blob(c, circles, base, rnd, lw=2.2, light=(0.35, -0.45)):
    xs = [x for x, y, r in circles]
    ys = [y for x, y, r in circles]
    rs = [r for x, y, r in circles]
    minx, maxx = min(x - r for x, y, r in circles), max(x + r for x, y, r in circles)
    miny, maxy = min(y - r for x, y, r in circles), max(y + r for x, y, r in circles)
    cx, cy = (minx + maxx) / 2, (miny + maxy) / 2
    R = max(maxx - minx, maxy - miny) / 2
    c.set_line_width(lw * 2)
    col(c, OUT, 0.9)
    for x, y, r in circles:
        c.new_sub_path()
        c.arc(x, y, r, 0, TAU)
    c.stroke()
    for x, y, r in circles:
        c.new_sub_path()
        c.arc(x, y, r, 0, TAU)
    rgrad(c, cx - R * light[0], cy + R * light[1], R * 0.1, R * 1.25, [(0, shade(base, 1.35), 1), (0.55, base, 1), (1, shade(base, 0.62), 1)])
    c.fill()
    for x, y, r in sorted(circles, key=lambda q: q[1]):
        c.new_sub_path()
        c.arc(x - r * 0.18, y - r * 0.22, r * 0.62, 0, TAU)
        col(c, shade(base, 1.28), 0.22)
        c.fill()
        c.new_sub_path()
        c.arc(x + r * 0.12, y + r * 0.35, r * 0.55, math.pi * 0.1, math.pi * 0.9)
        col(c, shade(base, 0.6), 0.25)
        c.set_line_width(1.2)
        c.stroke()
    for _ in range(int(R * 1.2)):
        x, y, r = circles[rnd.randrange(len(circles))]
        a = rnd.uniform(0, TAU)
        d = rnd.uniform(0, r * 0.85)
        col(c, shade(base, rnd.choice([0.7, 1.3, 1.15])), 0.35)
        c.arc(x + math.cos(a) * d, y + math.sin(a) * d, rnd.uniform(1.0, 2.4), 0, TAU)
        c.fill()


def trunk(c, x, y0, y1, w0, w1, colr):
    c.move_to(x - w0 / 2, y0)
    c.curve_to(x - w0 / 2, (y0 + y1) / 2, x - w1 / 2, y1 + 6, x - w1 / 2, y1)
    c.line_to(x + w1 / 2, y1)
    c.curve_to(x + w1 / 2, y1 + 6, x + w0 / 2, (y0 + y1) / 2, x + w0 / 2, y0)
    c.curve_to(x + w0 / 4, y0 + 3, x - w0 / 4, y0 + 3, x - w0 / 2, y0)
    c.close_path()
    lgrad(c, x - w0 / 2, 0, x + w0 / 2, 0, [(0, shade(colr, 1.2), 1), (1, shade(colr, 0.7), 1)])
    c.fill_preserve()
    outline(c, 2)


def roots(c, x, y, w, colr):
    for sx in (-1, 1):
        c.move_to(x + sx * w * 0.3, y - 6)
        c.curve_to(x + sx * w * 0.6, y - 2, x + sx * w * 0.9, y, x + sx * w * 1.1, y + 1)
        c.line_to(x + sx * w * 0.4, y + 1)
        c.close_path()
        col(c, colr, 1)
        c.fill_preserve()
        outline(c, 1.4)


def branch(c, x, y, ang, ln, w, depth, rnd, colr):
    x2 = x + math.cos(ang) * ln
    y2 = y + math.sin(ang) * ln
    for lw, cc in ((w + 2, OUT), (w, colr)):
        c.set_line_width(lw)
        col(c, cc, 0.95)
        c.move_to(x, y)
        c.line_to(x2, y2)
        c.stroke()
    if depth > 0:
        n = 2 if depth > 1 else rnd.choice([2, 3])
        for i in range(n):
            na = ang + rnd.uniform(-0.75, 0.75)
            branch(c, x2, y2, na, ln * rnd.uniform(0.58, 0.75), max(1.0, w * 0.62), depth - 1, rnd, colr)


def tree(kind, bare=False):
    W, H = 128, 176
    if kind in ('poplar', 'cypress'):
        W, H = 124, 212
    if kind == 'palm':
        W = 164
    if kind in ('pincushion', 'agave'):
        W, H = 64, 64
    if kind == 'bamboo':
        W, H = 124, 176
    s, c = surf(W, H)
    rnd = random.Random(shash(kind) & 0xffff)
    bx = W / 2
    gy = H - 10
    bark = {'birch': (226, 222, 212), 'palm': (150, 120, 84), 'saguaro': (90, 140, 70)}.get(kind, (112, 82, 56))
    if kind in ('oak', 'maple', 'willow', 'birch', 'poplar', 'cecropia', 'drago', 'teak'):
        tw = {'oak': 18, 'maple': 16, 'willow': 16, 'birch': 12, 'poplar': 12, 'cecropia': 10, 'drago': 16, 'teak': 16}[kind]
        top = {'oak': gy - 70, 'maple': gy - 72, 'willow': gy - 76, 'birch': gy - 84, 'poplar': gy - 70, 'cecropia': gy - 118, 'drago': gy - 74, 'teak': gy - 86}[kind]
        if bare:
            top = gy - 60
        roots(c, bx, gy, tw, shade(bark, 0.9))
        trunk(c, bx, gy, top, tw, tw * 0.55, bark)
        if kind == 'birch':
            for k in range(7):
                y = gy - 8 - k * 11 - rnd.uniform(0, 4)
                c.move_to(bx - tw * 0.4, y)
                c.line_to(bx + rnd.uniform(-2, 3), y + rnd.uniform(-1, 1))
                col(c, (40, 36, 34), 0.85)
                c.set_line_width(2.2)
                c.stroke()
        if bare:
            for a in (-2.1, -1.57, -1.0, -2.6, -0.5):
                branch(c, bx, top + 6, a + rnd.uniform(-0.15, 0.15), rnd.uniform(18, 26), 4, 2, rnd, bark)
            return s
        if kind == 'oak' or kind == 'teak':
            base = (78, 118, 46) if kind == 'oak' else (90, 112, 50)
            circ = [(bx + rnd.uniform(-34, 34), top - 22 + rnd.uniform(-22, 18), rnd.uniform(20, 28)) for _ in range(9)]
            circ += [(bx, top - 24, 30)]
        elif kind == 'maple':
            base = (186, 84, 44)
            circ = [(bx + rnd.uniform(-32, 32), top - 24 + rnd.uniform(-24, 16), rnd.uniform(18, 26)) for _ in range(10)] + [(bx, top - 26, 28)]
        elif kind == 'birch':
            base = (124, 160, 70)
            circ = [(bx + rnd.uniform(-26, 26), top - 26 + rnd.uniform(-28, 18), rnd.uniform(14, 20)) for _ in range(11)]
        elif kind == 'poplar':
            base = (96, 136, 52)
            circ = [(bx + rnd.uniform(-12, 12), top - 10 - k * 13, 17 - abs(k - 3) * 1.2) for k in range(8)]
        elif kind == 'willow':
            base = (110, 140, 62)
            circ = [(bx + rnd.uniform(-36, 36), top - 18 + rnd.uniform(-18, 12), rnd.uniform(18, 24)) for _ in range(9)]
        elif kind == 'cecropia':
            base = (98, 146, 58)
            circ = [(bx + rnd.uniform(-40, 40), top - 4 + rnd.uniform(-10, 8), rnd.uniform(14, 20)) for _ in range(9)]
        else:
            base = (70, 112, 52)
            circ = [(bx + (k - 4) * 9.5, top - 12 - (16 - abs(k - 4) * 3.2) * 0.6 + rnd.uniform(-3, 3), 15) for k in range(9)]
        blob(c, circ, base, rnd)
        if kind == 'willow':
            for k in range(14):
                x = bx + rnd.uniform(-46, 46)
                y0 = top - 10 + rnd.uniform(-6, 10)
                c.set_line_width(4)
                col(c, OUT, 0.7)
                c.move_to(x, y0)
                c.curve_to(x + 2, y0 + 18, x - 2, y0 + 30, x + 1, y0 + rnd.uniform(34, 48))
                c.stroke_preserve()
                c.set_line_width(2.4)
                col(c, shade(base, 1.1), 1)
                c.stroke()
        return s
    if kind == 'pine' or kind == 'spruce':
        roots(c, bx, gy, 12, shade(bark, 0.9))
        trunk(c, bx, gy, gy - 30, 12, 9, bark)
        base = (52, 92, 56) if kind == 'pine' else (46, 84, 70)
        tiers = 5
        for k in range(tiers):
            yb = gy - 22 - k * 24
            hw = 46 - k * 8
            ht = 44
            pts = []
            n = 9
            for i in range(n + 1):
                t = i / n
                x = bx - hw + 2 * hw * t
                pts.append((x, yb + (3 if i % 2 else 0)))
            c.move_to(bx, yb - ht)
            c.line_to(bx + hw, yb)
            for p in reversed(pts):
                c.line_to(*p)
            c.close_path()
            lgrad(c, bx - hw, yb - ht, bx + hw, yb, [(0, shade(base, 1.35), 1), (1, shade(base, 0.68), 1)])
            c.fill_preserve()
            outline(c, 2)
            for _ in range(12):
                x = bx + rnd.uniform(-hw * 0.7, hw * 0.7)
                y = yb - rnd.uniform(2, ht * 0.6)
                col(c, shade(base, 1.4), 0.25)
                c.arc(x, y, 1.6, 0, TAU)
                c.fill()
        return s
    if kind == 'palm':
        c.move_to(bx - 6, gy)
        c.curve_to(bx - 10, gy - 40, bx + 10, gy - 80, bx + 14, gy - 112)
        c.line_to(bx + 22, gy - 110)
        c.curve_to(bx + 18, gy - 80, bx + 2, gy - 40, bx + 8, gy)
        c.close_path()
        lgrad(c, bx - 6, 0, bx + 10, 0, [(0, shade(bark, 1.2), 1), (1, shade(bark, 0.7), 1)])
        c.fill_preserve()
        outline(c, 2)
        for k in range(9):
            y = gy - 10 - k * 11
            c.move_to(bx - 6 + k * 2.2, y)
            c.line_to(bx + 7 + k * 2.2, y - 2)
            col(c, shade(bark, 0.6), 0.8)
            c.set_line_width(1.2)
            c.stroke()
        tx, ty = bx + 18, gy - 112
        for a in [-2.9, -2.3, -1.8, -1.3, -0.8, -0.2, 0.4, 2.6]:
            ln = rnd.uniform(44, 56)
            ex, ey = tx + math.cos(a) * ln, ty + math.sin(a) * ln * 0.7 + 18
            c.move_to(tx, ty)
            c.curve_to(tx + math.cos(a) * ln * 0.5, ty + math.sin(a) * ln * 0.5 - 10, ex - math.cos(a) * 8, ey - 8, ex, ey)
            c.curve_to(ex - math.cos(a) * 14, ey - 2, tx + math.cos(a) * ln * 0.4, ty + math.sin(a) * ln * 0.4 + 4, tx, ty + 4)
            c.close_path()
            lgrad(c, tx, ty, ex, ey, [(0, (110, 150, 60), 1), (1, (70, 110, 40), 1)])
            c.fill_preserve()
            outline(c, 1.6)
        return s
    if kind == 'saguaro':
        g = (88, 140, 72)

        def arm(x0, y0, x1, y1, w):
            c.move_to(x0, y0)
            c.curve_to(x0, y0, x1, y0, x1, y1)
            c.set_line_width(w + 4)
            col(c, OUT, 0.9)
            c.stroke_preserve()
            c.set_line_width(w)
            col(c, g, 1)
            c.stroke()
        arm(bx - 4, gy - 60, bx - 26, gy - 96, 12)
        arm(bx + 4, gy - 40, bx + 24, gy - 84, 11)
        rrect(c, bx - 10, gy - 128, 20, 128, 10)
        lgrad(c, bx - 10, 0, bx + 10, 0, [(0, shade(g, 1.3), 1), (1, shade(g, 0.7), 1)])
        c.fill_preserve()
        outline(c, 2)
        c.set_line_width(1)
        for k in (-4, 0, 4):
            col(c, shade(g, 0.6), 0.7)
            c.move_to(bx + k, gy - 122)
            c.line_to(bx + k, gy - 4)
            c.stroke()
        return s
    if kind == 'pincushion':
        g = (96, 140, 76)
        ellipse(c, 32, 40, 17, 15)
        fs(c, lambda cc: rgrad(cc, 26, 32, 1, 20, [(0, shade(g, 1.3), 1), (1, shade(g, 0.7), 1)]), 2)
        for k in range(26):
            a = rnd.uniform(0, TAU)
            r = rnd.uniform(4, 15)
            x, y = 32 + math.cos(a) * r, 40 + math.sin(a) * r * 0.85
            col(c, (240, 236, 210), 0.9)
            c.arc(x, y, 0.9, 0, TAU)
            c.fill()
        for k in range(3):
            ellipse(c, 26 + k * 6, 26, 2.6, 2.4)
            fs(c, (236, 120, 160), 1)
        return s
    if kind == 'agave':
        g = (120, 156, 120)
        for k in range(9):
            a = math.pi + (k + 0.5) * math.pi / 9
            ex, ey = 32 + math.cos(a) * 28, 50 + math.sin(a) * 30
            poly(c, [(28, 52), (ex, ey), (36, 52)])
            lgrad(c, 32, 52, ex, ey, [(0, shade(g, 0.8), 1), (1, shade(g, 1.25), 1)])
            c.fill_preserve()
            outline(c, 1.4)
        return s
    if kind == 'bamboo':
        g = (126, 162, 74)
        for k in range(6):
            x = bx - 26 + k * 10 + rnd.uniform(-3, 3)
            h = rnd.uniform(110, 150)
            rrect(c, x - 3.5, gy - h, 7, h, 3)
            lgrad(c, x - 3, 0, x + 4, 0, [(0, shade(g, 1.25), 1), (1, shade(g, 0.7), 1)])
            c.fill_preserve()
            outline(c, 1.6)
            for j in range(1, int(h / 18)):
                c.move_to(x - 3.5, gy - j * 18)
                c.line_to(x + 3.5, gy - j * 18)
                col(c, shade(g, 0.55), 0.9)
                c.set_line_width(1.3)
                c.stroke()
            for j in range(3):
                yy = gy - h + 10 + j * 20
                sx = rnd.choice([-1, 1])
                c.move_to(x, yy)
                c.curve_to(x + sx * 10, yy - 6, x + sx * 18, yy - 2, x + sx * 22, yy + 4)
                c.curve_to(x + sx * 14, yy + 2, x + sx * 6, yy + 2, x, yy + 3)
                c.close_path()
                fs(c, shade(g, 1.05), 1.2)
        return s
    return s


def grass(variant, tall=False):
    s, c = surf(64, 64)
    rnd = random.Random(variant * 17 + (99 if tall else 0))
    n = 16 if not tall else 14
    for i in range(n):
        x = 32 + rnd.uniform(-20, 20)
        base_y = 54 + rnd.uniform(-4, 4)
        h = rnd.uniform(14, 26) if not tall else rnd.uniform(26, 44)
        lean = rnd.uniform(-9, 9)
        w = rnd.uniform(2.2, 3.6)
        g = rnd.choice([(118, 150, 60), (96, 130, 50), (136, 162, 70), (104, 140, 56)])
        if tall:
            g = rnd.choice([(150, 154, 72), (128, 146, 62), (162, 160, 84)])
        c.move_to(x - w, base_y)
        c.curve_to(x - w * 0.5, base_y - h * 0.5, x + lean * 0.6, base_y - h * 0.8, x + lean, base_y - h)
        c.curve_to(x + lean * 0.6 + 1, base_y - h * 0.8, x + w * 0.5, base_y - h * 0.5, x + w, base_y)
        c.close_path()
        lgrad(c, 0, base_y - h, 0, base_y, [(0, shade(g, 1.25), 1), (1, shade(g, 0.72), 1)])
        c.fill_preserve()
        outline(c, 1.0, OUT, 0.55)
    return s


def bush(kind, variant=0):
    s, c = surf(80, 80)
    rnd = random.Random(shash(kind) + variant * 7)
    base = {'bush': (80, 116, 52), 'berry': (74, 108, 56), 'berry_empty': (74, 108, 56), 'bramble': (110, 104, 62),
            'desertshrub': (138, 136, 80), 'moss': (96, 120, 76), 'sunfruit': (96, 132, 64), 'mendroot': (88, 132, 70)}[kind]
    if kind == 'bramble':
        for i in range(16):
            x0 = 40 + rnd.uniform(-6, 6)
            branch(c, x0, 66, rnd.uniform(-2.8, -0.4), rnd.uniform(14, 24), 2.2, 1, rnd, (120, 92, 60))
        circ = [(40 + rnd.uniform(-18, 18), 48 + rnd.uniform(-12, 10), rnd.uniform(5, 9)) for _ in range(7)]
        blob(c, circ, base, rnd, 1.6)
        return s
    if kind == 'mendroot':
        for k in range(7):
            a = -math.pi / 2 + (k - 3) * 0.42
            ex, ey = 40 + math.cos(a) * 26, 64 + math.sin(a) * 30
            c.move_to(40, 66)
            c.curve_to(40 + math.cos(a) * 10 - 6, 66 + math.sin(a) * 14, ex - 6, ey + 2, ex, ey)
            c.curve_to(ex + 6, ey + 2, 40 + math.cos(a) * 10 + 6, 66 + math.sin(a) * 14, 40, 66)
            c.close_path()
            lgrad(c, 40, 66, ex, ey, [(0, shade(base, 0.75), 1), (1, shade(base, 1.3), 1)])
            c.fill_preserve()
            outline(c, 1.4)
        for k in range(4):
            ellipse(c, 34 + k * 4, 34 + (k % 2) * 3, 2.4, 2.4)
            fs(c, (240, 240, 220), 1.0)
        return s
    if kind == 'moss':
        circ = [(40 + rnd.uniform(-22, 22), 56 + rnd.uniform(-6, 6), rnd.uniform(6, 10)) for _ in range(8)]
        blob(c, circ, base, rnd, 1.6)
        return s
    circ = [(40 + rnd.uniform(-18, 18), 48 + rnd.uniform(-12, 10), rnd.uniform(10, 15)) for _ in range(7)]
    if kind == 'desertshrub':
        circ = [(40 + rnd.uniform(-20, 20), 52 + rnd.uniform(-10, 8), rnd.uniform(7, 11)) for _ in range(9)]
    blob(c, circ, base, rnd, 1.8)
    if kind in ('berry', 'sunfruit'):
        fc = (150, 40, 110) if kind == 'berry' else (250, 170, 40)
        for _ in range(14 if kind == 'berry' else 7):
            x, y, r = circ[rnd.randrange(len(circ))]
            a = rnd.uniform(0, TAU)
            px, py = x + math.cos(a) * r * 0.7, y + math.sin(a) * r * 0.7
            ellipse(c, px, py, 2.6 if kind == 'berry' else 4, 2.6 if kind == 'berry' else 4)
            fs(c, lambda cc: rgrad(cc, px - 1, py - 1, 0.3, 4, [(0, shade(fc, 1.5), 1), (1, fc, 1)]), 1.0)
    return s


def crop(kind):
    s, c = surf(64, 80)
    rnd = random.Random(shash(kind) & 0xfff)
    if kind == 'rice':
        for i in range(7):
            x = 32 + (i - 3) * 6 + rnd.uniform(-2, 2)
            h = rnd.uniform(36, 48)
            lean = rnd.uniform(-6, 6)
            c.move_to(x - 2, 74)
            c.curve_to(x - 1, 74 - h * 0.5, x + lean, 74 - h * 0.8, x + lean, 74 - h)
            c.curve_to(x + lean + 1, 74 - h * 0.8, x + 1, 74 - h * 0.5, x + 2, 74)
            c.close_path()
            fs(c, (124, 160, 70), 1.0, OUT, 0.6)
            for k in range(5):
                ellipse(c, x + lean + 2 + k * 0.6, 74 - h + 4 + k * 4, 2.2, 1.6)
                fs(c, (228, 210, 140), 0.8)
        return s
    if kind == 'haygrass':
        for i in range(10):
            x = 32 + rnd.uniform(-22, 22)
            h = rnd.uniform(34, 52)
            lean = rnd.uniform(-8, 8)
            c.move_to(x - 2, 74)
            c.curve_to(x - 1, 74 - h * 0.5, x + lean, 74 - h * 0.8, x + lean, 74 - h)
            c.curve_to(x + lean + 1, 74 - h * 0.8, x + 1, 74 - h * 0.5, x + 2, 74)
            c.close_path()
            fs(c, rnd.choice([(196, 178, 96), (176, 170, 86), (210, 190, 110)]), 1.0, OUT, 0.6)
        return s
    if kind == 'corn':
        c.move_to(30, 76)
        c.line_to(30, 6)
        c.line_to(35, 6)
        c.line_to(35, 76)
        c.close_path()
        fs(c, (120, 156, 66), 1.4)
        for k in range(5):
            y = 66 - k * 13
            sx = 1 if k % 2 else -1
            c.move_to(32, y)
            c.curve_to(32 + sx * 12, y - 10, 32 + sx * 22, y - 6, 32 + sx * 28, y + 4)
            c.curve_to(32 + sx * 18, y - 1, 32 + sx * 10, y + 1, 32, y + 4)
            c.close_path()
            fs(c, (110, 150, 60), 1.3)
        ellipse(c, 40, 40, 5, 11)
        fs(c, (240, 210, 80), 1.4)
        c.move_to(36, 32)
        c.curve_to(38, 44, 44, 50, 46, 52)
        c.set_line_width(2.4)
        col(c, (130, 166, 70), 1)
        c.stroke()
        return s
    if kind in ('potato', 'strawberry', 'cotton', 'ironsilk', 'sprout0', 'sprout1'):
        if kind == 'cotton' or kind == 'ironsilk':
            g = (110, 140, 70) if kind == 'cotton' else (110, 60, 56)
            for i in range(4):
                x = 32 + (i - 1.5) * 9
                branch(c, x, 76, -math.pi / 2 + rnd.uniform(-0.3, 0.3), 26, 3, 1, rnd, g if kind == 'ironsilk' else (120, 100, 70))
            circ = [(32 + rnd.uniform(-18, 18), 44 + rnd.uniform(-12, 10), rnd.uniform(6, 9)) for _ in range(7)]
            blob(c, circ, g, rnd, 1.4)
            if kind == 'cotton':
                for _ in range(8):
                    x, y, r = circ[rnd.randrange(len(circ))]
                    ellipse(c, x + rnd.uniform(-4, 4), y + rnd.uniform(-4, 4), 4.2, 3.8)
                    fs(c, (248, 248, 244), 1.0)
            else:
                for _ in range(9):
                    x, y, r = circ[rnd.randrange(len(circ))]
                    c.move_to(x - 4, y)
                    c.line_to(x + 4, y + rnd.uniform(-3, 3))
                    col(c, (200, 40, 40), 0.9)
                    c.set_line_width(1.6)
                    c.stroke()
            return s
        if kind.startswith('sprout'):
            big = kind == 'sprout1'
            sz = 1.0 if big else 0.6
            c.move_to(32, 76)
            c.line_to(32, 76 - 22 * sz)
            c.set_line_width(2.4)
            col(c, (100, 140, 60), 1)
            c.stroke()
            for sx in (-1, 1):
                ellipse(c, 32 + sx * 8 * sz, 76 - 24 * sz, 8 * sz, 4.5 * sz)
                fs(c, (126, 172, 72), 1.2)
            return s
        g = (96, 140, 66)
        circ = [(32 + rnd.uniform(-18, 18), 58 + rnd.uniform(-8, 8), rnd.uniform(8, 12)) for _ in range(7)]
        blob(c, circ, g, rnd, 1.5)
        if kind == 'strawberry':
            for _ in range(7):
                x, y, r = circ[rnd.randrange(len(circ))]
                px, py = x + rnd.uniform(-6, 6), y + rnd.uniform(-2, 6)
                poly(c, [(px - 3, py - 2), (px + 3, py - 2), (px, py + 4)])
                fs(c, (220, 40, 50), 1.0)
        else:
            for _ in range(5):
                x, y, r = circ[rnd.randrange(len(circ))]
                ellipse(c, x + rnd.uniform(-4, 4), y + rnd.uniform(-3, 3), 1.6, 1.6)
                fs(c, (236, 230, 200), 0)
        return s
    return s


TREES = ['oak', 'poplar', 'pine', 'birch', 'maple', 'willow', 'palm', 'cecropia', 'bamboo', 'saguaro', 'drago', 'teak', 'spruce']
BARE = ['oak', 'poplar', 'birch', 'maple', 'willow', 'teak']


def build_plant_groups():
    items = []
    for v in range(3):
        items.append(('grass_%d' % v, grass(v)))
    for v in range(2):
        items.append(('tallgrass_%d' % v, grass(v + 5, True)))
    for k in ('bush', 'berry', 'berry_empty', 'bramble', 'desertshrub', 'moss', 'sunfruit', 'mendroot'):
        items.append(('shrub_%s' % k, bush(k)))
    items.append(('plant_pincushion', tree('pincushion')))
    items.append(('plant_agave', tree('agave')))
    group('PLANT_SMALL', items)
    group('CROP', [('crop_%s' % k, crop(k)) for k in ('rice', 'potato', 'corn', 'strawberry', 'cotton', 'haygrass', 'ironsilk', 'sprout0', 'sprout1')])
    group('TREE', [('tree_%s' % k, tree(k)) for k in TREES])
    group('TREE_BARE', [('treebare_%s' % k, tree(k, True)) for k in BARE])
