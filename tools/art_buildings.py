from art_common import *


def box(c, x, y, w, h, base, r=3, lw=2, face=0, a=1.0):
    if face > 0:
        rrect(c, x, y + h - face - r, w, face + r, r)
        col(c, shade(base, 0.55), a)
        c.fill_preserve()
        outline(c, lw)
        h -= face
    rrect(c, x, y, w, h, r)
    lgrad(c, x, y, x + w * 0.4, y + h, [(0, shade(base, 1.12), a), (1, shade(base, 0.82), a)])
    c.fill_preserve()
    outline(c, lw)


def wall(mask):
    s, c = surf(64, 64)
    N, E, S_, W = mask & 1, mask & 2, mask & 4, mask & 8
    x0 = 0 if W else 3
    x1 = 64 if E else 61
    y0 = 0 if N else 3
    y1 = 64 if S_ else 44
    c.rectangle(x0, y0, x1 - x0, y1 - y0)
    lgrad(c, 0, y0, 0, y1, [(0, gray(236), 1), (1, gray(200), 1)])
    c.fill()
    c.save()
    c.rectangle(x0, y0, x1 - x0, y1 - y0)
    c.clip()
    for row in range(-1, 9):
        yy = row * 10 + 2
        off = 10 if row % 2 else 0
        for k in range(-1, 5):
            xx = k * 20 + off
            rrect(c, xx + 1.2, yy + 1.2, 17.6, 7.6, 1.6)
            v = 210 + ((row * 7 + k * 13) % 5) * 7
            lgrad(c, xx, yy, xx, yy + 10, [(0, gray(min(255, v + 14)), 1), (1, gray(v - 12), 1)])
            c.fill_preserve()
            col(c, gray(118), 0.75)
            c.set_line_width(1.1)
            c.stroke()
    c.restore()
    if not N:
        c.rectangle(x0, y0, x1 - x0, 3)
        col(c, gray(255), 0.55)
        c.fill()
    if not S_:
        c.rectangle(x0, y1, x1 - x0, 61 - y1)
        lgrad(c, 0, y1, 0, 61, [(0, gray(150), 1), (1, gray(98), 1)])
        c.fill()
        c.set_line_width(1.2)
        col(c, gray(70), 0.55)
        for xx in range(int(x0) + 6, int(x1), 10):
            c.move_to(xx, y1 + 2)
            c.line_to(xx, 59)
            c.stroke()
        c.rectangle(x0, y1, x1 - x0, 2.2)
        col(c, gray(60), 0.6)
        c.fill()
    col(c, OUT, 0.95)
    c.set_line_width(2.4)
    if not N:
        c.move_to(x0, y0)
        c.line_to(x1, y0)
    if not E:
        c.move_to(x1, y0)
        c.line_to(x1, 61 if not S_ else 64)
    if not W:
        c.move_to(x0, y0)
        c.line_to(x0, 61 if not S_ else 64)
    if not S_:
        c.move_to(x0, 61)
        c.line_to(x1, 61)
    c.stroke()
    return s


def sandbag(mask):
    s, c = surf(64, 64)
    N, E, S_, W = mask & 1, mask & 2, mask & 4, mask & 8
    bags = [(32, 30)]
    if N:
        bags += [(32, 12), (32, 2)]
    if S_:
        bags += [(32, 48), (32, 60)]
    if E:
        bags += [(48, 30), (62, 30)]
    if W:
        bags += [(16, 30), (2, 30)]
    if mask == 0:
        bags += [(20, 32), (44, 32)]
    for x, y in sorted(bags, key=lambda b: b[1]):
        horiz = (E or W) and not (N or S_)
        rx, ry = (11, 8) if horiz or (x != 32) else (9, 9)
        ellipse(c, x, y, rx, ry)
        fs(c, lambda cc: rgrad(cc, x - 3, y - 3, 1, 12, [(0, (214, 196, 156), 1), (1, (150, 130, 92), 1)]), 1.6)
        c.move_to(x - rx * 0.6, y)
        c.line_to(x + rx * 0.6, y)
        col(c, (120, 100, 70), 0.6)
        c.set_line_width(1)
        c.stroke()
    return s


