"""Builds the CIA's animated 3D HOME Menu banner: the four base elements orbiting the sun,
like the title screen.

NOT USED: this banner froze the HOME Menu on a real 3DS (it works in Azahar), so the CIA
build uses a static bannertool banner instead (see the Makefile). The file is kept as
cia/banner_3d.bnr for reference. A working animated banner should be rebuilt the way
hardware-tested banners are made (pycgfx, one mesh per rigid animated node, plain
Transform CANM members, the SMDH's extendedbanner flag) rather than by patching.

  cia/banner_3d.bnr          the banner (CBMD: compressed CGFX model + the jingle)
  art/banner_atlas.png    its texture: the desk background on top, the element sprites below
  art/banner_preview.gif  the animation, rendered back from the finished banner file

How it works. bannertool (devkitPro) makes a static banner: one textured quad on one bone,
with the material, shader and animation-group bindings the HOME Menu expects. This script
starts from that file and adds to it:
  - a 256x256 texture (background + sprites) in place of the 256x128 picture,
  - four sprite quads, each in its own sub-mesh bound to its own bone,
  - four bones, children of the banner bone, and their animation-group bindings,
  - a looping skeletal animation ("COMMON") that moves the bones round a tilted ellipse in
    real depth (so the 3D slider shows it) and swells them slightly at the front.
New structures are appended after the existing data, so nothing bannertool wrote moves
except the image section, whose pointers are re-aimed. The layout follows the CGFX format
as documented by the open-source SPICA project (gdkchan/SPICA, Unlicense) and was checked
against bannertool's file (texture tiling, dictionary trees, vertex layout).

The emulator cannot show HOME Menu banners without the console's system files, so the
preview GIF is drawn by reading the generated file back (bones, curves, vertices, texture).

Usage: python tools/gen_banner.py        (Windows python: needs Pillow; runs bannertool)
"""
import math
import os
import struct
import subprocess
import tempfile

from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BANNERTOOL = os.path.join(os.environ.get("DEVKITPRO", r"C:\msys64\opt\devkitpro"), "tools", "bin", "bannertool.exe")

ELEMENTS = ["fire", "water", "earth", "air"]
FRAMES = 480            # one orbit (8 s at 60 fps); the animation loops
KEY_STEP = 20           # frames between keyframes (Hermite curves with exact slopes)
PX = 26 / 256           # banner units per texture pixel (bannertool's quad is 26 x 13 units)
SUN = (128, 80)         # sun centre, background pixels
ORBIT_RX, ORBIT_RY = 86, 19   # ellipse radii, pixels
ORBIT_Z0, ORBIT_RZ = 3.5, 3.0  # depth: centre and radius, units in front of the background
SPRITE_HALF = 1.45      # half size of a sprite quad, units (about 28 px)
SWELL = 0.16            # extra scale at the very front


# --- LZ11 (the CGFX in a banner is compressed) ----------------------------------------------
def lz11_decompress(src):
    assert src[0] == 0x11
    size = src[1] | src[2] << 8 | src[3] << 16
    i, out = 4, bytearray()
    while len(out) < size:
        flags = src[i]
        i += 1
        for b in range(8):
            if len(out) >= size:
                break
            if flags & (0x80 >> b):
                x = src[i]
                if x >> 4 == 0:
                    n = ((x & 0xF) << 4 | src[i + 1] >> 4) + 0x11
                    disp = ((src[i + 1] & 0xF) << 8 | src[i + 2]) + 1
                    i += 3
                elif x >> 4 == 1:
                    n = ((x & 0xF) << 12 | src[i + 1] << 4 | src[i + 2] >> 4) + 0x111
                    disp = ((src[i + 2] & 0xF) << 8 | src[i + 3]) + 1
                    i += 4
                else:
                    n = (x >> 4) + 1
                    disp = ((x & 0xF) << 8 | src[i + 1]) + 1
                    i += 2
                for _ in range(n):
                    out.append(out[-disp])
            else:
                out.append(src[i])
                i += 1
    return bytes(out)


