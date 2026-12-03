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

    if (!appendf(buf, cap, &n, "\nworkspace="))
        return 0;
    for (int i = 0; i < d->ws.count; i++) {
        const WsItem* it = &d->ws.items[i];
        if (!appendf(buf, cap, &n, "%s%s@%d,%d", i ? ";" : "", g_elements[it->el].id, (int)it->x, (int)it->y))
            return 0;
    }

    const HintState* h = &d->hints;
    if (!appendf(buf, cap, &n, "\nhints=%d,%d,%d\n", h->banked, h->disc_progress, (int)h->time_progress))
        return 0;
    if (h->target != ELEMENT_NONE && !appendf(buf, cap, &n, "hint=%s,%d\n", g_elements[h->target].id, h->level))
        return 0;

    if (!appendf(buf, cap, &n, "aether=%d\n", d->game.aether))
        return 0;
    if (!appendf(buf, cap, &n, "settings=%d,%d,%d\npalette=", d->settings.music_vol, d->settings.sfx_vol,
                 d->settings.reduce_motion ? 1 : 0))
        return 0;
    for (int i = 0; i < PALETTE_SLOTS; i++) {
        ElementId e = d->palette.slot[i];
        if (!appendf(buf, cap, &n, "%s%s", i ? "," : "", element_valid(e) ? g_elements[e].id : "-"))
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
                ElementId e = element_find(tok);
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

static void parse_hints(char* value, HintState* h)
{
    char* end;
    long banked = strtol(value, &end, 10);
    if (*end != ',')
        return;
    long disc = strtol(end + 1, &end, 10);
    if (*end != ',')
        return;
    long secs = strtol(end + 1, &end, 10);
    h->banked = (int)banked;
    h->disc_progress = (int)disc;
    h->time_progress = (float)secs;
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
    if (*end == ',') {  // optional third value (newer saves)
        char* motion_start = end + 1;
        long motion = strtol(motion_start, &end, 10);
        if (end != motion_start)
            st->reduce_motion = motion != 0;
    }
}

static void parse_palette(char* list, Palette* p)
{
    for (int i = 0; i < PALETTE_SLOTS; i++)
        p->slot[i] = ELEMENT_NONE;
    for (int i = 0; list && i < PALETTE_SLOTS; i++) {
        char* sep = strchr(list, ',');
        if (sep)
            *sep = '\0';
        p->slot[i] = element_find(trim(list));  // "-" or unknown -> ELEMENT_NONE
        list = sep ? sep + 1 : NULL;
    }
}

static void reset_data(SaveData* d)
{
    game_clear(&d->game);
    ws_clear(&d->ws);
    hints_new(&d->hints);
    settings_default(&d->settings);
    palette_default(&d->palette, &d->game);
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
            else if (strcmp(key, "aether") == 0)
                aether = value;
            else if (strcmp(key, "settings") == 0)
                parse_settings(value, &out->settings);
            else if (strcmp(key, "palette") == 0)
                palette_list = value;
        }
        line = nl ? nl + 1 : NULL;
    }
    game_ensure_base(&out->game);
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
        parse_palette(palette_list, &out->palette);
        palette_validate(&out->palette, &out->game);
    } else {
        palette_default(&out->palette, &out->game);  // save from before the palette
    }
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
                 (size_t)WS_MAX_ITEMS * (MAX_TOKEN + 24) + 512;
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
