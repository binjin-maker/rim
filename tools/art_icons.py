from art_common import *

WH = (238, 236, 230)


def I():
    return surf(64, 64)


def stroke2(c, w, rgb, a=1.0):
    c.set_line_width(w + 3)
    col(c, OUT, 0.9)
    c.stroke_preserve()
    c.set_line_width(w)
    col(c, rgb, a)
    c.stroke()


def ic(kind):
    s, c = I()
    if kind == 'mine':
        c.move_to(14, 50)
        c.line_to(40, 24)
        stroke2(c, 5, (150, 110, 70))
        c.move_to(20, 16)
        c.curve_to(32, 8, 48, 12, 54, 26)
        c.curve_to(46, 20, 36, 18, 28, 22)
        c.close_path()
        fs(c, (200, 204, 210), 2)
    elif kind == 'chop':
        c.move_to(16, 52)
        c.line_to(42, 18)
        stroke2(c, 5, (150, 110, 70))
        c.move_to(36, 14)
        c.curve_to(48, 8, 58, 18, 54, 30)
        c.line_to(42, 26)
        c.close_path()
        fs(c, (200, 204, 210), 2)
    elif kind == 'harvest':
        c.arc(34, 34, 18, -2.6, 0.4)
        stroke2(c, 4, (210, 214, 220))
        c.move_to(16, 30)
        c.line_to(10, 54)
        stroke2(c, 4, (150, 110, 70))
    elif kind == 'cut':
        for k in range(3):
            a = -1.2 + k * 0.5
            c.move_to(32, 54)
            c.curve_to(32 + math.cos(a) * 10 - 6, 54 + math.sin(a) * 14, 32 + math.cos(a) * 24, 54 + math.sin(a) * 34, 32 + math.cos(a) * 26, 54 + math.sin(a) * 38)
            stroke2(c, 3, (120, 180, 80))
        c.move_to(12, 18)
        c.line_to(52, 46)
        stroke2(c, 3, (220, 70, 60))
    elif kind == 'haul':
        rrect(c, 14, 22, 36, 30, 3)
        fs(c, (190, 150, 100), 2)
        c.move_to(14, 32)
        c.line_to(50, 32)
        col(c, OUT, 0.7)
        c.set_line_width(1.5)
        c.stroke()
        poly(c, [(32, 6), (44, 18), (36, 18), (36, 26), (28, 26), (28, 18), (20, 18)])
        fs(c, WH, 2)
    elif kind == 'hunt':
        c.arc(32, 32, 18, 0, TAU)
        stroke2(c, 3, (230, 80, 70))
        for a in range(4):
            ang = a * math.pi / 2
            c.move_to(32 + math.cos(ang) * 10, 32 + math.sin(ang) * 10)
            c.line_to(32 + math.cos(ang) * 26, 32 + math.sin(ang) * 26)
            stroke2(c, 3, (230, 80, 70))
    elif kind == 'tame':
        c.move_to(32, 50)
        c.curve_to(8, 34, 16, 12, 32, 24)
        c.curve_to(48, 12, 56, 34, 32, 50)
        c.close_path()
        fs(c, (240, 120, 150), 2)
    elif kind == 'slaughter':
        c.save()
        c.translate(32, 32)
        c.rotate(-0.6)
        rrect(c, -18, -12, 26, 20, 3)
        fs(c, (210, 214, 220), 2)
        rrect(c, 8, -4, 18, 7, 2)
        fs(c, (120, 84, 50), 1.6)
        c.restore()
    elif kind == 'deconstruct':
        c.move_to(14, 50)
        c.line_to(38, 26)
        stroke2(c, 5, (150, 110, 70))
        c.save()
        c.translate(40, 22)
        c.rotate(-0.78)
        rrect(c, -12, -6, 24, 12, 2)
        fs(c, (180, 184, 190), 2)
        c.restore()
        c.move_to(40, 42)
        c.line_to(54, 56)
        c.move_to(54, 42)
        c.line_to(40, 56)
        stroke2(c, 3, (230, 80, 70))
    elif kind == 'cancel':
        c.move_to(16, 16)
        c.line_to(48, 48)
        c.move_to(48, 16)
        c.line_to(16, 48)
        stroke2(c, 6, (220, 70, 60))
    elif kind == 'forbid':
        c.arc(32, 32, 18, 0, TAU)
        stroke2(c, 5, (220, 60, 50))
        c.move_to(19, 45)
        c.line_to(45, 19)
        stroke2(c, 5, (220, 60, 50))
    elif kind == 'allow':
        c.move_to(14, 34)
        c.line_to(28, 48)
        c.line_to(52, 18)
        stroke2(c, 6, (100, 200, 100))
    elif kind == 'draft':
        for a in (0.78, -0.78):
            c.save()
            c.translate(32, 32)
            c.rotate(a)
            rrect(c, -24, -3, 44, 6, 2)
            fs(c, (200, 204, 210), 1.8)
            rrect(c, -26, -6, 10, 12, 2)
            fs(c, (130, 90, 54), 1.6)
            c.restore()
    elif kind == 'rotate':
        c.arc(32, 34, 16, -2.8, 1.8)
        stroke2(c, 4, WH)
        poly(c, [(13, 18), (24, 28), (12, 32)])
        fs(c, WH, 1.8)
    elif kind == 'stockpile':
        for x, y in ((14, 36), (34, 36), (24, 18)):
            rrect(c, x, y, 18, 16, 2)
            fs(c, (190, 150, 100), 1.8)
    elif kind == 'grow':
        c.move_to(32, 54)
        c.line_to(32, 28)
        stroke2(c, 3, (110, 160, 70))
        for sx in (-1, 1):
            ellipse(c, 32 + sx * 10, 26, 10, 6)
            fs(c, (130, 190, 80), 1.8)
        c.move_to(10, 54)
        c.line_to(54, 54)
        stroke2(c, 3, (150, 110, 70))
    elif kind == 'dump':
        rrect(c, 18, 20, 28, 34, 3)
        fs(c, (150, 154, 160), 2)
        rrect(c, 14, 14, 36, 6, 2)
        fs(c, (170, 174, 180), 1.8)
    elif kind == 'home':
        poly(c, [(10, 32), (32, 12), (54, 32), (48, 32), (48, 54), (16, 54), (16, 32)])
        fs(c, (220, 200, 150), 2)
        rrect(c, 27, 38, 10, 16, 1)
        fs(c, (130, 90, 54), 1.4)
    elif kind == 'erase':
        c.save()
        c.translate(32, 34)
        c.rotate(-0.6)
        rrect(c, -18, -9, 36, 18, 3)
        fs(c, (240, 160, 170), 2)
        rrect(c, -18, -9, 12, 18, 3)
        fs(c, (200, 204, 210), 2)
        c.restore()
    elif kind == 'area':
        c.set_dash([6, 4])
        rrect(c, 12, 12, 40, 40, 2)
        stroke2(c, 3, WH)
        c.set_dash([])
    elif kind == 'power':
        poly(c, [(36, 6), (16, 36), (30, 36), (26, 58), (48, 26), (34, 26)])
        fs(c, (250, 210, 60), 2)
    elif kind == 'nopower':
        poly(c, [(36, 6), (16, 36), (30, 36), (26, 58), (48, 26), (34, 26)])
        fs(c, (250, 210, 60), 2)
        c.move_to(12, 12)
        c.line_to(52, 52)
        stroke2(c, 4, (220, 60, 50))
    elif kind == 'fuel':
        c.move_to(32, 8)
        c.curve_to(48, 26, 50, 40, 44, 50)
        c.curve_to(38, 58, 26, 58, 20, 50)
        c.curve_to(14, 40, 18, 26, 32, 8)
        c.close_path()
        fs(c, lambda cc: lgrad(cc, 0, 8, 0, 58, [(0, (255, 220, 80), 1), (1, (230, 90, 30), 1)]), 2)
    elif kind == 'bills':
        rrect(c, 14, 10, 36, 46, 3)
        fs(c, (230, 226, 210), 2)
        rrect(c, 24, 6, 16, 8, 2)
        fs(c, (150, 154, 160), 1.6)
        for k in range(4):
            c.move_to(20, 22 + k * 8)
            c.line_to(44, 22 + k * 8)
            col(c, (80, 80, 80), 0.8)
            c.set_line_width(2)
            c.stroke()
    elif kind == 'research':
        poly(c, [(26, 8), (38, 8), (38, 24), (52, 50), (46, 56), (18, 56), (12, 50), (26, 24)])
        fs(c, (220, 240, 250), 2)
        poly(c, [(19, 40), (45, 40), (51, 50), (46, 54), (18, 54), (13, 50)])
        fs(c, (100, 200, 170), 0)
    elif kind == 'letter':
        rrect(c, 8, 16, 48, 32, 3)
        fs(c, WH, 2)
        c.move_to(8, 18)
        c.line_to(32, 36)
        c.line_to(56, 18)
        col(c, OUT, 0.8)
        c.set_line_width(2)
        c.stroke()
    elif kind == 'alert':
        poly(c, [(32, 6), (58, 54), (6, 54)])
        fs(c, (240, 200, 60), 2)
        rrect(c, 29, 20, 6, 20, 2)
        col(c, OUT, 1)
        c.fill()
        c.arc(32, 46, 3.5, 0, TAU)
        c.fill()
    elif kind in ('passion1', 'passion2'):
        for k in range(1 if kind == 'passion1' else 2):
            ox = 0 if kind == 'passion1' else (-9 + k * 18)
            c.move_to(32 + ox, 8)
            c.curve_to(46 + ox, 26, 46 + ox, 42, 40 + ox, 50)
            c.curve_to(36 + ox, 56, 28 + ox, 56, 24 + ox, 50)
            c.curve_to(18 + ox, 42, 20 + ox, 26, 32 + ox, 8)
            c.close_path()
            fs(c, lambda cc: lgrad(cc, 0, 8, 0, 56, [(0, (255, 230, 90), 1), (1, (240, 120, 30), 1)]), 2)
    elif kind == 'sleep':
        for k, (x, y, sz) in enumerate(((18, 46, 14), (34, 32, 11), (46, 18, 8))):
            poly(c, [(x - sz / 2, y - sz / 2), (x + sz / 2, y - sz / 2), (x - sz / 2, y + sz / 2), (x + sz / 2, y + sz / 2)], close=False)
            stroke2(c, 3, (180, 200, 255))
    elif kind == 'food':
        c.move_to(22, 8)
        c.line_to(22, 56)
        stroke2(c, 4, WH)
        for x in (16, 22, 28):
            c.move_to(x, 8)
            c.line_to(x, 22)
            stroke2(c, 2, WH)
        ellipse(c, 42, 20, 6, 12)
        fs(c, WH, 2)
        c.move_to(42, 30)
        c.line_to(42, 56)
        stroke2(c, 4, WH)
    elif kind == 'heart':
        c.move_to(32, 52)
        c.curve_to(6, 34, 16, 8, 32, 22)
        c.curve_to(48, 8, 58, 34, 32, 52)
        c.close_path()
        fs(c, (230, 70, 80), 2)
    elif kind == 'medical':
        rrect(c, 26, 10, 12, 44, 2)
        fs(c, (90, 200, 130), 2)
        rrect(c, 10, 26, 44, 12, 2)
        fs(c, (90, 200, 130), 2)
    elif kind == 'prisoner':
        for x in (22, 42):
            c.arc(x, 34, 10, 0, TAU)
            stroke2(c, 4, (180, 184, 190))
        c.move_to(30, 34)
        c.line_to(34, 34)
        stroke2(c, 3, (180, 184, 190))
    elif kind == 'attack':
        c.save()
        c.translate(32, 32)
        c.rotate(-0.78)
        poly(c, [(-4, -26), (4, -26), (4, 12), (-4, 12)])
        fs(c, (220, 224, 230), 2)
        rrect(c, -12, 10, 24, 6, 2)
        fs(c, (160, 130, 60), 1.6)
        rrect(c, -3, 16, 6, 12, 2)
        fs(c, (110, 70, 40), 1.6)
        c.restore()
    elif kind == 'star':
        pts = []
        for i in range(10):
            a = -math.pi / 2 + i * math.pi / 5
            r = 26 if i % 2 == 0 else 11
            pts.append((32 + math.cos(a) * r, 34 + math.sin(a) * r))
        poly(c, pts)
        fs(c, (250, 210, 70), 2)
    elif kind == 'skull':
        ellipse(c, 32, 28, 20, 18)
        fs(c, WH, 2)
        rrect(c, 22, 38, 20, 14, 3)
        fs(c, WH, 2)
        for x in (24, 40):
            ellipse(c, x, 28, 5, 6)
            col(c, OUT, 1)
            c.fill()
    elif kind == 'gear':
        pts = []
        for i in range(16):
            a = i * math.pi / 8
            r = 24 if i % 2 == 0 else 18
            pts.append((32 + math.cos(a) * r, 32 + math.sin(a) * r))
        poly(c, pts)
        fs(c, (190, 194, 200), 2)
        c.arc(32, 32, 8, 0, TAU)
        col(c, OUT, 1)
        c.fill()
    elif kind == 'temp':
        rrect(c, 26, 8, 12, 36, 6)
        fs(c, WH, 2)
        c.arc(32, 46, 10, 0, TAU)
        fs(c, (230, 70, 60), 2)
        rrect(c, 29.5, 20, 5, 26, 2)
        col(c, (230, 70, 60), 1)
        c.fill()
    elif kind == 'floor':
        for i in range(2):
            for j in range(2):
                rrect(c, 12 + i * 21, 12 + j * 21, 19, 19, 2)
                fs(c, (180, 150, 110) if (i + j) % 2 else (150, 120, 84), 1.6)
    elif kind == 'wall':
        for row in range(3):
            for k in range(2 + row % 2):
                x = 8 + k * 24 - (12 if row % 2 else 0)
                rrect(c, max(8, x), 12 + row * 14, 22 if x >= 8 else 10, 12, 1.5)
                fs(c, (190, 120, 90), 1.6)
    elif kind == 'door':
        rrect(c, 16, 8, 32, 48, 3)
        fs(c, (170, 120, 80), 2)
        c.arc(42, 34, 2.5, 0, TAU)
        col(c, OUT, 1)
        c.fill()
    elif kind == 'furniture':
        rrect(c, 16, 10, 32, 12, 2)
        fs(c, (170, 120, 80), 1.8)
        rrect(c, 14, 30, 36, 10, 2)
        fs(c, (170, 120, 80), 1.8)
        for x in (18, 42):
            rrect(c, x, 22, 5, 32, 1.5)
            fs(c, (140, 96, 60), 1.4)
    elif kind == 'production':
        poly(c, [(8, 28), (50, 24), (58, 32), (40, 36), (40, 46), (48, 54), (16, 54), (24, 46), (24, 36), (8, 34)])
        fs(c, (150, 154, 160), 2)
    elif kind == 'security':
        c.move_to(32, 6)
        c.line_to(52, 14)
        c.curve_to(52, 38, 44, 50, 32, 58)
        c.curve_to(20, 50, 12, 38, 12, 14)
        c.close_path()
        fs(c, (110, 150, 200), 2)
    elif kind == 'misc':
        for x, y in ((20, 20), (44, 20), (20, 44), (44, 44)):
            c.arc(x, y, 8, 0, TAU)
            fs(c, WH, 2)
    elif kind == 'joy':
        c.arc(32, 32, 20, 0, TAU)
        fs(c, (250, 200, 80), 2)
        c.arc(32, 34, 11, 0.3, math.pi - 0.3)
        col(c, OUT, 1)
        c.set_line_width(3)
        c.stroke()
        for x in (25, 39):
            c.arc(x, 26, 2.5, 0, TAU)
            col(c, OUT, 1)
            c.fill()
    elif kind == 'trade':
        for x, y in ((22, 40), (40, 36), (30, 24)):
            ellipse(c, x, y, 12, 6)
            fs(c, (240, 210, 90), 2)
    elif kind == 'claim':
        c.move_to(18, 58)
        c.line_to(18, 8)
        stroke2(c, 4, (150, 110, 70))
        poly(c, [(20, 10), (52, 18), (20, 30)])
        fs(c, (100, 160, 230), 2)
    elif kind in ('plus', 'minus'):
        rrect(c, 12, 28, 40, 8, 2)
        fs(c, WH, 2)
        if kind == 'plus':
            rrect(c, 28, 12, 8, 40, 2)
            fs(c, WH, 2)
            rrect(c, 12, 28, 40, 8, 2)
            col(c, WH, 1)
            c.fill()
    elif kind in ('up', 'down'):
        if kind == 'up':
            poly(c, [(32, 12), (54, 44), (10, 44)])
        else:
            poly(c, [(32, 52), (54, 20), (10, 20)])
        fs(c, WH, 2)
    elif kind == 'copy':
        rrect(c, 12, 18, 28, 34, 3)
        fs(c, (200, 204, 210), 2)
        rrect(c, 24, 10, 28, 34, 3)
        fs(c, WH, 2)
    elif kind == 'paint':
        c.move_to(12, 52)
        c.line_to(36, 28)
        stroke2(c, 5, (150, 110, 70))
        rrect(c, 34, 10, 20, 20, 3)
        fs(c, (220, 100, 90), 2)
    elif kind == 'eye':
        ellipse(c, 32, 32, 24, 14)
        fs(c, WH, 2)
        c.arc(32, 32, 9, 0, TAU)
        fs(c, (80, 140, 200), 1.6)
    elif kind == 'flee':
        poly(c, [(10, 32), (30, 14), (30, 24), (54, 24), (54, 40), (30, 40), (30, 50)])
        fs(c, (240, 200, 90), 2)
    elif kind == 'hold':
        rrect(c, 12, 12, 40, 40, 4)
        fs(c, (200, 160, 80), 2)
        rrect(c, 22, 22, 20, 20, 2)
        fs(c, OUT, 0)
    elif kind == 'roof':
        poly(c, [(6, 40), (32, 14), (58, 40)])
        stroke2(c, 5, (200, 130, 100))
    elif kind == 'noroof':
        poly(c, [(6, 40), (32, 14), (58, 40)])
        stroke2(c, 5, (200, 130, 100))
        c.move_to(12, 12)
        c.line_to(52, 52)
        stroke2(c, 4, (220, 60, 50))
    elif kind == 'priority':
        poly(c, [(32, 6), (52, 30), (40, 30), (40, 58), (24, 58), (24, 30), (12, 30)])
        fs(c, (110, 200, 120), 2)
    return s


