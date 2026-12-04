"""Visitor sprite: "Wisp", a small white hooded figure with a scarf, plus each visitor's hat.

Writes source/visitor_art.c: the body frames (one per pose), the hats (by visitor, in the
order of data/visitors.csv) and the colour of each pixel letter. The game draws them as
rectangles at 2x; the scarf ('R') takes the visitor's colour from data/visitors.csv.

Usage: python tools/gen_visitor.py [--preview OUT.png]   (--preview needs Pillow)
Uses only the standard library otherwise, so `make` can run it with MSYS2's python.
"""
import csv
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# --- Parts (10 px wide) ------------------------------------------------------------------
# Letters: W white, K eyes, G feet (shaded to D), R scarf; '.' clear.
HEADS = {
    'front': [".....W....", "...WWWW...", "..WWWWWW..", "..WKWWKW..", "..WWWWWW..", "...WWWW..."],
    'left':  ["......W...", "...WWWW...", "..WWWWWW..", "..KWWKWW..", "..WWWWWW..", "...WWWW..."],
    'right': ["....W.....", "...WWWW...", "..WWWWWW..", "..WWKWWK..", "..WWWWWW..", "...WWWW..."],
    'blink': [".....W....", "...WWWW...", "..WWWWWW..", "..WLWWLW..", "..WWWWWW..", "...WWWW..."],
    'happy': [".....W....", "...WWWW...", "..WKWWKW..", "..WWWWWW..", "..WWKKWW..", "...WWWW..."],
    'shake': [".....W....", "...WWWW...", "..WWWWWW..", "..WKWWKW..", "..WWKKWW..", "...WWWW..."],
    'oh':    [".....W....", "...WWWW...", "..WKWWKW..", "..WWWWWW..", "..WWWKWW..", "...WWWW..."],
}
BODIES = {
    'down': ["..RRRRRR..", "..WWWWWRR.", "..WWWWWW..", ".WWWWWWWW.", ".WGWWWWGW."],
    'swA':  ["..RRRRRR..", "..WWWWWWRR", "..WWWWWW..", ".WWWWWWWW.", "WGWWWWWGW."],
    'swB':  ["..RRRRRR..", "..WWWWWRR.", "..WWWWWW..", ".WWWWWWWW.", ".WGWWWWWGW"],
    'up':   ["W.RRRRRR.W", ".WWWWWWWR.", "..WWWWWW..", ".WWWWWWWW.", ".WGWWWWGW."],
}
LEGS = {
    'stand': ["..WW..WW..", ".........."],
    'st1':   [".WW....WW.", ".........."],
    'st2':   ["..WW...WW.", ".........."],
    'hop':   ["..........", "..WW..WW.."],
}
HEAD_Y, BODY_Y, LEGS_Y = 0, 6, 11
W, BODY_H = 10, 13
HAT_ROWS = 3        # a hat's bottom row sits on the hood's tip (the head's top row)
TOP = HAT_ROWS - 1  # rows above the head for the hat
H = TOP + 1 + BODY_H  # +1: room for a hop

# The poses, in the order of the VisPose enum (visitor_art.h).
POSES = [
    ('IDLE',       'front', 'down', 'stand', 0),
    ('BOB',        'front', 'down', 'stand', 1),
    ('LOOK_LEFT',  'left',  'down', 'stand', 0),
    ('LOOK_RIGHT', 'right', 'down', 'stand', 0),
    ('BLINK',      'blink', 'down', 'stand', 0),
    ('WALK1',      'left',  'swA',  'st1',   0),
    ('WALK2',      'left',  'down', 'stand', 1),
    ('WALK3',      'left',  'swB',  'st2',   0),
    ('HAPPY',      'happy', 'up',   'hop',  -1),
    ('SHAKE',      'shake', 'down', 'stand', 0),
    ('HELD',       'oh',    'up',   'hop',   0),
    ('SHRUG',      'shake', 'up',   'stand', 0),
]

