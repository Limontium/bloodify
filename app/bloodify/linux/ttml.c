// A small TTML subset. GMarkup handles UTF-8 and entities without external resources.
// Each record is (paragraph?, begin, end, text start, text end) in ms and UTF-8 bytes.
#include <glib.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    uint64_t *rows, cap, count, line, span, used, size, duration;
    uint8_t *text;
    unsigned depth, skip, span_depth;
    gboolean bad;
} Lyrics;

static uint64_t timestamp(const char *s) {
    if (!s || !*s) return UINT64_MAX;
    uint64_t secs = 0, ms = 0;
    for (int field = 0; ; field++) {
        if (field > 2 || !g_ascii_isdigit(*s)) return UINT64_MAX;
        unsigned n = 0;
        while (g_ascii_isdigit(*s)) {
            n = n * 10 + (*s++ - '0');
            if (n > 86400) return UINT64_MAX;
        }
        if (field && n >= 60) return UINT64_MAX;
        secs = secs * 60 + n;
        if (*s != ':') break;
        s++;
    }
    if (*s == '.') {
        s++;
        if (!g_ascii_isdigit(*s)) return UINT64_MAX;
        for (int scale = 100; g_ascii_isdigit(*s); scale /= 10)
            ms += scale * (*s++ - '0');
    }
    if (*s == 's') s++;
    return *s ? UINT64_MAX : secs * 1000 + ms;
}

static void start_tag(GMarkupParseContext *ctx, const char *tag, const char **keys,
                      const char **values, gpointer data, GError **err) {
    (void)ctx; (void)err;
    Lyrics *x = data;
    if (++x->depth > 64) x->bad = TRUE;
    if (x->bad || x->skip) return;
    if (!strcmp(tag, "head")) { x->skip = x->depth; return; }
    gboolean p = !strcmp(tag, "p");
    if (!p && (!x->line || strcmp(tag, "span"))) return;
    gboolean timed = FALSE;
    uint64_t a = UINT64_MAX, b = UINT64_MAX;
    for (int i = 0; keys[i]; i++) {
        if (!strcmp(keys[i], "ttm:role") && !strcmp(values[i], "x-bg")) {
            x->skip = x->depth;
            return;
        }
        if (!strcmp(keys[i], "begin") || !strcmp(keys[i], "end")) timed = TRUE;
        if (!strcmp(keys[i], "begin")) a = timestamp(values[i]);
        if (!strcmp(keys[i], "end")) b = timestamp(values[i]);
    }
    // A wrapper has no timestamps of its own. Its children can still be timed.
    if (!p && !timed) return;
    if (a >= b || b > x->duration || x->cap - x->count < 5 ||
        x->span || (p && x->line)) { x->bad = TRUE; return; }
    uint64_t *r = x->rows + x->count;
    r[0] = p; r[1] = a; r[2] = b; r[3] = r[4] = x->used;
    x->count += 5;
    if (p) x->line = x->count;
    else { x->span = x->count; x->span_depth = x->depth; }
}

static void end_tag(GMarkupParseContext *ctx, const char *tag, gpointer data, GError **err) {
    (void)ctx; (void)err;
    Lyrics *x = data;
    if (x->skip) {
        if (x->depth == x->skip) x->skip = 0;
    } else if (!x->bad && x->line) {
        if (!strcmp(tag, "span") && x->span && x->depth == x->span_depth) {
            x->rows[x->span - 1] = x->used;
            x->span = 0;
        } else if (!strcmp(tag, "p")) {
            x->rows[x->line - 1] = x->used;
            x->line = 0;
        }
    }
    x->depth--;
}

static void characters(GMarkupParseContext *ctx, const char *s, gsize n, gpointer data, GError **err) {
    (void)ctx; (void)err;
    Lyrics *x = data;
    if (!x->line || x->skip || x->bad || !n) return;
    if (n > x->size - x->used) { x->bad = TRUE; return; }
    if (!x->span && memchr(s, '\n', n)) return;
    memcpy(x->text + x->used, s, n);
    x->used += n;
}

