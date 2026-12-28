/*
 * systest_strdirect - the string routines of compilerlib ($D61C-$D623,
 * OpenSpec change string-direct-paths: strasg and strcat2 with their
 * global entries, strcmph, strcmpl, streqh, streql) on the Amiga, observed as
 * cases (sysload.h; the expected data libs/tests/expected/systest_strdirect.txt).
 *
 *   systest_strdirect DIR
 *
 * compilerlib is the compiler's own library, linked beside whatever
 * library set a compile loads.  So its C build (compilerlib.obj) runs here
 * in both runs of libs_tests: with memlib, strings2lib and strcomplib of
 * this build and (LIBSET=orig) with those of the CD, and the cases are the
 * same.  Every result is compared with that of the general path, the
 * routines of the same set: the two strings copied behind each other and
 * assigned by stringass/gstringass, and strcomp (check()); written are the
 * allocated length, the characters, whether the memory was reused, the CCR
 * and the kept registers of every call.  A string that was never assigned
 * (address 0) and a second part at an odd place are among the cases; that
 * no routine reads -4(0) or a long at an odd address is checked by the
 * model on the host (libs/tests/host/test_strdirect.cpp).
 */
#include "sysload.h"
#include "rwe/rwemem.h"

/* the entries' indexes from $D600 */
enum { STRASG = 0x1c, STRCAT2 = 0x1e, STRCMPH = 0x20, STRCMPL = 0x21, STREQH = 0x22,
       STREQL = 0x23 };

#define NOMEM 0xffffffffUL              /* never assigned: the variable is 0 */
#define BIG 0x40006UL                   /* more than 64K longs */

static struct regs R, IN;
static UWORD CCR;
static ULONG membase;
static ULONG var[4];                    /* the variables: target, two operands, the general path's */
static UBYTE *work;                     /* the string work area */

#define CALL(code, setup) do {                                              \
        markregs(&R); setup;                                                \
        IN = R;                                                             \
        CCR = callregs(code, &R, 0, 0);                                     \
        obs_kept(&IN, &R); } while (0)

static UBYTE *entry(const char *lib, int i) { return entry_code(getlib(&loaded, lib), i); }

static ULONG hdr(ULONG p, int k) { return ((ULONG *)p)[k]; }
static ULONG slen(ULONG p) { return p ? hdr(p, -1) : 0; }

/* the general path: the characters at the work area to the variable v */
static void general(int global, ULONG *v, ULONG len)
{
    struct regs r;

    markregs(&r);
    r.a[2] = (ULONG)v;
    r.a[3] = (ULONG)work;
    r.a[6] = membase;
    /* the length on the stack is removed by the routine: a stub's frame */
    {
        static const UWORD stub[] = {   /* move.l d7,-(a7) : jsr (a5) : rts */
            0x2f07, 0x4e95, 0x4e75 };
        r.d[7] = len;
        r.a[5] = (ULONG)entry("strings2lib", global);
        CacheClearU();
        callregs((APTR)stub, &r, 0, 0);
    }
}

static void release(ULONG *v, int global)
{
    struct regs r;

    if (*v) {
        markregs(&r);
        r.a[1] = *v - 8;
        callregs(entry("memlib", global ? 3 : 1), &r, 0, 0);
        *v = 0;
    }
}

/* the variable v gets len characters (from the start value `from`), its
   memory `room` more; NOMEM: never assigned */
static void set(ULONG *v, int global, ULONG len, ULONG room, ULONG from)
{
    ULONG i;

    release(v, global);
    if (len == NOMEM)
        return;
    general(global, v, len + room);
    for (i = 0; i < len; i++)
        ((UBYTE *)*v)[i] = (UBYTE)(from + i * 37);
    ((UBYTE *)*v)[len] = 0;
    ((ULONG *)*v)[-1] = len;
}

static ULONG put(UBYTE *d, ULONG p)
{
    ULONG n = slen(p);

    memcpy(d, (APTR)p, n);
    return n;
}

/* one call of the assignment `idx` (and its global entry): a target of tl
   characters (its memory room more), the parts of l0 and l1; alias 1: the
   (first) part is the target.  parts 1: strasg */
