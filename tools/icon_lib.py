"""Style A "Crisp Outline" icon renderer and shape helpers (see art/STYLE_GUIDE.md).

An icon is a list of layers, bottom to top. Each layer is made with L(colour, *ops, ...):
  ops     shapes in a 32x32 space: E (ellipse box), C (circle), P (polygon), R (rect),
          RR (rounded rect), Ln (thick line through points), cut(op) (erase within the layer)
  shade   "auto" (lit from the top-left, 3 tones), "flat" (base colour only) or a tone -2..2
  cast    the layer casts a 1 px shadow down-right onto the layers below it
  clip    index of an earlier layer: this layer is limited to that layer's shape
The outline (1 px, 4-connected, #181222) goes around the union of all layers.

Shading of "auto" layers (see art/STYLE_GUIDE.md, Lighting):
  - every part: light on edges facing the top-left, shadow on edges facing the bottom-right
  - bigger rounded parts (FORM_MIN px or more, not boxy): broad form shading across the whole shape too
  - bigger parts: a darker rim along the silhouette's bottom-right edge, and a small soft highlight spot
    (not on boxy parts, where it would read as a stray pixel)
  - every solid part (CAST_MIN px or more) casts a contact shadow down-right onto the bigger parts below it
"""
import math

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SIZE = 32
SS = 8
OUTLINE = (24, 18, 34)
OUTLINE_WHITE = (253, 253, 253)  # the game's white outline (gfx_set_icon_outline): never used inside an icon
FORM_MIN = 80      # px: parts this big get form shading, a rim and a highlight spot
CAST_MIN = 10      # px: auto parts this big cast a contact shadow without being asked to
BOXY = 0.86        # a part filling this much of its bounding box is a flat panel: no form shading
FORM_LIT, FORM_SHADOW = 0.70, 0.30
SPOT, RIM = 3, -3  # extra tones: the highlight spot and the rim


# --- Shapes ---------------------------------------------------------------------
def E(x0, y0, x1, y1):
    return ("ellipse", (x0, y0, x1, y1))


def C(cx, cy, r):
    return ("ellipse", (cx - r, cy - r, cx + r, cy + r))


def P(*pts):
    if len(pts) == 1:
        pts = pts[0]
    return ("poly", list(pts))


def R(x0, y0, x1, y1):
    return ("poly", [(x0, y0), (x1, y0), (x1, y1), (x0, y1)])


def RR(x0, y0, x1, y1, r):
    return ("rrect", (x0, y0, x1, y1, r))


def Ln(pts, w=2.4):
    return ("line", list(pts), w)


def cut(op):
    return ("cut", op)


# --- Point generators ---------------------------------------------------------------
def leaf(base, tip, width, n=16):
    bx, by = base
    tx, ty = tip
    dx, dy = tx - bx, ty - by
    length = math.hypot(dx, dy)
    px, py = -dy / length, dx / length
    a, b = [], []
    for i in range(n + 1):
        t = i / n
        w = width * math.sin(math.pi * t) * (1 - 0.25 * t)
        cx, cy = bx + dx * t, by + dy * t
        a.append((cx + px * w, cy + py * w))
        b.append((cx - px * w, cy - py * w))
    return P(a + b[::-1])


def star(cx, cy, ro, ri, n=5, rot=-90):
    pts = []
    for i in range(2 * n):
        r = ro if i % 2 == 0 else ri
        a = math.radians(rot + i * 180 / n)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return P(pts)


def arc(cx, cy, r, a0, a1, n=20, ry=None):
    """Points on an arc; angles in degrees, 0 = right, 90 = down."""
    ry = r if ry is None else ry
    return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def hwave(x0, x1, y, amp, periods=1.5, phase=0.0, n=24):
    return [(x0 + (x1 - x0) * i / n, y + amp * math.sin(phase + 2 * math.pi * periods * i / n)) for i in range(n + 1)]


def vwave(x, y0, y1, amp, periods=1.5, phase=0.0, n=24):
    return [(x + amp * math.sin(phase + 2 * math.pi * periods * i / n), y0 + (y1 - y0) * i / n) for i in range(n + 1)]


def rot_rect(cx, cy, half_len, half_wid, angle_deg):
    a = math.radians(angle_deg)
    ux, uy = math.cos(a), math.sin(a)
    vx, vy = -uy, ux
    return P([(cx + sx * half_len * ux + sy * half_wid * vx, cy + sx * half_len * uy + sy * half_wid * vy)
              for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))])


def spiral(cx, cy, r0, r1, turns, a0=0, n=40):
    pts = []
    for i in range(n + 1):
        t = i / n
        a = math.radians(a0) + t * turns * 2 * math.pi
        r = r0 + (r1 - r0) * t
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def flake(cx, cy, r, w=2.2):
    """Six-armed snowflake as line ops."""
    ops = []
    for k in range(3):
        a = math.radians(90 + 60 * k)
        ops.append(Ln([(cx - r * math.cos(a), cy - r * math.sin(a)), (cx + r * math.cos(a), cy + r * math.sin(a))], w))
    for k in range(6):
        a = math.radians(90 + 60 * k)
        tx, ty = cx + r * 0.62 * math.cos(a), cy + r * 0.62 * math.sin(a)
        for s in (-1, 1):
            b = a + s * math.radians(50)
            ops.append(Ln([(tx, ty), (tx + r * 0.38 * math.cos(b), ty + r * 0.38 * math.sin(b))], w * 0.8))
    return ops


