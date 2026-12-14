from art_common import *


def S():
    return surf(64, 64)


def log_pile():
    s, c = S()
    logs = [(17, 44), (32, 44), (47, 44), (24.5, 30), (39.5, 30), (32, 17)]
    for x, y in logs:
        rrect(c, x - 13, y - 7, 26, 14, 7)
        lgrad(c, 0, y - 7, 0, y + 7, [(0, (166, 120, 76), 1), (1, (104, 72, 44), 1)])
        c.fill_preserve()
        outline(c, 1.6)
        ellipse(c, x + 8.5, y, 5, 6.5)
        rgrad(c, x + 8.5, y, 0.5, 6, [(0, (226, 190, 140), 1), (0.6, (196, 156, 104), 1), (1, (150, 110, 70), 1)])
        c.fill_preserve()
        outline(c, 1.3)
        c.arc(x + 8.5, y, 2.4, 0, TAU)
        col(c, (150, 110, 70), 0.8)
        c.set_line_width(0.8)
        c.stroke()
    return s


def bars(colr, n=3, shine=1.3):
    s, c = S()
    pos = [(14, 40), (32, 40), (50, 40), (23, 26), (41, 26), (32, 13)][:max(n, 3)]
    for x, y in [(14, 42), (32, 42), (50, 42), (23, 29), (41, 29), (32, 16)]:
        poly(c, [(x - 11, y + 7), (x - 8, y - 6), (x + 8, y - 6), (x + 11, y + 7)])
        lgrad(c, 0, y - 6, 0, y + 7, [(0, shade(colr, shine), 1), (1, shade(colr, 0.7), 1)])
        c.fill_preserve()
        outline(c, 1.5)
        c.move_to(x - 6, y - 4)
        c.line_to(x + 6, y - 4)
        col(c, (255, 255, 255), 0.5)
        c.set_line_width(1.2)
        c.stroke()
    return s


def plates(colr):
    s, c = S()
    for k in range(4):
        y = 46 - k * 8
        rrect(c, 10, y - 6, 44, 10, 2)
        lgrad(c, 0, y - 6, 0, y + 4, [(0, shade(colr, 1.3), 1), (1, shade(colr, 0.75), 1)])
        c.fill_preserve()
        outline(c, 1.5)
    return s


def components():
    s, c = S()
    rrect(c, 12, 22, 40, 30, 4)
    lgrad(c, 0, 22, 0, 52, [(0, (196, 176, 110), 1), (1, (120, 104, 60), 1)])
    c.fill_preserve()
    outline(c, 1.8)
    cx, cy = 32, 30
    n = 10
    pts = []
    for i in range(n * 2):
        a = i * math.pi / n
        r = 13 if i % 2 == 0 else 10
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r * 0.8))
    poly(c, pts)
    lgrad(c, 0, cy - 12, 0, cy + 12, [(0, (210, 214, 220), 1), (1, (110, 114, 120), 1)])
    c.fill_preserve()
    outline(c, 1.5)
    ellipse(c, cx, cy, 4, 3.2)
    col(c, (60, 62, 66), 1)
    c.fill()
    for x in (17, 47):
        rrect(c, x - 3, 40, 6, 8, 1)
        col(c, (80, 160, 90), 1)
        c.fill_preserve()
        outline(c, 1)
    return s


def coins():
    s, c = S()
    for x, y, n in ((22, 46, 5), (40, 48, 4), (32, 36, 6)):
        for k in range(n):
            yy = y - k * 3
            ellipse(c, x, yy, 10, 4.5)
            lgrad(c, x - 10, 0, x + 10, 0, [(0, (236, 238, 244), 1), (1, (150, 154, 162), 1)])
            c.fill_preserve()
            outline(c, 1.2)
    return s


def ingots(colr):
    s, c = S()
    for x, y in ((20, 44), (44, 44), (32, 30)):
        poly(c, [(x - 13, y + 6), (x - 9, y - 6), (x + 9, y - 6), (x + 13, y + 6)])
        lgrad(c, 0, y - 6, 0, y + 6, [(0, shade(colr, 1.35), 1), (1, shade(colr, 0.72), 1)])
        c.fill_preserve()
        outline(c, 1.5)
    return s


