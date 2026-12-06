#include "save.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MAKE_DIR(p) mkdir((p), 0777)
#endif

#define HEADER     "AETHERIUM "
#define MAX_PATH_LEN 256
#define MAX_TOKEN  64

// --- CRC32 (IEEE 802.3, reflected, as used by zip/png) -------------------------
uint32_t save_crc32(const void* data, size_t len)
{
    const uint8_t* p = data;
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= p[i];
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

// --- Writing -------------------------------------------------------------------
static bool appendf(char* buf, size_t cap, size_t* n, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int w = vsnprintf(buf + *n, cap - *n, fmt, args);
    va_end(args);
    if (w < 0 || (size_t)w >= cap - *n)
        return false;
    *n += (size_t)w;
    return true;
}

size_t save_serialize(const SaveData* d, char* buf, size_t cap)
{
    size_t n = 0;
    if (!buf || cap == 0)
        return 0;
    buf[0] = '\0';
    if (!appendf(buf, cap, &n, "%s%d\n", HEADER, SAVE_VERSION))
        return 0;

    if (!appendf(buf, cap, &n, "discovered="))
        return 0;
    for (int i = 0; i < d->game.count; i++)
        if (!appendf(buf, cap, &n, "%s%s", i ? "," : "", g_elements[d->game.order[i]].id))
            return 0;

    if (!appendf(buf, cap, &n, "\nrecipes="))
        return 0;
    bool first = true;
    for (int i = 0; i < RECIPE_COUNT; i++) {
        if (!d->game.recipe_found[i])
            continue;
        if (!appendf(buf, cap, &n, "%s%s+%s", first ? "" : ",",
                     g_elements[recipe_a(i)].id, g_elements[recipe_b(i)].id))
            return 0;
        first = false;
    }

    if (!appendf(buf, cap, &n, "\n"))
        return 0;
    for (int i = 0; i < d->game.woven_count; i++) {
        const WovenDef* w = &d->game.woven[i];
        const char* cat = w->category < CATEGORY_COUNT ? g_categories[w->category].id : "-";
        if (!appendf(buf, cap, &n, "woven=%s,%s,%s,%d|%s|%s|%s|", element_key(w->a), element_key(w->b), cat,
                     (int)w->after, w->name, w->desc, w->by))
            return 0;
        bool first = true;
        for (int t = 0; t < TRAIT_COUNT; t++)
            if ((w->traits >> t) & 1) {
                if (!appendf(buf, cap, &n, first ? "%s" : " %s", g_traits[t].id))
                    return 0;
                first = false;
            }
        if (!appendf(buf, cap, &n, "\n"))
            return 0;
    }

    if (!appendf(buf, cap, &n, "workspace="))
        return 0;
    for (int i = 0; i < d->ws.count; i++) {
        const WsItem* it = &d->ws.items[i];
        if (!appendf(buf, cap, &n, "%s%s@%d,%d", i ? ";" : "", element_key(it->el), (int)it->x, (int)it->y))
            return 0;
    }

    const HintState* h = &d->hints;
    if (!appendf(buf, cap, &n, "\nhints=%d\n", h->banked))
        return 0;
    if (h->target != ELEMENT_NONE && !appendf(buf, cap, &n, "hint=%s,%d\n", g_elements[h->target].id, h->level))
        return 0;

    if (!appendf(buf, cap, &n, "tutorial=%lx\n", (unsigned long)d->tutorial.seen))
        return 0;
    if (!appendf(buf, cap, &n, "aether=%d\n", d->game.aether))
        return 0;
    const PlaceStats* ps = &d->game.places;
    if ((ps->shared || ps->scryed || ps->coins || ps->sold || ps->earned || ps->revealed || ps->energy_coins) &&
        !appendf(buf, cap, &n, "places=%d,%d,%d,%d,%d,%d,%d\n", ps->shared, ps->scryed, ps->coins, ps->sold,
                 ps->earned, ps->revealed, ps->energy_coins))
        return 0;
    if (d->market.day != MARKET_NO_DAY) {
        char m[160];
        market_format(&d->market, m, sizeof(m));
        if (!appendf(buf, cap, &n, "market=%s\n", m))
            return 0;
    }
    const BattleState* bt = &d->battle;
    if (bt->stamp != BATTLE_NO_STAMP || bt->creature != CREATURE_NONE || bt->beaten) {
        char m[160];
        battle_format(bt, m, sizeof(m));
        if (!appendf(buf, cap, &n, "battle=%s\n", m))
            return 0;
    }
    const VisitState* v = &d->visit;
    if (!appendf(buf, cap, &n, "visit=%d,%s\n", (int)v->wait, v->request >= 0 ? g_requests[v->request].id : "-"))
        return 0;
    for (int pass = 0; pass < 2; pass++) {  // helped=..., then chains=...
        bool any = false;
        int count = pass == 0 ? VISITOR_COUNT : CHAIN_COUNT;
        for (int i = 0; i < count; i++) {
            int value = pass == 0 ? v->helped[i] : v->chain_done[i];
            if (value <= 0)
                continue;
            if (!appendf(buf, cap, &n, "%s%s:%d", any ? "," : pass == 0 ? "helped=" : "chains=",
                         pass == 0 ? g_visitors[i].id : g_chains[i].id, value))
                return 0;
            any = true;
        }
        if (any && !appendf(buf, cap, &n, "\n"))
            return 0;
    }
    if (!appendf(buf, cap, &n, "settings=%d,%d,%d,%d,%d,%d\npalette=", d->settings.music_vol, d->settings.sfx_vol,
                 0, d->settings.weave_prompt ? 1 : 0, d->settings.visitors ? 1 : 0, d->settings.white_outline ? 1 : 0))
        return 0;
    for (int i = 0; i < PALETTE_SLOTS; i++) {
        ElementId e = d->palette.slot[i];
        if (!appendf(buf, cap, &n, "%s%s", i ? "," : "", element_key(e)))
            return 0;
    }
    if (!appendf(buf, cap, &n, "\n"))
        return 0;

    uint32_t crc = save_crc32(buf, n);
    if (!appendf(buf, cap, &n, "crc=%08lx\n", (unsigned long)crc))
        return 0;
    return n;
}

// --- Parsing -------------------------------------------------------------------
static char* trim(char* s)
{
    while (*s == ' ' || *s == '\t' || *s == '\r')
        s++;
    char* e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r'))
        *--e = '\0';
    return s;
}

// A built-in id, or "~N" for woven element N of this game (it must exist already).
static ElementId find_in(const GameState* g, const char* id)
{
    if (id[0] == '~') {
        char* end;
        long i = strtol(id + 1, &end, 10);
        return end != id + 1 && *end == '\0' && i >= 0 && i < g->woven_count ? woven_id((int)i) : ELEMENT_NONE;
    }
    return element_find(id);
}

static int find_category(const char* id)
{
    for (int c = 0; c < CATEGORY_COUNT; c++)
        if (strcmp(g_categories[c].id, id) == 0)
            return c;
    return -1;
}

static char s_owner[TEXT_BUF(WOVEN_BY_MAX)];

void save_set_owner(const char* name)
{
    game_clean_text(s_owner, WOVEN_BY_MAX, name);
}

// woven=a,b,category,after|name|desc|by|types (type ids, space-separated). Every line becomes woven element N (the Nth
// line), even a damaged one, so the "~N" ids in the rest of the file still match.
static void parse_woven(char* value, GameState* g)
{
    if (g->woven_count >= WOVEN_MAX)
        return;
    WovenDef* w = &g->woven[g->woven_count];
    memset(w, 0, sizeof(*w));
    w->a = w->b = ELEMENT_NONE;
    char* name = strchr(value, '|');
    char* desc = name ? strchr(name + 1, '|') : NULL;
    if (name)
        *name++ = '\0';
    if (desc)
        *desc++ = '\0';
    char* by = desc ? strchr(desc, '|') : NULL;
    if (by)
        *by++ = '\0';
    char* types = by ? strchr(by, '|') : NULL;
    if (types) {
        *types++ = '\0';
        char* stray = strchr(types, '|');
        if (stray)
            *stray = '\0';
    }
    while (types && *types) {  // an unknown type is dropped
        char* end = strchr(types, ' ');
        if (end)
            *end = '\0';
        int k = trait_find(types);
        if (k >= 0)
            w->traits |= 1u << k;
        types = end ? end + 1 : NULL;
    }
    char* field[4] = { 0 };
    char* p = value;
    for (int i = 0; i < 4 && p; i++) {
        char* sep = strchr(p, ',');
        if (sep)
            *sep = '\0';
        field[i] = trim(p);
        p = sep ? sep + 1 : NULL;
    }
    if (field[0] && field[1]) {
        w->a = find_in(g, field[0]);
        w->b = find_in(g, field[1]);
        if (w->a == ELEMENT_NONE || w->b == ELEMENT_NONE)
            w->a = w->b = ELEMENT_NONE;  // the element stays, its recipe is lost
    }
    int cat = field[2] ? find_category(field[2]) : -1;
    w->category = (uint8_t)(cat < 0 ? 0 : cat);
    long after = field[3] ? strtol(field[3], NULL, 10) : 0;
    w->after = (int16_t)(after < 0 ? 0 : after > g->count ? g->count : after);
    game_clean_text(w->name, ELEMENT_NAME_MAX, name ? name : "");
    if (!w->name[0])
        snprintf(w->name, sizeof(w->name), "Woven %d", (g->woven_count + 1) % 1000);
    game_clean_text(w->desc, ELEMENT_DESC_MAX, desc ? desc : "");
    game_clean_text(w->by, WOVEN_BY_MAX, by ? by : s_owner);  // no field: an older save, woven here
    g->woven_count++;
}

static void parse_discovered(char* list, GameState* g)
{
    while (list) {
        char* sep = strchr(list, ',');
        if (sep)
            *sep = '\0';
        char* tok = trim(list);
        if (*tok && strlen(tok) < MAX_TOKEN)
            game_discover(g, element_find(tok));  // ignores unknown ids and duplicates
        list = sep ? sep + 1 : NULL;
    }
}

static void parse_workspace(char* list, const GameState* g, Workspace* ws)
{
    while (list) {
        char* sep = strchr(list, ';');
        if (sep)
            *sep = '\0';
        char* tok = trim(list);
        char* at = strchr(tok, '@');
        if (at) {
            *at = '\0';
            char* end;
            long x = strtol(at + 1, &end, 10);
            if (*end == ',') {
                char* end2;
                long y = strtol(end + 1, &end2, 10);
                ElementId e = find_in(g, tok);
                if (end2 != end + 1 && *end2 == '\0' && game_has(g, e))
                    ws_add(ws, e, (float)x, (float)y);  // clamps; ignored when full
            }
        }
        list = sep ? sep + 1 : NULL;
    }
}

static void parse_recipes(char* list, GameState* g)
{
    while (list) {
        char* sep = strchr(list, ',');
        if (sep)
            *sep = '\0';
        char* tok = trim(list);
        char* plus = strchr(tok, '+');
        if (plus) {
            *plus = '\0';
            int i = element_recipe_index(element_find(trim(tok)), element_find(trim(plus + 1)));
            if (i >= 0 && game_has(g, g_recipes[i].result))
                game_mark_recipe(g, i);
        }
        list = sep ? sep + 1 : NULL;
    }
}

// "hints=N". hints_validate clamps N after loading.
static void parse_hints(char* value, HintState* h)
{
    char* end;
    long banked = strtol(value, &end, 10);
    if (end == value || *end != '\0')
        return;
    h->banked = banked < -1000 ? -1000 : banked > 1000 ? 1000 : (int)banked;
}

static void parse_hint_target(char* value, HintState* h)
{
    char* comma = strchr(value, ',');
    if (!comma)
        return;
    *comma = '\0';
    h->target = element_find(trim(value));
    h->level = (int)strtol(comma + 1, NULL, 10);
}

static void parse_settings(char* value, Settings* st)
{
    char* end;
    long music = strtol(value, &end, 10);
    if (end == value || *end != ',')
        return;
    char* sfx_start = end + 1;
    long sfx = strtol(sfx_start, &end, 10);
    if (end == sfx_start)
        return;
    st->music_vol = settings_clamp_volume((int)(music < 0 ? 0 : music > 1000 ? 1000 : music));
    st->sfx_vol = settings_clamp_volume((int)(sfx < 0 ? 0 : sfx > 1000 ? 1000 : sfx));
    if (*end == ',') {  // optional third value: unused (was Reduce motion)
        char* unused_start = end + 1;
        strtol(unused_start, &end, 10);
        if (end != unused_start && *end == ',') {  // optional fourth value (weaving)
            char* weave_start = end + 1;
            long weave = strtol(weave_start, &end, 10);
            if (end != weave_start)
                st->weave_prompt = weave != 0;
            if (end != weave_start && *end == ',') {  // optional fifth value (visitors)
                char* vis_start = end + 1;
                long vis = strtol(vis_start, &end, 10);
                if (end != vis_start)
                    st->visitors = vis != 0;
                if (end != vis_start && *end == ',') {  // optional sixth value (white icon outlines)
                    char* out_start = end + 1;
                    long out = strtol(out_start, &end, 10);
                    if (end != out_start)
                        st->white_outline = out != 0;
                }
            }
        }
    }
}

static void parse_palette(char* list, const GameState* g, Palette* p)
{
    for (int i = 0; i < PALETTE_SLOTS; i++)
        p->slot[i] = ELEMENT_NONE;
    for (int i = 0; list && i < PALETTE_SLOTS; i++) {
        char* sep = strchr(list, ',');
        if (sep)
            *sep = '\0';
        p->slot[i] = find_in(g, trim(list));  // "-" or unknown -> ELEMENT_NONE
        list = sep ? sep + 1 : NULL;
    }
}

static void parse_visit(char* value, VisitState* v)
{
    char* end;
    long wait = strtol(value, &end, 10);
    if (end == value || *end != ',')
        return;
    v->wait = (float)(wait < 0 ? 0 : wait > 100000 ? 100000 : wait);
    v->request = visit_find_request(trim(end + 1));  // "-" or unknown -> -1
}

// name:count,name:count (helped= or chains=); find gives the index of a name, or -1.
static void parse_counts(char* list, int (*find)(const char*), void (*set)(VisitState*, int, long), VisitState* v)
{
    while (list && *list) {
        char* sep = strchr(list, ',');
        if (sep)
            *sep = '\0';
        char* colon = strchr(list, ':');
        if (colon) {
            *colon = '\0';
            int i = find(trim(list));
            long n = strtol(colon + 1, NULL, 10);
            if (i >= 0 && n > 0)
                set(v, i, n);
        }
        list = sep ? sep + 1 : NULL;
    }
}

static void set_helped(VisitState* v, int i, long n)
{
    v->helped[i] = (uint16_t)(n > 0xFFFF ? 0xFFFF : n);
}

static void set_chain(VisitState* v, int i, long n)
{
    v->chain_done[i] = (uint8_t)(n > 255 ? 255 : n);
}

static void reset_data(SaveData* d)
{
    game_clear(&d->game);
    ws_clear(&d->ws);
    hints_new(&d->hints);
    settings_default(&d->settings);
    palette_default(&d->palette, &d->game);
    visit_new(&d->visit);
    tutorial_new(&d->tutorial);
    market_new(&d->market);
    battle_new(&d->battle);
}

// places=shared,scryed,coins,sold,earned,revealed,energy_coins: each a number from 0; a bad or missing field
// (older saves have fewer) reads as 0.
static void parse_places(const char* value, PlaceStats* out)
{
    int v[7] = { 0, 0, 0, 0, 0, 0, 0 };
    const char* p = value;
    for (int i = 0; i < 7 && p; i++) {
        char* end;
        long x = strtol(p, &end, 10);
        if (end != p && x > 0 && x < 1000000000L)
            v[i] = (int)x;
        p = strchr(p, ',');
        if (p)
            p++;
    }
    out->shared = v[0];
    out->scryed = v[1];
    out->coins = v[2];
    out->sold = v[3];
    out->earned = v[4];
    out->revealed = v[5];
    out->energy_coins = v[6] > v[2] ? v[2] : v[6];  // never more than all the coins
}

bool save_parse(const char* text, size_t len, SaveData* out)
{
    reset_data(out);
    if (!text || len == 0 || len > SAVE_MAX_FILE)
        return false;

    char* s = malloc(len + 1);
    if (!s)
        return false;
    memcpy(s, text, len);
    s[len] = '\0';
    bool ok = false;

    if (strlen(s) != len || strncmp(s, HEADER, strlen(HEADER)) != 0)
        goto done;
    char* end;
    long version = strtol(s + strlen(HEADER), &end, 10);
    if (end == s + strlen(HEADER) || *end != '\n' || version < 1 || version > SAVE_VERSION)
        goto done;
    char* body = end + 1;

    // The CRC line is the last "\ncrc=" in the file.
    char* crc_nl = NULL;
    for (char* p = strstr(s, "\ncrc="); p; p = strstr(p + 1, "\ncrc="))
        crc_nl = p;
    if (!crc_nl || crc_nl + 1 < body)
        goto done;
    char* hex = crc_nl + 5;
    unsigned long stored = strtoul(hex, &end, 16);
    if (end - hex != 8)
        goto done;
    for (; *end; end++)
        if (*end != '\n' && *end != '\r' && *end != ' ')
            goto done;
    size_t body_len = (size_t)(crc_nl + 1 - s);
    if (save_crc32(s, body_len) != (uint32_t)stored)
        goto done;

    // key=value lines between the header and the crc line
    // Lists that refer to discoveries are parsed after them, whatever the line order.
    char* ws_list = NULL;
    char* recipe_list = NULL;
    char* palette_list = NULL;
    char* aether = NULL;
    char* visit = NULL;
    char* woven[WOVEN_MAX];
    int woven_lines = 0;
    *crc_nl = '\0';
    for (char* line = body; line && *line;) {
        char* nl = strchr(line, '\n');
        if (nl)
            *nl = '\0';
        char* eq = strchr(line, '=');
        if (eq) {
            *eq = '\0';
            char* key = trim(line);
            char* value = trim(eq + 1);
            if (strcmp(key, "discovered") == 0)
                parse_discovered(value, &out->game);
            else if (strcmp(key, "recipes") == 0)
                recipe_list = value;
            else if (strcmp(key, "workspace") == 0)
                ws_list = value;
            else if (strcmp(key, "hints") == 0)
                parse_hints(value, &out->hints);
            else if (strcmp(key, "hint") == 0)
                parse_hint_target(value, &out->hints);
            else if (strcmp(key, "tutorial") == 0)
                out->tutorial.seen = (uint32_t)strtoul(value, NULL, 16);
            else if (strcmp(key, "woven") == 0) {
                if (woven_lines < WOVEN_MAX)
                    woven[woven_lines++] = value;
            } else if (strcmp(key, "aether") == 0)
                aether = value;
            else if (strcmp(key, "settings") == 0)
                parse_settings(value, &out->settings);
            else if (strcmp(key, "palette") == 0)
                palette_list = value;
            else if (strcmp(key, "visit") == 0)
                visit = value;
            else if (strcmp(key, "helped") == 0)
                parse_counts(value, visit_find_visitor, set_helped, &out->visit);
            else if (strcmp(key, "chains") == 0)
                parse_counts(value, visit_find_chain, set_chain, &out->visit);
            else if (strcmp(key, "places") == 0)
                parse_places(value, &out->game.places);
            else if (strcmp(key, "market") == 0)
                market_parse(&out->market, value);
            else if (strcmp(key, "battle") == 0)
                battle_parse(&out->battle, value);
        }
        line = nl ? nl + 1 : NULL;
    }
    game_ensure_base(&out->game);
    for (int i = 0; i < woven_lines; i++)  // after the discoveries: "after" is checked against them
        parse_woven(woven[i], &out->game);
    if (aether) {
        long v = strtol(aether, NULL, 10);
        out->game.aether = v < 0 ? 0 : v > AETHER_MAX ? AETHER_MAX : (int)v;
    }
    if (recipe_list)
        parse_recipes(recipe_list, &out->game);
    else
        game_backfill_recipes(&out->game);  // save from before recipes were tracked
    if (ws_list)
        parse_workspace(ws_list, &out->game, &out->ws);
    hints_validate(&out->hints, &out->game);
    if (palette_list) {
        parse_palette(palette_list, &out->game, &out->palette);
        palette_validate(&out->palette, &out->game);
    } else {
        palette_default(&out->palette, &out->game);  // save from before the palette
    }
    if (visit)
        parse_visit(visit, &out->visit);
    visit_validate(&out->visit, &out->game);
    ok = true;

done:
    free(s);
    if (!ok)
        reset_data(out);
    return ok;
}

// --- Files ---------------------------------------------------------------------
static void make_parent_dirs(const char* path)
{
    char tmp[MAX_PATH_LEN];
    if (strlen(path) >= sizeof(tmp))
        return;
    strcpy(tmp, path);
    for (char* p = tmp + 1; *p; p++) {
        if (*p == '/' && p[-1] != ':') {
            *p = '\0';
            MAKE_DIR(tmp);  // fails harmlessly if it already exists
            *p = '/';
        }
    }
}

static bool with_suffix(char* out, const char* path, const char* suffix)
{
    int w = snprintf(out, MAX_PATH_LEN, "%s%s", path, suffix);
    return w > 0 && w < MAX_PATH_LEN;
}

// Reads a whole file. Returns false only if it does not exist. A file that exists
// but cannot be read (or is too big) comes back empty, so parsing rejects it.
// The caller frees *data (which may be NULL).
static bool read_all(const char* path, char** data, size_t* len)
{
    *data = NULL;
    *len = 0;
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    long size = -1;
    if (fseek(f, 0, SEEK_END) == 0)
        size = ftell(f);
    if (size >= 0 && size <= SAVE_MAX_FILE && fseek(f, 0, SEEK_SET) == 0) {
        char* buf = malloc((size_t)size + 1);
        if (buf && fread(buf, 1, (size_t)size, f) == (size_t)size) {
            *data = buf;
            *len = (size_t)size;
        } else {
            free(buf);
        }
    }
    fclose(f);
    return true;
}

bool save_write_file(const char* path, const SaveData* d)
{
    char tmp[MAX_PATH_LEN];
    if (!with_suffix(tmp, path, ".tmp"))
        return false;

    size_t cap = (size_t)ELEMENT_COUNT * (MAX_TOKEN + 1) + (size_t)RECIPE_COUNT * (2 * MAX_TOKEN + 2) +
                 (size_t)WS_MAX_ITEMS * (MAX_TOKEN + 24) +
                 (size_t)WOVEN_MAX * (2 * MAX_TOKEN + TEXT_BUF(ELEMENT_NAME_MAX) + TEXT_BUF(ELEMENT_DESC_MAX) + 2 * WOVEN_BY_MAX + 40) + 512;
    char* buf = malloc(cap);
    if (!buf)
        return false;
    size_t n = save_serialize(d, buf, cap);
    if (n == 0) {
        free(buf);
        return false;
    }

    make_parent_dirs(path);
    FILE* f = fopen(tmp, "wb");
    bool ok = f != NULL;
    if (ok) {
        ok = fwrite(buf, 1, n, f) == n;
        ok = (fflush(f) == 0) && ok;
        ok = (fclose(f) == 0) && ok;
    }
    free(buf);
    if (!ok) {
        remove(tmp);
        return false;
    }
    // FAT (the SD card) cannot rename over an existing file. If we stop between
    // these two calls, the .tmp file is complete and save_read_file picks it up.
    remove(path);
    return rename(tmp, path) == 0;
}

static void move_to_backup(const char* src, const char* path)
{
    char bak[MAX_PATH_LEN];
    if (!with_suffix(bak, path, ".bak"))
        return;
    remove(bak);
    rename(src, bak);
}

SaveStatus save_read_file(const char* path, SaveData* out)
{
    char tmp[MAX_PATH_LEN];
    if (!with_suffix(tmp, path, ".tmp"))
        return SAVE_NONE;

    char* data;
    size_t len;
    bool have_main = read_all(path, &data, &len);
    if (have_main) {
        bool ok = save_parse(data, len, out);
        free(data);
        if (ok) {
            remove(tmp);  // stale leftover from an earlier interrupted write
            return SAVE_OK;
        }
    }

    bool have_tmp = read_all(tmp, &data, &len);
    if (have_tmp) {
        bool ok = save_parse(data, len, out);
        free(data);
        if (ok) {  // an interrupted write left a good .tmp: promote it
            if (have_main)
                move_to_backup(path, path);
            remove(path);
            rename(tmp, path);
            return SAVE_OK;
        }
        remove(tmp);
    }

    if (!have_main && !have_tmp) {
        reset_data(out);
        return SAVE_NONE;
    }
    if (have_main)
        move_to_backup(path, path);
    return SAVE_CORRUPT;
}

// --- Woven sprites -------------------------------------------------------------
// File: "AWSP" 1, then 1024 pixels as R G B A bytes, then the CRC32 of everything before.
#define SPRITE_MAGIC     "AWSP"
#define SPRITE_FILE_SIZE (5 + SPRITE_PIXELS * 4 + 4)

bool save_sprite_path(char* out, size_t cap, const char* save_path, int index)
{
    const char* slash = strrchr(save_path, '/');
    int dir_len = slash ? (int)(slash - save_path) : 0;
    int w = slash ? snprintf(out, cap, "%.*s/woven/%d.spr", dir_len, save_path, index)
                  : snprintf(out, cap, "woven/%d.spr", index);
    return w > 0 && (size_t)w < cap;
}

bool save_write_sprite(const char* path, const uint32_t px[SPRITE_PIXELS])
{
    char tmp[MAX_PATH_LEN];
    if (!with_suffix(tmp, path, ".tmp"))
        return false;
    uint8_t* buf = malloc(SPRITE_FILE_SIZE);
    if (!buf)
        return false;
    memcpy(buf, SPRITE_MAGIC, 4);
    buf[4] = 1;
    for (int i = 0; i < SPRITE_PIXELS; i++) {
        uint8_t* p = buf + 5 + i * 4;
        p[0] = (uint8_t)(px[i] >> 24);
        p[1] = (uint8_t)(px[i] >> 16);
        p[2] = (uint8_t)(px[i] >> 8);
        p[3] = (uint8_t)px[i];
    }
    uint32_t crc = save_crc32(buf, SPRITE_FILE_SIZE - 4);
    for (int k = 0; k < 4; k++)
        buf[SPRITE_FILE_SIZE - 4 + k] = (uint8_t)(crc >> (24 - 8 * k));

    make_parent_dirs(path);
    FILE* f = fopen(tmp, "wb");
    bool ok = f != NULL;
    if (ok) {
        ok = fwrite(buf, 1, SPRITE_FILE_SIZE, f) == SPRITE_FILE_SIZE;
        ok = (fflush(f) == 0) && ok;
        ok = (fclose(f) == 0) && ok;
    }
    free(buf);
    if (!ok) {
        remove(tmp);
        return false;
    }
    remove(path);
    return rename(tmp, path) == 0;
}

bool save_read_sprite(const char* path, uint32_t px[SPRITE_PIXELS])
{
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    uint8_t* buf = malloc(SPRITE_FILE_SIZE + 1);
    size_t n = buf ? fread(buf, 1, SPRITE_FILE_SIZE + 1, f) : 0;
    fclose(f);
    bool ok = n == SPRITE_FILE_SIZE && memcmp(buf, SPRITE_MAGIC, 4) == 0 && buf[4] == 1;
    if (ok) {
        uint32_t stored = 0;
        for (int k = 0; k < 4; k++)
            stored = (stored << 8) | buf[SPRITE_FILE_SIZE - 4 + k];
        ok = stored == save_crc32(buf, SPRITE_FILE_SIZE - 4);
    }
    if (ok)
        for (int i = 0; i < SPRITE_PIXELS; i++) {
            const uint8_t* p = buf + 5 + i * 4;
            px[i] = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
        }
    free(buf);
    return ok;
}
