/*
 * wbicon.c - Workbench icons: read, change, write (wbicon.h).
 */
#include "wbicon.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* offsets in the DiskObject */
enum {
    O_MAGIC = 0,
    O_VERSION = 2,
    O_GADGET_RENDER = 4 + 18,
    O_SELECT_RENDER = 4 + 22,
    O_USERDATA = 4 + 40,
    O_TYPE = 48,
    O_TOOL = 50,
    O_TOOLTYPES = 54,
    O_X = 58,
    O_Y = 62,
    O_DRAWER = 66,
    O_TOOLWINDOW = 70,
    O_STACK = 74
};

/* the value written into a pointer of a part that is stored (only "not
 * NULL" counts; a pointer read keeps its value) */
#define STORED 0x00000001u

static uint32_t get16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t get32(const uint8_t *p) { return get16(p) << 16 | get16(p + 2); }
static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void put32(uint8_t *p, uint32_t v) { put16(p, v >> 16); put16(p + 2, v); }

static int fail(char *err, size_t errlen, const char *fmt, ...)
{
    va_list ap;

    if (err && errlen) {
        va_start(ap, fmt);
        vsnprintf(err, errlen, fmt, ap);
        va_end(ap);
    }
    return -1;
}

static size_t planes_size(const uint8_t *image)
{
    size_t w = get16(image + 4), h = get16(image + 6), d = get16(image + 8);
    return (w + 15) / 16 * 2 * h * d;
}

/* a text of the file at *pos: a long with its length (the 0 included), the
 * bytes; NULL on an error (message in err) */
static char *read_text(const uint8_t *data, size_t size, size_t *pos, const char *what, char *err,
                       size_t errlen)
{
    size_t at = *pos, len;
    char *s;

    if (size - at < 4) {
        fail(err, errlen, "%s at offset %zu: cut off (no length)", what, at);
        return NULL;
    }
    len = get32(data + at);
    if (len == 0 || len > size - at - 4) {
        fail(err, errlen, "%s at offset %zu: length %zu does not fit the file (%zu bytes)", what, at,
             len, size);
        return NULL;
    }
    if (data[at + 4 + len - 1] != 0 || memchr(data + at + 4, 0, len - 1)) {
        fail(err, errlen, "%s at offset %zu: not a text of %zu bytes ending in its 0", what, at, len);
        return NULL;
    }
    if (!(s = malloc(len))) {
        fail(err, errlen, "no memory");
        return NULL;
    }
    memcpy(s, data + at + 4, len);
    *pos = at + 4 + len;
    return s;
}

