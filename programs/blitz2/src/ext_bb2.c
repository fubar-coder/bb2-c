/*
 * ext_bb2.c - blitz2's implementation of the extension points (ext.h):
 * BB2 mode only.  No logic: every point handles nothing, so the chunk
 * files do what blitz2.s does; the data are BB2's.  The bodies are in
 * ext_bb2.h: with AB3 mode on, this file defines them out of line
 * (blitz2-ab3 links the AB3 modules, ab3*.c, instead); with AB3 mode off,
 * ext.h has already included them as static inline functions and this
 * file adds nothing.  The warnings (ext_warnsets, ext_warning) and the
 * includes (ext_incopen, ext_readinc, ext_incline, ext_incdone,
 * ext_errpos) are the editor's (ext_bb2ed.c) or the command line's of
 * blitz2-compiler (compargs.c, cliinc.c).
 */
#include "blitz2.h"
#include "ext_bb2.h"
