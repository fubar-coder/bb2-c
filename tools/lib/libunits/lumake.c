/*
 * lumake.c - the unit table of a Blitz library built from C (lumake.h).
 */
#include <stdlib.h>
#include <string.h>
#include "lumake.h"
#include "blitzlib.h"

/* ------------------------------------------------------------ helpers */

static char *dupn(const char *s, size_t n)
{
    char *d = malloc(n + 1);

    if (d) {
        memcpy(d, s, n);
        d[n] = 0;
    }
    return d;
}

/* the next line of *p (without its newline) into a fresh string; NULL at
   the end of the text or without memory (*oom set) */
static char *nextline(const char **p, int *oom)
{
    const char *s = *p, *e;
    char *l;

    if (!*s)
        return NULL;
    e = strchr(s, '\n');
    if (!e)
        e = s + strlen(s);
    *p = *e ? e + 1 : e;
    l = dupn(s, (size_t)(e - s));
    if (!l)
        *oom = 1;
    else if (e > s && l[e - s - 1] == '\r')
        l[e - s - 1] = 0;
    return l;
}

/* the whitespace-separated words of line (in place); at most max */
static int words(char *line, char **w, int max)
{
    int n = 0;
    char *s = line;

    while (*s && n < max) {
        while (*s == ' ' || *s == '\t')
            s++;
        if (!*s)
            break;
        w[n++] = s;
        while (*s && *s != ' ' && *s != '\t')
            s++;
        if (*s)
            *s++ = 0;
    }
    return n;
}

static int hexval(const char *s, uint32_t *v)
{
    char *e;
    unsigned long long x;

    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        s += 2;
    if (!*s)
        return -1;
    x = strtoull(s, &e, 16);
    if (*e || x > 0xFFFFFFFFULL)
        return -1;
    *v = (uint32_t)x;
    return 0;
}

/* the last path component of s (n characters) */
static const char *base(const char *s, size_t *n)
{
    const char *b = s;
    size_t i;

    for (i = 0; i < *n; i++)
        if (s[i] == '/' || s[i] == '\\')
            b = s + i + 1;
    *n -= (size_t)(b - s);
    return b;
}

#define GROW(arr, n)                                                        \
    do {                                                                    \
        if ((n) % 64 == 0) {                                                \
            void *g_ = realloc((arr), ((n) + 64) * sizeof *(arr));          \
            if (!g_)                                                        \
                goto oom;                                                   \
            (arr) = g_;                                                     \
        }                                                                   \
    } while (0)

static uint32_t findsec(const struct lumake_objects *o, const char *object, const char *name)
{
    uint32_t i;

    for (i = 0; i < o->nsections; i++)
        if (!strcmp(o->sections[i].object, object) && !strcmp(o->sections[i].name, name))
            return i;
    return LUMAKE_NONE;
}

static void seterr(char *err, size_t errlen, const char *what, const char *line)
{
    snprintf(err, errlen, "%s: %.120s", what, line);
}

/* ------------------------------------------------------------ objdump */