int wbicon_read(const uint8_t *data, size_t size, struct wbicon *icon, char *err, size_t errlen)
{
    size_t pos = WBICON_HEADER_SIZE;
    int i;

    memset(icon, 0, sizeof *icon);
    if (size < WBICON_HEADER_SIZE)
        return fail(err, errlen, "%zu bytes: shorter than a DiskObject (%d bytes)", size,
                    WBICON_HEADER_SIZE);
    if (get16(data + O_MAGIC) != 0xE310)
        return fail(err, errlen, "magic 0x%04X, not 0xE310 (no icon)", (unsigned)get16(data + O_MAGIC));
    if (get16(data + O_VERSION) != 1)
        return fail(err, errlen, "version %u, not 1", (unsigned)get16(data + O_VERSION));
    memcpy(icon->header, data, WBICON_HEADER_SIZE);
    icon->type = data[O_TYPE];
    icon->x = (int32_t)get32(data + O_X);
    icon->y = (int32_t)get32(data + O_Y);
    icon->stack = get32(data + O_STACK);

    if (get32(data + O_DRAWER)) {
        if (size - pos < WBICON_DRAWER_SIZE)
            return fail(err, errlen, "the drawer data at offset %zu: cut off", pos);
        icon->has_drawer = 1;
        memcpy(icon->drawer, data + pos, WBICON_DRAWER_SIZE);
        pos += WBICON_DRAWER_SIZE;
    }
    for (i = 0; i < 2; i++) {
        size_t n;

        if (!get32(data + (i ? O_SELECT_RENDER : O_GADGET_RENDER))) {
            if (!i)
                return fail(err, errlen, "no image (GadgetRender is NULL)");
            continue;
        }
        if (size - pos < WBICON_IMAGE_SIZE)
            return fail(err, errlen, "image %d at offset %zu: cut off", i + 1, pos);
        n = planes_size(data + pos);
        if (!n)
            return fail(err, errlen, "image %d at offset %zu: no planes (%ux%u, depth %u)", i + 1, pos,
                        (unsigned)get16(data + pos + 4), (unsigned)get16(data + pos + 6),
                        (unsigned)get16(data + pos + 8));
        if (size - pos - WBICON_IMAGE_SIZE < n)
            return fail(err, errlen, "image %d at offset %zu: its %zu bytes of planes are cut off",
                        i + 1, pos, n);
        if (!(icon->image[i] = malloc(WBICON_IMAGE_SIZE + n)))
            return fail(err, errlen, "no memory");
        memcpy(icon->image[i], data + pos, WBICON_IMAGE_SIZE + n);
        icon->image_size[i] = WBICON_IMAGE_SIZE + n;
        pos += WBICON_IMAGE_SIZE + n;
    }
    if (get32(data + O_TOOL) && !(icon->tool = read_text(data, size, &pos, "the default tool", err, errlen)))
        return -1;
    if (get32(data + O_TOOLTYPES)) {
        size_t n;

        if (size - pos < 4)
            return fail(err, errlen, "the tool types at offset %zu: cut off (no count)", pos);
        n = get32(data + pos);
        if (n < 4 || n % 4 || n / 4 - 1 > (size - pos) / 5)
            return fail(err, errlen, "the tool types at offset %zu: count field %zu is not (N+1)*4 "
                        "for the file", pos, n);
        pos += 4;
        n = n / 4 - 1;
        if (!(icon->tooltypes = calloc(n + 1, sizeof *icon->tooltypes)))
            return fail(err, errlen, "no memory");
        for (icon->ntooltypes = 0; icon->ntooltypes < n; icon->ntooltypes++) {
            char what[40];

            snprintf(what, sizeof what, "tool type %zu", icon->ntooltypes + 1);
            if (!(icon->tooltypes[icon->ntooltypes] = read_text(data, size, &pos, what, err, errlen)))
                return -1;
        }
    }
    if (get32(data + O_TOOLWINDOW)
        && !(icon->toolwindow = read_text(data, size, &pos, "the tool window", err, errlen)))
        return -1;
    /* DrawerData2: announced by UserData, or (icon.library of 3.1 writes
       it so) exactly its 6 bytes left behind the drawer data */
    if (icon->has_drawer
        && ((get32(data + O_USERDATA) & 0xFF) >= 1 || size - pos == WBICON_DRAWER2_SIZE)) {
        if (size - pos < WBICON_DRAWER2_SIZE)
            return fail(err, errlen, "the drawer data of 2.0 at offset %zu: cut off", pos);
        icon->has_drawer2 = 1;
        memcpy(icon->drawer2, data + pos, WBICON_DRAWER2_SIZE);
        pos += WBICON_DRAWER2_SIZE;
    }
    if (pos != size)
        return fail(err, errlen, "%zu bytes after the icon's last part (offset %zu)", size - pos, pos);
    return 0;
}

static void put_text(uint8_t **p, const char *s)
{
    size_t len = strlen(s) + 1;

    put32(*p, (uint32_t)len);
    memcpy(*p + 4, s, len);
    *p += 4 + len;
}

/* keep a pointer read from the file, else STORED; 0 when the part is not stored */
static void put_ptr(uint8_t *h, int at, int stored)
{
    put32(h + at, !stored ? 0 : get32(h + at) ? get32(h + at) : STORED);
}