def chunk(rnd_seed=1, colr=gray(200)):
    s, c = S()
    rnd = random.Random(rnd_seed)
    pts = []
    for i in range(9):
        a = i * TAU / 9 + rnd.uniform(-0.2, 0.2)
        r = rnd.uniform(17, 24)
        pts.append((32 + math.cos(a) * r, 36 + math.sin(a) * r * 0.75))
    poly(c, pts)
    rgrad(c, 26, 28, 2, 28, [(0, shade(colr, 1.15), 1), (1, shade(colr, 0.62), 1)])
    c.fill_preserve()
    outline(c, 2)
    c.set_line_width(1.0)
    for i in range(4):
        col(c, shade(colr, 0.5), 0.6)
        c.move_to(32 + rnd.uniform(-12, 12), 36 + rnd.uniform(-10, 10))
        c.line_to(32 + rnd.uniform(-14, 14), 36 + rnd.uniform(-10, 10))
        c.stroke()
    return s


def blocks():
    s, c = S()
    for row in range(3):
        for k in range(3 - (row == 2)):
            x = 10 + k * 15 + (7 if row == 2 else 0) + (row % 2) * 4
            y = 44 - row * 11
            rrect(c, x, y, 14, 10, 1.5)
            lgrad(c, 0, y, 0, y + 10, [(0, gray(236), 1), (1, gray(160), 1)])
            c.fill_preserve()
            outline(c, 1.3)
    return s


def fabric(colr, rolled=True):
    s, c = S()
    for k in range(3):
        y = 46 - k * 10
        rrect(c, 10 + k * 2, y - 6, 44 - k * 4, 12, 5)
        lgrad(c, 0, y - 6, 0, y + 6, [(0, shade(colr, 1.15), 1), (1, shade(colr, 0.72), 1)])
        c.fill_preserve()
        outline(c, 1.4)
        c.move_to(14 + k * 2, y + 2)
        c.line_to(50 - k * 2, y + 2)
        col(c, shade(colr, 0.6), 0.5)
        c.set_line_width(1)
        c.stroke()
    return s


def hide():
    s, c = S()
    pts = [(10, 26), (18, 16), (32, 20), (46, 14), (54, 26), (50, 40), (56, 50), (40, 52), (32, 48), (24, 54), (8, 48), (14, 38)]
    smooth = pts
    poly(c, smooth)
    rgrad(c, 30, 28, 2, 30, [(0, gray(236), 1), (1, gray(168), 1)])
    c.fill_preserve()
    outline(c, 1.8)
    return s


def wool():
    s, c = S()
    rnd = random.Random(3)
    for _ in range(14):
        x, y = 32 + rnd.uniform(-16, 16), 38 + rnd.uniform(-10, 10)
        ellipse(c, x, y, 8, 7)
        fs(c, lambda cc: rgrad(cc, x - 2, y - 2, 1, 9, [(0, gray(250), 1), (1, gray(190), 1)]), 1.2)
    return s


def meat():
    s, c = S()
    for x, y, r in ((22, 42, 13), (42, 42, 12), (32, 28, 12)):
        pts = []
        for i in range(8):
            a = i * TAU / 8
            pts.append((x + math.cos(a) * r * (0.9 + 0.2 * math.sin(i * 3)), y + math.sin(a) * r * 0.7))
        poly(c, pts)
        rgrad(c, x - 3, y - 3, 1, r, [(0, (220, 96, 96), 1), (1, (150, 40, 46), 1)])
        c.fill_preserve()
        outline(c, 1.6)
        c.move_to(x - r * 0.5, y)
        c.curve_to(x - 2, y - 4, x + 2, y + 4, x + r * 0.5, y - 1)
        col(c, (250, 220, 210), 0.8)
        c.set_line_width(1.6)
        c.stroke()
    return s


def heap(colr, grains=60, r=(1.6, 2.6), mound=True):
    s, c = S()
    rnd = random.Random(colr[0] * 7 + colr[1])
    if mound:
        ellipse(c, 32, 42, 24, 14)
        rgrad(c, 28, 36, 2, 26, [(0, shade(colr, 1.1), 1), (1, shade(colr, 0.7), 1)])
        c.fill_preserve()
        outline(c, 1.6)
    for _ in range(grains):
        a = rnd.uniform(0, TAU)
        d = math.sqrt(rnd.random())
        x, y = 32 + math.cos(a) * d * 20, 40 + math.sin(a) * d * 11
        ellipse(c, x, y, rnd.uniform(*r), rnd.uniform(*r) * 0.7)
        col(c, shade(colr, rnd.uniform(0.85, 1.25)), 1)
        c.fill()
    return s