def door_half():
    s, c = surf(40, 30)
    rrect(c, 1.5, 2, 37, 26, 2.5)
    lgrad(c, 0, 2, 0, 28, [(0, gray(236), 1), (1, gray(186), 1)])
    c.fill_preserve()
    outline(c, 2)
    c.set_line_width(1.2)
    col(c, gray(120), 0.8)
    for y in (9.5, 15, 20.5):
        c.move_to(5, y)
        c.line_to(35, y)
        c.stroke()
    rrect(c, 30, 11, 4, 8, 1)
    col(c, gray(90), 1)
    c.fill()
    return s


def autodoor_half():
    s, c = surf(40, 30)
    rrect(c, 1.5, 2, 37, 26, 2.5)
    lgrad(c, 0, 2, 0, 28, [(0, (196, 204, 214), 1), (1, (150, 158, 170), 1)])
    c.fill_preserve()
    outline(c, 2)
    rrect(c, 6, 8, 22, 14, 2)
    col(c, (120, 128, 140), 1)
    c.fill()
    rrect(c, 30, 10, 5, 10, 1.5)
    col(c, (90, 200, 255), 1)
    c.fill()
    return s


def bed(kind):
    W = 128 if kind == 'double' else 64
    H = 128
    fr, bl = surf(W, H), surf(W, H)
    s, c = fr
    fc = gray(214) if kind != 'hospital' else (214, 220, 226)
    box(c, 3, 2, W - 6, H - 5, fc, 5, 2)
    box(c, 3, 2, W - 6, 14, shade(fc, 0.85), 4, 1.8)
    rrect(c, 8, 14, W - 16, H - 24, 5)
    col(c, (236, 232, 224), 1)
    c.fill_preserve()
    outline(c, 1.4)
    pillows = [(W / 2,)] if kind != 'double' else [(W / 2 - 26,), (W / 2 + 26,)]
    for (px,) in pillows:
        rrect(c, px - 20, 18, 40, 20, 7)
        fs(c, lambda cc: lgrad(cc, 0, 18, 0, 38, [(0, (255, 255, 255), 1), (1, (210, 212, 216), 1)]), 1.5)
    if kind == 'hospital':
        for x in (2, W - 8):
            rrect(c, x, 40, 6, 50, 2)
            fs(c, (170, 176, 184), 1.4)
    s2, c2 = bl
    rrect(c2, 6, 42, W - 12, H - 50, 6)
    lgrad(c2, 0, 42, 0, H - 8, [(0, gray(250), 1), (1, gray(196), 1)])
    c2.fill_preserve()
    outline(c2, 1.8)
    rrect(c2, 6, 42, W - 12, 12, 5)
    col(c2, gray(255), 0.55)
    c2.fill()
    c2.set_line_width(1.0)
    col(c2, gray(150), 0.5)
    for k in range(3):
        y = 64 + k * 16
        c2.move_to(10, y)
        c2.curve_to(W * 0.35, y + 3, W * 0.65, y - 3, W - 10, y)
        c2.stroke()
    return fr[0], bl[0]


def table(w, h):
    s, c = surf(w * 64, h * 64)
    W, H = w * 64, h * 64
    for x, y in ((6, 6), (W - 14, 6), (6, H - 14), (W - 14, H - 14)):
        rrect(c, x, y + 4, 8, 8, 2)
        fs(c, gray(140), 1.4)
    box(c, 3, 3, W - 6, H - 8, gray(222), 4, 2, face=5)
    c.save()
    rrect(c, 3, 3, W - 6, H - 13, 4)
    c.clip()
    c.set_line_width(1.0)
    rnd = random.Random(w * 10 + h)
    for k in range(int(H / 6)):
        y = 6 + k * 6 + rnd.uniform(-1, 1)
        col(c, gray(170), 0.35)
        c.move_to(4, y)
        c.curve_to(W * 0.3, y + rnd.uniform(-2, 2), W * 0.7, y + rnd.uniform(-2, 2), W - 4, y)
        c.stroke()
    c.restore()
    return s


def seat(kind):
    s, c = surf(64, 64)
    if kind == 'stool':
        ellipse(c, 32, 34, 17, 17)
        fs(c, lambda cc: rgrad(cc, 28, 30, 1, 18, [(0, gray(240), 1), (1, gray(170), 1)]), 2)
        ellipse(c, 32, 34, 11, 11)
        col(c, gray(150), 0.35)
        c.set_line_width(1)
        c.stroke()
    elif kind == 'chair':
        box(c, 14, 20, 36, 34, gray(220), 4, 2, face=4)
        box(c, 12, 8, 40, 12, gray(190), 3, 2)
        for x in (16, 28, 40):
            c.move_to(x + 2, 10)
            c.line_to(x + 2, 18)
            col(c, gray(130), 0.6)
            c.set_line_width(1.2)
            c.stroke()
    elif kind == 'armchair':
        box(c, 8, 8, 48, 50, gray(200), 8, 2, face=4)
        box(c, 14, 20, 36, 30, gray(236), 6, 1.6)
        box(c, 8, 8, 48, 13, gray(176), 6, 1.8)
        for x in (6, 48):
            box(c, x, 16, 10, 38, gray(186), 4, 1.6)
    return s