uint64_t bl_ttml(const uint8_t *xml, uint64_t length, uint64_t duration,
                 uint8_t *text, uint64_t size, uint64_t *rows, uint64_t cap) {
    static const GMarkupParser parser = {start_tag, end_tag, characters, NULL, NULL};
    Lyrics x = {.rows=rows, .cap=cap, .text=text, .size=size, .duration=duration};
    GMarkupParseContext *ctx = g_markup_parse_context_new(&parser, 0, &x, NULL);
    gboolean ok = g_markup_parse_context_parse(ctx, (const char *)xml, length, NULL)
               && g_markup_parse_context_end_parse(ctx, NULL);
    g_markup_parse_context_free(ctx);
    return ok && !x.bad ? x.count : 0;
}

// QQ QRC uses [start,duration] before a line and (start,duration) after
// each word. XML attribute whitespace may be normalized, so scan tokens
// instead of depending on physical newlines.
static const char *qrc_pair(const char *s, uint64_t *start, uint64_t *length) {
    char close = *s == '[' ? ']' : ')';
    uint64_t values[2] = {0, 0};
    s++;
    for (int i = 0; i < 2; i++) {
        if (!g_ascii_isdigit(*s)) return NULL;
        while (g_ascii_isdigit(*s)) {
            values[i] = values[i] * 10 + (*s++ - '0');
            if (values[i] > 86400000) return NULL;
        }
        if (*s != (i ? close : ',')) return NULL;
        s++;
    }
    *start = values[0];
    *length = values[1];
    return s;
}

static gboolean qrc_row(Lyrics *x, gboolean line, uint64_t start, uint64_t length,
                        const char *word, gsize n) {
    if (x->cap - x->count < 5 || n > x->size - x->used ||
        start + length > x->duration || !length) return FALSE;
    uint64_t *r = x->rows + x->count;
    r[0] = line; r[1] = start; r[2] = start + length; r[3] = x->used;
    if (n) memcpy(x->text + x->used, word, n);
    x->used += n;
    r[4] = x->used;
    x->count += 5;
    return TRUE;
}

static gboolean qrc_body(Lyrics *x, const char *s) {
    const char *word = NULL;
    for (;;) {
        uint64_t start = 0, length = 0;
        const char *next = (*s == '[' || *s == '(') ? qrc_pair(s, &start, &length) : NULL;
        if (!*s || (next && *s == '[')) {
            if (x->line) {
                // Preserve plain lines, but never invent word boundaries.
                const char *end = s;
                while (end > word && g_ascii_isspace(end[-1])) end--;
                if (end > word) {
                    gsize n = end - word;
                    if (n > x->size - x->used) return FALSE;
                    memcpy(x->text + x->used, word, n);
                    x->used += n;
                }
                if (x->used == x->rows[x->line - 2]) x->count = x->line - 5;
                else x->rows[x->line - 1] = x->used;
            }
            if (!*s) return TRUE;
            if (!qrc_row(x, TRUE, start, length, NULL, 0)) return FALSE;
            x->line = x->count;
            word = s = next;
        } else if (next && word) {
            if (s == word || !qrc_row(x, FALSE, start, length, word, s - word)) return FALSE;
            word = s = next;
        } else s++;
    }
}

static void qrc_tag(GMarkupParseContext *ctx, const char *tag, const char **keys,
                    const char **values, gpointer data, GError **err) {
    (void)ctx; (void)err;
    Lyrics *x = data;
    if (x->bad || strcmp(tag, "Lyric_1")) return;
    for (int i = 0; keys[i]; i++) {
        if (!strcmp(keys[i], "LyricContent")) {
            if (x->count || !qrc_body(x, values[i])) x->bad = TRUE;
            return;
        }
    }
}

uint64_t bl_qrc(const uint8_t *xml, uint64_t length, uint64_t duration,
                uint8_t *text, uint64_t size, uint64_t *rows, uint64_t cap) {
    static const GMarkupParser parser = {qrc_tag, NULL, NULL, NULL, NULL};
    Lyrics x = {.rows=rows, .cap=cap, .text=text, .size=size, .duration=duration};
    GMarkupParseContext *ctx = g_markup_parse_context_new(&parser, 0, &x, NULL);
    gboolean ok = g_markup_parse_context_parse(ctx, (const char *)xml, length, NULL)
               && g_markup_parse_context_end_parse(ctx, NULL);
    g_markup_parse_context_free(ctx);
    return ok && !x.bad ? x.count : 0;
}