def lz11_compress(data):
    n = len(data)
    out = bytearray([0x11, n & 0xFF, (n >> 8) & 0xFF, (n >> 16) & 0xFF])
    chains = {}
    i = 0
    while i < n:
        flag_pos = len(out)
        out.append(0)
        flags = 0
        for b in range(8):
            if i >= n:
                break
            best_len, best_disp = 0, 0
            if i + 3 <= n:
                key = data[i:i + 3]
                cands = chains.get(key, [])
                for p in reversed(cands[-64:]):
                    disp = i - p
                    if disp > 0x1000:
                        break
                    l = 3
                    maxl = min(0x10110, n - i)
                    while l < maxl and data[p + l] == data[i + l]:
                        l += 1
                    if l > best_len:
                        best_len, best_disp = l, disp
                        if l == maxl:
                            break
            if best_len >= 3:
                flags |= 0x80 >> b
                l, d = best_len, best_disp - 1
                if l <= 0x10:
                    out += bytes([((l - 1) << 4) | (d >> 8), d & 0xFF])
                elif l <= 0x110:
                    l -= 0x11
                    out += bytes([l >> 4, ((l & 0xF) << 4) | (d >> 8), d & 0xFF])
                else:
                    l -= 0x111
                    out += bytes([0x10 | (l >> 12), (l >> 4) & 0xFF, ((l & 0xF) << 4) | (d >> 8), d & 0xFF])
                step = best_len
            else:
                out.append(data[i])
                step = 1
            for k in range(i, min(i + step, n - 2)):
                chains.setdefault(data[k:k + 3], []).append(k)
            i += step
        out[flag_pos] = flags
    while len(out) % 4:
        out.append(0)
    return bytes(out)


# --- Art ------------------------------------------------------------------------------------
def icon(eid):
    for folder in ("icons", "icons_gen"):
        p = os.path.join(ROOT, "gfx", folder, f"{eid}.png")
        if os.path.exists(p):
            return Image.open(p).convert("RGBA")
    raise FileNotFoundError(eid)