int lumake_parse_objdump(struct lumake_objects *o, const char *text, char *err, size_t errlen)
{
    const char *p = text;
    char *line, *object = NULL;
    int oom = 0, mode = 0;              /* 1 sections, 2 symbols, 3 relocations */
    uint32_t relsec = LUMAKE_NONE;
    uint32_t first = o->nsections;      /* the sections of this text */

    while ((line = nextline(&p, &oom)) != NULL) {
        char *w[8];
        int n;
        char *ff = strstr(line, ":     file format ");

        if (ff) {                       /* a new object */
            size_t len = (size_t)(ff - line);
            const char *b = base(line, &len);

            free(object);
            object = dupn(b, len);
            if (!object)
                goto oom;
            mode = 0;
        } else if (!strncmp(line, "Sections:", 9)) {
            mode = 1;
        } else if (!strncmp(line, "SYMBOL TABLE:", 13)) {
            mode = 2;
        } else if (!strncmp(line, "RELOCATION RECORDS FOR [", 24)) {
            char *e = strrchr(line, ']');

            if (!object || !e) {
                seterr(err, errlen, "relocations without an object", line);
                goto bad;
            }
            *e = 0;
            relsec = findsec(o, object, line + 24);
            if (relsec == LUMAKE_NONE || relsec < first) {
                seterr(err, errlen, "relocations of a section objdump -h did not name", line + 24);
                goto bad;
            }
            mode = 3;
        } else if (mode == 1) {
            n = words(line, w, 8);
            /* "Idx Name Size VMA LMA File off Algn", then the flags line */
            if (n >= 7 && w[0][0] >= '0' && w[0][0] <= '9') {
                struct lumake_section s = { 0 };

                if (!object || hexval(w[2], &s.size)) {
                    seterr(err, errlen, "a section line", w[1]);
                    goto bad;
                }
                s.object = strdup(object);
                s.name = strdup(w[1]);
                s.known = 1;
                if (!s.object || !s.name) {
                    free(s.object);
                    free(s.name);
                    goto oom;
                }
                GROW(o->sections, o->nsections);
                o->sections[o->nsections++] = s;
            }
        } else if (mode == 2) {
            /* "%08x %7 flags% SECTION ... NAME": the section from
               column 17, the name the last word */
            size_t len = strlen(line);
            char v8[9];
            uint32_t v;

            memcpy(v8, line, len >= 8 ? 8 : len);
            v8[len >= 8 ? 8 : len] = 0;
            if (len > 17 && line[8] == ' ' && !hexval(v8, &v)) {
                char *rest = line + 17;
                int k = words(rest, w, 8);

                if (k >= 2) {
                    struct lumake_symbol s = { 0 };

                    s.section = strcmp(w[0], "*UND*") ? findsec(o, object, w[0]) : LUMAKE_NONE;
                    if (s.section != LUMAKE_NONE && s.section < first)
                        s.section = LUMAKE_NONE;
                    s.object = strdup(object ? object : "");
                    s.name = strdup(w[k - 1]);
                    if (!s.object || !s.name) {
                        free(s.object);
                        free(s.name);
                        goto oom;
                    }
                    GROW(o->symbols, o->nsymbols);
                    o->symbols[o->nsymbols++] = s;
                }
            }
        } else if (mode == 3) {
            n = words(line, w, 4);
            if (n == 0) {
                mode = 0;
            } else if (n >= 3 && strcmp(w[0], "OFFSET")) {
                struct lumake_reloc r = { 0 };
                char *plus = strpbrk(w[2] + 1, "+-");

                if (hexval(w[0], &r.offset)) {
                    seterr(err, errlen, "a relocation line", w[0]);
                    goto bad;
                }
                if (plus)
                    *plus = 0;          /* an addend (ELF); the hunk format has none */
                r.section = relsec;
                r.type = strdup(w[1]);
                r.value = strdup(w[2]);
                if (!r.type || !r.value) {
                    free(r.type);
                    free(r.value);
                    goto oom;
                }
                GROW(o->relocs, o->nrelocs);
                o->relocs[o->nrelocs++] = r;
            }
        }
        free(line);
        continue;
oom:
        free(line);
        free(object);
        snprintf(err, errlen, "out of memory");
        return -1;
bad:
        free(line);
        free(object);
        return -1;
    }
    free(object);
    if (oom) {
        snprintf(err, errlen, "out of memory");
        return -1;
    }
    return 0;
}

/* ---------------------------------------------------------------- map */

