/*
 * direct.c - the direct binding of the headless editor (edstub.h): the
 * services (services.c) linked with the compiler library into one
 * program.  The editor's session of b2host.h (ed_init, ed_main,
 * ed_exit) and the compiler's calls as calls of b2api.h.  Compiled with
 * the compiler's options and linked with libnix (tedstub-c,
 * blitz2-compiler, blitz2-ab3).
 */
#include <setjmp.h>
#include <string.h>
#include <exec/types.h>
#include "b2api.h"
#include "edstub.h"

/* the main entry's frame for edstub_abort */
static jmp_buf mainjmp;

/* where blitz2.s loads blitz2:ted: the frame instead, then the
   program's set-up */
BOOL ed_init(void)
{
    if (!edstub_open())
        return FALSE;
    edstub_init();
    return TRUE;
}

/* the frame is closed behind main (or by an abort); nothing is left */
void ed_exit(void)
{
    edstub_close();
}

/* the editor's main loop: the program's main */
void ed_main(char *file)
{
    if (!setjmp(mainjmp))
        edstub_run(file);
}

void edstub_abort(void)
{
    longjmp(mainjmp, 1);
}

/* no announcement: the compiler always calls ed_progress */
void edstub_set_progress(int on)
{
    (void)on;
}

/* the compiler does not use the bitmap: ed_progress draws into it */
void edstub_bind_bitmap(UBYTE *bitmap, UWORD bmapmul)
{
    (void)bitmap;
    (void)bmapmul;
}

/* ---------------------------------------------------------------------
 * the compiler's calls
 * ------------------------------------------------------------------- */
WORD edstub_menu(UWORD item, APTR first, UWORD numlines)
{
    return (WORD)b2_menu(item, (struct editem *)first, numlines);
}

void edstub_loadxtra(BPTR fh)
{
    b2_loadxtra(fh);
}

void edstub_savextra(BPTR fh)
{
    b2_savextra(fh);
}

APTR edstub_tokens(void)
{
    return b2_toklist();
}

void edstub_chars(UBYTE chars[4])
{
    memcpy(chars, b2_chars, 4);
}
