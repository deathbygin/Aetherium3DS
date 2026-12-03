"""Builds the CIA's animated 3D HOME Menu banner: the four base elements orbiting the sun,
like the title screen, with the Aetherium logo above.

  cia/banner.cgfx         the banner model (bannertool packs it with the jingle: see the Makefile)
  art/banner_preview.gif  a rough preview from the HOME Menu camera (the emulator can't show banners)
  build/banner/           the intermediate glTF scene and textures

It follows the workflow that has been tested on real 3DS hardware (GBAtemp, "How to Make a 3D
Banner Like an Official Nintendo 3DS Game", and the ClouDS Music FA banner): a glTF scene is
converted to CGFX by pycgfx, then CGFX-only settings are patched and the result is checked.
An earlier banner, made by patching bannertool's flat banner by hand, froze the HOME Menu.

The scene (glTF node names become CGFX bone names):
  COMMON              scene root (pycgfx names the model and the animation COMMON too)
  ├── world           what the HOME Menu turns: the sun and the four elements
  │   ├── sun         a lit sphere
  │   └── orb_<id>    rigid, double-sided element tokens; each one's translation is animated
  └── name            the logo: an identity node with its transform baked into the vertices,
                      set to YAxial billboarding (5) so it always faces the viewer

Hardware rules checked before writing (the build fails otherwise): no skinning (every primitive
set uses skinning mode 0, no bone index or weight streams), every animation member is an
ordinary Transform (5), every mesh names its node (mesh_node_name), the model and animation
are COMMON, and the file is under 512 KiB. Specular lighting is removed (it washes banners
out); the element tokens and the logo are unlit so their pixel colours stay true.

Usage: .tools/pycgfx/.venv/Scripts/python tools/gen_banner.py
  pycgfx (github.com/skyfloogle/pycgfx, commit 1f78850) is cloned into .tools/pycgfx, with
  gltflib and Pillow installed in its .venv (see the README).
"""
import json
import math
import os
import struct
import sys

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PYCGFX = os.path.join(ROOT, ".tools", "pycgfx")
OUT_CGFX = os.path.join(ROOT, "cia", "banner.cgfx")
OUT_PREVIEW = os.path.join(ROOT, "art", "banner_preview.gif")
WORK = os.path.join(ROOT, "build", "banner")
MAX_CGFX = 512 * 1024

ELEMENTS = ["fire", "water", "earth", "air"]
LOOP_SECONDS = 8.0        # one orbit
KEYS_PER_SECOND = 15      # linear translation keys
CENTER_Y = 0.2            # orbit centre (units; the HOME Menu camera looks at y = 1)
ORBIT_RX, ORBIT_RZ = 8.5, 3.5  # ellipse radii across and in depth
ORBIT_TILT = 1.5          # the front of the orbit dips by this much (the back rises)
SUN_R = 1.7
TOKEN_HALF = 1.6          # half size of an element token
LOGO_H = 3.0              # logo height; its width follows the texture
LOGO_Y = 5.3              # logo centre

# HOME Menu banner camera (pycgfx's banner-camera.gltf)
CAM_POS = (0.0, 1.0, 44.786)
CAM_YFOV = 0.523599
CAM_ASPECT = 5 / 3


# --- Art ------------------------------------------------------------------------------------
def icon(eid):
    for folder in ("icons", "icons_gen"):
        p = os.path.join(ROOT, "gfx", folder, f"{eid}.png")
        if os.path.exists(p):
            return Image.open(p).convert("RGBA")
    raise FileNotFoundError(eid)