int lumake_parse_map(struct lumake_objects *o, const char *text, char *err, size_t errlen)
{
    const char *p = strstr(text, "\nLinker script and memory map");
    char *line, *pending = NULL;
    int oom = 0;

    if (!p) {
        snprintf(err, errlen, "no \"Linker script and memory map\" in the map");
        return -1;
    }
    p++;
    while ((line = nextline(&p, &oom)) != NULL) {
        char *w[4], *rest;
        int n;

        if (!strncmp(line, "/DISCARD/", 9) || !strncmp(line, "LOAD ", 5)
            || !strncmp(line, "OUTPUT(", 7)) {
            free(line);
            break;
        }
        if (pending) {
            rest = line;
        } else if (line[0] == ' ' && line[1] && line[1] != ' ' && line[1] != '*') {
            /* " NAME [ADDR SIZE FILE]": an input section */
            char *e = line + 1;

            while (*e && *e != ' ' && *e != '\t')
                e++;
            pending = dupn(line + 1, (size_t)(e - line - 1));
            if (!pending)
                goto oom;
            rest = e;
        } else {
            free(line);
            continue;
        }
        n = words(rest, w, 4);
        if (n == 0) {                   /* the place on the next line */
            free(line);
            continue;
        }
        if (n >= 3 && w[0][0] == '0') {
            uint32_t addr, size, s;
            size_t len = strlen(w[2]);
            const char *obj = w[2], *lp = strchr(w[2], '(');
            char *object;

            if (hexval(w[0], &addr) || hexval(w[1], &size)) {
                seterr(err, errlen, "an input section of the map", pending);
                free(pending);
                free(line);
                return -1;
            }
            if (lp && w[2][len - 1] == ')') {           /* ARCHIVE(MEMBER) */
                obj = lp + 1;
                len = strlen(obj) - 1;
            }
            obj = base(obj, &len);
            object = dupn(obj, len);
            if (!object)
                goto oom;
            s = findsec(o, object, pending);
            if (s == LUMAKE_NONE) {
                struct lumake_section ns = { 0 };

                ns.object = object;
                ns.name = pending;
                ns.size = size;
                GROW(o->sections, o->nsections);
                o->sections[o->nsections] = ns;
                s = o->nsections++;
                pending = NULL;
            } else {
                free(object);
                free(pending);
                pending = NULL;
                if (o->sections[s].size != size) {
                    seterr(err, errlen, "the map's size of a section is not objdump's",
                           o->sections[s].name);
                    free(line);
                    return -1;
                }
            }
            o->sections[s].placed = 1;
            o->sections[s].addr = addr;
        } else {
            /* a symbol or an assignment under the name: not an input section */
            free(pending);
            pending = NULL;
        }
        free(line);
        continue;
oom:
        free(line);
        free(pending);
        snprintf(err, errlen, "out of memory");
        return -1;
    }
    free(pending);
    if (oom) {
        snprintf(err, errlen, "out of memory");
        return -1;
    }
    return 0;
}

void lumake_free(struct lumake_objects *o)
{
    uint32_t i;

    for (i = 0; i < o->nsections; i++) {
        free(o->sections[i].object);
        free(o->sections[i].name);
    }
    for (i = 0; i < o->nrelocs; i++) {
        free(o->relocs[i].type);
        free(o->relocs[i].value);
    }
    for (i = 0; i < o->nsymbols; i++) {
        free(o->symbols[i].object);
        free(o->symbols[i].name);
    }
    free(o->sections);
    free(o->relocs);
    free(o->symbols);
    memset(o, 0, sizeof *o);
}

/* ------------------------------------------------------------ library */

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