def corn_cobs():
    s, c = S()
    for x, y, a in ((22, 40, -0.3), (40, 42, 0.25), (31, 28, 0.05)):
        c.save()
        c.translate(x, y)
        c.rotate(a)
        ellipse(c, 0, 0, 7, 15)
        fs(c, lambda cc: lgrad(cc, -7, 0, 7, 0, [(0, (255, 226, 110), 1), (1, (210, 160, 40), 1)]), 1.5)
        for k in range(-3, 4):
            c.move_to(-6, k * 3.5)
            c.line_to(6, k * 3.5)
            col(c, (190, 140, 30), 0.6)
            c.set_line_width(0.8)
            c.stroke()
        c.move_to(-6, 10)
        c.curve_to(-10, 4, -4, -6, 0, 14)
        c.close_path()
        fs(c, (130, 170, 70), 1.2)
        c.restore()
    return s


def potatoes():
    s, c = S()
    rnd = random.Random(5)
    for x, y in ((20, 44), (34, 46), (46, 40), (26, 32), (40, 30), (33, 20)):
        ellipse(c, x, y, rnd.uniform(8, 10), rnd.uniform(6, 7.5))
        fs(c, lambda cc: rgrad(cc, x - 2, y - 2, 1, 10, [(0, (206, 166, 110), 1), (1, (140, 100, 60), 1)]), 1.4)
        for _ in range(2):
            col(c, (110, 80, 50), 0.8)
            c.arc(x + rnd.uniform(-4, 4), y + rnd.uniform(-3, 3), 0.9, 0, TAU)
            c.fill()
    return s


def berries(colr):
    s, c = S()
    rnd = random.Random(colr[0])
    for _ in range(26):
        a = rnd.uniform(0, TAU)
        d = math.sqrt(rnd.random())
        x, y = 32 + math.cos(a) * d * 18, 40 + math.sin(a) * d * 10 - (1 - d) * 6
        ellipse(c, x, y, 3.6, 3.6)
        fs(c, lambda cc: rgrad(cc, x - 1, y - 1, 0.3, 4, [(0, shade(colr, 1.5), 1), (1, colr, 1)]), 1.0)
    return s


def strawberries():
    s, c = S()
    rnd = random.Random(9)
    for _ in range(10):
        x, y = 32 + rnd.uniform(-16, 16), 40 + rnd.uniform(-9, 9)
        poly(c, [(x - 5, y - 4), (x + 5, y - 4), (x + 1, y + 6), (x - 1, y + 6)])
        fs(c, (222, 44, 54), 1.1)
        poly(c, [(x - 4, y - 4), (x, y - 7), (x + 4, y - 4)])
        fs(c, (90, 150, 60), 0.8)
    return s


def jug():
    s, c = S()
    c.move_to(24, 54)
    c.curve_to(16, 54, 16, 30, 24, 26)
    c.line_to(26, 14)
    c.line_to(38, 14)
    c.line_to(40, 26)
    c.curve_to(48, 30, 48, 54, 40, 54)
    c.close_path()
    fs(c, lambda cc: lgrad(cc, 16, 0, 48, 0, [(0, (250, 250, 246), 1), (1, (190, 190, 186), 1)]), 1.8)
    rrect(c, 24, 10, 16, 6, 2)
    fs(c, (130, 110, 80), 1.4)
    return s


def eggs():
    s, c = S()
    for x, y in ((22, 44), (36, 46), (46, 38), (30, 32)):
        ellipse(c, x, y, 7, 8.5)
        fs(c, lambda cc: rgrad(cc, x - 2, y - 3, 1, 9, [(0, (255, 250, 240), 1), (1, (214, 196, 170), 1)]), 1.4)
    return s