def lamp(kind):
    s, c = surf(64, 64)
    if kind == 'lamp':
        ellipse(c, 32, 50, 10, 5)
        fs(c, (90, 94, 100), 1.6)
        c.move_to(32, 50)
        c.line_to(32, 22)
        col(c, (70, 72, 78), 1)
        c.set_line_width(3)
        c.stroke()
        poly(c, [(20, 26), (24, 10), (40, 10), (44, 26)])
        fs(c, lambda cc: lgrad(cc, 20, 0, 44, 0, [(0, (250, 236, 200), 1), (1, (210, 186, 140), 1)]), 1.8)
    elif kind == 'torch':
        c.move_to(32, 56)
        c.line_to(32, 22)
        col(c, (100, 70, 44), 1)
        c.set_line_width(5)
        c.stroke_preserve()
        col(c, OUT, 0.6)
        c.set_line_width(1)
        c.stroke()
        rrect(c, 26, 16, 12, 10, 3)
        fs(c, (80, 60, 40), 1.5)
    elif kind == 'sunlamp':
        rrect(c, 10, 10, 44, 44, 8)
        fs(c, lambda cc: lgrad(cc, 0, 10, 0, 54, [(0, (180, 186, 194), 1), (1, (110, 116, 124), 1)]), 2)
        ellipse(c, 32, 32, 15, 15)
        fs(c, lambda cc: rgrad(cc, 32, 32, 1, 16, [(0, (255, 255, 240), 1), (1, (250, 220, 130), 1)]), 1.6)
    return s


def campfire():
    s, c = surf(64, 64)
    rnd = random.Random(2)
    for i in range(10):
        a = i * TAU / 10
        x, y = 32 + math.cos(a) * 20, 36 + math.sin(a) * 16
        ellipse(c, x, y, 6, 4.5)
        fs(c, lambda cc: rgrad(cc, x - 1, y - 1, 1, 7, [(0, gray(190), 1), (1, gray(110), 1)]), 1.4)
    for a in (0.5, 2.1, 3.6):
        c.save()
        c.translate(32, 36)
        c.rotate(a)
        rrect(c, -14, -3.5, 28, 7, 3.5)
        fs(c, (110, 76, 46), 1.4)
        c.restore()
    ellipse(c, 32, 36, 8, 6)
    col(c, (40, 30, 26), 0.8)
    c.fill()
    return s