# Hats, by visitor id (None: the hood's tip shows). 10 wide, HAT_ROWS tall.
HATS = {
    'wanderer':   None,
    'farmer':     ["..........", "...YYYY...", ".yyyyyyyy."],
    'fisher':     ["..........", "..yyyyyy..", ".yyyyyyyy."],
    'sailor':     ["..........", "...WWWW...", "..BBBBBB.."],
    'miner':      ["....OO....", "...YYYY...", "..YYYYYY.."],
    'blacksmith': ["..........", "...kkkk...", "..kkkkkk.."],
    'baker':      ["...WWWW...", "...WWWW...", "...GGGG..."],
    'builder':    ["...oooo...", "..oooooo..", ".oooooooo."],
    'hunter':     [".......r..", "...vvvvr..", "..vvvvvv.."],
    'doctor':     ["...WrrW...", "...rrrr...", "...WrrW..."],
    'astronaut':  ["....rr....", "...GGGG...", "..GGGGGG.."],
    'pilot':      ["..........", "..nccccn..", "..nnnnnn.."],
    'lumberjack': ["....rr....", "...rkrk...", "..krkrkr.."],
    'shepherd':   ["..........", "...nnnn...", "..nqqqqn.."],
    'beekeeper':  ["..........", "...YYYY...", ".LLLLLLLL."],
    'astronomer': ["....SS....", "...PPPP...", "..PPPPPP.."],
    'artist':     ["......k...", "..kkkkkk..", "..kkkkkk.."],
    'knight':     ["....YY....", "...TTTT...", "..TTTTTT.."],
    'explorer':   ["..........", "...qqqq...", ".qqqqqqqq."],
}

COLOURS = {
    'W': (250, 250, 246), 'L': (200, 220, 238), 'D': (150, 172, 196), 'K': (22, 26, 24),
    'G': (182, 190, 186), 'Y': (226, 190, 92), 'y': (170, 128, 52), 'B': (60, 108, 196),
    'O': (240, 170, 60), 'k': (58, 58, 66), 'o': (238, 138, 44), 'r': (206, 70, 52),
    'v': (96, 120, 60), 'n': (120, 84, 52), 'c': (70, 170, 170), 'q': (204, 182, 132),
    'S': (250, 222, 110), 'P': (112, 84, 180), 'T': (168, 176, 188),
}


def stamp(c, part, x0, y0):
    for y, row in enumerate(part):
        for x, ch in enumerate(row):
            if ch != '.' and 0 <= y0 + y < len(c):
                c[y0 + y][x0 + x] = ch


def shade(c, body=True):
    """Light from the top left: white on a right or bottom edge turns pale blue; the
    body's grey feet turn cool blue."""
    h, w = len(c), len(c[0])
    out = [row[:] for row in c]
    for y in range(h):
        for x in range(w):
            if body and c[y][x] == 'G':
                out[y][x] = 'D'
            elif c[y][x] == 'W':
                if x + 1 >= w or c[y][x + 1] == '.' or y + 1 >= h or c[y + 1][x] == '.':
                    out[y][x] = 'L'
    return out


def frame(head, body, legs, bob):
    """A pose's pixels, and the row its head's top sits on."""
    c = [['.'] * W for _ in range(H)]
    oy = TOP + 1 + max(bob, 0)
    lift = min(bob, 0)
    stamp(c, LEGS[legs], 0, TOP + 1 + LEGS_Y + lift)
    stamp(c, BODIES[body], 0, oy + BODY_Y + lift)
    head_y = oy + HEAD_Y + lift
    stamp(c, HEADS[head], 0, head_y)
    return shade(c), head_y


def visitors():
    with open(os.path.join(ROOT, 'data', 'visitors.csv'), newline='', encoding='utf-8') as f:
        return [r['id'] for r in csv.DictReader(f)]


def c_str(row):
    return '"' + ''.join(row) + '"'


