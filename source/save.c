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

    if (!appendf(buf, cap, &n, "\nworkspace="))
        return 0;
    for (int i = 0; i < d->ws.count; i++) {
        const WsItem* it = &d->ws.items[i];
        if (!appendf(buf, cap, &n, "%s%s@%d,%d", i ? ";" : "", g_elements[it->el].id, (int)it->x, (int)it->y))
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

bool save_parse(const char* text, size_t len, SaveData* out)
{
    game_clear(&out->game);
    ws_clear(&out->ws);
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
    char* ws_list = NULL;
    *crc_nl = '\0';
    for (char* line = body; line && *line;) {
        char* nl = strchr(line, '\n');
        if (nl)
            *nl = '\0';
        char* eq = strchr(line, '=');
        if (eq) {
            *eq = '\0';
            char* key = trim(line);
            if (strcmp(key, "discovered") == 0)
                parse_discovered(eq + 1, &out->game);
            else if (strcmp(key, "workspace") == 0)
                ws_list = eq + 1;  // after discoveries, whatever the line order
        }
        line = nl ? nl + 1 : NULL;
    }
    game_ensure_base(&out->game);
    if (ws_list)
        parse_workspace(ws_list, &out->game, &out->ws);
    ok = true;

done:
    free(s);
    if (!ok) {
        game_clear(&out->game);
        ws_clear(&out->ws);
    }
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

    size_t cap = (size_t)ELEMENT_COUNT * (MAX_TOKEN + 1) + (size_t)WS_MAX_ITEMS * (MAX_TOKEN + 24) + 256;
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
        game_clear(&out->game);
        ws_clear(&out->ws);
        return SAVE_NONE;
    }
    if (have_main)
        move_to_backup(path, path);
    return SAVE_CORRUPT;
}
