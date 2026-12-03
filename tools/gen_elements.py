"""Element data pipeline: validates data/*.csv and generates C tables + the icon sprite-sheet list.

Inputs:   data/categories.csv, data/elements.csv, data/recipes.csv
Outputs:  source/elements_ids.h   (enums: element + category ids)
          source/elements_data.c  (element, category and recipe tables)
          gfx/element_icons.t3s        (icon list; icon index == element id)

Icons come from gfx/icons/<id>.png (final, hand-made) or, failing that,
gfx/icons_gen/<id>.png (generated drafts, see tools/gen_icons.py).

Usage: python tools/gen_elements.py [--check] [--data DIR]
  --check     validate only, write nothing
  --data DIR  validate the CSVs in DIR instead of data/ (implies --check)
Uses only the standard library so `make` can run it with MSYS2's python.
Exit code 1 on any validation error.
"""
import csv
import os
import re
import sys
from collections import deque

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "data")

ID_RE = re.compile(r"^[a-z][a-z0-9_]*$")
COLOR_RE = re.compile(r"^#[0-9A-Fa-f]{6}$")
MAX_NAME = 14          # fits the tray label and the top-screen title
MAX_DESC = 64          # two lines in the discovery panel
MAX_ELEMENTS = 1024    # element ids are uint16_t; keep well clear of ELEMENT_NONE


class Problems:
    def __init__(self):
        self.errors, self.warnings = [], []

    def error(self, msg):
        self.errors.append(msg)

    def warn(self, msg):
        self.warnings.append(msg)