def hay():
    s, c = S()
    rnd = random.Random(4)
    ellipse(c, 32, 40, 24, 14)
    fs(c, (200, 176, 96), 1.6)
    c.set_line_width(1.2)
    for _ in range(40):
        x, y = 32 + rnd.uniform(-20, 20), 40 + rnd.uniform(-10, 10)
        a = rnd.uniform(0, TAU)
        col(c, rnd.choice([(230, 210, 120), (170, 146, 70)]), 0.9)
        c.move_to(x, y)
        c.line_to(x + math.cos(a) * 7, y + math.sin(a) * 4)
        c.stroke()
    return s


def meal(kind):
    s, c = S()
    if kind == 'simple':
        ellipse(c, 32, 38, 22, 15)
        fs(c, lambda cc: lgrad(cc, 0, 24, 0, 54, [(0, (180, 130, 80), 1), (1, (110, 76, 44), 1)]), 1.8)
        ellipse(c, 32, 35, 17, 10)
        fs(c, lambda cc: rgrad(cc, 30, 33, 1, 18, [(0, (196, 140, 70), 1), (1, (150, 96, 46), 1)]), 1.2)
        for x, y, cc in ((26, 34, (230, 200, 120)), (36, 33, (120, 150, 70)), (32, 38, (210, 120, 70))):
            ellipse(c, x, y, 3, 2)
            col(c, cc, 1)
            c.fill()
    else:
        big = kind == 'lavish'
        ellipse(c, 32, 38, 26 if big else 23, 16 if big else 14)
        fs(c, lambda cc: lgrad(cc, 0, 24, 0, 54, [(0, (250, 250, 248), 1), (1, (190, 192, 196), 1)]), 1.8)
        ellipse(c, 32, 37, 19 if big else 16, 11 if big else 9)
        col(c, (226, 228, 230), 1)
        c.fill()
        ellipse(c, 27, 36, 8, 6)
        fs(c, (170, 90, 60), 1.2)
        ellipse(c, 38, 34, 6, 4)
        fs(c, (110, 160, 70), 1.0)
        ellipse(c, 37, 40, 5, 3.5)
        fs(c, (236, 200, 90), 1.0)
        if big:
            ellipse(c, 28, 30, 4, 3)
            fs(c, (220, 70, 60), 1.0)
            ellipse(c, 44, 39, 3, 3)
            fs(c, (240, 150, 50), 1.0)
    return s


def ration():
    s, c = S()
    for k, (x, y) in enumerate(((24, 42), (40, 40), (32, 28))):
        rrect(c, x - 12, y - 8, 24, 16, 3)
        fs(c, lambda cc: lgrad(cc, x - 12, y - 8, x + 12, y + 8, [(0, (226, 230, 234), 1), (0.5, (170, 176, 184), 1), (1, (210, 214, 220), 1)]), 1.5)
        rrect(c, x - 7, y - 3, 14, 6, 1)
        col(c, (200, 70, 50), 1)
        c.fill()
    return s


def trailmix():
    s, c = S()
    for x, y in ((22, 42), (42, 42), (32, 28)):
        rrect(c, x - 13, y - 6, 26, 12, 3)
        fs(c, lambda cc: lgrad(cc, 0, y - 6, 0, y + 6, [(0, (176, 130, 84), 1), (1, (110, 76, 46), 1)]), 1.5)
        c.move_to(x - 13, y)
        c.line_to(x + 13, y)
        col(c, (220, 200, 160), 0.8)
        c.set_line_width(1.2)
        c.stroke()
    return s


def kibble():
    return heap((156, 104, 60), 70, (1.8, 2.8))


def medicine(kind):
    s, c = S()
    if kind == 'herbal':
        rnd = random.Random(1)
        for k in range(6):
            a = -2.4 + k * 0.32
            c.move_to(32, 50)
            ex, ey = 32 + math.cos(a) * 24, 50 + math.sin(a) * 26
            c.curve_to(32 + math.cos(a) * 8 - 5, 50 + math.sin(a) * 10, ex - 5, ey, ex, ey)
            c.curve_to(ex + 5, ey, 32 + math.cos(a) * 8 + 5, 50 + math.sin(a) * 10, 32, 50)
            c.close_path()
            fs(c, lambda cc: lgrad(cc, 32, 50, ex, ey, [(0, (70, 110, 50), 1), (1, (130, 176, 80), 1)]), 1.3)
        rrect(c, 27, 44, 10, 6, 2)
        fs(c, (180, 150, 100), 1.2)
        return s
    body = (240, 242, 244) if kind == 'med' else (90, 150, 220)
    rrect(c, 12, 22, 40, 28, 5)
    fs(c, lambda cc: lgrad(cc, 0, 22, 0, 50, [(0, shade(body, 1.1), 1), (1, shade(body, 0.75), 1)]), 1.8)
    rrect(c, 26, 16, 12, 7, 2)
    fs(c, shade(body, 0.7), 1.4)
    cc2 = (60, 170, 110) if kind == 'med' else (240, 250, 255)
    rrect(c, 29, 27, 6, 18, 1)
    col(c, cc2, 1)
    c.fill()
    rrect(c, 23, 33, 18, 6, 1)
    col(c, cc2, 1)
    c.fill()
    return s


