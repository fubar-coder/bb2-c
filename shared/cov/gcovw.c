/*
 * gcovw.c - the gcov data of instrumented m68k code as a stream file in
 * TEST:cov (gcovw.h).  Not instrumented itself.
 */
#include "gcovw.h"

#include <exec/execbase.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <gcov.h>

#define __NOLIBBASE__
#define EXEC_BASE_NAME (*(struct ExecBase **)4L)
#define DOS_BASE_NAME gcovw_dos
#include <proto/exec.h>
#include <proto/dos.h>
#undef __NOLIBBASE__

#define GCOVW_DIR "TEST:cov"

static struct Library *gcovw_dos;

/* the stream: the file and a buffer of its next bytes (the writer hands
   it a few bytes at a time) */
struct gcovw_out {
    BPTR fh;
    ULONG n;
    UBYTE buf[2048];
};
static struct gcovw_out gcovw_out;

/* the memory __gcov_info_to_gcda asks for (only for value profiles, which
   --coverage has not): a small arena, NULL when it is used up */
static ULONG gcovw_arena[256];
static ULONG gcovw_used;

BOOL GCOVW_CALL gcovw_table_ok(const struct gcovw_table *p)
{
    return p->magic[0] == GCOVW_MAGIC0 && p->magic[1] == GCOVW_MAGIC1 && p->self == p
           && (const UBYTE *)p->end >= (const UBYTE *)(p + 1)
           && (const UBYTE *)p->end - (const UBYTE *)(p + 1) < 0x100000L;
}

static void gcovw_flush(struct gcovw_out *o)
{
    if (o->n && o->fh)
        Write(o->fh, o->buf, (LONG)o->n);
    o->n = 0;
}

static void gcovw_dump(const void *d, unsigned n, void *arg)
{
    struct gcovw_out *o = arg;
    const UBYTE *p = d;

    while (n) {
        ULONG k = sizeof o->buf - o->n;
        if (k > n)
            k = n;
        CopyMem((APTR)p, o->buf + o->n, k);
        o->n += k;
        p += k;
        n -= k;
        if (o->n == sizeof o->buf)
            gcovw_flush(o);
    }
}

static void gcovw_filename(const char *f, void *arg)
{
    __gcov_filename_to_gcfn(f, gcovw_dump, arg);
}

static void *gcovw_allocate(unsigned n, void *arg)
{
    ULONG words = ((ULONG)n + 3) >> 2;

    (void)arg;
    if (words > sizeof gcovw_arena / 4 - gcovw_used)
        return NULL;
    gcovw_used += words;
    return gcovw_arena + gcovw_used - words;
}

/* "TEST:cov/NAME-N.gcs" into buf (64 bytes) */
static void gcovw_name(char *buf, const char *name, ULONG n)
{
    static const char dir[] = GCOVW_DIR "/";
    char digits[12];
    int i = 0, k = 0;

    while (dir[i])
        buf[k++] = dir[i++];
    for (i = 0; name[i] && k < 40; i++)
        buf[k++] = name[i];
    buf[k++] = '-';
    i = 0;
    do {
        digits[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i)
        buf[k++] = digits[--i];
    buf[k++] = '.';
    buf[k++] = 'g';
    buf[k++] = 'c';
    buf[k++] = 's';
    buf[k] = 0;
}

/* a new file TEST:cov/NAME-N.gcs; 0 if TEST:cov is not there */
static BPTR gcovw_open(const char *name)
{
    char path[64];
    BPTR dir, l, fh = 0;
    ULONG n;

    dir = Lock((CONST_STRPTR)GCOVW_DIR, ACCESS_READ);
    if (!dir)
        return 0;
    for (n = 1; n < 100000; n++) {
        gcovw_name(path, name, n);
        l = Lock((CONST_STRPTR)path, ACCESS_READ);
        if (l) {
            UnLock(l);
            continue;
        }
        fh = Open((CONST_STRPTR)path, MODE_NEWFILE);
        break;
    }
    UnLock(dir);
    return fh;
}

/* the gcov data of a valid table into the open stream */
static void gcovw_put(const struct gcovw_table *t)
{
    const struct gcov_info *const *p;

    for (p = (const struct gcov_info *const *)(t + 1); p < t->end && *p; p++) {
        gcovw_used = 0;
        __gcov_info_to_gcda(*p, gcovw_filename, gcovw_dump, gcovw_allocate, &gcovw_out);
    }
}

/* the tables of [from, to) (t: the one table, from and to NULL) into one
   stream file; the number of tables */
static ULONG gcovw_tables(const char *name, const struct gcovw_table *t, const UBYTE *from,
                          const UBYTE *to)
{
    struct Process *pr = (struct Process *)FindTask(NULL);
    APTR win = NULL;
    ULONG n = 0;

    gcovw_dos = OpenLibrary((CONST_STRPTR) "dos.library", 0);
    if (!gcovw_dos)
        return 0;
    /* no requester for a missing TEST: */
    if (pr->pr_Task.tc_Node.ln_Type == NT_PROCESS) {
        win = pr->pr_WindowPtr;
        pr->pr_WindowPtr = (APTR)-1;
    }
    gcovw_out.n = 0;
    gcovw_out.fh = 0;
    if (t) {
        if (gcovw_table_ok(t) && (const void *)t->end != (const void *)(t + 1)
            && (gcovw_out.fh = gcovw_open(name)) != 0) {
            gcovw_put(t);
            n = 1;
        }
    } else {
        const UBYTE *p = (const UBYTE *)(((ULONG)from + 1) & ~1UL);

        for (; p + sizeof(struct gcovw_table) <= to; p += 2) {
            t = (const struct gcovw_table *)p;
            if (t->magic[0] != GCOVW_MAGIC0 || !gcovw_table_ok(t)
                || (const void *)t->end == (const void *)(t + 1))
                continue;           /* no table, or one without data */
            if (!gcovw_out.fh && !(gcovw_out.fh = gcovw_open(name)))
                break;
            gcovw_put(t);
            n++;
        }
    }
    if (gcovw_out.fh) {
        gcovw_flush(&gcovw_out);
        Close(gcovw_out.fh);
        gcovw_out.fh = 0;
    }
    if (pr->pr_Task.tc_Node.ln_Type == NT_PROCESS)
        pr->pr_WindowPtr = win;
    CloseLibrary(gcovw_dos);
    gcovw_dos = NULL;
    return n;
}

void GCOVW_CALL gcovw_write(const char *name, const struct gcovw_table *t)
{
    gcovw_tables(name, t, NULL, NULL);
}

ULONG GCOVW_CALL gcovw_scan(const char *name, const UBYTE *from, const UBYTE *to)
{
    return gcovw_tables(name, NULL, from, to);
}