ICONS = ['mine', 'chop', 'harvest', 'cut', 'haul', 'hunt', 'tame', 'slaughter', 'deconstruct', 'cancel', 'forbid', 'allow', 'draft',
         'rotate', 'stockpile', 'grow', 'dump', 'home', 'erase', 'area', 'power', 'nopower', 'fuel', 'bills', 'research', 'letter',
         'alert', 'passion1', 'passion2', 'sleep', 'food', 'heart', 'medical', 'prisoner', 'attack', 'star', 'skull', 'gear', 'temp',
         'floor', 'wall', 'door', 'furniture', 'production', 'security', 'misc', 'joy', 'trade', 'claim', 'plus', 'minus', 'up', 'down',
         'copy', 'paint', 'eye', 'flee', 'hold', 'roof', 'noroof', 'priority']


def fx(kind, k=0):
    if kind == 'fire':
        s, c = surf(64, 80)
        rnd = random.Random(k * 13 + 1)
        for layer, (colr, scale) in enumerate((((240, 90, 30), 1.0), ((255, 170, 50), 0.72), ((255, 240, 160), 0.42))):
            pts = []
            n = 9
            for i in range(n):
                a = math.pi + i * math.pi / (n - 1)
                r = 22 * scale
                pts.append((32 + math.cos(a) * r, 64 + math.sin(a) * r * 0.5))
            tipx = 32 + rnd.uniform(-6, 6)
            c.move_to(32 - 22 * scale, 64)
            c.curve_to(32 - 26 * scale, 40, tipx - 8 * scale, 30, tipx, 64 - 58 * scale - rnd.uniform(0, 6))
            c.curve_to(tipx + 8 * scale, 30, 32 + 26 * scale, 40, 32 + 22 * scale, 64)
            c.curve_to(32 + 14 * scale, 72, 32 - 14 * scale, 72, 32 - 22 * scale, 64)
            c.close_path()
            col(c, colr, 0.95)
            c.fill()
        return s
    if kind == 'smoke':
        s, c = surf(64, 64)
        rgrad(c, 32, 32, 2, 30, [(0, gray(200), 0.8), (0.6, gray(180), 0.4), (1, gray(160), 0)])
        c.arc(32, 32, 30, 0, TAU)
        c.fill()
        return s
    if kind == 'glow':
        s, c = surf(128, 128)
        rgrad(c, 64, 64, 0, 64, [(0, gray(255), 1), (0.4, gray(255), 0.5), (1, gray(255), 0)])
        c.arc(64, 64, 64, 0, TAU)
        c.fill()
        return s
    if kind == 'shadow':
        s, c = surf(64, 32)
        c.save()
        c.translate(32, 16)
        c.scale(1, 0.5)
        rgrad(c, 0, 0, 0, 30, [(0, gray(0), 0.55), (0.7, gray(0), 0.3), (1, gray(0), 0)])
        c.arc(0, 0, 30, 0, TAU)
        c.fill()
        c.restore()
        return s
    if kind == 'circle':
        s, c = surf(64, 64)
        c.arc(32, 32, 30, 0, TAU)
        col(c, gray(255), 1)
        c.fill()
        return s
    if kind == 'white':
        s, c = surf(8, 8)
        c.rectangle(0, 0, 8, 8)
        col(c, gray(255), 1)
        c.fill()
        return s
    if kind in ('blood', 'dirt', 'vomit', 'ash', 'rubble'):
        s, c = surf(64, 64)
        rnd = random.Random(shash(kind) + k * 31)
        colr = {'blood': (140, 20, 20), 'dirt': (96, 74, 52), 'vomit': (150, 150, 70), 'ash': (60, 58, 56), 'rubble': (130, 126, 120)}[kind]
        n = 7 if kind != 'rubble' else 12
        for _ in range(n):
            x, y = 32 + rnd.uniform(-20, 20), 32 + rnd.uniform(-20, 20)
            r = rnd.uniform(3, 9) if kind != 'rubble' else rnd.uniform(2, 5)
            if kind == 'rubble':
                pts = [(x + math.cos(a) * r * rnd.uniform(0.7, 1.2), y + math.sin(a) * r * rnd.uniform(0.7, 1.2)) for a in [i * TAU / 6 for i in range(6)]]
                poly(c, pts)
                fs(c, shade(colr, rnd.uniform(0.8, 1.2)), 1.2)
            else:
                ellipse(c, x, y, r, r * rnd.uniform(0.6, 1.0))
                col(c, colr, rnd.uniform(0.55, 0.85))
                c.fill()
        return s
    if kind == 'bullet':
        s, c = surf(32, 8)
        rrect(c, 0, 2, 32, 4, 2)
        lgrad(c, 0, 0, 32, 0, [(0, (255, 220, 120), 0), (1, (255, 250, 220), 1)])
        c.fill()
        return s
    if kind == 'arrow':
        s, c = surf(40, 12)
        c.move_to(2, 6)
        c.line_to(32, 6)
        col(c, (110, 80, 50), 1)
        c.set_line_width(2)
        c.stroke()
        poly(c, [(30, 2), (39, 6), (30, 10)])
        fs(c, (180, 184, 190), 1)
        poly(c, [(2, 2), (8, 6), (2, 10)])
        fs(c, (220, 220, 210), 0.8)
        return s
    if kind == 'burst':
        s, c = surf(128, 128)
        rgrad(c, 64, 64, 2, 64, [(0, (255, 250, 220), 1), (0.3, (255, 190, 80), 0.9), (0.7, (220, 80, 30), 0.5), (1, (120, 40, 20), 0)])
        c.arc(64, 64, 64, 0, TAU)
        c.fill()
        return s
    if kind == 'bubble':
        s, c = surf(64, 48)
        rrect(c, 4, 4, 56, 32, 10)
        poly(c, [(14, 34), (12, 46), (26, 34)])
        col(c, (250, 250, 246), 0.95)
        c.fill()
        rrect(c, 4, 4, 56, 32, 10)
        outline(c, 1.6)
        return s
    if kind == 'lightning':
        s, c = surf(64, 256)
        rnd = random.Random(k + 5)
        x = 32
        pts = [(x, 0)]
        for i in range(1, 12):
            x += rnd.uniform(-12, 12)
            x = max(8, min(56, x))
            pts.append((x, i * 23))
        for w, a in ((10, 0.3), (5, 0.6), (2, 1.0)):
            c.move_to(*pts[0])
            for p in pts[1:]:
                c.line_to(*p)
            col(c, (230, 240, 255), a)
            c.set_line_width(w)
            c.stroke()
        return s
    return surf(8, 8)[0]


def build_icon_groups():
    group('ICON', [('ic_%s' % k, ic(k)) for k in ICONS])
    fxl = [('fx_fire_%d' % k, fx('fire', k)) for k in range(4)]
    fxl += [('fx_smoke', fx('smoke')), ('fx_glow', fx('glow')), ('fx_shadow', fx('shadow')), ('fx_circle', fx('circle')), ('fx_white', fx('white'))]
    for kind in ('blood', 'dirt', 'vomit', 'ash', 'rubble'):
        fxl += [('fx_%s_%d' % (kind, k), fx(kind, k)) for k in range(2)]
    fxl += [('fx_bullet', fx('bullet')), ('fx_arrow', fx('arrow')), ('fx_burst', fx('burst')), ('fx_bubble', fx('bubble')), ('fx_lightning', fx('lightning'))]
    group('FX', fxl)