def bench(kind):
    W, H = 192, 64
    if kind == 'research_hitech':
        H = 128
    s, c = surf(W, H)
    rnd = random.Random(shash(kind) & 0xfff)
    if kind in ('stove_fueled', 'stove_electric', 'smithy'):
        base = (112, 116, 122) if kind != 'smithy' else (96, 96, 100)
        box(c, 4, 4, W - 8, H - 8, base, 4, 2, face=8)
        for k in range(4 if kind != 'smithy' else 2):
            x = 30 + k * 40 if kind != 'smithy' else 50 + k * 80
            if kind == 'smithy':
                if k == 0:
                    rrect(c, x - 24, 12, 48, 30, 4)
                    fs(c, lambda cc: rgrad(cc, x, 27, 1, 26, [(0, (255, 170, 70), 1), (1, (150, 60, 20), 1)]), 1.8)
                else:
                    poly(c, [(x - 26, 22), (x + 22, 20), (x + 30, 28), (x + 10, 30), (x + 10, 40), (x - 18, 40), (x - 18, 30), (x - 26, 30)])
                    fs(c, lambda cc: lgrad(cc, 0, 20, 0, 40, [(0, (120, 122, 128), 1), (1, (60, 62, 66), 1)]), 1.8)
                continue
            ellipse(c, x, 26, 14, 11)
            col(c, (40, 40, 44), 1)
            c.fill_preserve()
            outline(c, 1.6)
            ellipse(c, x, 26, 9, 7)
            col(c, (200, 70, 40) if kind == 'stove_electric' else (70, 70, 74), 0.9 if kind == 'stove_electric' else 1)
            c.set_line_width(2)
            c.stroke()
        if kind == 'stove_fueled':
            rrect(c, W - 30, 10, 20, 36, 3)
            fs(c, (60, 50, 44), 1.6)
            for k in range(3):
                rrect(c, W - 28, 14 + k * 10, 16, 6, 2)
                fs(c, (130, 90, 56), 1.0)
        if kind == 'stove_electric':
            for k in range(4):
                ellipse(c, 30 + k * 40, H - 14, 3, 2.4)
                col(c, (90, 200, 120), 1)
                c.fill()
        return s
    if kind in ('butcher', 'tailor', 'machining', 'stonecutter', 'fabrication', 'druglab', 'research', 'research_hitech', 'comms'):
        top = {'butcher': (196, 160, 116), 'tailor': (180, 144, 104), 'machining': (130, 136, 144), 'stonecutter': (150, 150, 146),
               'fabrication': (150, 160, 176), 'druglab': (200, 206, 212), 'research': (176, 140, 100), 'research_hitech': (170, 180, 194),
               'comms': (120, 128, 140)}[kind]
        box(c, 4, 4, W - 8, H - 8, top, 4, 2, face=8)
        if kind == 'butcher':
            for k in range(6):
                ellipse(c, rnd.uniform(30, 160), rnd.uniform(14, 40), rnd.uniform(3, 7), rnd.uniform(2, 4))
                col(c, (150, 30, 30), 0.6)
                c.fill()
            c.save()
            c.translate(140, 26)
            c.rotate(-0.3)
            rrect(c, -14, -8, 22, 14, 2)
            fs(c, (220, 224, 230), 1.4)
            rrect(c, 8, -3, 16, 5, 2)
            fs(c, (90, 60, 40), 1.2)
            c.restore()
            rrect(c, 30, 14, 60, 26, 4)
            fs(c, (200, 110, 110), 1.4)
        elif kind == 'tailor':
            rrect(c, 24, 14, 50, 28, 2)
            fs(c, (90, 120, 170), 1.4)
            rrect(c, 110, 12, 40, 30, 5)
            fs(c, (230, 230, 226), 1.6)
            rrect(c, 116, 8, 10, 22, 3)
            fs(c, (60, 60, 64), 1.4)
            ellipse(c, 165, 28, 8, 8)
            fs(c, (200, 60, 60), 1.4)
        elif kind == 'machining':
            rrect(c, 20, 12, 36, 28, 3)
            fs(c, (80, 84, 92), 1.6)
            ellipse(c, 38, 26, 8, 8)
            fs(c, (170, 174, 180), 1.4)
            for k in range(4):
                rrect(c, 90 + k * 18, 14, 10, 24, 2)
                fs(c, (160, 164, 170) if k % 2 else (200, 150, 60), 1.2)
            rrect(c, 160, 16, 18, 22, 2)
            fs(c, (60, 64, 70), 1.4)
        elif kind == 'stonecutter':
            ellipse(c, 70, 26, 20, 20)
            fs(c, lambda cc: rgrad(cc, 70, 26, 2, 20, [(0, (230, 232, 236), 1), (1, (120, 124, 130), 1)]), 1.8)
            for k in range(16):
                a = k * TAU / 16
                c.move_to(70 + math.cos(a) * 18, 26 + math.sin(a) * 18)
                c.line_to(70 + math.cos(a + 0.15) * 21, 26 + math.sin(a + 0.15) * 21)
                col(c, (90, 94, 100), 1)
                c.set_line_width(1.6)
                c.stroke()
            for k in range(3):
                rrect(c, 116 + k * 20, 16, 16, 12, 2)
                fs(c, gray(170), 1.2)
        elif kind == 'fabrication':
            rrect(c, 20, 12, 70, 30, 4)
            fs(c, (60, 70, 86), 1.6)
            for k in range(5):
                rrect(c, 26 + k * 12, 18, 8, 8, 1)
                col(c, (90, 210, 255) if k % 2 else (120, 255, 160), 1)
                c.fill()
            rrect(c, 110, 14, 60, 26, 4)
            fs(c, (190, 196, 206), 1.5)
        elif kind == 'druglab':
            for k in range(5):
                x = 30 + k * 30
                ellipse(c, x, 30, 9, 9)
                fs(c, lambda cc: rgrad(cc, x - 2, 27, 1, 10, [(0, (240, 250, 255), 1), (1, (140, 200, 180), 1)]), 1.4)
                rrect(c, x - 3, 12, 6, 12, 1)
                fs(c, (220, 230, 236), 1.2)
        elif kind in ('research', 'research_hitech'):
            for k in range(3):
                rrect(c, 20 + k * 16, 12, 12, 22, 2)
                fs(c, rnd.choice([(170, 60, 50), (60, 90, 160), (70, 130, 70)]), 1.2)
            ellipse(c, 110, 24, 10, 12)
            fs(c, lambda cc: rgrad(cc, 108, 22, 1, 12, [(0, (220, 250, 240), 1), (1, (90, 180, 150), 1)]), 1.4)
            rrect(c, 140, 12, 34, 26, 3)
            fs(c, (236, 232, 220), 1.4)
            if kind == 'research_hitech':
                rrect(c, 20, 60, 150, 46, 4)
                fs(c, (60, 70, 86), 1.6)
                for k in range(8):
                    rrect(c, 28 + k * 17, 70, 12, 26, 2)
                    col(c, (90, 210, 255) if k % 3 else (120, 255, 160), 0.9)
                    c.fill()
        elif kind == 'comms':
            rrect(c, 20, 12, 100, 32, 4)
            fs(c, (40, 50, 60), 1.6)
            for k in range(6):
                rrect(c, 28 + k * 15, 18, 10, 18, 2)
                col(c, (90, 230, 150), 0.9)
                c.fill()
            ellipse(c, 155, 28, 16, 16)
            fs(c, (200, 206, 214), 1.6)
        return s
    return s