def read_csv(name, columns, probs):
    path = os.path.join(DATA, name)
    with open(path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        if reader.fieldnames != columns:
            probs.error(f"{name}: header must be {','.join(columns)} (got {reader.fieldnames})")
            return []
        rows = []
        for lineno, row in enumerate(reader, start=2):
            if not any((v or "").strip() for v in row.values()):
                continue
            row = {k: (v or "").strip() for k, v in row.items()}
            row["_where"] = f"{name}:{lineno}"
            rows.append(row)
        return rows


def load(probs):
    cats = read_csv("categories.csv", ["id", "name", "color"], probs)
    elems = read_csv("elements.csv", ["id", "name", "category", "base", "description"], probs)
    recipes = read_csv("recipes.csv", ["a", "b", "result"], probs)

    cat_ids = {}
    for c in cats:
        w = c["_where"]
        if not ID_RE.match(c["id"]):
            probs.error(f"{w}: bad category id '{c['id']}'")
        if c["id"] in cat_ids:
            probs.error(f"{w}: duplicate category '{c['id']}'")
        if not COLOR_RE.match(c["color"]):
            probs.error(f"{w}: colour must be #RRGGBB (got '{c['color']}')")
        cat_ids[c["id"]] = len(cat_ids)

    elem_ids = {}
    names = {}
    for e in elems:
        w = e["_where"]
        if not ID_RE.match(e["id"]):
            probs.error(f"{w}: bad element id '{e['id']}' (lowercase snake_case)")
        if e["id"] in elem_ids:
            probs.error(f"{w}: duplicate element id '{e['id']}'")
        if not e["name"]:
            probs.error(f"{w}: '{e['id']}' has no name")
        elif len(e["name"]) > MAX_NAME:
            probs.error(f"{w}: name '{e['name']}' longer than {MAX_NAME} characters")
        if e["name"].lower() in names:
            probs.error(f"{w}: name '{e['name']}' already used by '{names[e['name'].lower()]}'")
        names[e["name"].lower()] = e["id"]
        if e["category"] not in cat_ids:
            probs.error(f"{w}: unknown category '{e['category']}'")
        if e["base"] not in ("0", "1"):
            probs.error(f"{w}: base must be 0 or 1")
        if not e["description"]:
            probs.error(f"{w}: '{e['id']}' has no description")
        elif len(e["description"]) > MAX_DESC:
            probs.error(f"{w}: description of '{e['id']}' is {len(e['description'])} chars (max {MAX_DESC})")
        elem_ids[e["id"]] = len(elem_ids)

    if len(elems) > MAX_ELEMENTS:
        probs.error(f"too many elements ({len(elems)} > {MAX_ELEMENTS})")
    if not any(e["base"] == "1" for e in elems):
        probs.error("elements.csv: no base elements")

    pairs = {}
    for r in recipes:
        w = r["_where"]
        ok = True
        for col in ("a", "b", "result"):
            if r[col] not in elem_ids:
                probs.error(f"{w}: unknown element '{r[col]}' in column {col}")
                ok = False
        if not ok:
            continue
        if r["result"] in (r["a"], r["b"]):
            probs.error(f"{w}: {r['a']} + {r['b']} gives one of its own ingredients")
        key = tuple(sorted((elem_ids[r["a"]], elem_ids[r["b"]])))
        if key in pairs:
            prev = pairs[key]
            probs.error(f"{w}: {r['a']} + {r['b']} already defined at {prev['_where']} "
                        f"(-> {prev['result']})")
            continue
        pairs[key] = r
        if elems[elem_ids[r["result"]]]["base"] == "1":
            probs.error(f"{w}: base element '{r['result']}' must not be a recipe result")

    return cats, cat_ids, elems, elem_ids, pairs


def check_tree(elems, elem_ids, pairs, probs):
    """Reachability from the base elements, recipe coverage, dead ends."""
    known = {e["id"] for e in elems if e["base"] == "1"}
    by_ingredient = {}
    for r in pairs.values():
        by_ingredient.setdefault(r["a"], []).append(r)
        by_ingredient.setdefault(r["b"], []).append(r)
    queue = deque(known)
    while queue:
        cur = queue.popleft()
        for r in by_ingredient.get(cur, []):
            if r["a"] in known and r["b"] in known and r["result"] not in known:
                known.add(r["result"])
                queue.append(r["result"])

    results = {r["result"] for r in pairs.values()}
    for e in elems:
        if e["base"] == "1":
            continue
        if e["id"] not in results:
            probs.error(f"{e['_where']}: '{e['id']}' has no recipe")
        elif e["id"] not in known:
            probs.error(f"{e['_where']}: '{e['id']}' cannot be reached from the base elements")

    terminal = {e["id"] for e in elems if e["id"] not in by_ingredient}
    return terminal


def icon_path(eid):
    for sub in ("icons", "icons_gen"):
        rel = f"{sub}/{eid}.png"
        if os.path.exists(os.path.join(ROOT, "gfx", rel)):
            return rel
    return None


def c_str(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def c_ident(s):
    return s.upper()


def write_if_changed(path, text):
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            if f.read() == text:
                os.utime(path)  # mark up to date for make, without changing content
                return False
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    return True


HEADER = "// GENERATED by tools/gen_elements.py from data/*.csv -- do not edit.\n"


def generate(cats, cat_ids, elems, elem_ids, pairs, terminal):
    # --- ids header -----------------------------------------------------------
    h = [HEADER, "#pragma once\n\n", "enum {\n"]
    for e in elems:
        h.append(f"    EL_{c_ident(e['id'])} = {elem_ids[e['id']]},\n")
    h.append(f"    ELEMENT_COUNT = {len(elems)}\n}};\n\n")
    h.append("enum {\n")
    for c in cats:
        h.append(f"    CAT_{c_ident(c['id'])} = {cat_ids[c['id']]},\n")
    h.append(f"    CATEGORY_COUNT = {len(cats)}\n}};\n\n")
    h.append(f"#define RECIPE_COUNT {len(pairs)}\n")
    h.append(f"#define BASE_ELEMENT_COUNT {sum(1 for e in elems if e['base'] == '1')}\n")

    # --- data -----------------------------------------------------------------
    c = [HEADER, '#include "elements.h"\n\n']
    c.append("const CategoryInfo g_categories[CATEGORY_COUNT] = {\n")
    for cat in cats:
        col = cat["color"].lstrip("#")
        c.append(f"    {{ {c_str(cat['id'])}, {c_str(cat['name'])}, 0x{col.upper()} }},\n")
    c.append("};\n\n")
    c.append("const ElementInfo g_elements[ELEMENT_COUNT] = {\n")
    for e in elems:
        flags = []
        if e["base"] == "1":
            flags.append("ELEMENT_BASE")
        if e["id"] in terminal:
            flags.append("ELEMENT_TERMINAL")
        c.append(f"    {{ {c_str(e['id'])}, {c_str(e['name'])}, {c_str(e['description'])}, "
                 f"CAT_{c_ident(e['category'])}, {' | '.join(flags) or '0'} }},\n")
    c.append("};\n\n")
    c.append("// Sorted by key = (min(a,b) << 16) | max(a,b) for binary search.\n")
    c.append("const RecipeEntry g_recipes[RECIPE_COUNT] = {\n")
    for key in sorted(pairs):
        r = pairs[key]
        packed = (key[0] << 16) | key[1]
        c.append(f"    {{ 0x{packed:08X}u, EL_{c_ident(r['result'])} }},"
                 f" // {elems[key[0]]['id']} + {elems[key[1]]['id']}\n")
    c.append("};\n")

    # --- icon sheet -----------------------------------------------------------
    t = ["--atlas -f rgba8888 -z auto\n"]
    for e in elems:
        t.append(icon_path(e["id"]) + "\n")

    changed = []
    for rel, text in (("source/elements_ids.h", "".join(h)),
                      ("source/elements_data.c", "".join(c)),
                      ("gfx/element_icons.t3s", "".join(t))):
        if write_if_changed(os.path.join(ROOT, rel), text):
            changed.append(rel)
    return changed


def main():
    global DATA
    args = sys.argv[1:]
    check_only = "--check" in args
    if "--data" in args:  # validate another data folder (used to test the validator)
        DATA = os.path.abspath(args[args.index("--data") + 1])
        check_only = True
    probs = Problems()
    cats, cat_ids, elems, elem_ids, pairs = load(probs)
    terminal = set()
    if not probs.errors:
        terminal = check_tree(elems, elem_ids, pairs, probs)
    if not probs.errors:
        missing = [e["id"] for e in elems if icon_path(e["id"]) is None]
        if missing:
            probs.error("no icon for: " + ", ".join(missing) +
                        "  (run: python tools/gen_icons.py)")
    if terminal:
        probs.warn(f"{len(terminal)} dead-end element(s), not used in any recipe: "
                   + ", ".join(sorted(terminal)))

    for w in probs.warnings:
        print("warning:", w)
    for e in probs.errors:
        print("error:", e)
    if probs.errors:
        print(f"gen_elements: {len(probs.errors)} error(s)")
        return 1

    summary = f"{len(elems)} elements, {len(pairs)} recipes, {len(cats)} categories"
    if check_only:
        print("gen_elements: OK -", summary)
        return 0
    changed = generate(cats, cat_ids, elems, elem_ids, pairs, terminal)
    print("gen_elements:", summary, "- updated:", ", ".join(changed) if changed else "nothing")
    return 0


if __name__ == "__main__":
    sys.exit(main())