def gust(x0, x1, y, up=True, r=3.0):
    """Straight stroke from x0 to x1 that curls back over (up) or under itself."""
    s = -1 if up else 1
    cx, cy = x1, y + s * r
    pts = [(x0, y)]
    # start at the bottom (up) / top (down) of the curl and hook back ~230 degrees
    start = 90 if up else -90
    for i in range(18):
        ang = math.radians(start + s * i / 17 * 230)
        pts.append((cx + r * math.cos(ang), cy + r * math.sin(ang)))
    return pts


def scaled(op, sx, sy, dx, dy):
    """Scale/translate an op (for reusing a shape at another size)."""
    kind = op[0]
    if kind == "ellipse":
        x0, y0, x1, y1 = op[1]
        return ("ellipse", (x0 * sx + dx, y0 * sy + dy, x1 * sx + dx, y1 * sy + dy))
    if kind == "poly":
        return ("poly", [(x * sx + dx, y * sy + dy) for x, y in op[1]])
    if kind == "line":
        return ("line", [(x * sx + dx, y * sy + dy) for x, y in op[1]], op[2] * (sx + sy) / 2)
    if kind == "rrect":
        x0, y0, x1, y1, r = op[1]
        return ("rrect", (x0 * sx + dx, y0 * sy + dy, x1 * sx + dx, y1 * sy + dy, r * (sx + sy) / 2))
    if kind == "cut":
        return ("cut", scaled(op[1], sx, sy, dx, dy))
    raise ValueError(kind)


# --- Layers -----------------------------------------------------------------------
class Layer:
    def __init__(self, color, ops, shade="auto", cast=False, clip=None):
        self.color, self.ops, self.shade, self.cast, self.clip = color, ops, shade, cast, clip


def L(color, *ops, shade="auto", cast=False, clip=None):
    flat_ops = []
    for op in ops:
        if isinstance(op, list):
            flat_ops.extend(op)
        else:
            flat_ops.append(op)
    return Layer(color, flat_ops, shade, cast, clip)


# --- Rendering ---------------------------------------------------------------------
def rasterize(ops, size=SIZE):
    big = size * SS
    img = Image.new("L", (big, big), 0)
    d = ImageDraw.Draw(img)

    def tp(p):
        return (p[0] * SS, p[1] * SS)

    def draw(op, fill):
        kind = op[0]
        if kind == "ellipse":
            x0, y0, x1, y1 = op[1]
            d.ellipse([x0 * SS, y0 * SS, x1 * SS, y1 * SS], fill=fill)
        elif kind == "poly":
            d.polygon([tp(p) for p in op[1]], fill=fill)
        elif kind == "rrect":
            x0, y0, x1, y1, r = op[1]
            d.rounded_rectangle([x0 * SS, y0 * SS, x1 * SS, y1 * SS], radius=r * SS, fill=fill)
        elif kind == "line":
            pts = [tp(p) for p in op[1]]
            w = max(1, int(op[2] * SS))
            d.line(pts, fill=fill, width=w, joint="curve")
            r = w / 2
            for x, y in (pts[0], pts[-1]):
                d.ellipse([x - r, y - r, x + r, y + r], fill=fill)
        elif kind == "cut":
            draw(op[1], 0)
        else:
            raise ValueError(kind)

    for op in ops:
        draw(op, 255)
    return np.array(img.resize((size, size), Image.BOX)) >= 128


def hex_rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def _shift_hue(h, target, amount):
    diff = ((target - h + 0.5) % 1.0) - 0.5
    return (h + math.copysign(min(abs(diff), amount), diff)) % 1.0


def ramp(hexcol):
    import colorsys
    r, g, b = [c / 255 for c in hex_rgb(hexcol)]
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    blue, yellow = 240 / 360, 55 / 360

    def mk(hh, ss, vv):
        rr, gg, bb = colorsys.hsv_to_rgb(hh % 1, min(max(ss, 0), 1), min(max(vv, 0), 1))
        return (int(rr * 255), int(gg * 255), int(bb * 255))

    r = {
        -2: mk(_shift_hue(h, blue, 0.06), s + 0.12, v * 0.62),
        -1: mk(_shift_hue(h, blue, 0.03), s + 0.06, v * 0.80),
        0: mk(h, s, v),
        1: mk(_shift_hue(h, yellow, 0.03), s - 0.12, v * 1.12 + 0.05),
        2: mk(_shift_hue(h, yellow, 0.05), s * 0.35, 1.0),
    }
    r[SPOT] = _mix(r[1], r[2], 0.5)
    r[RIM] = _mix(r[-1], r[-2], 0.6)
    return r


