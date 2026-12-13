/*
 * wbicon.h - Workbench icons (".info" files, the DiskObject of
 * workbench/workbench.h as icon.library reads and writes it, AmigaOS 1.3
 * on): read one into a structure, change its type, default tool, tool
 * types, position and stack, write it again.  The release's icons are made
 * from the original icons of archive/sources/ this way (cmake/release,
 * tools/wbicon).
 *
 * The file, big-endian: the DiskObject (78 bytes: magic 0xE310, version 1,
 * the Gadget, do_Type, the pointers DefaultTool, ToolTypes, DrawerData,
 * ToolWindow, which only say whether the part is stored, CurrentX/Y,
 * StackSize); the DrawerData (56 bytes: a NewWindow and CurrentX/Y) when
 * its pointer is set; the Image of GadgetRender (20 bytes and its planes)
 * and that of SelectRender when its pointer is set; the default tool (a
 * length with its 0, the text); the tool types (a long (N+1)*4, then N
 * texts as the default tool); the tool window (a text); after DrawerData
 * of an icon whose gadget UserData is 1 (WB_DISKREVISION, 2.0) the 6
 * bytes of DrawerData2 (also read when exactly 6 bytes are left: the
 * icons of 3.1's icon.library with UserData 0 have them).  Nothing may follow (the read refuses an icon with
 * bytes behind its parts: NewIcons and colour icons are not read).
 */
#ifndef WBICON_H
#define WBICON_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* do_Type */
enum {
    WBICON_DISK = 1,
    WBICON_DRAWER = 2,
    WBICON_TOOL = 3,
    WBICON_PROJECT = 4,
    WBICON_GARBAGE = 5,
    WBICON_DEVICE = 6,
    WBICON_KICK = 7,
    WBICON_APPICON = 8
};

/* do_CurrentX/Y of an icon that Workbench places itself */
#define WBICON_NO_POSITION ((int32_t)0x80000000)

/* the bytes of each part */
#define WBICON_HEADER_SIZE 78
#define WBICON_DRAWER_SIZE 56
#define WBICON_DRAWER2_SIZE 6
#define WBICON_IMAGE_SIZE 20

struct wbicon {
    uint8_t header[WBICON_HEADER_SIZE]; /* as read: the gadget and the rest; the fields
                                           below are written over it */
    int type;                           /* do_Type */
    int32_t x, y;                       /* do_CurrentX/Y */
    uint32_t stack;                     /* do_StackSize */
    int has_drawer;
    uint8_t drawer[WBICON_DRAWER_SIZE];
    int has_drawer2;
    uint8_t drawer2[WBICON_DRAWER2_SIZE];
    uint8_t *image[2];                  /* the Image structure and its planes, NULL = none */
    size_t image_size[2];
    char *tool;                         /* the default tool, NULL = none */
    char **tooltypes;                   /* NULL = none stored */
    size_t ntooltypes;
    char *toolwindow;                   /* NULL = none */
};

/**
 * @brief Read an icon file.
 * @param data    the file's bytes
 * @param size    their count
 * @param icon    out: the icon (wbicon_free it, also after an error)
 * @param err     the message of an error (names the part and the offset)
 * @param errlen  the size of err
 * @return 0 = read, -1 = no icon (wrong magic or version, a part cut off,
 *         a text without its 0 or longer than its part, an image without
 *         planes, bytes after the last part)
 */
int wbicon_read(const uint8_t *data, size_t size, struct wbicon *icon, char *err, size_t errlen);

/**
 * @brief Write an icon file.
 * @param icon  the icon
 * @param out   out: the bytes (malloc'd, free it)
 * @param size  out: their count
 * @return 0 = written, -1 = no memory
 */
int wbicon_write(const struct wbicon *icon, uint8_t **out, size_t *size);

/** @brief Free what wbicon_read and the setters allocated (the structure itself stays). */
void wbicon_free(struct wbicon *icon);

/**
 * @brief Make the icon one of TYPE: a disk or drawer icon gets a drawer
 *        window (wbicon_drawer_window) when it has none; other types lose
 *        theirs (and DrawerData2).
 * @return 0, -1 = TYPE unknown
 */
int wbicon_set_type(struct wbicon *icon, int type);

/**
 * @brief The drawer window of a disk or drawer icon made here: at 50,30,
 *        400 x 120 pixels, the flags of Workbench 1.3's drawer windows
 *        (sizing, dragging, depth, close gadgets), on the Workbench screen.
 */
void wbicon_drawer_window(uint8_t drawer[WBICON_DRAWER_SIZE]);

/** @brief Set the default tool (NULL: none); -1 = no memory. */
int wbicon_set_tool(struct wbicon *icon, const char *tool);

/** @brief Set the tool types (N texts; n = 0: none stored); -1 = no memory. */
int wbicon_set_tooltypes(struct wbicon *icon, const char *const *tooltypes, size_t n);

/** @brief The name of a do_Type ("disk", "project", ...), "?" for others. */
const char *wbicon_type_name(int type);

/** @brief The do_Type of a name of wbicon_type_name, -1 for others. */
int wbicon_type_of(const char *name);

/** @brief Width, height and depth of image I (0 or 1); 0 = there is none. */
int wbicon_image_dims(const struct wbicon *icon, int i, int *width, int *height, int *depth);

/* the largest image a grid may give (wbicon_grid_image), each way */
#define WBICON_GRID_MAX 256

/**
 * @brief An image drawn as text: a pixel grid, one character per pixel,
 *        one line per row, in the 4 pens of a 2-plane icon:
 *        `.` pen 0 (the background: blue on Workbench 1.3, grey on 3.1),
 *        `1` pen 1 (white; 3.1: black), `2` pen 2 (black; 3.1: white),
 *        `3` pen 3 (orange; 3.1: blue).  A line that starts with `;` is a
 *        comment; the last line may end without its newline.  Every row
 *        has the first row's width; at most WBICON_GRID_MAX pixels each way.
 * @param text    the grid
 * @param len     its bytes
 * @param image   out: the Image structure (20 bytes: at 0,0, depth 2,
 *                PlanePick 3) and its planes (malloc'd, free it)
 * @param size    out: their bytes
 * @param err     the message of an error (names the line and the column)
 * @param errlen  the size of err
 * @return 0 = made, -1 = no grid (no row, a row of another width, an
 *         unknown character, too large, no memory)
 */
int wbicon_grid_image(const char *text, size_t len, uint8_t **image, size_t *size, char *err,
                      size_t errlen);

/**
 * @brief A new icon of TYPE (wbicon_set_type) without images, tool, tool
 *        types or position (Workbench places it), stack 0; the gadget a
 *        boolean gadget as in Workbench's icons.  Give it its images with
 *        wbicon_set_images before writing it.
 * @return 0, -1 = TYPE unknown
 */
int wbicon_new(struct wbicon *icon, int type);

/**
 * @brief Give the icon its images (taken over: wbicon_free frees them,
 *        also those it had): the gadget gets the size of the first, its
 *        height one more (as the original icons of archive/sources/ have
 *        it), and is highlighted with the second image or, without one,
 *        by complementing the first.
 * @param image          the first image (an Image and its planes, as
 *                       wbicon_grid_image makes it)
 * @param selected       the image of the selected icon, NULL = none
 * @return 0, -1 = the selected image has another size than the first
 *         (nothing taken over; the message in err)
 */
int wbicon_set_images(struct wbicon *icon, uint8_t *image, size_t size, uint8_t *selected,
                      size_t selected_size, char *err, size_t errlen);

#ifdef __cplusplus
}
#endif

#endif