static void assign(int idx, int global, ULONG tl, ULONG room, ULONG l0, ULONG l1, int alias, int parts)
{
    static const char *const names[2][2] = {
        { "strasg", "strcat2" }, { "gstrasg", "gstrcat2" } };
    ULONG n, old, cap, a, b, sum0, sum1, i;
    int same;

    ROUT = names[global][(idx - STRASG) / 2];
    sprintf(VEC, "target %ld+%lu, %ld,%ld alias %d", tl, room, l0, parts == 2 ? l1 : 0, alias);
    set(&var[0], global, tl, room, 200);
    set(&var[3], global, tl, room, 200);
    set(&var[1], global, l0, 0, 1);
    set(&var[2], global, l1, 0, 90);
    a = alias ? var[0] : var[1];
    b = var[2];
    /* the general path, on the variable 3, first: the operands as they are */
    n = put(work, a);
    if (parts == 2)
        n += put(work + n, b);
    work[n] = 0;
    general(global, &var[3], n);
    old = var[0];
    cap = old ? hdr(old, -2) : 0;
    for (sum0 = i = 0; i < slen(var[1]); i++)
        sum0 = sum0 * 31 + ((UBYTE *)var[1])[i];
    CALL(entry("compilerlib", idx + global),
         R.a[0] = a; R.a[1] = parts == 2 ? b : R.a[1];
         R.a[2] = (ULONG)&var[0]; R.a[6] = membase);
    for (sum1 = i = 0; i < slen(var[1]); i++)
        sum1 = sum1 * 31 + ((UBYTE *)var[1])[i];
    same = var[0] && slen(var[0]) == n && !memcmp((APTR)var[0], (APTR)var[3], n + 1)
        && sum0 == sum1 && (alias || slen(var[1]) == (l0 == NOMEM ? 0 : l0));
    if (!same)
        printf("%s %s\n", ROUT, VEC);
    check("the general path's string, the operands unchanged", same);
    OBS("alloc'd", hdr(var[0], -2));
    OBSBYTES("characters and 0", (APTR)var[0], slen(var[0]) + 1);
    check("the general path's allocated length", hdr(var[0], -2) == hdr(var[3], -2));
    OBS("reused", old && n <= cap && var[0] == old);
    OBS("a6", R.a[6] - membase);
}

static void test_assign(int global)
{
    static const ULONG lens[] = { NOMEM, 0, 1, 3, 4, 5, 9 };
    static const ULONG tgt[][2] = { { NOMEM, 0 }, { 0, 0 }, { 5, 4 }, { 30, 10 } };
    unsigned i, k, t;

    for (t = 0; t < sizeof tgt / sizeof tgt[0]; t++)
        for (i = 0; i < sizeof lens / sizeof lens[0]; i++) {
            assign(STRASG, global, tgt[t][0], tgt[t][1], lens[i], 0, 0, 1);
            for (k = 0; k < sizeof lens / sizeof lens[0]; k++)
                assign(STRCAT2, global, tgt[t][0], tgt[t][1], lens[i], lens[k], 0, 2);
        }
    for (t = 0; t < sizeof tgt / sizeof tgt[0]; t++)
        assign(STRASG, global, tgt[t][0], tgt[t][1], 1, 0, 1, 1);
    /* more than 64K longs, the second part at an even and an odd place */
    assign(STRASG, global, 3, 0, BIG, 0, 0, 1);
    assign(STRCAT2, global, 3, 0, 4, BIG, 0, 2);
    assign(STRCAT2, global, 3, 0, 3, BIG, 0, 2);
}

/* strcomp on the two strings behind each other in the work area */
static UWORD strcompccr(ULONG a, ULONG b)
{
    static const UWORD stub[] = {   /* move.l d6,-(a7) : move.l d7,-(a7) : jsr (a5) : rts */
        0x2f06, 0x2f07, 0x4e95, 0x4e75 };
    struct regs r;
    ULONG n;

    markregs(&r);
    n = put(work, a);
    n += put(work + n, b);
    r.d[6] = slen(a);
    r.d[7] = slen(b);
    r.a[3] = (ULONG)work + n;
    r.a[5] = (ULONG)entry("strcomplib", 0);
    return callregs((APTR)stub, &r, 0, 0);
}

static void compare(void)
{
    ULONG a = var[1], b = var[2], n = slen(a);
    UWORD want = strcompccr(a, b);

    ROUT = "strcmph";
    CALL(entry("compilerlib", STRCMPH), R.a[0] = a; R.a[1] = b);
    OBS("ccr", CCR);
    check("strcmph: the CCR of strcomp", CCR == want);
    /* the left string in the work area, at an odd address */
    put(work + 1, a);
    ROUT = "strcmpl";
    CALL(entry("compilerlib", STRCMPL), R.a[0] = (ULONG)work + 1; R.d[0] = n; R.a[1] = b);
    OBS("ccr", CCR);
    check("strcmpl: the CCR of strcomp", CCR == want);
    /* = and <>: only Z */
    ROUT = "streqh";
    CALL(entry("compilerlib", STREQH), R.a[0] = a; R.a[1] = b);
    OBS("z", CCR & 4);
    check("streqh: the Z of strcomp", (CCR & 4) == (want & 4));
    ROUT = "streql";
    CALL(entry("compilerlib", STREQL), R.a[0] = (ULONG)work + 1; R.d[0] = n; R.a[1] = b);
    OBS("z", CCR & 4);
    check("streql: the Z of strcomp", (CCR & 4) == (want & 4));
}