def _mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def boxy(mask):
    """A part that nearly fills its bounding box: a flat panel, not a rounded form."""
    ys, xs = np.nonzero(mask)
    return mask.sum() / ((ys.max() - ys.min() + 1) * (xs.max() - xs.min() + 1)) >= BOXY


LIGHT = np.array([-1.0, -1.0, 1.1])
LIGHT /= np.linalg.norm(LIGHT)


def lighting(mask, blur=2.2):
    img = Image.fromarray((mask * 255).astype(np.uint8))
    h = np.array(img.filter(ImageFilter.GaussianBlur(blur))).astype(float) / 255
    gy, gx = np.gradient(h)
    n = np.stack([-gx, -gy, np.full_like(h, 0.18)], axis=-1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n @ LIGHT


def clean_isolated(tone, own):
    hgt, wid = tone.shape
    out = tone.copy()
    for y in range(hgt):
        for x in range(wid):
            if own[y, x] < 0:
                continue
            neigh = [tone[y + dy, x + dx] for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))
                     if 0 <= x + dx < wid and 0 <= y + dy < hgt and own[y + dy, x + dx] == own[y, x]]
            if neigh and tone[y, x] not in neigh:
                out[y, x] = max(set(neigh), key=neigh.count)
    return out


def outline_pixels(union):
    pad = np.pad(union, 1)
    nb = pad[:-2, 1:-1] | pad[2:, 1:-1] | pad[1:-1, :-2] | pad[1:-1, 2:]
    return nb & ~union


def render(layers):
    """Layers -> 32x32 RGBA PIL image. Returns (image, warnings)."""
    masks = []
    for lay in layers:
        m = rasterize(lay.ops)
        if lay.clip is not None:
            m &= masks[lay.clip]
        masks.append(m)
    own = np.full((SIZE, SIZE), -1)
    for i, m in enumerate(masks):
        own[m] = i
    union = own >= 0
    tone = np.zeros((SIZE, SIZE), int)
    light, form = {}, set()
    for i, (lay, m) in enumerate(zip(layers, masks)):
        sel = own == i
        if lay.shade == "auto" and m.any():
            d = lighting(m)
            if sel.sum() >= FORM_MIN and not boxy(m):
                d = d + 1.5 * (lighting(m, 5.0) - 0.61)  # the wider blur gives the shape's overall roundness
                t = np.where(d > FORM_LIT, 1, np.where(d < FORM_SHADOW, -1, 0))
                form.add(i)
            else:
                t = np.where(d > 0.62, 1, np.where(d < -0.10, -1, 0))
            light[i] = d
        elif lay.shade == "flat" or lay.shade == "auto":
            t = np.zeros_like(tone)
        else:
            t = np.full_like(tone, int(lay.shade))
        tone[sel] = t[sel]
    tone = clean_isolated(tone, own)
    big = np.isin(own, [j for j in range(len(layers)) if (own == j).sum() >= FORM_MIN])
    for i, (lay, m) in enumerate(zip(layers, masks)):
        auto = lay.shade == "auto" and (own == i).sum() >= CAST_MIN
        if not (lay.cast or auto):
            continue
        sh = np.zeros_like(m)
        sh[1:, 1:] = m[:-1, :-1]
        hit = sh & ~m & (own >= 0) & (own < i)
        if not lay.cast:
            hit &= big  # unasked-for shadows only fall on bigger parts: on a small face they read as smudges
        tone[hit] = np.maximum(tone[hit] - 1, -2)
    pad = np.pad(union, 1)
    open_br = union & (~pad[2:, 1:-1] | ~pad[1:-1, 2:])  # on the silhouette's edge, open below or to the right
    for i, d in light.items():
        sel = own == i
        area = sel.sum()
        if area < FORM_MIN:
            continue
        tone[sel & open_br & (tone == -1)] = RIM
        if i not in form:
            continue
        cand = sel & (tone == 1) & (d > 0.78)
        if cand.sum() >= 2:
            k = int(min(8, max(2, area * 0.035)))
            vals = np.sort(d[cand])[::-1]
            tone[cand & (d >= vals[min(k, len(vals)) - 1])] = SPOT
    rgba = np.zeros((SIZE, SIZE, 4), np.uint8)
    ramps = [ramp(l.color) for l in layers]
    for y, x in zip(*np.nonzero(union)):
        rgba[y, x] = (*ramps[own[y, x]][int(tone[y, x])], 255)
    for y, x in zip(*np.nonzero(outline_pixels(union))):
        rgba[y, x] = (*OUTLINE, 255)
    warnings = []
    # the game swaps the outline colour for OUTLINE_WHITE when the player picks white outlines (gfx.c), so
    # neither colour may appear inside an icon
    fill = rgba[union][:, :3]
    if (fill == OUTLINE).all(-1).any() or (fill == OUTLINE_WHITE).all(-1).any():
        warnings.append("uses an outline colour inside the icon (breaks the white-outline setting)")
    if union[0, :].any() or union[-1, :].any() or union[:, 0].any() or union[:, -1].any():
        warnings.append("touches the edge (no room for the outline)")
    if union.sum() < 120:
        warnings.append(f"very small ({union.sum()} px)")
    return Image.fromarray(rgba, "RGBA"), warnings