int lumake_lib_read(const struct hunk *h, const struct blitzlib *b, struct lumake_lib *lib)
{
    unsigned i, k = 0;
    uint16_t ft = h->size >= 16 ? (uint16_t)(h->data[14] << 8 | h->data[15]) : 0;

    memset(lib, 0, sizeof *lib);
    lib->code = h->data;
    lib->size = h->size;
    lib->libnum = b->libnum;
    lib->codestart = b->codestart;
    lib->error = b->error;
    lib->init = h->size >= 0x20 ? rd32(h->data + 0x16) : 0;
    lib->finit = h->size >= 0x20 ? rd32(h->data + 0x1C) : 0;
    lib->libfin = b->libfin;
    lib->relocs = h->reloc_offset;
    lib->nrelocs = h->nrelocs;
    lib->subsbuf = calloc(b->nsubs ? b->nsubs : 1, sizeof *lib->subsbuf);
    lib->entries = calloc(b->nentries ? b->nentries : 1, sizeof *lib->entries);
    if (!lib->subsbuf || !lib->entries) {
        lumake_lib_free(lib);
        return -1;
    }
    for (i = 0; i < b->nsubs; i++) {
        uint32_t s = b->subs[i];

        if (s + 12 <= h->size) {
            lib->subsbuf[i][0] = rd32(h->data + s);
            lib->subsbuf[i][1] = rd32(h->data + s + 4);
            lib->subsbuf[i][2] = rd32(h->data + s + 8);
        }
    }
    /* the !subs in the order of the entries: one per form of a
       statement, function or command, one of a nullsub */
    for (i = 0; i < b->nentries; i++) {
        const struct blitzlib_entry *e = &b->entries[i];
        struct lumake_entry *le = &lib->entries[i];
        unsigned n = 0;

        if (e->kind != 8 && !(e->kind & 4))
            n = (e->kind & 0xF) == 0 ? 1 : e->nforms;
        if (k + n > b->nsubs)
            n = b->nsubs - k;
        le->token = (b->libnum & 0x8000) ? (uint32_t)ft + i : (uint32_t)b->libnum * 128 + 1 + i;
        le->nsubs = n;
        le->subs = (const uint32_t (*)[3])(lib->subsbuf + k);
        k += n;
    }
    lib->nentries = b->nentries;
    return 0;
}

void lumake_lib_free(struct lumake_lib *lib)
{
    free(lib->subsbuf);
    free(lib->entries);
    lib->subsbuf = NULL;
    lib->entries = NULL;
}

uint32_t lumake_crc32(const uint8_t *p, uint32_t len)
{
    uint32_t c = 0xFFFFFFFFUL;

    while (len--) {
        int k;

        c ^= *p++;
        for (k = 0; k < 8; k++)
            c = (c >> 1) ^ (0xEDB88320UL & (0U - (c & 1)));
    }
    return ~c;
}

/* -------------------------------------------------------------- build */

struct unit {
    uint32_t sec;               /* its section */
    uint32_t start, end, flags;
};

struct ref {
    uint32_t unit, site, target;
};

static int cmpunit(const void *a, const void *b)
{
    const struct unit *x = a, *y = b;

    return x->start < y->start ? -1 : x->start > y->start;
}

static int cmpref(const void *a, const void *b)
{
    const struct ref *x = a, *y = b;

    if (x->unit != y->unit)
        return x->unit < y->unit ? -1 : 1;
    return x->site < y->site ? -1 : x->site > y->site;
}

static int cmpu32(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;

    return x < y ? -1 : x > y;
}

static uint32_t unitofsec(const struct unit *u, uint32_t n, uint32_t sec)
{
    uint32_t i;

    for (i = 0; i < n; i++)
        if (u[i].sec == sec)
            return i;
    return LUMAKE_NONE;
}

static uint32_t unitat(const struct unit *u, uint32_t n, uint32_t off)
{
    uint32_t i;

    for (i = 0; i < n; i++)
        if (u[i].start <= off && off < u[i].end)
            return i;
    return LUMAKE_NONE;
}

static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

/* the section of the symbol name, preferring object's own */
static uint32_t symsec(const struct lumake_objects *o, const char *object, const char *name)
{
    uint32_t i, found = LUMAKE_NONE;

    for (i = 0; i < o->nsymbols; i++) {
        const struct lumake_symbol *s = &o->symbols[i];

        if (s->section == LUMAKE_NONE || strcmp(s->name, name))
            continue;
        if (!strcmp(s->object, object))
            return s->section;
        if (found == LUMAKE_NONE)
            found = s->section;
    }
    return found;
}

#define REFUSE(n)                                                           \
    do {                                                                    \
        if (!first || (n) < first)                                          \
            first = (n);                                                    \
    } while (0)