static void setstr(ULONG *v, const char *s, ULONG len)
{
    if (!s) {
        release(v, 0);
        return;
    }
    set(v, 0, len, 0, 0);
    memcpy((APTR)*v, s, len);
}

static void test_compare(void)
{
    static const struct { const char *s; ULONG len; } strs[] = {
        { NULL, 0 }, { "", 0 }, { "a", 1 }, { "b", 1 }, { "ab", 2 }, { "abc", 3 }, { "abd", 3 },
        { "abc\0", 4 }, { "\xff", 1 }, { "\x80", 1 }, { "\x7f", 1 }, { "a\0b", 3 }, { "a\0c", 3 },
        { "hello world", 11 }, { "hello worle", 11 }, { "hello", 5 }, { "\0", 1 } };
#define NS (sizeof strs / sizeof strs[0])
    static const ULONG lng[][3] = {         /* left, right length, changed */
        { 66000, 66000, 0 }, { 66000, 66001, 0 }, { 66001, 66000, 0 }, { 65536, 65536, 0 },
        { 66000, 66000, 65600 }, { 66000, 66000, 400 } };
    unsigned i, j;

    for (i = 0; i < NS; i++)
        for (j = 0; j < NS; j++) {
            sprintf(VEC, "%u,%u", i, j);
            setstr(&var[1], strs[i].s, strs[i].len);
            setstr(&var[2], strs[j].s, strs[j].len);
            compare();
        }
    for (i = 0; i < sizeof lng / sizeof lng[0]; i++) {
        sprintf(VEC, "long %lu,%lu,%lu", lng[i][0], lng[i][1], lng[i][2]);
        set(&var[1], 0, lng[i][0], 0, 3);
        set(&var[2], 0, lng[i][1], 0, 3);
        if (lng[i][2])
            ((UBYTE *)var[2])[lng[i][2]] ^= 0x80;
        compare();
    }
}

/* memlib, strings2lib and strcomplib of the run's set, compilerlib of this
   build (behind the set: it references no other library) */
static BOOL load(const char *dir)
{
    static const char *names[] = { "memlib", "strings2lib", "strcomplib", NULL };
    struct lib *l;
    char path[256];
    ULONG i;

    if (!load_set(dir, names))
        return FALSE;
    l = &loaded.lib[loaded.n];
    l->name = "compilerlib";
    sprintf(path, "%s/compilerlib.obj", dir);
    if (!loadfile(l, path))
        return FALSE;
    loaded.n++;
    for (i = 0; i < l->nrelocs; i++)
        *(ULONG *)(l->code + l->relocs[i]) += (ULONG)l->code;
    CacheClearU();
    return TRUE;
}

int main(int argc, char **argv)
{
    struct regs r;
    int g, i;

    if (argc < 2) {
        printf("usage: systest_strdirect DIR\n");
        return 20;
    }
    if (!load(argv[1]))
        return 20;
    /* the compiler: a2 for the next value of a comma list of assignments;
       the values of an enclosing expression in d2-d5, those in d0 and d1
       saved around the call (design.md, "Register contracts") */
    KEEPS("strasg", d2-d7|a2|a3|a6);
    KEEPS("strcat2", d2-d7|a2|a3|a6);
    KEEPS("gstrasg", d2-d7|a2|a3);
    KEEPS("gstrcat2", d2-d7|a2|a3);
    KEEPS("strcmph", d2-d7|a2|a3|a6);
    KEEPS("strcmpl", d2-d7|a2|a3|a6);
    KEEPS("streqh", d2-d7|a2|a3|a6);
    KEEPS("streql", d2-d7|a2|a3|a6);

    work = AllocMem(BIG + 1024, MEMF_PUBLIC);
    if (!work) {
        check("the work area", FALSE);
        return 20;
    }
    rwe_mem_start();
    markregs(&r);
    callregs(entry("memlib", 7), &r, 0, 0);
    membase = r.d[0];
    /* a procedure's list, so that local and global memory are two lists:
       a block freed in the wrong one is "Unable to Free Memory" */
    markregs(&r);
    callregs(entry("memlib", 4), &r, 0, 0);
    for (g = 0; g < 2; g++) {
        test_assign(g);
        for (i = 0; i < 4; i++)
            release(&var[i], g);
    }
    test_compare();
    markregs(&r);
    callregs(entry("memlib", 8), &r, 0, 0);
    check("strings: all memory back", rwe_mem_back());
    FreeMem(work, BIG + 1024);

    printf("%d checks, %d failures\n", checks, failures);
    kept_summary();
    return failures ? 5 : 0;
}