def make_textures():
    """COMMON1: the logo (256x64), COMMON2: the element tokens side by side (128x32),
    COMMON3: the sun's surface (32x32)."""
    logo = Image.open(os.path.join(ROOT, "gfx", "logo", "logo.png")).convert("RGBA")
    logo = logo.crop(logo.getbbox())
    tex_logo = Image.new("RGBA", (256, 64), (0, 0, 0, 0))
    w = min(252, round(logo.width * 62 / logo.height))
    h = round(logo.height * w / logo.width)
    tex_logo.alpha_composite(logo.resize((w, h), Image.LANCZOS), ((256 - w) // 2, (64 - h) // 2))
    logo_aspect = w / h

    tex_orbs = Image.new("RGBA", (128, 32), (0, 0, 0, 0))
    for k, eid in enumerate(ELEMENTS):
        tex_orbs.alpha_composite(icon(eid), (k * 32, 0))

    tex_sun = Image.new("RGBA", (32, 32))
    px = tex_sun.load()
    for y in range(32):
        for x in range(32):
            lat = abs(y - 15.5) / 15.5  # brighter round the equator, deeper toward the poles
            ripple = 0.5 + 0.5 * math.sin(x * 0.8 + y * 1.7)
            t = 0.25 * lat + 0.08 * ripple
            px[x, y] = (255, round(226 - 70 * t), round(140 - 90 * t), 255)

    # Clear pixels take a neighbour's colour, so filtering never pulls in black at the edges.
    for im in (tex_logo, tex_orbs):
        p = im.load()
        for y in range(im.height):
            for x in range(im.width):
                if p[x, y][3] == 0:
                    p[x, y] = (255, 230, 170, 0)
    return tex_logo, tex_orbs, tex_sun, logo_aspect


# --- Scene ------------------------------------------------------------------------------------
def orbit_pos(k, t):
    a = 2 * math.pi * (t / LOOP_SECONDS + k / len(ELEMENTS))
    return (ORBIT_RX * math.cos(a), CENTER_Y - ORBIT_TILT * math.sin(a), ORBIT_RZ * math.sin(a))


class Buffer:
    def __init__(self):
        self.data = bytearray()
        self.views, self.accessors = [], []

    def add(self, fmt, rows, gltf_type, component, target=None, minmax=False):
        while len(self.data) % 4:
            self.data.append(0)
        start = len(self.data)
        for r in rows:
            self.data += struct.pack("<" + fmt, *(r if isinstance(r, (tuple, list)) else (r,)))
        view = {"buffer": 0, "byteOffset": start, "byteLength": len(self.data) - start}
        if target:
            view["target"] = target
        self.views.append(view)
        acc = {"bufferView": len(self.views) - 1, "componentType": component, "count": len(rows),
               "type": gltf_type}
        if minmax:
            n = len(rows[0])
            acc["min"] = [min(r[i] for r in rows) for i in range(n)]
            acc["max"] = [max(r[i] for r in rows) for i in range(n)]
        self.accessors.append(acc)
        return len(self.accessors) - 1


def quad(buf, x0, y0, x1, y1, u0, v0, u1, v1):
    """A quad facing +z, as glTF mesh attributes (v grows downwards in glTF)."""
    pos = [(x0, y0, 0.0), (x1, y0, 0.0), (x1, y1, 0.0), (x0, y1, 0.0)]
    nrm = [(0.0, 0.0, 1.0)] * 4
    uv = [(u0, v1), (u1, v1), (u1, v0), (u0, v0)]
    return {"attributes": {"POSITION": buf.add("3f", pos, "VEC3", 5126, 34962, True),
                           "NORMAL": buf.add("3f", nrm, "VEC3", 5126, 34962),
                           "TEXCOORD_0": buf.add("2f", uv, "VEC2", 5126, 34962)},
            "indices": buf.add("H", [0, 1, 2, 0, 2, 3], "SCALAR", 5123, 34963)}


def sphere(buf, r, seg=16, rings=10):
    pos, nrm, uv, idx = [], [], [], []
    for i in range(rings + 1):
        th = math.pi * i / rings
        for j in range(seg + 1):
            ph = 2 * math.pi * j / seg
            n = (math.sin(th) * math.cos(ph), math.cos(th), -math.sin(th) * math.sin(ph))
            nrm.append(n)
            pos.append(tuple(r * c for c in n))
            uv.append((j / seg, i / rings))
    for i in range(rings):
        for j in range(seg):
            a, b = i * (seg + 1) + j, (i + 1) * (seg + 1) + j
            idx += [a, b, a + 1, a + 1, b, b + 1]
    return {"attributes": {"POSITION": buf.add("3f", pos, "VEC3", 5126, 34962, True),
                           "NORMAL": buf.add("3f", nrm, "VEC3", 5126, 34962),
                           "TEXCOORD_0": buf.add("2f", uv, "VEC2", 5126, 34962)},
            "indices": buf.add("H", idx, "SCALAR", 5123, 34963)}


def build_scene(logo_aspect):
    buf = Buffer()
    meshes, nodes = [], []

    def material(name, image, nearest, mask):
        return {"name": name, "doubleSided": mask, "alphaMode": "MASK" if mask else "OPAQUE",
                **({"alphaCutoff": 0.5} if mask else {}),
                "pbrMetallicRoughness": {"baseColorTexture": {"index": image}, "metallicFactor": 0.0,
                                         "roughnessFactor": 1.0}}

    materials = [material("logo", 0, False, True), material("orb", 1, True, True),
                 material("sun", 2, False, False)]
    textures = [{"source": 0, "sampler": 0}, {"source": 1, "sampler": 1}, {"source": 2, "sampler": 0}]
    samplers = [{"magFilter": 9729, "minFilter": 9729, "wrapS": 33071, "wrapT": 33071},   # smooth
                {"magFilter": 9728, "minFilter": 9728, "wrapS": 33071, "wrapT": 33071}]   # pixel art
    images = [{"uri": "COMMON1.png", "name": "COMMON1"}, {"uri": "COMMON2.png", "name": "COMMON2"},
              {"uri": "COMMON3.png", "name": "COMMON3"}]

    def mesh(name, prim, mat):
        prim["material"] = mat
        meshes.append({"name": name, "primitives": [prim]})
        return len(meshes) - 1

    def node(name, **kw):
        nodes.append({"name": name, **kw})
        return len(nodes) - 1

    # Logo: identity node, transform baked into the vertices
    lw = LOGO_H * logo_aspect
    logo_mesh = mesh("name", quad(buf, -lw / 2, LOGO_Y - LOGO_H / 2, lw / 2, LOGO_Y + LOGO_H / 2,
                                  (256 - 62 * logo_aspect) / 512, 0.0, 1 - (256 - 62 * logo_aspect) / 512, 1.0), 0)
    sun = node("sun", mesh=mesh("sun", sphere(buf, SUN_R), 2), translation=[0.0, CENTER_Y, 0.0])
    orbs = []
    for k, eid in enumerate(ELEMENTS):
        h = TOKEN_HALF
        m = mesh(f"orb_{eid}", quad(buf, -h, -h, h, h, k / 4, 0.0, (k + 1) / 4, 1.0), 1)
        orbs.append(node(f"orb_{eid}", mesh=m, translation=list(orbit_pos(k, 0))))
    world = node("world", children=[sun] + orbs)
    name = node("name", mesh=logo_mesh)
    common = node("COMMON", children=[world, name])

    # Animation: the tokens' translations, one loop, linear keys (the first and last match)
    n = int(LOOP_SECONDS * KEYS_PER_SECOND)
    times = [i / KEYS_PER_SECOND for i in range(n + 1)]
    t_acc = buf.add("f", times, "SCALAR", 5126)
    buf.accessors[t_acc]["min"], buf.accessors[t_acc]["max"] = [0.0], [LOOP_SECONDS]
    samplers_a, channels = [], []
    for k, o in enumerate(orbs):
        out = buf.add("3f", [orbit_pos(k, t) for t in times], "VEC3", 5126)
        samplers_a.append({"input": t_acc, "output": out, "interpolation": "LINEAR"})
        channels.append({"sampler": len(samplers_a) - 1, "target": {"node": o, "path": "translation"}})

    gltf = {
        "asset": {"version": "2.0", "generator": "Aetherium tools/gen_banner.py"},
        "scene": 0, "scenes": [{"nodes": [common]}],
        "nodes": nodes, "meshes": meshes, "materials": materials,
        "textures": textures, "samplers": samplers, "images": images,
        "animations": [{"name": "orbit", "samplers": samplers_a, "channels": channels}],
        "buffers": [{"uri": "scene.bin", "byteLength": len(buf.data)}],
        "bufferViews": buf.views, "accessors": buf.accessors,
    }
    return gltf, bytes(buf.data)


# --- Conversion, patches and checks ---------------------------------------------------------
def convert(gltf_path):
    sys.path.insert(0, PYCGFX)
    import gltflib
    import main as pycgfx
    from cgfx.canm import CANMBoneTransform, PrimitiveType
    from cgfx.mtob import ColorFloat, FragmentLightingFlags
    from cgfx.primitives import VertexAttributeUsage
    from cgfx.sobj import BillboardMode

    gltf = gltflib.GLTF.load(gltf_path, load_file_resources=True)
    cgfx = pycgfx.convert_gltf(gltf)
    problems = []

    models = list(cgfx.data.models)
    if models != ["COMMON"]:
        problems.append(f"models {models}, expected COMMON")
    model = cgfx.data.models["COMMON"]
    bones = model.skeleton.bones
    bones["name"].billboard_mode = BillboardMode.YAxial

    mesh_nodes = ["name", "sun"] + [f"orb_{e}" for e in ELEMENTS]
    for mesh in model.meshes.data.contents:
        node = next((n for n in mesh_nodes if mesh.name == n or mesh.name.startswith(n + "_")), None)
        if node is None:
            problems.append(f"mesh {mesh.name}: no node")
        else:
            mesh.mesh_node_name = node

    for shape in model.shapes.data.contents:
        for ps in shape.primitive_sets.data.contents:
            if ps.skinning_mode != 0:
                problems.append(f"{shape.name}: skinning mode {ps.skinning_mode}")
        for attr in shape.vertex_attributes.data.contents:
            streams = getattr(attr, "vertex_streams", None)
            for usage in ([attr] + list(streams.data.contents if streams is not None else [])):
                if usage.usage in (VertexAttributeUsage.BoneIndex, VertexAttributeUsage.BoneWeight):
                    problems.append(f"{shape.name}: bone index/weight stream")

    for mat_name in model.materials:
        m = model.materials[mat_name]
        # no specular: bypass the specular stage and drop its lookup table
        m.material_color.constant[0] = ColorFloat(0, 0, 0, 1)
        m.fragment_shader.texture_combiners[2].src_rgb = 0xFFF
        m.fragment_shader.texture_combiners[2].combine_rgb = 0
        m.fragment_shader.fragment_lighting.flags = FragmentLightingFlags(0)
        m.fragment_shader.fragment_lighting_table.distribution_0_sampler = None
        if mat_name in ("logo", "orb"):  # unlit: bypass the diffuse stage too
            m.fragment_shader.texture_combiners[1].src_rgb = 0xFFF
            m.fragment_shader.texture_combiners[1].combine_rgb = 0

    anims = list(cgfx.data.skeletal_animations)
    if anims != ["COMMON"]:
        problems.append(f"skeletal animations {anims}, expected COMMON")
    anim = cgfx.data.skeletal_animations["COMMON"]
    members = list(anim.member_animations_data)
    if sorted(members) != sorted(f"orb_{e}" for e in ELEMENTS):
        problems.append(f"animation members {members}")
    for name in members:
        mem = anim.member_animations_data[name]
        if not isinstance(mem, CANMBoneTransform) or mem.primitive_type != PrimitiveType.Transform:
            problems.append(f"{name}: not an ordinary Transform (5) member")

    data = pycgfx.write(cgfx)
    if len(data) >= MAX_CGFX:
        problems.append(f"CGFX is {len(data)} bytes (limit {MAX_CGFX})")
    if problems:
        raise SystemExit("banner not written:\n  " + "\n  ".join(problems))
    return data, [n for n in bones]


# --- Preview --------------------------------------------------------------------------------
def project(p, w, h):
    d = CAM_POS[2] - p[2]
    ty = math.tan(CAM_YFOV / 2)
    x = p[0] / (d * ty * CAM_ASPECT)
    y = (p[1] - CAM_POS[1]) / (d * ty)
    return w / 2 + x * w / 2, h / 2 - y * h / 2, (CAM_POS[2]) / d


def render_preview(tex_logo, tex_orbs, logo_aspect, path, w=400, h=240, frames=40):
    """The scene from the HOME Menu camera, front view, over a plain backdrop. The faint frame
    is the area bannertool's flat banners fill (26 x 13 units), a guide to the safe area."""
    out = []
    lw = LOGO_H * logo_aspect
    logo_px = tex_logo.crop(((256 - round(62 * logo_aspect)) // 2, 0, (256 + round(62 * logo_aspect)) // 2, 64))
    for f in range(frames):
        t = LOOP_SECONDS * f / frames
        im = Image.new("RGBA", (w, h), (238, 238, 242, 255))
        d = ImageDraw.Draw(im)
        a, b = project((-13, 7.5, 0), w, h)[:2], project((13, -5.5, 0), w, h)[:2]
        d.rectangle((a[0], a[1], b[0], b[1]), outline=(205, 205, 215, 255))
        items = [(0.0, "sun", (0.0, CENTER_Y, 0.0))]
        items += [(orbit_pos(k, t)[2], k, orbit_pos(k, t)) for k in range(len(ELEMENTS))]
        for _, what, p in sorted(items, key=lambda i: i[0]):
            x, y, s = project(p, w, h)
            if what == "sun":
                r = SUN_R * s * h / (2 * CAM_POS[2] * math.tan(CAM_YFOV / 2))
                for i in range(int(r), 0, -1):  # lit from the upper left
                    c = 1 - i / r
                    d.ellipse((x - i - (r - i) * 0.3, y - i - (r - i) * 0.3, x + i - (r - i) * 0.3,
                               y + i - (r - i) * 0.3), fill=(255, round(170 + 60 * c), round(70 + 90 * c), 255))
            else:
                size = round(2 * TOKEN_HALF * s * h / (2 * CAM_POS[2] * math.tan(CAM_YFOV / 2)))
                spr = tex_orbs.crop((what * 32, 0, what * 32 + 32, 32)).resize((size, size), Image.NEAREST)
                im.alpha_composite(spr, (round(x - size / 2), round(y - size / 2)))
        x, y, s = project((0, LOGO_Y, 0), w, h)
        sh = round(LOGO_H * s * h / (2 * CAM_POS[2] * math.tan(CAM_YFOV / 2)))
        lg = logo_px.resize((round(sh * logo_aspect), sh), Image.LANCZOS)
        im.alpha_composite(lg, (round(x - lg.width / 2), round(y - sh / 2)))
        out.append(im.convert("P", palette=Image.ADAPTIVE))
    out[0].save(path, save_all=True, append_images=out[1:], duration=round(1000 * LOOP_SECONDS / frames), loop=0)


def main():
    os.makedirs(WORK, exist_ok=True)
    tex_logo, tex_orbs, tex_sun, logo_aspect = make_textures()
    for name, im in (("COMMON1", tex_logo), ("COMMON2", tex_orbs), ("COMMON3", tex_sun)):
        im.save(os.path.join(WORK, f"{name}.png"))
    gltf, bin_data = build_scene(logo_aspect)
    open(os.path.join(WORK, "scene.bin"), "wb").write(bin_data)
    gltf_path = os.path.join(WORK, "scene.gltf")
    with open(gltf_path, "w") as f:
        json.dump(gltf, f, indent=1)
    data, bones = convert(gltf_path)
    open(OUT_CGFX, "wb").write(data)
    render_preview(tex_logo, tex_orbs, logo_aspect, OUT_PREVIEW)
    print(f"cia/banner.cgfx: {len(data)} bytes; bones: {', '.join(bones)}")
    print("checked: COMMON model and animation, no skinning, Transform (5) members, mesh nodes, size")


if __name__ == "__main__":
    main()