int wbicon_write(const struct wbicon *icon, uint8_t **out, size_t *size)
{
    size_t n = WBICON_HEADER_SIZE, i;
    uint8_t *buf, *p;

    if (icon->has_drawer)
        n += WBICON_DRAWER_SIZE;
    n += icon->image_size[0] + icon->image_size[1];
    if (icon->tool)
        n += 4 + strlen(icon->tool) + 1;
    if (icon->tooltypes) {
        n += 4;
        for (i = 0; i < icon->ntooltypes; i++)
            n += 4 + strlen(icon->tooltypes[i]) + 1;
    }
    if (icon->toolwindow)
        n += 4 + strlen(icon->toolwindow) + 1;
    if (icon->has_drawer && icon->has_drawer2)
        n += WBICON_DRAWER2_SIZE;
    if (!(buf = p = malloc(n)))
        return -1;

    memcpy(p, icon->header, WBICON_HEADER_SIZE);
    put16(p + O_MAGIC, 0xE310);
    put16(p + O_VERSION, 1);
    p[O_TYPE] = (uint8_t)icon->type;
    put_ptr(p, O_GADGET_RENDER, icon->image[0] != NULL);
    put_ptr(p, O_SELECT_RENDER, icon->image[1] != NULL);
    put_ptr(p, O_TOOL, icon->tool != NULL);
    put_ptr(p, O_TOOLTYPES, icon->tooltypes != NULL);
    put_ptr(p, O_DRAWER, icon->has_drawer);
    put_ptr(p, O_TOOLWINDOW, icon->toolwindow != NULL);
    put32(p + O_X, (uint32_t)icon->x);
    put32(p + O_Y, (uint32_t)icon->y);
    put32(p + O_STACK, icon->stack);
    if (!(icon->has_drawer && icon->has_drawer2))
        put32(p + O_USERDATA, get32(p + O_USERDATA) & ~0xFFu);
    p += WBICON_HEADER_SIZE;

    if (icon->has_drawer) {
        memcpy(p, icon->drawer, WBICON_DRAWER_SIZE);
        p += WBICON_DRAWER_SIZE;
    }
    for (i = 0; i < 2; i++)
        if (icon->image[i]) {
            memcpy(p, icon->image[i], icon->image_size[i]);
            p += icon->image_size[i];
        }
    if (icon->tool)
        put_text(&p, icon->tool);
    if (icon->tooltypes) {
        put32(p, (uint32_t)(icon->ntooltypes + 1) * 4);
        p += 4;
        for (i = 0; i < icon->ntooltypes; i++)
            put_text(&p, icon->tooltypes[i]);
    }
    if (icon->toolwindow)
        put_text(&p, icon->toolwindow);
    if (icon->has_drawer && icon->has_drawer2) {
        memcpy(p, icon->drawer2, WBICON_DRAWER2_SIZE);
        p += WBICON_DRAWER2_SIZE;
    }
    *out = buf;
    *size = n;
    return 0;
}

static void free_tooltypes(struct wbicon *icon)
{
    size_t i;

    if (icon->tooltypes)
        for (i = 0; i < icon->ntooltypes; i++)
            free(icon->tooltypes[i]);
    free(icon->tooltypes);
    icon->tooltypes = NULL;
    icon->ntooltypes = 0;
}

void wbicon_free(struct wbicon *icon)
{
    free(icon->image[0]);
    free(icon->image[1]);
    free(icon->tool);
    free(icon->toolwindow);
    free_tooltypes(icon);
    icon->image[0] = icon->image[1] = NULL;
    icon->image_size[0] = icon->image_size[1] = 0;
    icon->tool = icon->toolwindow = NULL;
}

