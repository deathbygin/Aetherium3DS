"""Element data pipeline: validates data/*.csv and generates C tables + the icon sprite-sheet list.

Inputs:   data/categories.csv, data/traits.csv, data/elements.csv, data/recipes.csv,
          data/visitors.csv, data/requests.csv, data/costs.csv
Outputs:  source/elements_ids.h   (enums: element + category ids, visitor counts)
          source/elements_data.c  (element, category and recipe tables)
          source/visitors_data.c  (visitors, their requests and storylines)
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

# Aether economy (see ECONOMY.md). An element's cost is COST_X Aether per base element its
# cheapest recipe tree uses up, unless data/costs.csv sets it by hand.
COST_X = 2
MAX_COST = 9999        # fits the cost label on a palette slot
MAX_TRAITS = 32        # types are bits of a uint32_t
MAX_TRAIT_NAME = 9     # fits a chip in the weaving screen's type picker
MAX_TRAIT_MISSING = 40  # "Close, but <missing>." must fit a speech bubble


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
    traits = read_csv("traits.csv", ["id", "name", "missing"], probs)
    elems = read_csv("elements.csv", ["id", "name", "category", "base", "description", "traits"], probs)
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

    trait_ids = {}
    for t in traits:
        w = t["_where"]
        if not ID_RE.match(t["id"]) or t["id"] in trait_ids:
            probs.error(f"{w}: bad or duplicate type '{t['id']}'")
        if not t["name"] or len(t["name"]) > MAX_TRAIT_NAME:
            probs.error(f"{w}: type name must be 1-{MAX_TRAIT_NAME} characters")
        if not t["missing"] or len(t["missing"]) > MAX_TRAIT_MISSING:
            probs.error(f"{w}: 'missing' must be 1-{MAX_TRAIT_MISSING} characters")
        trait_ids[t["id"]] = len(trait_ids)
    if len(traits) > MAX_TRAITS:
        probs.error(f"traits.csv: at most {MAX_TRAITS} types (got {len(traits)})")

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
        e["_traits"] = 0
        tl = e["traits"].split()
        if len(tl) != len(set(tl)):
            probs.error(f"{w}: '{e['id']}' lists a type twice")
        for t in tl:
            if t not in trait_ids:
                probs.error(f"{w}: unknown type '{t}'")
            else:
                e["_traits"] |= 1 << trait_ids[t]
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

    return cats, cat_ids, traits, trait_ids, elems, elem_ids, pairs


def load_costs(elems, elem_ids, probs):
    """data/costs.csv: costs set by hand, {id: Aether}."""
    fixed = {}
    for r in read_csv("costs.csv", ["id", "cost", "why"], probs):
        w = r["_where"]
        if r["id"] not in elem_ids:
            probs.error(f"{w}: unknown element '{r['id']}'")
            continue
        if elems[elem_ids[r["id"]]]["base"] == "1":
            probs.error(f"{w}: base element '{r['id']}' is always free")
        if r["id"] in fixed:
            probs.error(f"{w}: '{r['id']}' already has a cost")
        if not r["cost"].isdigit() or not 1 <= int(r["cost"]) <= MAX_COST:
            probs.error(f"{w}: cost must be a whole number 1-{MAX_COST}")
            continue
        if not r["why"]:
            probs.error(f"{w}: say why '{r['id']}' has a cost set by hand")
        fixed[r["id"]] = int(r["cost"])
    return fixed


def compute_costs(elems, recipes, fixed):
    """Every element's cost in Aether and what discovering it pays, from the recipes.

    recipes: (a, b, result) id triples. Returns (cost, payback, via): base elements cost 0;
    payback is the higher of the element's cost and its cheapest ingredients' (so buying
    them to discover it never loses); via is that cheapest pair."""
    base = {e["id"] for e in elems if e["base"] == "1"}
    units = {e: 1 for e in base}                       # base elements used up
    units.update({e: c / COST_X for e, c in fixed.items()})
    via = {}
    changed = True
    while changed:
        changed = False
        for a, b, c in recipes:
            if c in base or a not in units or b not in units:
                continue
            u = units[a] + units[b]
            if c in fixed:  # the cost stays as set; only remember its cheapest ingredients
                if c not in via or u < units[via[c][0]] + units[via[c][1]]:
                    via[c] = (a, b)
                    changed = True
            elif c not in units or u < units[c]:
                units[c] = u
                via[c] = (a, b)
                changed = True
    cost = {e: 0 if e in base else round(units[e] * COST_X) for e in units}
    payback = {e: 0 if e in base else max(cost[e], cost[via[e][0]] + cost[via[e][1]]) for e in units}
    return cost, payback, via


MIN_REQUESTS = 6       # standalone requests per visitor, so no visitor gets repetitive
MAX_SPEECH = 90        # a request or thank-you line (it must also wrap to two bubble lines:
                       # tests/test_visitors.c checks that with the pixel font's widths)
ANSWER_CAT = 0x8000    # answer: any element in category (low bits)
ANSWER_WOVEN = 0xFFFE  # answer: any woven element
ANSWER_TRAITS = 0x4000  # answer: any element with every type in g_request_traits[low bits]


def load_visitors(cat_ids, trait_ids, elems, elem_ids, probs):
    """data/visitors.csv and data/requests.csv: who visits, and what they ask for."""
    visitors = read_csv("visitors.csv", ["id", "name", "job", "scarf"], probs)
    requests = read_csv("requests.csv", ["id", "visitor", "chain", "step", "text", "answers", "best", "thanks"],
                        probs)
    trait_sets = []  # the type masks "#a+#b" answers ask for (shared)
    vis_ids = {}
    for v in visitors:
        w = v["_where"]
        if not ID_RE.match(v["id"]):
            probs.error(f"{w}: bad visitor id '{v['id']}'")
        if v["id"] in vis_ids:
            probs.error(f"{w}: duplicate visitor '{v['id']}'")
        if not v["name"] or len(v["name"]) > MAX_NAME:
            probs.error(f"{w}: visitor name must be 1-{MAX_NAME} characters")
        if v["job"] and v["job"] not in elem_ids:
            probs.error(f"{w}: unknown job element '{v['job']}'")
        if not COLOR_RE.match(v["scarf"]):
            probs.error(f"{w}: scarf must be #RRGGBB (got '{v['scarf']}')")
        vis_ids[v["id"]] = len(vis_ids)
    if not any(not v["job"] for v in visitors):
        probs.error("visitors.csv: needs a visitor with no job (it visits before any job is discovered)")

    req_ids = set()
    chains = {}  # id -> {"visitor", "steps": {step: request}}
    standalone = {v["id"]: 0 for v in visitors}
    for r in requests:
        w = r["_where"]
        if not ID_RE.match(r["id"]) or r["id"] in req_ids:
            probs.error(f"{w}: bad or duplicate request id '{r['id']}'")
        req_ids.add(r["id"])
        if r["visitor"] not in vis_ids:
            probs.error(f"{w}: unknown visitor '{r['visitor']}'")
            continue
        for col in ("text", "thanks"):
            if len(r[col]) > MAX_SPEECH or "|" in r[col]:
                probs.error(f"{w}: {col} longer than {MAX_SPEECH} characters (or has '|')")
        if not r["text"]:
            probs.error(f"{w}: request has no text")
        answers = r["answers"].split()
        r["_answers"] = []
        if not answers:
            probs.error(f"{w}: request has no answers")
        for a in answers:
            if a == "@woven":
                r["_answers"].append(ANSWER_WOVEN)
            elif a.startswith("#"):
                mask = 0
                for part in a.split("+"):
                    if not part.startswith("#") or part[1:] not in trait_ids:
                        probs.error(f"{w}: unknown type '{part}' in '{a}'")
                        mask = 0
                        break
                    mask |= 1 << trait_ids[part[1:]]
                if mask:
                    if mask not in trait_sets:
                        trait_sets.append(mask)
                    r["_answers"].append(ANSWER_TRAITS | trait_sets.index(mask))
                    r.setdefault("_masks", []).append(mask)
            elif a.startswith("@"):
                if a[1:] not in cat_ids:
                    probs.error(f"{w}: unknown category '{a}'")
                else:
                    r["_answers"].append(ANSWER_CAT | cat_ids[a[1:]])
            elif a not in elem_ids:
                probs.error(f"{w}: unknown answer '{a}'")
            else:
                r["_answers"].append(elem_ids[a])
        if len(set(answers)) != len(answers):
            probs.error(f"{w}: an answer is listed twice")
        if r["best"] and r["best"] not in elem_ids:
            probs.error(f"{w}: unknown best answer '{r['best']}'")
        elif r["best"] and r["best"] not in answers and not any(a.startswith("@") for a in answers):
            bt = elems[elem_ids[r["best"]]]["_traits"]
            if not any(bt & m == m for m in r.get("_masks", [])):
                probs.error(f"{w}: best answer '{r['best']}' is not one of the answers")
        if bool(r["chain"]) != bool(r["step"]):
            probs.error(f"{w}: give both chain and step, or neither")
        elif r["chain"]:
            if not ID_RE.match(r["chain"]) or not r["step"].isdigit():
                probs.error(f"{w}: bad chain '{r['chain']}' or step '{r['step']}'")
                continue
            ch = chains.setdefault(r["chain"], {"visitor": r["visitor"], "steps": {}, "_where": w})
            if ch["visitor"] != r["visitor"]:
                probs.error(f"{w}: chain '{r['chain']}' belongs to {ch['visitor']}")
            if int(r["step"]) in ch["steps"]:
                probs.error(f"{w}: chain '{r['chain']}' has step {r['step']} twice")
            ch["steps"][int(r["step"])] = r
        else:
            standalone[r["visitor"]] += 1
    for vid, n in standalone.items():
        if n < MIN_REQUESTS:
            probs.error(f"visitors.csv: {vid} has {n} standalone requests (at least {MIN_REQUESTS})")
    for cid, ch in chains.items():
        if sorted(ch["steps"]) != list(range(1, len(ch["steps"]) + 1)) or len(ch["steps"]) < 2:
            probs.error(f"{ch['_where']}: chain '{cid}' needs steps 1, 2, ... (at least 2)")
    return visitors, vis_ids, requests, chains, trait_sets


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


def generate(cats, cat_ids, traits, elems, elem_ids, pairs, terminal, vis, costs):
    # --- ids header -----------------------------------------------------------
    h = [HEADER, "#pragma once\n\n", "enum {\n"]
    for e in elems:
        h.append(f"    EL_{c_ident(e['id'])} = {elem_ids[e['id']]},\n")
    h.append(f"    ELEMENT_COUNT = {len(elems)}\n}};\n\n")
    h.append("enum {\n")
    for c in cats:
        h.append(f"    CAT_{c_ident(c['id'])} = {cat_ids[c['id']]},\n")
    h.append(f"    CATEGORY_COUNT = {len(cats)}\n}};\n\n")
    h.append("enum {\n")
    for i, t in enumerate(traits):
        h.append(f"    TRAIT_{c_ident(t['id'])} = {i},\n")
    h.append(f"    TRAIT_COUNT = {len(traits)}\n}};\n\n")
    h.append(f"#define RECIPE_COUNT {len(pairs)}\n")
    h.append(f"#define BASE_ELEMENT_COUNT {sum(1 for e in elems if e['base'] == '1')}\n")

    # --- data -----------------------------------------------------------------
    c = [HEADER, '#include "elements.h"\n\n']
    c.append("const CategoryInfo g_categories[CATEGORY_COUNT] = {\n")
    for cat in cats:
        col = cat["color"].lstrip("#")
        c.append(f"    {{ {c_str(cat['id'])}, {c_str(cat['name'])}, 0x{col.upper()} }},\n")
    c.append("};\n\n")
    c.append("const TraitInfo g_traits[TRAIT_COUNT] = {\n")
    for t in traits:
        c.append(f"    {{ {c_str(t['id'])}, {c_str(t['name'])}, {c_str(t['missing'])} }},\n")
    c.append("};\n\n")
    c.append("const ElementInfo g_elements[ELEMENT_COUNT] = {\n")
    for e in elems:
        flags = []
        if e["base"] == "1":
            flags.append("ELEMENT_BASE")
        if e["id"] in terminal:
            flags.append("ELEMENT_TERMINAL")
        c.append(f"    {{ {c_str(e['id'])}, {c_str(e['name'])}, {c_str(e['description'])}, "
                 f"CAT_{c_ident(e['category'])}, {' | '.join(flags) or '0'}, "
                 f"{costs[0][e['id']]}, {costs[1][e['id']]}, 0x{e['_traits']:08X}u }},\n")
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

    # --- visitors -------------------------------------------------------------
    visitors, vis_ids, requests, chains, trait_sets = vis
    chain_order = list(chains)
    # Requests: standalone ones in file order, then each chain's steps in order.
    ordered = [r for r in requests if not r["chain"]]
    chain_first = {}
    for cid in chain_order:
        chain_first[cid] = len(ordered)
        ordered += [chains[cid]["steps"][s] for s in sorted(chains[cid]["steps"])]
    h.append(f"\n#define VISITOR_COUNT {len(visitors)}\n")
    h.append(f"#define REQUEST_COUNT {len(ordered)}\n")
    h.append(f"#define CHAIN_COUNT {len(chains)}\n")
    v = [HEADER, '#include "visitors.h"\n\n']
    v.append("const VisitorInfo g_visitors[VISITOR_COUNT] = {\n")
    for vi in visitors:
        job = f"EL_{c_ident(vi['job'])}" if vi["job"] else "ELEMENT_NONE"
        v.append(f"    {{ {c_str(vi['id'])}, {c_str(vi['name'])}, {job}, 0x{vi['scarf'].lstrip('#').upper()} }},\n")
    v.append("};\n\n")
    answers = []
    rows = []
    for r in ordered:
        first = len(answers)
        answers += r["_answers"]
        best = f"EL_{c_ident(r['best'])}" if r["best"] else "ELEMENT_NONE"
        chain = chain_order.index(r["chain"]) if r["chain"] else -1
        step = int(r["step"]) if r["chain"] else 0
        thanks = c_str(r["thanks"]) if r["thanks"] else "NULL"
        rows.append(f"    {{ {c_str(r['id'])}, {vis_ids[r['visitor']]}, {chain}, {step}, {c_str(r['text'])}, "
                    f"{thanks}, {best}, {first}, {len(r['_answers'])} }},\n")
    v.append(f"const uint16_t g_request_answers[{len(answers)}] = {{\n")
    for i in range(0, len(answers), 12):
        v.append("    " + ", ".join(f"0x{a:04X}" for a in answers[i:i + 12]) + ",\n")
    v.append("};\n\n")
    v.append(f"const uint32_t g_request_traits[{max(1, len(trait_sets))}] = {{\n")
    v.append("    " + ", ".join(f"0x{m:08X}u" for m in trait_sets or [0]) + ",\n")
    v.append("};\n\n")
    v.append("const RequestInfo g_requests[REQUEST_COUNT] = {\n")
    v += rows
    v.append("};\n\n")
    v.append("const ChainInfo g_chains[CHAIN_COUNT] = {\n")
    for cid in chain_order:
        v.append(f"    {{ {c_str(cid)}, {vis_ids[chains[cid]['visitor']]}, {len(chains[cid]['steps'])}, "
                 f"{chain_first[cid]} }},\n")
    v.append("};\n")

    changed = []
    for rel, text in (("source/elements_ids.h", "".join(h)),
                      ("source/elements_data.c", "".join(c)),
                      ("source/visitors_data.c", "".join(v)),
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
    cats, cat_ids, traits, trait_ids, elems, elem_ids, pairs = load(probs)
    vis = load_visitors(cat_ids, trait_ids, elems, elem_ids, probs)
    fixed = load_costs(elems, elem_ids, probs)
    terminal = set()
    costs = None
    if not probs.errors:
        terminal = check_tree(elems, elem_ids, pairs, probs)
    if not probs.errors:
        costs = compute_costs(elems, [(r["a"], r["b"], r["result"]) for r in pairs.values()], fixed)
        for e, c in costs[1].items():
            if c > MAX_COST:
                probs.error(f"'{e}' would pay {c} Aether to discover (max {MAX_COST})")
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

    summary = (f"{len(elems)} elements, {len(pairs)} recipes, {len(cats)} categories, {len(traits)} types, "
               f"{len(vis[0])} visitors, {len(vis[2])} requests")
    if check_only:
        print("gen_elements: OK -", summary)
        return 0
    changed = generate(cats, cat_ids, traits, elems, elem_ids, pairs, terminal, vis, costs)
    print("gen_elements:", summary, "- updated:", ", ".join(changed) if changed else "nothing")
    return 0


if __name__ == "__main__":
    sys.exit(main())
