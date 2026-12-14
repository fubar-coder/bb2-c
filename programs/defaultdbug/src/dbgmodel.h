/*
 * dbgmodel.h - the text model of the debugger window "Blitz Debugger"
 * (defaultdbug, design D7): what the window shows, row by row, readable by
 * the test drivers (tests/ted-ab/amiga/teddrive.c `dbgtext`,
 * tests/memory/memdrv.c `dbgtext`) through the window's UserData.  The
 * module writes it under Forbid and draws it; a reader copies it under
 * Forbid and checks the magic.
 *
 * Row 0 to nrows - 1: the source rows, the shown line in the middle; row
 * nrows: the message line.  A row's text is what the window shows of the
 * line (cut to the window's columns; the mark's cell not included), mcol
 * the column of the mark in it (-1: none).
 */
#ifndef DBGMODEL_H
#define DBGMODEL_H

#define DBGM_MAGIC 0x44424731UL         /* "DBG1" */
#define DBGM_COLS 160                   /* cells of a row (1280 pixels) */
#define DBGM_ROWS 24                    /* rows, the message line included */

/* the kind of a row */
enum {
    DBGM_EMPTY,                         /* nothing */
    DBGM_LINE,                          /* a source line around the shown one */
    DBGM_CUR,                           /* the line of the current statement */
    DBGM_HIST,                          /* the line of a history entry */
    DBGM_INC,                           /* the Include line of a statement in an included file */
    DBGM_MSG                            /* the message line */
};

struct dbgm_row {
    unsigned char kind;
    unsigned char pad;
    short mcol;
    char text[DBGM_COLS + 2];           /* 0 terminated */
};

struct dbgm {
    unsigned long magic;
    unsigned short nrows;               /* source rows; the message is row nrows */
    unsigned short cols;
    struct dbgm_row row[DBGM_ROWS];
};

#endif