void wbicon_drawer_window(uint8_t d[WBICON_DRAWER_SIZE])
{
    memset(d, 0, WBICON_DRAWER_SIZE);
    put16(d + 0, 50);           /* LeftEdge */
    put16(d + 2, 30);           /* TopEdge */
    put16(d + 4, 400);          /* Width */
    put16(d + 6, 120);          /* Height */
    d[8] = d[9] = 0xFF;         /* DetailPen, BlockPen: the screen's */
    put32(d + 14, 0x0240027F);  /* Flags: sizing, dragging, depth, close, ... */
    put16(d + 36, 90);          /* MinWidth */
    put16(d + 38, 40);          /* MinHeight */
    put16(d + 40, 0xFFFF);      /* MaxWidth */
    put16(d + 42, 0xFFFF);      /* MaxHeight */
    put16(d + 44, 1);           /* Type: WBENCHSCREEN */
    /* dd_CurrentX/Y (48, 52): 0, the scroll position */
}

int wbicon_set_type(struct wbicon *icon, int type)
{
    if (type < WBICON_DISK || type > WBICON_APPICON)
        return -1;
    icon->type = type;
    if (type == WBICON_DISK || type == WBICON_DRAWER || type == WBICON_GARBAGE) {
        if (!icon->has_drawer) {
            wbicon_drawer_window(icon->drawer);
            icon->has_drawer = 1;
        }
    } else {
        icon->has_drawer = icon->has_drawer2 = 0;
    }
    return 0;
}

int wbicon_set_tool(struct wbicon *icon, const char *tool)
{
    char *s = NULL;

    if (tool && !(s = strdup(tool)))
        return -1;
    free(icon->tool);
    icon->tool = s;
    return 0;
}

int wbicon_set_tooltypes(struct wbicon *icon, const char *const *tooltypes, size_t n)
{
    size_t i;

    free_tooltypes(icon);
    if (!n)
        return 0;
    if (!(icon->tooltypes = calloc(n + 1, sizeof *icon->tooltypes)))
        return -1;
    for (i = 0; i < n; i++) {
        if (!(icon->tooltypes[i] = strdup(tooltypes[i]))) {
            icon->ntooltypes = i;
            return -1;
        }
    }
    icon->ntooltypes = n;
    return 0;
}

static const char *const type_names[] = {
    NULL, "disk", "drawer", "tool", "project", "garbage", "device", "kick", "appicon"
};

const char *wbicon_type_name(int type)
{
    return type >= WBICON_DISK && type <= WBICON_APPICON ? type_names[type] : "?";
}

int wbicon_type_of(const char *name)
{
    int t;

    for (t = WBICON_DISK; t <= WBICON_APPICON; t++)
        if (!strcmp(name, type_names[t]))
            return t;
    return -1;
}

int wbicon_image_dims(const struct wbicon *icon, int i, int *width, int *height, int *depth)
{
    const uint8_t *im = i == 0 || i == 1 ? icon->image[i] : NULL;

    if (!im)
        return 0;
    *width = (int)get16(im + 4);
    *height = (int)get16(im + 6);
    *depth = (int)get16(im + 8);
    return 1;
}

/* gadget fields in the DiskObject (the Gadget starts at offset 4) */
enum {
    O_GADGET_WIDTH = 4 + 8,
    O_GADGET_HEIGHT = 4 + 10,
    O_GADGET_FLAGS = 4 + 12,
    O_GADGET_ACTIVATION = 4 + 14,
    O_GADGET_TYPE = 4 + 16
};

/* Gadget Flags: GADGIMAGE, GADGHCOMP (0) or GADGHIMAGE; Activation
   RELVERIFY | GADGIMMEDIATE; GadgetType BOOLGADGET: as in the original
   icons of archive/sources/ */
#define GADGIMAGE 0x0004u
#define GADGHIMAGE 0x0002u