def spot(kind):
    s, c = surf(64, 64)
    c.set_line_width(2.4)
    col(c, OUT, 0.6)
    c.set_dash([5, 4])
    c.arc(32, 32, 22, 0, TAU)
    c.stroke()
    c.set_dash([])
    if kind == 'craft':
        c.save()
        c.translate(32, 32)
        c.rotate(-0.7)
        rrect(c, -3, -14, 6, 26, 2)
        fs(c, (120, 84, 50), 1.4)
        rrect(c, -10, -18, 20, 9, 2)
        fs(c, (150, 154, 160), 1.4)
        c.restore()
    else:
        c.save()
        c.translate(32, 32)
        c.rotate(0.5)
        rrect(c, -12, -9, 18, 14, 2)
        fs(c, (220, 224, 230), 1.4)
        rrect(c, 6, -3, 14, 5, 2)
        fs(c, (90, 60, 40), 1.2)
        c.restore()
    return s


def generator():
    s, c = surf(128, 128)
    box(c, 6, 10, 116, 110, (110, 114, 120), 6, 2, face=10)
    rrect(c, 20, 26, 48, 40, 4)
    fs(c, (50, 50, 54), 1.8)
    rrect(c, 26, 32, 36, 28, 3)
    fs(c, lambda cc: rgrad(cc, 44, 46, 2, 22, [(0, (255, 190, 80), 1), (1, (170, 60, 20), 1)]), 1.4)
    ellipse(c, 92, 40, 16, 16)
    fs(c, lambda cc: rgrad(cc, 90, 38, 1, 16, [(0, (150, 154, 160), 1), (1, (70, 72, 76), 1)]), 1.8)
    ellipse(c, 92, 40, 9, 9)
    col(c, (30, 30, 32), 1)
    c.fill()
    for k in range(4):
        rrect(c, 20 + k * 22, 80, 16, 16, 2)
        fs(c, (90, 94, 100), 1.2)
    return s


def solar():
    s, c = surf(192, 192)
    box(c, 4, 4, 184, 184, (100, 104, 110), 5, 2, face=6)
    for i in range(3):
        for j in range(3):
            x, y = 12 + i * 58, 12 + j * 56
            rrect(c, x, y, 52, 50, 2)
            fs(c, lambda cc: lgrad(cc, x, y, x + 52, y + 50, [(0, (90, 130, 200), 1), (0.5, (40, 70, 140), 1), (1, (70, 110, 180), 1)]), 1.4)
            c.set_line_width(0.8)
            col(c, (150, 180, 230), 0.5)
            for k in range(1, 4):
                c.move_to(x + k * 13, y)
                c.line_to(x + k * 13, y + 50)
                c.move_to(x, y + k * 12.5)
                c.line_to(x + 52, y + k * 12.5)
            c.stroke()
    return s