int lumake_build(const struct lumake_objects *o, const struct lumake_lib *lib, uint8_t **table,
                 uint32_t *size, FILE *err, const char *name)
{
    struct unit *u = calloc(o->nsections ? o->nsections : 1, sizeof *u);
    struct ref *refs = calloc(o->nrelocs ? o->nrelocs : 1, sizeof *refs);
    uint32_t *osites = calloc(o->nrelocs ? o->nrelocs : 1, sizeof *osites);
    uint32_t *fsites = calloc(lib->nrelocs ? lib->nrelocs : 1, sizeof *fsites);
    uint32_t nu = 0, nr = 0, no = 0, nf = 0, i, j, cursor, headend = lib->codestart;
    int first = 0;
    uint8_t *t;

    *table = NULL;
    *size = 0;
    if (!u || !refs || !osites || !fsites) {
        free(u);
        free(refs);
        free(osites);
        free(fsites);
        return -1;
    }

    /* the units: the placed sections with contents but the header */
    for (i = 0; i < o->nsections; i++) {
        const struct lumake_section *s = &o->sections[i];

        if (!s->placed || !s->size)
            continue;
        if (!strcmp(s->name, LUMAKE_HEAD)) {
            /* its alignment padding may lie behind the token table */
            for (j = lib->codestart; j < s->addr + s->size && j < lib->size; j++)
                if (j >= s->addr && lib->code[j]) {
                    fprintf(err, "%s: refusal 1: header section %s of %s at $%X+$%X runs into "
                            "the code (from $%X)\n", name, s->name, s->object, s->addr,
                            s->size, lib->codestart);
                    REFUSE(1);
                    break;
                }
            if (s->addr + s->size > headend)
                headend = s->addr + s->size;
            continue;
        }
        if (!s->known) {
            fprintf(err, "%s: refusal 1: section %s of %s at $%X+$%X: no objdump of its object "
                    "(its relocations are not known)\n", name, s->name, s->object, s->addr,
                    s->size);
            REFUSE(1);
        }
        u[nu].sec = i;
        u[nu].start = s->addr;
        u[nu].end = s->addr + s->size;
        nu++;
    }
    qsort(u, nu, sizeof *u, cmpunit);

    /* refusal 1: the units cover the code, the bytes between them are 0;
       refusal 2: no unit crosses the start of the error check area */
    cursor = headend;
    for (i = 0; i <= nu; i++) {
        uint32_t start = i < nu ? u[i].start : lib->size;

        if (start < cursor) {
            fprintf(err, "%s: refusal 1: unit %s at $%X overlaps the %s (up to $%X)\n", name,
                    o->sections[u[i].sec].name, start, i ? "unit before it" : "header", cursor);
            REFUSE(1);
        } else {
            for (j = cursor; j < start && j < lib->size; j++)
                if (lib->code[j]) {
                    fprintf(err, "%s: refusal 1: byte $%02X at $%X is in no unit\n", name,
                            lib->code[j], j);
                    REFUSE(1);
                    break;
                }
        }
        if (i == nu)
            break;
        if (u[i].end > lib->size) {
            fprintf(err, "%s: refusal 1: unit %s at $%X+$%X runs past the end of the library "
                    "($%X)\n", name, o->sections[u[i].sec].name, u[i].start,
                    u[i].end - u[i].start, lib->size);
            REFUSE(1);
        }
        if (lib->error && u[i].start < lib->error && lib->error < u[i].end) {
            fprintf(err, "%s: refusal 2: unit %s at $%X-$%X crosses the start of the error "
                    "check area ($%X)\n", name, o->sections[u[i].sec].name, u[i].start,
                    u[i].end, lib->error);
            REFUSE(2);
        }
        if (lib->error && u[i].start >= lib->error)
            u[i].flags = LIBUNITS_ERRCHK;
        if (u[i].end > cursor)
            cursor = u[i].end;
    }

    /* the references of the units: refusals 4, 5 (the long), 6, 8 */
    for (i = 0; i < o->nrelocs; i++) {
        const struct lumake_reloc *r = &o->relocs[i];
        const struct lumake_section *s = &o->sections[r->section];
        uint32_t from = unitofsec(u, nu, r->section), tsec, to, site, value;

        if (from == LUMAKE_NONE)
            continue;                   /* the header's, or not linked */
        site = s->addr + r->offset;
        tsec = findsec(o, s->object, r->value);
        if (tsec == LUMAKE_NONE)
            tsec = symsec(o, s->object, r->value);
        if (strcmp(r->type, "RELOC32")) {
            if (tsec == r->section)
                continue;               /* inside the section: resolved in it */
            fprintf(err, "%s: refusal 4: %s reference at $%X in unit %s to %s: not an "
                    "absolute long (a reference between units must be one)\n", name, r->type,
                    site, s->name, r->value);
            REFUSE(4);
            continue;
        }
        osites[no++] = site;
        if (tsec == LUMAKE_NONE || !strcmp(o->sections[tsec].name, LUMAKE_HEAD)) {
            fprintf(err, "%s: refusal 6: the long at $%X in unit %s references %s, %s\n", name,
                    site, s->name, r->value,
                    tsec == LUMAKE_NONE ? "which no object of the library defines (the "
                                          "header, blitz_tok: a token call, or another "
                                          "library)" : "the header (the token table)");
            REFUSE(6);
            continue;
        }
        to = unitofsec(u, nu, tsec);
        if (to == LUMAKE_NONE) {
            fprintf(err, "%s: refusal 6: the long at $%X in unit %s references %s, a section "
                    "that is no unit\n", name, site, s->name, r->value);
            REFUSE(6);
            continue;
        }
        if (site + 4 > lib->size) {
            fprintf(err, "%s: refusal 5: the long at $%X in unit %s lies behind the library\n",
                    name, site, s->name);
            REFUSE(5);
            continue;
        }
        value = rd32(lib->code + site);
        if (value < u[to].start || value > u[to].end) {
            fprintf(err, "%s: refusal 5: the long at $%X in unit %s holds $%X, outside its "
                    "target %s ($%X-$%X)\n", name, site, s->name, value,
                    o->sections[tsec].name, u[to].start, u[to].end);
            REFUSE(5);
            continue;
        }
        if (!(u[from].flags & LIBUNITS_ERRCHK) && (u[to].flags & LIBUNITS_ERRCHK)) {
            fprintf(err, "%s: refusal 8: unit %s of the normal code references unit %s of the "
                    "error check area (the long at $%X)\n", name, s->name,
                    o->sections[tsec].name, site);
            REFUSE(8);
            continue;
        }
        refs[nr].unit = from;
        refs[nr].site = site;
        refs[nr].target = to;
        nr++;
    }

    /* refusal 5: the units' relocations are the file's behind the header */
    for (i = 0; i < lib->nrelocs; i++)
        if (lib->relocs[i] >= lib->codestart)
            fsites[nf++] = lib->relocs[i];
    qsort(osites, no, sizeof *osites, cmpu32);
    qsort(fsites, nf, sizeof *fsites, cmpu32);
    for (i = j = 0; i < no || j < nf;) {
        if (j >= nf || (i < no && osites[i] < fsites[j])) {
            uint32_t at = unitat(u, nu, osites[i]);

            fprintf(err, "%s: refusal 5: the relocation at $%X of unit %s is not in the library "
                    "file\n", name, osites[i], at != LUMAKE_NONE ? o->sections[u[at].sec].name
                                                                 : "?");
            REFUSE(5);
            i++;
        } else if (i >= no || fsites[j] < osites[i]) {
            uint32_t at = unitat(u, nu, fsites[j]);

            fprintf(err, "%s: refusal 5: the library file's relocation at $%X (unit %s) is not "
                    "one of the objects\n", name, fsites[j],
                    at != LUMAKE_NONE ? o->sections[u[at].sec].name : "none");
            REFUSE(5);
            j++;
        } else {
            i++;
            j++;
        }
    }

    /* refusals 3 and 7: the token entries */
    if (lib->init || lib->finit) {
        fprintf(err, "%s: refusal 7: the library has %s\n", name,
                lib->init && lib->finit ? "init and finit" : lib->init ? "init" : "finit");
        REFUSE(7);
    }
    if (lib->libfin) {
        fprintf(err, "%s: refusal 7: the library has a !libfin block at $%X (max block, object "
                "handlers)\n", name, lib->libfin);
        REFUSE(7);
    }
    for (i = 0; i < lib->nentries; i++) {
        const struct lumake_entry *e = &lib->entries[i];
        unsigned f, k;

        for (f = 0; f < e->nsubs; f++)
            for (k = 0; k < 3; k++) {
                static const char *const what[3] = { "error1", "code", "error2" };
                uint32_t off = e->subs[f][k] & ~1UL;

                if (!off)
                    continue;
                if (unitat(u, nu, off) == LUMAKE_NONE) {
                    fprintf(err, "%s: refusal 3: token $%04X: %s at $%X lies in no unit\n",
                            name, e->token, what[k], off);
                    REFUSE(3);
                } else if (off + 2 <= lib->size && lib->code[off] == 0xA0) {
                    fprintf(err, "%s: refusal 7: token $%04X: %s at $%X is an inline or "
                            "Blitz/Amiga entry ($%02X%02X)\n", name, e->token, what[k], off,
                            lib->code[off], lib->code[off + 1]);
                    REFUSE(7);
                }
            }
    }

    if (!first) {
        uint32_t len = LIBUNITS_HEADSIZE + nu * LIBUNITS_UNITSIZE + nr * LIBUNITS_RELOCSIZE;
        uint32_t r = 0;

        qsort(refs, nr, sizeof *refs, cmpref);
        t = calloc(1, len);
        if (!t) {
            first = -1;
        } else {
            wr32(t, LIBUNITS_MAGIC);
            t[4] = 0;
            t[5] = LIBUNITS_VERSION;
            t[6] = (uint8_t)(lib->libnum >> 8);
            t[7] = (uint8_t)lib->libnum;
            wr32(t + 8, lib->size - lib->codestart);
            wr32(t + 12, lumake_crc32(lib->code + lib->codestart, lib->size - lib->codestart));
            wr32(t + 16, nu);
            wr32(t + 20, nr);
            for (i = 0; i < nu; i++) {
                uint8_t *q = t + LIBUNITS_HEADSIZE + i * LIBUNITS_UNITSIZE;

                wr32(q, u[i].start);
                wr32(q + 4, u[i].end);
                wr32(q + 8, r);
                wr32(q + 12, u[i].flags);
                while (r < nr && refs[r].unit == i)
                    r++;
            }
            for (i = 0; i < nr; i++) {
                uint8_t *q = t + LIBUNITS_HEADSIZE + nu * LIBUNITS_UNITSIZE
                             + i * LIBUNITS_RELOCSIZE;

                wr32(q, refs[i].site);
                wr32(q + 4, refs[i].target);
            }
            *table = t;
            *size = len;
        }
    }
    free(u);
    free(refs);
    free(osites);
    free(fsites);
    return first;
}