int wbicon_grid_image(const char *text, size_t len, uint8_t **image, size_t *size, char *err,
                      size_t errlen)
{
    size_t at = 0, line = 0, width = 0, height = 0, n, row;
    size_t bpr; /* bytes per row of a plane */
    uint8_t *im;

    *image = NULL;
    *size = 0;
    /* first pass: the size, and every row checked */
    while (at < len) {
        const char *s = text + at, *e = memchr(s, '\n', len - at);
        size_t w = e ? (size_t)(e - s) : len - at, x;

        line++;
        at += w + (e != NULL);
        if (w && s[0] == ';')
            continue;
        for (x = 0; x < w; x++)
            if (!strchr(".123", s[x]) || !s[x])
                return fail(err, errlen, "line %zu, column %zu: unknown character 0x%02X "
                            "(a pixel is . 1 2 3)", line, x + 1, (unsigned)(unsigned char)s[x]);
        if (!height)
            width = w;
        if (w != width)
            return fail(err, errlen, "line %zu: %zu pixels, not %zu (the first row's)", line, w, width);
        if (!w)
            return fail(err, errlen, "line %zu: an empty row", line);
        if (++height > WBICON_GRID_MAX || width > WBICON_GRID_MAX)
            return fail(err, errlen, "line %zu: larger than %d x %d pixels", line, WBICON_GRID_MAX,
                        WBICON_GRID_MAX);
    }
    if (!height)
        return fail(err, errlen, "no row of pixels");
    bpr = (width + 15) / 16 * 2;
    n = WBICON_IMAGE_SIZE + bpr * height * 2;
    if (!(im = calloc(1, n)))
        return fail(err, errlen, "no memory");
    put16(im + 4, (uint32_t)width);
    put16(im + 6, (uint32_t)height);
    put16(im + 8, 2);               /* Depth */
    put32(im + 10, STORED);         /* ImageData: the planes follow */
    im[14] = 3;                     /* PlanePick */
    /* second pass: the planes */
    for (at = 0, row = 0; at < len;) {
        const char *s = text + at, *e = memchr(s, '\n', len - at);
        size_t w = e ? (size_t)(e - s) : len - at, x;

        at += w + (e != NULL);
        if (w && s[0] == ';')
            continue;
        for (x = 0; x < w; x++) {
            int pen = s[x] == '.' ? 0 : s[x] - '0';
            size_t byte = WBICON_IMAGE_SIZE + row * bpr + x / 8;

            if (pen & 1)
                im[byte] |= (uint8_t)(0x80 >> x % 8);
            if (pen & 2)
                im[byte + bpr * height] |= (uint8_t)(0x80 >> x % 8);
        }
        row++;
    }
    *image = im;
    *size = n;
    return 0;
}

int wbicon_new(struct wbicon *icon, int type)
{
    memset(icon, 0, sizeof *icon);
    put16(icon->header + O_MAGIC, 0xE310);
    put16(icon->header + O_VERSION, 1);
    put16(icon->header + O_GADGET_FLAGS, GADGIMAGE);
    put16(icon->header + O_GADGET_ACTIVATION, 0x0003);
    put16(icon->header + O_GADGET_TYPE, 0x0001);
    icon->x = icon->y = WBICON_NO_POSITION;
    return wbicon_set_type(icon, type);
}

int wbicon_set_images(struct wbicon *icon, uint8_t *image, size_t size, uint8_t *selected,
                      size_t selected_size, char *err, size_t errlen)
{
    if (selected && (get16(selected + 4) != get16(image + 4) || get16(selected + 6) != get16(image + 6)))
        return fail(err, errlen, "the selected image is %ux%u, the first %ux%u",
                    (unsigned)get16(selected + 4), (unsigned)get16(selected + 6),
                    (unsigned)get16(image + 4), (unsigned)get16(image + 6));
    free(icon->image[0]);
    free(icon->image[1]);
    icon->image[0] = image;
    icon->image_size[0] = size;
    icon->image[1] = selected;
    icon->image_size[1] = selected ? selected_size : 0;
    put16(icon->header + O_GADGET_WIDTH, get16(image + 4));
    put16(icon->header + O_GADGET_HEIGHT, get16(image + 6) + 1);
    put16(icon->header + O_GADGET_FLAGS,
          (get16(icon->header + O_GADGET_FLAGS) & ~0x0003u) | GADGIMAGE | (selected ? GADGHIMAGE : 0));
    return 0;
}
