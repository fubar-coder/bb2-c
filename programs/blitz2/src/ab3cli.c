/*
 * ab3cli.c - AB3 mode in a command-line run of blitz2-ab3 (clirun.c, the
 * extension points ext_cli* of ext.h; change ab3-mode-g2, design D3):
 *   - a text source in AB3 mode is loaded as AmiBlitz3 loads it
 *     (shared/tokenizer: AmiBlitz3's tokeniser with the compiler's token
 *     list, its embedded header as empty lines, lines cut at 250
 *     characters; a byte from $80 in a string or a comment as the literal
 *     character $90 byte, so that the compiled string holds the byte,
 *     rules TOKENIZER_RULES_AB3_LIT, spec ab3-compat/strings),
 *   - the options of a source with AmiBlitz3's embedded header are the
 *     header's; a companion .xtra in AmiBlitz3's binary format is not
 *     used (a note), in both modes,
 *   - an include of text in AB3 mode is tokenised as AmiBlitz3 tokenises
 *     an include (its embedded header as empty lines, no line cut).
 */
#include <exec/memory.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include "edstub.h"
#include "clirun.h"
#include "ext.h"
#include "ab3job.h"
#include "xtra.h"
#include "state.h"
#include "tokit.h"
#include "tokenizer.h"

/* ---------------------------------------------------------------------
 * AmiBlitz3's tokeniser (shared/tokenizer, change ab3-mode-g2 design D3)
 * for the main source and the includes of text
 * ------------------------------------------------------------------- */
#define NBUCKET 4096                    /* hash buckets of the token list */

static struct tokenizer tz;
static struct tokenizer_entry *tzentry;
static uint16_t *tzbucket;
static ULONG tzcap;

static void ab3_freetokenizer(void)
{
    if (tzentry)
        FreeMem(tzentry, tzcap * sizeof *tzentry);
    if (tzbucket)
        FreeMem(tzbucket, NBUCKET * sizeof *tzbucket);
    tzentry = 0;
    tzbucket = 0;
}

/* the compiler's token list (its own tokens, then the libraries': the
   order of AmiBlitz3's preproc_QueryTokens), once; 0 if out of memory
   (reported) */
static int ab3_tokenizer(void)
{
    const struct tokennode *t;
    ULONG n = 0;

    if (tzentry)
        return 1;
    for (t = tokens; t; t = t->next)
        n++;
    tzcap = n ? n : 1;
    tzentry = AllocMem(tzcap * sizeof *tzentry, MEMF_PUBLIC);
    tzbucket = AllocMem(NBUCKET * sizeof *tzbucket, MEMF_PUBLIC);
    if (!tzentry || !tzbucket
        || tokenizer_init(&tz, TOKENIZER_RULES_AB3_LIT, tzentry, tzcap, tzbucket, NBUCKET)) {
        ab3_freetokenizer();
        cli_report("out of memory");
        return 0;
    }
    for (t = tokens; t; t = t->next)
        tokenizer_add(&tz, (const uint8_t *)t->name, edstub_strlen(t->name),
                      (uint16_t)(t->num | 0x8000));  /* as tokit writes it */
    return 1;
}

/* the text src[0..len) tokenised behind nh empty lines (the embedded
   header AmiBlitz3 skips: the lines keep their numbers), in AllocMem(*out
   + 1) memory; NULL if out of memory (reported) */
static UBYTE *ab3_tokenise(const UBYTE *src, ULONG len, ULONG nh, ULONG *out)
{
    ULONG cap = TOKENIZER_BOUND(len);
    UBYTE *tmp = AllocMem(cap, MEMF_PUBLIC), *mem = 0;
    size_t n = 0;
    ULONG i;

    if (tmp && tokenizer_text(&tz, src, len, tmp, cap, &n) == TOKENIZER_OK
        && (mem = AllocMem(nh + n + 1, MEMF_PUBLIC))) {
        for (i = 0; i < nh; i++)
            mem[i] = 0;
        memcpy(mem + nh, tmp, n);
        mem[nh + n] = 0;
        *out = nh + n;
    } else
        cli_report("out of memory");
    if (tmp)
        FreeMem(tmp, cap);
    return mem;
}

/* the main source as lines of the editor: one block of items */
static UBYTE *srcblock;
static ULONG srcblocklen;

#define ITEMSIZE(k) (((ULONG)lenitem + (k) + 1 + 1) & ~1UL) /* even: next.l */

/* a text source in AB3 mode as AmiBlitz3's LoadSource loads it
   (CLIModeSupport.ab3:437): its embedded header skipped (as empty lines,
   not for .ab2), the rest tokenised, the lines cut at 250 characters.
   1 = loaded (firstitem, numlines), 0 = error (reported) */
