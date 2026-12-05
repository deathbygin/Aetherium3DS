"""Works out the proposed Aether economy's numbers from the element data (see ECONOMY.md).

Costs and discovery payments come from tools/gen_elements.py (compute_costs), the same code
the game's element table is built with; visitor payments follow from them.

Writes the tables into ECONOMY.md between the <!-- prices --> markers and prints a summary.
Usage: python tools/economy_table.py
"""
import csv
import os
import statistics
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from gen_elements import compute_costs  # noqa: E402

# the proposal's knobs (also in ECONOMY.md)
PAY_RIGHT_X, PAY_RIGHT_MIN = 2, 5   # a right answer pays 2 x its cost
PAY_BEST_X, PAY_BEST_MIN = 5, 10     # the favourite pays 5 x its cost


def load():
    rd = lambda f: list(csv.DictReader(open(os.path.join(ROOT, "data", f), encoding="utf-8")))  # noqa: E731
    fixed = {r["id"]: int(r["cost"]) for r in rd("costs.csv")}
    return rd("elements.csv"), rd("recipes.csv"), rd("requests.csv"), rd("categories.csv"), fixed


def steps(e, via, seen=None):
    """Combines needed to make e from the base elements (shared parts counted once)."""
    seen = set() if seen is None else seen
    if e not in via or e in seen:
        return 0
    seen.add(e)
    a, b = via[e]
    return 1 + steps(a, via, seen) + steps(b, via, seen)


def pay(p, x, lo):
    return max(lo, round(p * x))


def main():
    elements, recipes, requests, cats, fixed = load()
    elems = elements
    triples = [(r["a"], r["b"], r["result"]) for r in recipes]
    price, payback, via = compute_costs(elements, triples, fixed)
    raw, _, _ = compute_costs(elements, triples, {})
    print("Set by hand (from the recipes -> set):")
    for e, c in fixed.items():
        print(f"  {e:10s} {raw[e]:4d} -> {c}")
    names = {e["id"]: e["name"] for e in elements}
    derived = [e for e in elements if e["base"] != "1"]
    vals = sorted(price[e["id"]] for e in derived)
    st = sorted(steps(e["id"], via) for e in derived)
    disc_total = sum(payback[e["id"]] for e in derived)

    q = lambda v, f: v[int(len(v) * f)]  # noqa: E731
    lines = []
    lines.append("| | Median | 75th % | 90th % | Most |")
    lines.append("|---|---|---|---|---|")
    lines.append(f"| Cost | {statistics.median(vals):g} | {q(vals, .75)} | {q(vals, .9)} | {vals[-1]} |")
    lines.append(f"| Combines to make it from scratch | {statistics.median(st):g} | {q(st, .75)} | {q(st, .9)} | {st[-1]} |")
    lines.append("")
    lines.append(f"All 496 discoveries together pay **{disc_total:,} Aether**.")
    lines.append("")

    # visitor examples
    lines.append("Sample visitor requests (pay for a right answer / the favourite):")
    lines.append("")
    lines.append("| Request | Cheapest right answer | The favourite |")
    lines.append("|---|---|---|")
    for rid in ("wanderer_cold", "farmer_dry", "sailor_dark", "baker_sweet", "astronaut_ride", "knight_castle"):
        r = next(x for x in requests if x["id"] == rid)
        ans = []
        for a in r["answers"].split():
            if a.startswith("#"):  # by type: every element with all of them
                want = {t[1:] for t in a.split("+")}
                ans += [e["id"] for e in elems if want <= set(e["traits"].split()) and e["id"] in price]
            elif a in price:
                ans.append(a)
        cheap = min(ans, key=lambda a: price[a])
        best = r["best"]
        lines.append(f"| {r['text']} | {names[cheap]} (cost {price[cheap]}): pays "
                     f"{pay(price[cheap], PAY_RIGHT_X, PAY_RIGHT_MIN)} "
                     f"| {names[best]} (cost {price[best]}): pays {pay(price[best], PAY_BEST_X, PAY_BEST_MIN)} |")
    lines.append("")

    # the full table, by category
    lines.append("Every element's cost, by category:")
    lines.append("")
    by_cat = {}
    for e in derived:
        by_cat.setdefault(e["category"], []).append(e)
    for c in cats:
        es = sorted(by_cat.get(c["id"], []), key=lambda e: (price[e["id"]], e["name"]))
        if not es:
            continue
        body = ", ".join(f"{e['name']} {price[e['id']]}" for e in es)
        lines.append(f"- **{c['name']}** ({len(es)}): {body}")
    lines.append("")
    lines.append("Most expensive, and the recipe that sets the cost:")
    lines.append("")
    for e in sorted(derived, key=lambda e: -price[e["id"]])[:5]:
        a, b = via[e["id"]]
        lines.append(f"- {e['name']} {price[e['id']]}: made from {names[a]} ({price[a]}) and {names[b]} ({price[b]})")

    path = os.path.join(ROOT, "ECONOMY.md")
    doc = open(path, encoding="utf-8").read()
    start, end = "<!-- prices -->", "<!-- /prices -->"
    i, j = doc.index(start) + len(start), doc.index(end)
    open(path, "w", encoding="utf-8").write(doc[:i] + "\n" + "\n".join(lines) + "\n" + doc[j:])
    print("\n".join(lines))


if __name__ == "__main__":
    main()