def generate():
    ids = visitors()
    missing = [v for v in ids if v not in HATS]
    if missing:
        sys.exit('gen_visitor: no hat for ' + ', '.join(missing))
    out = ['// GENERATED by tools/gen_visitor.py -- do not edit.\n', '#include "visitor_art.h"\n\n']
    out.append('const VisFrame g_vis_frames[VIS_POSE_COUNT] = {\n')
    for name, *pose in POSES:
        px, head_y = frame(*pose)
        out.append(f'    {{ {head_y}, {{  // {name}\n')
        out += [f'        {c_str(r)},\n' for r in px]
        out.append('    } },\n')
    out.append('};\n\n')
    out.append('const char* const g_vis_hats[VISITOR_COUNT][VIS_HAT_ROWS] = {\n')
    for v in ids:
        hat = HATS[v]
        if hat is None:
            out.append(f'    {{ NULL, NULL, NULL }},  // {v}\n')
        else:
            rows = shade([list(r) for r in hat], body=False)
            out.append('    { ' + ', '.join(c_str(r) for r in rows) + f' }},  // {v}\n')
    out.append('};\n\n')
    out.append('// Colour of each pixel letter (0xRRGGBB); R, the scarf, comes from the visitor.\n')
    out.append('const uint32_t g_vis_colours[128] = {\n')
    for ch in sorted(COLOURS):
        r, g, b = COLOURS[ch]
        out.append(f"    ['{ch}'] = 0x{r:02X}{g:02X}{b:02X},\n")
    out.append('};\n')

    hdr = ['// GENERATED by tools/gen_visitor.py -- do not edit.\n', '#pragma once\n',
           '#include <stdint.h>\n#include <stddef.h>\n\n#include "elements_ids.h"\n\n',
           f'#define VIS_W        {W}   // sprite pixels (drawn at 2x)\n',
           f'#define VIS_H        {H}\n',
           f'#define VIS_HAT_ROWS {HAT_ROWS}\n\n',
           'typedef enum {\n']
    hdr += [f'    VIS_{name},\n' for name, *_ in POSES]
    hdr.append('    VIS_POSE_COUNT\n} VisPose;\n\n')
    hdr.append('typedef struct {\n    int head_y;               // row of the head\'s top (a hat\'s bottom row)\n'
               '    const char* rows[VIS_H];  // pixel letters, \'.\' clear\n} VisFrame;\n\n')
    hdr.append('extern const VisFrame g_vis_frames[VIS_POSE_COUNT];\n')
    hdr.append('extern const char* const g_vis_hats[VISITOR_COUNT][VIS_HAT_ROWS];  // rows, or NULL\n')
    hdr.append('extern const uint32_t g_vis_colours[128];\n')

    for rel, text in (('source/visitor_art.c', ''.join(out)), ('source/visitor_art.h', ''.join(hdr))):
        path = os.path.join(ROOT, rel)
        if os.path.exists(path) and open(path, encoding='utf-8').read() == text:
            os.utime(path)
            continue
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
    print(f'gen_visitor: {len(POSES)} poses, {len(ids)} hats')


def preview(path):
    """Every visitor in every pose, at 6x."""
    from PIL import Image, ImageDraw
    ids = visitors()
    with open(os.path.join(ROOT, 'data', 'visitors.csv'), newline='', encoding='utf-8') as f:
        scarves = {r['id']: r['scarf'] for r in csv.DictReader(f)}
    S = 6
    im = Image.new('RGB', (len(POSES) * (W + 4) * S, len(ids) * (H + 3) * S), (34, 54, 45))
    d = ImageDraw.Draw(im)
    for vi, v in enumerate(ids):
        sc = tuple(int(scarves[v][i:i + 2], 16) for i in (1, 3, 5))
        for pi, (_, *pose) in enumerate(POSES):
            px, head_y = frame(*pose)
            if HATS[v]:
                stamp(px, shade([list(r) for r in HATS[v]], body=False), 0, head_y - (HAT_ROWS - 1))
            for y, row in enumerate(px):
                for x, ch in enumerate(row):
                    if ch == '.':
                        continue
                    col = sc if ch == 'R' else COLOURS[ch]
                    x0, y0 = (pi * (W + 4) + 2 + x) * S, (vi * (H + 3) + 1 + y) * S
                    d.rectangle([x0, y0, x0 + S - 1, y0 + S - 1], fill=col)
    im.save(path)
    print('preview:', path)


if __name__ == '__main__':
    generate()
    if '--preview' in sys.argv:
        preview(sys.argv[sys.argv.index('--preview') + 1])