/* ------------------------------------------------------------- report */

struct counter {
    const struct lumake_lib *lib;
};

static void rcopy(void *ctx, uint32_t off, uint32_t len, uint32_t dest)
{
    (void)ctx, (void)off, (void)len, (void)dest;
}

static uint32_t rreadl(void *ctx, uint32_t off)
{
    const struct counter *c = ctx;

    return off + 4 <= c->lib->size ? rd32(c->lib->code + off) : 0;
}

static void rwritel(void *ctx, uint32_t dest, uint32_t value)
{
    (void)ctx, (void)dest, (void)value;
}

static void rreloc(void *ctx, uint32_t dest)
{
    (void)ctx, (void)dest;
}

/* the name of the section at the unit's start */
static const char *unitname(const struct lumake_objects *o, uint32_t start, uint32_t end)
{
    uint32_t i;

    for (i = 0; o && i < o->nsections; i++)
        if (o->sections[i].placed && o->sections[i].addr == start
            && o->sections[i].addr + o->sections[i].size == end && o->sections[i].size)
            return o->sections[i].name;
    return NULL;
}

/* the closure of the units of the offsets offs (n of them) */
static void closure(const struct libunits *t, const struct lumake_objects *o,
                    const struct lumake_lib *lib, const uint32_t *offs, unsigned n, uint32_t *addr,
                    FILE *out)
{
    struct counter c = { lib };
    struct libunits_ops ops = { &c, rcopy, rreadl, rwritel, rreloc };
    uint32_t lib0 = 0x1000, at = lib0, k, bytes = 0, nunits = 0;
    unsigned i;

    memset(addr, 0, t->nunits * sizeof *addr);
    for (i = 0; i < n; i++) {
        uint32_t un = libunits_find(t, offs[i]);

        if (un != LIBUNITS_NONE)
            libunits_place(t, addr, un, &at, &ops);
    }
    for (k = 0; k < t->nunits; k++)
        if (addr[k]) {
            bytes += libunits_end(t, k) - libunits_start(t, k);
            nunits++;
        }
    fprintf(out, "%u units, %u bytes:", nunits, bytes);
    for (k = 0; k < t->nunits; k++)
        if (addr[k]) {
            const char *nm = unitname(o, libunits_start(t, k), libunits_end(t, k));

            if (nm)
                fprintf(out, " %s", nm);
            else
                fprintf(out, " $%X-$%X", libunits_start(t, k), libunits_end(t, k));
        }
    fputc('\n', out);
}