def turbine_parts():
    s, c = surf(64, 64)
    box(c, 12, 12, 40, 40, (170, 176, 184), 6, 2, face=4)
    ellipse(c, 32, 30, 10, 10)
    fs(c, lambda cc: rgrad(cc, 30, 28, 1, 10, [(0, (240, 244, 248), 1), (1, (150, 156, 164), 1)]), 1.8)
    s2, c2 = surf(320, 20)
    rrect(c2, 4, 4, 312, 12, 6)
    fs(c2, lambda cc: lgrad(cc, 0, 4, 0, 16, [(0, (250, 250, 252), 1), (1, (176, 180, 186), 1)]), 1.8)
    return s, s2


def small_building(kind):
    s, c = surf(64, 64)
    if kind == 'heater':
        box(c, 8, 8, 48, 48, (160, 110, 90), 5, 2, face=4)
        for k in range(5):
            rrect(c, 14, 14 + k * 7, 36, 4, 1.5)
            col(c, (230, 110, 60), 1)
            c.fill()
    elif kind == 'cooler':
        box(c, 4, 6, 56, 52, (150, 170, 190), 4, 2, face=4)
        ellipse(c, 32, 30, 18, 18)
        fs(c, (70, 90, 110), 1.6)
        for k in range(4):
            c.save()
            c.translate(32, 30)
            c.rotate(k * math.pi / 2 + 0.4)
            ellipse(c, 8, 0, 8, 4)
            fs(c, (190, 214, 236), 1.2)
            c.restore()
    elif kind == 'vent':
        box(c, 6, 10, 52, 44, gray(190), 4, 2, face=4)
        for k in range(6):
            c.move_to(12, 16 + k * 5.5)
            c.line_to(52, 16 + k * 5.5)
            col(c, gray(90), 0.9)
            c.set_line_width(2)
            c.stroke()
    elif kind == 'pcooler':
        box(c, 8, 8, 48, 48, gray(214), 4, 2, face=4)
        for x, y in ((22, 24), (40, 24), (31, 38)):
            rrect(c, x - 7, y - 6, 14, 12, 2)
            fs(c, (200, 230, 250), 1.2)
    elif kind == 'battery':
        s, c = surf(64, 128)
        box(c, 8, 6, 48, 116, (130, 136, 146), 6, 2, face=8)
        rrect(c, 18, 18, 28, 80, 3)
        fs(c, (40, 44, 50), 1.6)
        for x in (20, 36):
            rrect(c, x, 8, 8, 6, 1)
            col(c, (200, 70, 50) if x == 20 else (60, 60, 64), 1)
            c.fill()
    elif kind == 'switch':
        box(c, 16, 16, 32, 32, (120, 126, 134), 4, 2, face=3)
        rrect(c, 28, 22, 8, 16, 2)
        fs(c, (220, 200, 80), 1.2)
    elif kind == 'turret_base':
        ellipse(c, 32, 34, 22, 20)
        fs(c, lambda cc: rgrad(cc, 28, 30, 2, 24, [(0, (150, 156, 164), 1), (1, (70, 74, 80), 1)]), 2)
        for k in range(3):
            a = k * TAU / 3 + 0.5
            c.move_to(32 + math.cos(a) * 18, 34 + math.sin(a) * 16)
            c.line_to(32 + math.cos(a) * 28, 34 + math.sin(a) * 26)
            col(c, (60, 64, 70), 1)
            c.set_line_width(4)
            c.stroke()
    elif kind == 'turret_gun':
        rrect(c, 20, 24, 24, 16, 5)
        fs(c, lambda cc: lgrad(cc, 0, 24, 0, 40, [(0, (170, 176, 184), 1), (1, (90, 94, 100), 1)]), 1.8)
        rrect(c, 40, 29, 22, 6, 2)
        fs(c, (60, 62, 66), 1.6)
    elif kind == 'spiketrap':
        rrect(c, 8, 8, 48, 48, 3)
        fs(c, (120, 96, 66), 1.6)
        for i in range(3):
            for j in range(3):
                x, y = 18 + i * 14, 18 + j * 14
                poly(c, [(x - 4, y + 4), (x, y - 6), (x + 4, y + 4)])
                fs(c, (190, 180, 160), 1.0)
    elif kind == 'horseshoes':
        c.move_to(32, 34)
        c.line_to(32, 14)
        col(c, (90, 94, 100), 1)
        c.set_line_width(4)
        c.stroke()
        for x, y, a in ((20, 44, 0.3), (42, 46, -0.6)):
            c.save()
            c.translate(x, y)
            c.rotate(a)
            c.arc(0, 0, 7, 0.4, math.pi * 2 - 0.4 + math.pi)
            col(c, (150, 154, 160), 1)
            c.set_line_width(3)
            c.stroke()
            c.restore()
    elif kind == 'chess':
        box(c, 4, 4, 56, 54, gray(200), 4, 2, face=4)
        for i in range(6):
            for j in range(6):
                if (i + j) % 2 == 0:
                    c.rectangle(11 + i * 7, 9 + j * 6.5, 7, 6.5)
                    col(c, (60, 50, 40), 0.9)
                    c.fill()
        for x, y, w in ((15, 12, 1), (40, 40, 0), (30, 22, 1), (22, 36, 0)):
            ellipse(c, x, y, 2.5, 2.5)
            fs(c, (250, 250, 245) if w else (30, 28, 26), 0.8)
    elif kind == 'endtable':
        box(c, 10, 10, 44, 44, gray(214), 4, 2, face=5)
    elif kind == 'plantpot':
        ellipse(c, 32, 40, 16, 13)
        fs(c, lambda cc: rgrad(cc, 30, 38, 1, 16, [(0, gray(230), 1), (1, gray(150), 1)]), 2)
        ellipse(c, 32, 37, 12, 9)
        col(c, (80, 60, 44), 1)
        c.fill()
    elif kind == 'plantpot_flowers':
        rnd = random.Random(11)
        for _ in range(7):
            x, y = 32 + rnd.uniform(-10, 10), 32 + rnd.uniform(-8, 6)
            ellipse(c, x, y, 5, 4)
            fs(c, (80, 130, 60), 1.0)
        for _ in range(6):
            x, y = 32 + rnd.uniform(-10, 10), 30 + rnd.uniform(-8, 6)
            fc = rnd.choice([(230, 80, 90), (250, 210, 80), (200, 120, 230), (250, 250, 250)])
            for k in range(5):
                a = k * TAU / 5
                ellipse(c, x + math.cos(a) * 2.6, y + math.sin(a) * 2.6, 2.2, 2.2)
                col(c, fc, 1)
                c.fill()
            ellipse(c, x, y, 1.4, 1.4)
            col(c, (250, 220, 80), 1)
            c.fill()
    elif kind == 'droppod':
        ellipse(c, 32, 34, 24, 22)
        fs(c, lambda cc: rgrad(cc, 26, 28, 2, 26, [(0, (210, 214, 220), 1), (1, (100, 104, 110), 1)]), 2)
        ellipse(c, 32, 34, 12, 11)
        fs(c, (60, 64, 70), 1.6)
        for k in range(4):
            a = k * TAU / 4 + 0.78
            ellipse(c, 32 + math.cos(a) * 18, 34 + math.sin(a) * 16, 3, 3)
            col(c, (230, 120, 40), 1)
            c.fill()
    return s