def sunfruit():
    s, c = S()
    for x, y in ((24, 42), (40, 42), (32, 30)):
        ellipse(c, x, y, 9, 9)
        fs(c, lambda cc: rgrad(cc, x - 3, y - 3, 1, 10, [(0, (255, 236, 150), 1), (1, (236, 140, 30), 1)]), 1.5)
    return s


def pants():
    s, c = S()
    c.move_to(18, 10)
    c.line_to(46, 10)
    c.line_to(50, 56)
    c.line_to(36, 56)
    c.line_to(32, 26)
    c.line_to(28, 56)
    c.line_to(14, 56)
    c.close_path()
    fs(c, lambda cc: lgrad(cc, 14, 0, 50, 0, [(0, gray(240), 1), (1, gray(180), 1)]), 2)
    rrect(c, 17, 9, 30, 6, 1.5)
    fs(c, gray(170), 1.4)
    return s


def sculpture(big=False):
    W = 128 if big else 64
    s, c = surf(W, W)
    k = W / 64.0
    rrect(c, 14 * k, 46 * k, 36 * k, 12 * k, 2 * k)
    fs(c, lambda cc: lgrad(cc, 0, 46 * k, 0, 58 * k, [(0, gray(210), 1), (1, gray(140), 1)]), 1.8)
    c.move_to(24 * k, 48 * k)
    c.curve_to(10 * k, 30 * k, 30 * k, 26 * k, 26 * k, 12 * k)
    c.curve_to(36 * k, 8 * k, 48 * k, 22 * k, 40 * k, 30 * k)
    c.curve_to(34 * k, 36 * k, 44 * k, 44 * k, 40 * k, 48 * k)
    c.close_path()
    fs(c, lambda cc: rgrad(cc, 28 * k, 22 * k, 1, 26 * k, [(0, gray(250), 1), (1, gray(170), 1)]), 2)
    ellipse(c, 33 * k, 24 * k, 5 * k, 6 * k)
    col(c, gray(150), 0.6)
    c.fill()
    return s


def build_item_groups():
    items = [
        ('item_wood', log_pile()), ('item_steel', bars((150, 158, 168))), ('item_components', components()),
        ('item_silver', coins()), ('item_gold', ingots((236, 190, 70))), ('item_duraplate', plates((112, 150, 166))),
        ('item_uranium', ingots((90, 110, 80))), ('item_jade', chunk(7, (90, 170, 110))), ('item_chunk', chunk(3)),
        ('item_blocks', blocks()), ('item_cloth', fabric((236, 230, 212))), ('item_leather', hide()), ('item_wool', wool()),
        ('item_ironsilk', fabric((150, 40, 40))), ('item_meat', meat()), ('item_rice', heap((240, 236, 220), 80, (1.4, 2.2))),
        ('item_corn', corn_cobs()), ('item_potato', potatoes()), ('item_berries', berries((140, 40, 110))),
        ('item_strawberry', strawberries()), ('item_milk', jug()), ('item_eggs', eggs()), ('item_hay', hay()),
        ('item_meal_simple', meal('simple')), ('item_meal_fine', meal('fine')), ('item_meal_lavish', meal('lavish')),
        ('item_ration', ration()), ('item_trailmix', trailmix()), ('item_kibble', kibble()),
        ('item_herbalmed', medicine('herbal')), ('item_medicine', medicine('med')), ('item_nanomed', medicine('nano')),
        ('item_sunfruit', sunfruit()), ('item_pants', pants()), ('item_sculpture_s', sculpture()), ('item_sculpture_l', sculpture(True)),
    ]
    group('ITEM', items)