int lumake_report(const struct libunits *t, const struct lumake_objects *o,
                  const struct lumake_lib *lib, FILE *out)
{
    uint32_t *addr = calloc(t->nunits ? t->nunits : 1, sizeof *addr);
    uint32_t i;

    if (!addr)
        return -1;
    for (i = 0; i < lib->nentries; i++) {
        const struct lumake_entry *e = &lib->entries[i];
        uint32_t offs[64];
        unsigned f, n = 0, m = 0;

        if (!e->nsubs)
            continue;
        for (f = 0; f < e->nsubs && n < 64; f++)
            if (e->subs[f][1] & ~1UL)
                offs[n++] = e->subs[f][1] & ~1UL;
        fprintf(out, "$%04X code: ", e->token);
        closure(t, o, lib, offs, n, addr, out);
        for (f = 0; f < e->nsubs && m < 64; f++) {
            if (e->subs[f][0] & ~1UL)
                offs[m++] = e->subs[f][0] & ~1UL;
            if (e->subs[f][2] & ~1UL && m < 64)
                offs[m++] = e->subs[f][2] & ~1UL;
        }
        if (m) {
            fprintf(out, "$%04X error checks: ", e->token);
            closure(t, o, lib, offs, m, addr, out);
        }
    }
    free(addr);
    return 0;
}

int lumake_match(const struct libunits *t, const struct lumake_lib *lib, FILE *err,
                 const char *name)
{
    uint32_t len = lib->size - lib->codestart;
    uint32_t crc = lumake_crc32(lib->code + lib->codestart, len);
    int ok = 1;

    if (t->libnum != lib->libnum) {
        fprintf(err, "%s: the table is for library %u, the library is %u\n", name,
                (unsigned)t->libnum, (unsigned)lib->libnum);
        ok = 0;
    }
    if (t->codelen != len) {
        fprintf(err, "%s: the table is for $%X bytes of code, the library has $%X\n", name,
                t->codelen, len);
        ok = 0;
    }
    if (t->crc != crc) {
        fprintf(err, "%s: the table is for code of CRC-32 $%08X, the library's is $%08X\n", name,
                t->crc, crc);
        ok = 0;
    }
    return ok && libunits_match(t, lib->libnum, len, &crc);
}