def dresser():
    s, c = surf(128, 64)
    box(c, 4, 6, 120, 52, gray(214), 4, 2, face=8)
    for k in range(3):
        rrect(c, 12 + k * 38, 14, 30, 24, 2)
        fs(c, gray(196), 1.2)
        ellipse(c, 27 + k * 38, 26, 2.5, 2.5)
        col(c, gray(90), 1)
        c.fill()
    return s


def grave(filled=True):
    s, c = surf(64, 128)
    if filled:
        ellipse(c, 32, 70, 24, 48)
        fs(c, lambda cc: rgrad(cc, 28, 60, 2, 50, [(0, (130, 100, 72), 1), (1, (80, 60, 42), 1)]), 2)
    else:
        rrect(c, 10, 22, 44, 96, 8)
        fs(c, (60, 44, 32), 2)
    rrect(c, 18, 4, 28, 22, 8)
    fs(c, lambda cc: lgrad(cc, 0, 4, 0, 26, [(0, gray(210), 1), (1, gray(140), 1)]), 2)
    return s


def billiards():
    s, c = surf(192, 128)
    box(c, 4, 4, 184, 118, (120, 84, 52), 8, 2, face=6)
    rrect(c, 16, 14, 160, 92, 4)
    fs(c, lambda cc: rgrad(cc, 96, 60, 10, 100, [(0, (60, 150, 80), 1), (1, (30, 100, 50), 1)]), 1.6)
    for x, y in ((16, 14), (96, 12), (176, 14), (16, 106), (96, 108), (176, 106)):
        ellipse(c, x, y, 5, 5)
        col(c, (20, 20, 20), 1)
        c.fill()
    for x, y, cc in ((60, 60, (250, 250, 250)), (120, 54, (220, 40, 40)), (128, 62, (240, 200, 40)), (128, 46, (40, 80, 200))):
        ellipse(c, x, y, 3.5, 3.5)
        fs(c, cc, 0.8)
    return s