def make_atlas():
    """256x256: rows 0-127 the backdrop quad (logo, sun and track on transparency, so the
    HOME Menu shows through), rows 128-191 the four sprites at 2x."""
    atlas = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    bg = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
    # The sun: a warm glow and a bright core.
    cx, cy = SUN
    glow = Image.new("RGBA", (256, 128), (255, 196, 110, 0))
    gp = glow.load()
    for y in range(128):
        for x in range(256):
            r = math.hypot(x - cx, y - cy)
            gp[x, y] = (255, 196, 110, int(150 * math.exp(-(r / 26) ** 2) + 40 * math.exp(-(r / 60) ** 2)))
    bg.alpha_composite(glow)
    core = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
    ImageDraw.Draw(core).ellipse((cx - 9, cy - 9, cx + 9, cy + 9), fill=(255, 241, 200, 245))
    bg.alpha_composite(core.filter(ImageFilter.GaussianBlur(0.7)))
    # The brass track the elements ride on (drawn over the wood, never through it)
    track = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
    td = ImageDraw.Draw(track)
    for i in range(72):
        a = i * 2 * math.pi / 72
        x, y = cx + math.cos(a) * ORBIT_RX, cy + math.sin(a) * ORBIT_RY
        td.rectangle((int(x), int(y), int(x) + (1 if math.sin(a) >= 0 else 0), int(y)),
                     fill=(212, 165, 69, 200) if math.sin(a) >= 0 else (138, 100, 36, 170))
    bg.alpha_composite(track)
    # The script logo, scaled to fit across the top
    logo = Image.open(os.path.join(ROOT, "gfx", "logo", "logo.png")).convert("RGBA")
    lw = 196
    logo = logo.resize((lw, round(logo.height * lw / logo.width)), Image.LANCZOS)
    bg.alpha_composite(logo, ((256 - lw) // 2, -3))
    # Fully clear pixels take the glow's colour, so filtering at soft edges never pulls in black.
    px = bg.load()
    for y in range(128):
        for x in range(256):
            if px[x, y][3] == 0:
                px[x, y] = (255, 196, 110, 0)
    atlas.paste(bg, (0, 0))
    for k, eid in enumerate(ELEMENTS):
        atlas.alpha_composite(icon(eid).resize((64, 64), Image.NEAREST), (k * 64, 128))
    return atlas


BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def encode_rgba4(im, dither_rows=128):
    """PICA RGBA4: 8x8 tiles row by row from the top, Morton order inside a tile.
    The top `dither_rows` (the soft background) get ordered dithering against banding;
    the pixel-art sprites below are rounded plainly."""
    w, h = im.size
    px = im.load()
    out = bytearray()
    for ty in range(h // 8):
        for tx in range(w // 8):
            for k in range(64):
                x = y = 0
                for b in range(3):
                    x |= ((k >> (2 * b)) & 1) << b
                    y |= ((k >> (2 * b + 1)) & 1) << b
                X, Y = tx * 8 + x, ty * 8 + y
                r, g, b_, a = px[X, Y]
                bias = (BAYER[Y % 4][X % 4] + 0.5) / 16 - 0.5 if Y < dither_rows else 0
                q = lambda c: min(15, max(0, round(c * 15 / 255 + bias)))
                out += struct.pack("<H", q(r) << 12 | q(g) << 8 | q(b_) << 4 | q(a))
    return bytes(out)


# --- Orbit ----------------------------------------------------------------------------------
def orbit(k, f):
    """Bone translation (x, y, z), scale and their per-frame slopes for element k at frame f."""
    w = 2 * math.pi / FRAMES
    a = w * f + k * math.pi / 2 + 0.35
    # In the banner bone's space the background spans y 5.5 (top row) to -7.5 (bottom row).
    cx = (SUN[0] - 128) * PX
    cy = 5.5 - SUN[1] * PX
    rx, ry = ORBIT_RX * PX, ORBIT_RY * PX
    pos = (cx + rx * math.cos(a), cy - ry * math.sin(a), ORBIT_Z0 + ORBIT_RZ * math.sin(a))
    slope = (-rx * math.sin(a) * w, -ry * math.cos(a) * w, ORBIT_RZ * math.cos(a) * w)
    s = 1 + SWELL * (1 + math.sin(a)) / 2
    ds = SWELL * math.cos(a) / 2 * w
    return pos, slope, s, ds


# --- CGFX writer ----------------------------------------------------------------------------
class Cgfx:
    def __init__(self, data):
        self.imag = data.index(b"IMAG")
        self.b = bytearray(data[:self.imag])
        self.strings = {}
        self.imag_ptrs = []  # (field, offset inside the new image data)

    def u32(self, o):
        return struct.unpack_from("<I", self.b, o)[0]

    def ptr(self, o):
        v = self.u32(o)
        return (o + v) & 0xFFFFFFFF if v else 0

    def w32(self, o, v):
        struct.pack_into("<I", self.b, o, v & 0xFFFFFFFF)

    def wf(self, o, *v):
        struct.pack_into("<" + "f" * len(v), self.b, o, *v)

    def wptr(self, field, target):
        self.w32(field, (target - field) if target else 0)

    def alloc(self, n, align=4):
        while len(self.b) % align:
            self.b.append(0)
        o = len(self.b)
        self.b += bytes(n)
        return o

    def copy(self, src, n):
        o = self.alloc(n)
        self.b[o:o + n] = self.b[src:src + n]
        return o

    def string(self, s):
        if s not in self.strings:
            o = self.alloc(len(s) + 1, 1)
            self.b[o:o + len(s)] = s.encode("ascii")
            self.strings[s] = o
        return self.strings[s]

    def cstr(self, o):
        return self.b[o:self.b.index(0, o)].decode("ascii") if o else None

    def dict(self, entries):
        """DICT (Patricia tree) of (name, target). Returns its offset."""
        nodes = build_patricia([n for n, _ in entries])
        o = self.alloc(12 + 16 * len(nodes))
        self.b[o:o + 4] = b"DICT"
        self.w32(o + 4, 12 + 16 * len(nodes))
        self.w32(o + 8, len(entries))
        for i, nd in enumerate(nodes):
            p = o + 12 + 16 * i
            self.w32(p, nd["ref"])
            struct.pack_into("<HH", self.b, p + 4, nd["left"], nd["right"])
            if i:
                self.wptr(p + 8, self.string(entries[i - 1][0]))
                self.wptr(p + 12, entries[i - 1][1])
        return o

    def set_dict(self, field, entries):
        self.w32(field, len(entries))
        self.wptr(field + 4, self.dict(entries))

    def dict_values(self, o):
        n = self.u32(o + 8)
        return [(self.cstr(self.ptr(o + 12 + 16 * i + 8)), self.ptr(o + 12 + 16 * i + 12)) for i in range(1, n + 1)]


def getbit(name, bit):
    b = name.encode("ascii") if name is not None else b""
    pos = bit >> 3
    return (b[pos] >> (bit & 7)) & 1 if pos < len(b) else 0


def build_patricia(names):
    """Node list for a CGFX DICT (root first), as SPICA's PatriciaTree.Insert builds it."""
    nodes = [{"ref": 0xFFFFFFFF, "left": 0, "right": 0, "name": None}]
    maxlen = max(len(n) for n in names)

    def traverse(name, bit=0):
        root = nodes[0]
        out = root["left"]
        left = nodes[out]
        while root["ref"] > left["ref"] > bit:
            out = left["right"] if getbit(name, left["ref"]) else left["left"]
            root, left = left, nodes[out]
        return out, root

    for name in names:
        nd = {"name": name}
        bit = (maxlen << 3) - 1
        idx, _ = traverse(name)
        while getbit(nodes[idx]["name"], bit) == getbit(name, bit):
            bit -= 1
            assert bit >= 0, "duplicate name " + name
        nd["ref"] = bit
        if getbit(name, bit):
            nd["left"], root = traverse(name, bit)
            nd["right"] = len(nodes)
        else:
            nd["left"] = len(nodes)
            nd["right"], root = traverse(name, bit)
        if getbit(name, root["ref"]):
            root["right"] = len(nodes)
        else:
            root["left"] = len(nodes)
        nodes.append(nd)
    return nodes


def build_banner(cg):
    c = Cgfx(cg)
    models = c.dict_values(c.ptr(0x1C + 4))
    model = models[0][1]
    # GfxModel fields (after GfxObject 0x18, GfxNode 0x14+dict, transforms): see SPICA
    meshes_list, shapes_list, skel_field = model + 0xB4, model + 0xC4, model + 0xE0
    shape = c.ptr(c.ptr(shapes_list + 4))
    skel = c.ptr(skel_field)
    anim_groups = dict(c.dict_values(c.ptr(model + 0x2C)))
    skel_group = anim_groups["SkeletalAnimation"]
    root_bone = c.dict_values(c.ptr(skel + 0x1C))[0][1]
    root_name = c.cstr(c.ptr(root_bone))
    textures = c.dict_values(c.ptr(0x24 + 4))
    tex = textures[0][1]
    vb = c.ptr(c.ptr(shape + 0x38 + 4))
    old_sub = c.ptr(c.ptr(shape + 0x2C + 4))
    old_face = c.ptr(c.ptr(old_sub + 0x10))
    old_desc = c.ptr(c.ptr(old_face + 4))
    assert c.u32(shape) == 0x10000001 and c.u32(skel) == 0x02000000 and c.u32(tex) == 0x20000011
    assert c.u32(vb) == 0x40000002 and struct.unpack_from("<i", c.b, vb + 36)[0] == 20

    # Image data: index buffers, vertex buffer, texture (each placed and aimed at below)
    atlas = make_atlas()
    texdata = encode_rgba4(atlas)
    old_vtx = struct.unpack_from("<20f", cg, c.ptr(vb + 24))
    verts = []
    for i in range(4):  # the background quad keeps bannertool's corners; its UVs move to the top half
        x, y, z, u, v = old_vtx[i * 5:i * 5 + 5]
        verts.append((x, y, z, u, 0.5 + v * 0.5))
    for k in range(len(ELEMENTS)):
        h = SPRITE_HALF
        u0, u1, v0, v1 = k * 0.25, (k + 1) * 0.25, 0.25, 0.5
        verts += [(-h, -h, 0, u0, v0), (h, -h, 0, u1, v0), (-h, h, 0, u0, v1), (h, h, 0, u1, v1)]
    vbuf = b"".join(struct.pack("<5f", *v) for v in verts)
    quad = bytes(cg[c.ptr(old_desc + 12):c.ptr(old_desc + 12) + 6])  # bannertool's index order
    ibufs = [bytes(q + 4 * k for q in quad) for k in range(1 + len(ELEMENTS))]

    # --- Bones: the banner bone stays the root; one child per element ---------------------
    bone_size = 224
    bones = [root_bone]
    names = [root_name] + ["orb_" + e for e in ELEMENTS]
    for k, e in enumerate(ELEMENTS):
        b = c.copy(root_bone, bone_size)
        bones.append(b)
        (x, y, z), _, s, _ = orbit(k, 0)
        c.wptr(b, c.string(names[k + 1]))
        c.w32(b + 4, 0x1C4)  # rotation zero, matrices computed (scale is animated, not uniform)
        struct.pack_into("<ii", c.b, b + 8, k + 1, 0)
        c.wf(b + 32, s, s, 1.0, 0, 0, 0, x, y, z)
        c.wf(b + 68, 1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, z)             # local
        c.wf(b + 116, 1, 0, 0, x, 0, 1, 0, y + 1, 0, 0, 1, z)        # world (banner bone is at y 1)
        c.wf(b + 164, 1, 0, 0, -x, 0, 1, 0, -y - 1, 0, 0, 1, -z)     # inverse world
        c.w32(b + 212, 0)  # no billboarding of its own: it follows the banner bone
    for k, b in enumerate(bones):
        if k:
            c.wptr(b + 16, root_bone)
            c.wptr(b + 24, bones[k - 1] if k > 1 else 0)
            c.wptr(b + 28, bones[k + 1] if k + 1 < len(bones) else 0)
    c.wptr(root_bone + 20, bones[1])
    c.set_dict(skel + 0x18, list(zip(names, bones)))

    # Animation-group bindings for the new bones (copies of the banner bone's entry)
    old_elem = c.dict_values(c.ptr(skel_group + 0x14))[0][1]
    elems = [(root_name, old_elem)]
    for n in names[1:]:
        e = c.copy(old_elem, 48)
        c.wptr(e + 4, c.string(n))
        c.wptr(e + 8, c.string(n))
        elems.append((n, e))
    c.set_dict(skel_group + 0x10, elems)

    # --- Shape: one sub-mesh per bone ---------------------------------------------------
    subs = []
    for k in range(len(bones)):
        sm = c.alloc(20)
        bone_arr = c.alloc(4)
        face_arr = c.alloc(4)
        face = c.alloc(16)
        desc_arr = c.alloc(4)
        bo_arr = c.alloc(4)
        desc = c.copy(old_desc, 44)
        c.w32(sm, 1); c.wptr(sm + 4, bone_arr); c.w32(bone_arr, k)
        c.w32(sm + 8, 0)  # no skinning: the sub-mesh follows its bone
        c.w32(sm + 12, 1); c.wptr(sm + 16, face_arr); c.wptr(face_arr, face)
        c.w32(face, 1); c.wptr(face + 4, desc_arr); c.wptr(desc_arr, desc)
        c.w32(face + 8, 1); c.wptr(face + 12, bo_arr)
        c.w32(desc + 8, 6)
        c.imag_ptrs.append((desc + 12, ("idx", k)))
        subs.append(sm)
    arr = c.alloc(4 * len(subs))
    for k, sm in enumerate(subs):
        c.wptr(arr + 4 * k, sm)
    c.w32(shape + 0x2C, len(subs))
    c.wptr(shape + 0x30, arr)
    c.imag_ptrs.append((old_desc + 12, ("idx", 0)))
    bbox = c.ptr(shape + 0x1C)
    c.wf(bbox + 12, ORBIT_Z0)
    c.wf(bbox + 60, 2 * (ORBIT_Z0 + ORBIT_RZ))
    c.w32(vb + 20, len(vbuf))
    c.imag_ptrs.append((vb + 24, ("vtx", 0)))

    # --- Texture: 256x256 ----------------------------------------------------------------
    img = c.ptr(tex + 0x38)
    c.w32(tex + 0x18, 256)
    c.w32(img, 256)
    c.w32(img + 8, len(texdata))
    c.imag_ptrs.append((img + 12, ("tex", 0)))

    # --- Skeletal animation --------------------------------------------------------------
    anim = c.alloc(40)
    c.b[anim:anim + 4] = b"CANM"
    c.w32(anim + 4, 0x05000000)
    c.wptr(anim + 8, c.string("COMMON"))
    c.wptr(anim + 12, c.string("SkeletalAnimation"))
    c.w32(anim + 16, 1)  # loop
    c.wf(anim + 20, float(FRAMES))
    anim_elems = []
    keys_at = list(range(0, FRAMES + 1, KEY_STEP))
    for k, n in enumerate(names[1:]):
        e = c.alloc(20 + 40)
        consts = {5: 0.0, 6: 0.0, 3: 0.0, 4: 0.0, 2: 1.0}  # rotation x/y/z/w, scale z
        flags = 1 << 4  # rotation is zero
        for slot in consts:
            flags |= 1 << (6 + slot)
        c.w32(e, flags)
        c.wptr(e + 4, c.string(n))
        c.wptr(e + 8, c.string(n))
        c.w32(e + 12, 0)
        c.w32(e + 16, 5)  # transform
        content = e + 20
        for slot, v in consts.items():
            c.wf(content + 4 * slot, v)
        for slot, fn in ((0, "s"), (1, "s"), (7, 0), (8, 1), (9, 2)):
            samples = []
            for f in keys_at:
                pos, slope, s, ds = orbit(k, f)
                samples.append((f, s, ds) if fn == "s" else (f, pos[fn], slope[fn]))
            grp = c.alloc(24 + 20 + 16 * len(samples))
            c.wf(grp, 0.0, float(FRAMES))
            c.b[grp + 8] = 1   # pre-repeat: repeat
            c.b[grp + 9] = 1   # post-repeat: repeat
            c.w32(grp + 12, 0)
            c.w32(grp + 16, 1)
            c.w32(grp + 20, 4)
            blk = grp + 24
            c.wf(blk, 0.0, float(FRAMES))
            c.w32(blk + 8, 0)  # Hermite128 (frame, value, in-slope, out-slope as floats)
            c.w32(blk + 12, len(samples))
            c.wf(blk + 16, 1.0 / FRAMES)
            for i, (f, v, dv) in enumerate(samples):
                c.wf(blk + 20 + 16 * i, float(f), v, dv, dv)
            c.wptr(content + 4 * slot, grp)
        anim_elems.append((n, e))
    c.set_dict(anim + 24, anim_elems)
    c.set_dict(0x1C + 9 * 8, [("COMMON", anim)])

    # --- Image section and header --------------------------------------------------------
    while len(c.b) % 8:
        c.b.append(0)
    imag = len(c.b)
    data = bytearray(b"IMAG\0\0\0\0")
    where = {}

    def place(key, blob, align):
        while (imag + len(data)) % align:
            data.append(0)
        where[key] = imag + len(data)
        data.extend(blob)

    for k, ib in enumerate(ibufs):
        place(("idx", k), ib, 8)
    place(("vtx", 0), vbuf, 8)
    place(("tex", 0), texdata, 128)
    struct.pack_into("<I", data, 4, len(data))
    for field, key in c.imag_ptrs:
        c.wptr(field, where[key])
    out = bytes(c.b) + bytes(data)
    out = bytearray(out)
    struct.pack_into("<I", out, 0x0C, len(out))
    struct.pack_into("<I", out, 0x18, imag - 0x14)
    return bytes(out), atlas


# --- Reading the result back (for the preview and as a check) -------------------------------
def read_back(cg):
    c = Cgfx(cg)
    full = cg
    model = c.dict_values(c.ptr(0x20))[0][1]
    shape = c.ptr(c.ptr(model + 0xC4 + 4))
    skel = c.ptr(model + 0xE0)
    bones = c.dict_values(c.ptr(skel + 0x1C))
    vb = c.ptr(c.ptr(shape + 0x38 + 4))
    vraw = struct.unpack_from("<I", full, vb + 24)[0] + vb + 24
    vn = struct.unpack_from("<I", full, vb + 20)[0]
    verts = [struct.unpack_from("<5f", full, vraw + 20 * i) for i in range(vn // 20)]
    subs = []
    arr = c.ptr(shape + 0x30)
    for k in range(c.u32(shape + 0x2C)):
        sm = c.ptr(arr + 4 * k)
        bone = struct.unpack_from("<i", c.b, c.ptr(sm + 4))[0]
        desc = c.ptr(c.ptr(c.ptr(c.ptr(sm + 16)) + 4))
        raw = (desc + 12 + struct.unpack_from("<I", full, desc + 12)[0]) & 0xFFFFFFFF
        subs.append((bone, full[raw:raw + struct.unpack_from("<I", full, desc + 8)[0]]))
    tex = c.dict_values(c.ptr(0x28))[0][1]
    img = c.ptr(tex + 0x38)
    h, w, n = struct.unpack_from("<III", full, img)
    traw = img + 12 + struct.unpack_from("<I", full, img + 12)[0]
    texim = Image.new("RGBA", (w, h))
    px = texim.load()
    i = traw
    for ty in range(h // 8):
        for tx in range(w // 8):
            for k in range(64):
                x = y = 0
                for b in range(3):
                    x |= ((k >> (2 * b)) & 1) << b
                    y |= ((k >> (2 * b + 1)) & 1) << b
                v = struct.unpack_from("<H", full, i)[0]
                i += 2
                px[tx * 8 + x, ty * 8 + y] = ((v >> 12) * 17, (v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17)
    anim = c.dict_values(c.ptr(0x1C + 9 * 8 + 4))[0][1]
    frames = struct.unpack_from("<f", full, anim + 20)[0]
    tracks = {}
    for name, e in c.dict_values(c.ptr(anim + 28)):
        flags = c.u32(e)
        content = e + 20
        ch = {}
        for slot in range(10):
            fld = content + 4 * slot
            if flags & (1 << (6 + slot)):
                ch[slot] = [(0.0, struct.unpack_from("<f", full, fld)[0], 0.0, 0.0)]
            elif not flags & (1 << (16 + slot)):
                grp = c.ptr(fld)
                blk = grp + 20 + struct.unpack_from("<I", full, grp + 20)[0]
                cnt = struct.unpack_from("<i", full, blk + 12)[0]
                ch[slot] = [struct.unpack_from("<4f", full, blk + 20 + 16 * q) for q in range(cnt)]
        tracks[name] = ch
    rest = {name: struct.unpack_from("<3f", full, b + 56) for name, b in bones}
    root = rest[bones[0][0]]
    for name, _ in bones[1:]:  # children sit in the root bone's space
        rest[name] = tuple(a + b for a, b in zip(rest[name], root))
    return verts, subs, texim, frames, tracks, [n for n, _ in bones], rest


def hermite(keys, f):
    if len(keys) == 1:
        return keys[0][1]
    for (f0, v0, _, o0), (f1, v1, i1, _) in zip(keys, keys[1:]):
        if f0 <= f <= f1:
            d = f1 - f0
            t = (f - f0) / d
            h00, h10 = 2 * t ** 3 - 3 * t ** 2 + 1, t ** 3 - 2 * t ** 2 + t
            h01, h11 = -2 * t ** 3 + 3 * t ** 2, t ** 3 - t ** 2
            return h00 * v0 + h10 * d * o0 + h01 * v1 + h11 * d * i1
    return keys[-1][1]


def render_preview(cg, path):
    verts, subs, texim, frames, tracks, names, rest = read_back(cg)
    W, H, scale, cam = 512, 256, 512 / 26, 40.0  # 2x the banner; a simple perspective camera
    out = []
    for f in range(0, int(frames), 8):
        fr = Image.new("RGBA", (W, H), (226, 226, 230, 255))  # roughly the HOME Menu's light theme
        quads = []
        for bone, idx in subs:
            name = names[bone]
            ch = tracks.get(name, {})
            off = rest[names[0]] if bone else (0, 0, 0)
            tx = hermite(ch[7], f) + off[0] if 7 in ch else rest[name][0]
            ty = hermite(ch[8], f) + off[1] if 8 in ch else rest[name][1]
            tz = hermite(ch[9], f) + off[2] if 9 in ch else rest[name][2]
            sx = hermite(ch[0], f) if 0 in ch else 1.0
            sy = hermite(ch[1], f) if 1 in ch else 1.0
            vs = [verts[i] for i in sorted(set(idx))]
            quads.append((tz, vs, tx, ty, sx, sy))
        for tz, vs, tx, ty, sx, sy in sorted(quads, key=lambda q: q[0]):
            xs = [v[0] * sx + tx for v in vs]
            ys = [v[1] * sy + ty for v in vs]
            p = cam / (cam - tz)
            x0, x1 = min(xs) * p, max(xs) * p
            y0, y1 = max(ys) * p, min(ys) * p
            us, vv = [v[3] for v in vs], [v[4] for v in vs]
            crop = texim.crop((round(min(us) * 256), round((1 - max(vv)) * 256), round(max(us) * 256),
                               round((1 - min(vv)) * 256)))
            box = (round(W / 2 + x0 * scale), round(H / 2 - y0 * scale))
            size = (max(1, round((x1 - x0) * scale)), max(1, round((y0 - y1) * scale)))
            fr.alpha_composite(crop.resize(size, Image.NEAREST), box)
        out.append(fr.convert("RGB"))
    out[0].save(path, save_all=True, append_images=out[1:], duration=133, loop=0)


def main():
    with tempfile.TemporaryDirectory() as tmp:
        base = os.path.join(tmp, "static.bnr")
        subprocess.run([BANNERTOOL, "makebanner", "-i", os.path.join(ROOT, "cia", "banner.png"),
                        "-a", os.path.join(ROOT, "cia", "banner.wav"), "-o", base],
                       check=True, stdout=subprocess.DEVNULL)
        cbmd = open(base, "rb").read()
    assert cbmd[:4] == b"CBMD"
    cg_off = struct.unpack_from("<I", cbmd, 8)[0]
    cwav_off = struct.unpack_from("<I", cbmd, 0x84)[0]
    cg = lz11_decompress(cbmd[cg_off:cwav_off])
    new_cg, atlas = build_banner(cg)
    comp = lz11_compress(new_cg)
    assert lz11_decompress(comp) == new_cg
    head = bytearray(cbmd[:0x88])
    body = bytearray(head) + comp
    while len(body) % 0x20:
        body.append(0)
    struct.pack_into("<I", body, 0x84, len(body))
    body += cbmd[cwav_off:]
    open(os.path.join(ROOT, "cia", "banner_3d.bnr"), "wb").write(body)
    atlas.save(os.path.join(ROOT, "art", "banner_atlas.png"))
    render_preview(new_cg, os.path.join(ROOT, "art", "banner_preview.gif"))
    print(f"cia/banner_3d.bnr: {len(body)} bytes (model {len(new_cg)} bytes, compressed {len(comp)})")


if __name__ == "__main__":
    main()