static int ab3_loadsource(const struct ab3job *job, const UBYTE *src, ULONG slen)
{
    int how = tokenizer_ab3_source(job->source, edstub_strlen(job->source));
    ULONG hdr = (how & TOKENIZER_AB3_HEADER) ? tokenizer_ab3_header(src, slen) : 0;
    ULONG nh = tokenizer_lines(src, hdr), tlen, n = 0, size = 0, pos;
    struct item *prev = 0, *it;
    UBYTE *tok, *p;
    size_t keep;

    if (!ab3_tokenizer() || !(tok = ab3_tokenise(src + hdr, slen - hdr, nh, &tlen)))
        return 0;
    for (pos = 0; pos < tlen; n++) {
        pos = tokenizer_ab3_mainline_lit(tok, tlen, pos, &keep);
        size += ITEMSIZE(keep);
    }
    if (!n) {                           /* the editor has a line at least */
        n = 1;
        size = ITEMSIZE(0);
    }
    if (n > 65535) {
        cli_report("too many lines");
        FreeMem(tok, tlen + 1);
        return 0;
    }
    if (!(srcblock = AllocMem(size, MEMF_PUBLIC | MEMF_CLEAR))) {
        cli_report("out of memory");
        FreeMem(tok, tlen + 1);
        return 0;
    }
    srcblocklen = size;
    freeall();                          /* donew's line */
    firstitem = (struct item *)srcblock;
    p = srcblock;
    for (pos = 0; pos < tlen || p == srcblock; ) {
        ULONG start = pos;

        if (pos < tlen)
            pos = tokenizer_ab3_mainline_lit(tok, tlen, pos, &keep);
        else
            keep = 0;
        it = (struct item *)p;
        it->lastitem = prev;
        if (prev)
            prev->nextitem = it;
        it->numchars = (UBYTE)(keep + 1);
        memcpy(it->chars, tok + start, keep);
        it->chars[keep] = 0;
        prev = it;
        p += ITEMSIZE(keep);
    }
    numlines = (UWORD)n;
    FreeMem(tok, tlen + 1);
    return 1;
}

/* ---------------------------------------------------------------------
 * the extension points of a command-line run (ext.h)
 * ------------------------------------------------------------------- */
/* in AB3 mode a text source as AmiBlitz3 loads it */
BOOL ext_cliload(const struct ab3job *job, int *ok)
{
    UBYTE *src;
    LONG slen;
    int type;

    if (job->mode != XTRA_MODE_AB3)
        return FALSE;
    if (!(src = cli_readfile(job->source, &slen))) {
        cli_report(slen ? "cannot read the source" : "cannot open the source");
        *ok = 0;
        return TRUE;
    }
    type = xtra_detect(src, (size_t)slen, job->source);
    if (type == XTRA_T_AB3 || type == XTRA_T_TEXT) {
        *ok = ab3_loadsource(job, src, (ULONG)slen);
        cli_freefile(src, slen);
        return TRUE;
    }
    cli_freefile(src, slen);
    return FALSE;                       /* a tokenised source: as TED */
}

/* AmiBlitz3's embedded header: its options (none without one); a
   companion .xtra in AmiBlitz3's binary format: not used */
int ext_clioptions(const struct ab3job *job, const UBYTE *src, LONG slen, int type,
                   const UBYTE *xb, LONG xlen, const char *xtraname, struct xtra *x)
{
    static struct xtra_error e;

    if (type == XTRA_T_AB3) {
        if (xtra_load(x, type, src, (size_t)slen, 0, 0, &e)) {
            cli_xtraerror(job->source, &e);
            return -1;
        }
        return x->ab3.header ? 1 : 2;   /* without one: the compiler's own */
    }
    if (xb && xtra_is_ab3_xtra(xb, (size_t)xlen)) {
        /* AmiBlitz3's binary .xtra (15 switch words): loadxtra would read
           its buffer sizes 2 bytes late and xtra_load refuses it; it is not
           loaded (AmiBlitz3 drops tokenised sources, docs/formats.md 7),
           the compiler's own options are used */
        cli_say(xtraname);
        cli_say(": AmiBlitz3's format, its options are not used\n");
        return 2;
    }
    return 0;
}

/* an include of text in AB3 mode as AmiBlitz3's read_includeline
   tokenises it (AmiBlitz3.ab3:19412): its embedded header skipped (as
   *nh empty lines), no line cut */
BOOL ext_clitokfile(const struct ab3job *job, const char *name, ULONG *len, ULONG *nh, UBYTE **lines)
{
    LONG flen;
    UBYTE *src;
    ULONG hdr;

    if (job->mode != XTRA_MODE_AB3)
        return FALSE;
    *lines = 0;
    if (!(src = cli_readfile(name, &flen))) {
        cli_report(flen ? "cannot read the include" : "cannot open the include");
        return TRUE;
    }
    hdr = tokenizer_ab3_incheader(src, (ULONG)flen);
    *nh = tokenizer_lines(src, hdr);
    if (ab3_tokenizer())
        *lines = ab3_tokenise(src + hdr, (ULONG)flen - hdr, *nh, len);
    cli_freefile(src, flen);
    return TRUE;
}

/* the lines of ext_cliload and the tokeniser go */
BOOL ext_clidone(const struct ab3job *job)
{
    BOOL mine = srcblock != 0;

    (void)job;
    if (srcblock) {
        FreeMem(srcblock, srcblocklen);
        srcblock = 0;
    }
    ab3_freetokenizer();
    return mine;
}