def tv():
    s, c = surf(128, 64)
    box(c, 14, 6, 100, 50, (70, 66, 62), 6, 2, face=6)
    rrect(c, 22, 12, 70, 32, 6)
    fs(c, lambda cc: rgrad(cc, 57, 28, 2, 40, [(0, (150, 180, 190), 1), (1, (50, 70, 80), 1)]), 1.6)
    for k in range(2):
        ellipse(c, 104, 18 + k * 14, 4, 4)
        fs(c, (180, 180, 176), 1.0)
    return s


def shelf():
    s, c = surf(128, 64)
    box(c, 4, 8, 120, 48, gray(214), 3, 2, face=6)
    for k in range(1, 3):
        c.move_to(4 + k * 40, 10)
        c.line_to(4 + k * 40, 50)
        col(c, gray(130), 0.8)
        c.set_line_width(2)
        c.stroke()
    return s


def hydroponics():
    s, c = surf(64, 256)
    box(c, 4, 4, 56, 246, (140, 150, 160), 5, 2, face=6)
    rrect(c, 12, 14, 40, 222, 4)
    fs(c, (70, 110, 140), 1.6)
    return s


def shipchunk():
    s, c = surf(128, 128)
    rnd = random.Random(8)
    pts = [(14, 40), (40, 14), (90, 18), (118, 50), (108, 100), (60, 118), (20, 96)]
    poly(c, pts)
    fs(c, lambda cc: lgrad(cc, 14, 14, 118, 118, [(0, (180, 186, 196), 1), (1, (80, 84, 92), 1)]), 2.4)
    for k in range(6):
        x, y = rnd.uniform(30, 100), rnd.uniform(30, 100)
        rrect(c, x, y, rnd.uniform(10, 24), rnd.uniform(6, 14), 2)
        fs(c, (100, 106, 116), 1.2)
    c.move_to(40, 40)
    c.line_to(90, 80)
    col(c, (40, 40, 44), 0.7)
    c.set_line_width(2)
    c.stroke()
    return s


def build_building_groups():
    group('WALL', [('wall_%d' % m, wall(m)) for m in range(16)])
    group('SANDBAG', [('sandbag_%d' % m, sandbag(m)) for m in range(16)])
    items = [('door_half', door_half()), ('autodoor_half', autodoor_half())]
    for k in ('single', 'double', 'hospital'):
        fr, bl = bed(k)
        items += [('bed_%s_frame' % k, fr), ('bed_%s_blanket' % k, bl)]
    items += [('table_1x2', table(1, 2)), ('table_2x2', table(2, 2)), ('table_2x4', table(2, 4)),
              ('stool', seat('stool')), ('chair', seat('chair')), ('armchair', seat('armchair')),
              ('lamp', lamp('lamp')), ('torch', lamp('torch')), ('sunlamp', lamp('sunlamp')), ('campfire', campfire())]
    for k in ('stove_fueled', 'stove_electric', 'smithy', 'butcher', 'tailor', 'machining', 'stonecutter', 'fabrication', 'druglab', 'research', 'research_hitech', 'comms'):
        items.append(('bench_%s' % k, bench(k)))
    items += [('spot_craft', spot('craft')), ('spot_butcher', spot('butcher')), ('generator', generator()), ('solar', solar())]
    hub, blade = turbine_parts()
    items += [('turbine_hub', hub), ('turbine_blade', blade)]
    for k in ('heater', 'cooler', 'vent', 'pcooler', 'battery', 'switch', 'turret_base', 'turret_gun', 'spiketrap', 'horseshoes',
              'chess', 'endtable', 'plantpot', 'plantpot_flowers', 'droppod'):
        items.append(('b_%s' % k, small_building(k)))
    items += [('dresser', dresser()), ('grave', grave(True)), ('grave_open', grave(False)), ('billiards', billiards()), ('tv', tv()),
              ('shelf', shelf()), ('hydroponics', hydroponics()), ('shipchunk', shipchunk())]
    group('BLD', items)
