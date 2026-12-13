// test_epcheck - the check of the __entrypoint routines (tools/lib/epcheck)
// with objdump texts from memory: a routine that keeps a6 passes, one that
// writes a6 without saving it fails, one that saves a6 at its start
// passes; a call and a jump into a routine from another function fail
// (a C call, identical code folding), a routine that begins with a jump
// into another one fails; an archive with two members; a text in the
// code that objdump shows as a branch into a routine fails without the
// assembler output and passes with it (its label begins data); the data
// labels of an assembler text.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <snitch/snitch.hpp>
extern "C" {
#include "epcheck.h"
}

static char rep[4096];

static long run(const char *symtab, const char *disasm, long *n,
                const struct epcheck_asm *asms = NULL, size_t nasms = 0)
{
    FILE *f = fmemopen(rep, sizeof rep, "w");
    long r;

    REQUIRE(f != NULL);
    memset(rep, 0, sizeof rep);
    r = epcheck_text(symtab, disasm, asms, nasms, f, n);
    fclose(f);
    return r;
}

#define HEAD "In archive libx.a:\n\nx.c.obj:     file format amiga\n\n"

static const char symtab[] = HEAD
    "SYMBOL TABLE:\n"
    "00000000 g       .text      0000 01 _ep\n"
    "00000000 l       .text      0000 21 _ep_c\n"
    "00000000 g       .text      0000 01 ___blitz_entrypoint_ep\n"
    "00000010 l       .text      0000 21 _plain\n"
    "00000030 l       .text      0000 00 ___blitz_epcall_7\n"
    "00000000         *UND*      0001 81 _g\n"
    "00000000 l       .blitzlib.head 0000 21 _bl_header_0\n";

TEST_CASE("epcheck", "[epcheck]")
{
    long n;
    char d[2048];

    INFO(rep);                          // the report of the last run, shown with a failure

    /* a routine that uses d2-d6 and keeps a6: passes */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\tmovel d0,d6\n"
             "   2:\tmoveq #0,d2\n"
             "   4:\tjsr 0 <_g>\n"
             "   a:\tbras 2 <_ep+0x2>\n"
             "   c:\tmovel d2,d0\n"
             "   e:\trts\n"
             "\n00000010 <_plain>:\n"
             "  10:\tmoveml d2-d6/a2/a6,sp@-\n"
             "  14:\tmoveal 4,a6\n"
             "  18:\tmoveml sp@+,d2-d6/a2/a6\n"
             "  1c:\trts\n");
    CHECK(run(symtab, d, &n) == 0);
    CHECK(n == 1);
    CHECK(rep[0] == 0);

    /* writes a6 without saving it: fails */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\tmovel d0,d6\n"
             "   2:\tmoveal 4,a6\n"
             "   6:\tjsr a6@(-198)\n"
             "   a:\trts\n"
             "\n00000010 <_plain>:\n"
             "  10:\trts\n");
    CHECK(run(symtab, d, &n) == 1);
    CHECK(strstr(rep, "x.c.obj: ep: the __entrypoint routine writes a6 without saving it at "
                      "its start (2: moveal 4,a6)") != NULL);

    /* a6 in a register list restored, a6@+ and lea: each a write */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\tmovel d2,sp@-\n"
             "   2:\tmoveml sp@+,d2/a2-a6\n"
             "   6:\tmovel d0,a6@+\n"
             "   8:\tleal a0@(4),a6\n"
             "   c:\tmovel a6@(4),d0\n"
             "   e:\trts\n"
             "\n00000010 <_plain>:\n"
             "  10:\trts\n");
    CHECK(run(symtab, d, &n) == 3);

    /* a6 saved at the start: passes */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\tmoveml d2/a6,sp@-\n"
             "   4:\tmoveal 4,a6\n"
             "   8:\tmoveml sp@+,d2/a6\n"
             "   c:\trts\n"
             "\n00000010 <_plain>:\n"
             "  10:\trts\n");
    CHECK(run(symtab, d, &n) == 0);

    /* a call into the routine from C, and the jump of identical code
       folding (the plain function with the same body): both fail */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\tmovel d0,d6\n"
             "   2:\trts\n"
             "\n00000010 <_plain>:\n"
             "  10:\tjsr %%pc@(0 <_ep>)\n"
             "  14:\tbsrw 2 <_ep_c+0x2>\n"
             "  18:\tbras 0 <_ep>\n");
    CHECK(run(symtab, d, &n) == 3);
    CHECK(strstr(rep, "x.c.obj: 18: bras 0 <_ep>: a call or jump into the __entrypoint routine "
                      "ep, which keeps no d2-d7/a2 for a caller") != NULL);
    CHECK(strstr(rep, "x.c.obj: 10: jsr %pc@(0 <_ep>): a call or jump") != NULL);

    /* the same jsr with a marker symbol at its address (BLITZ_EP_CALL): passes */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\trts\n"
             "\n00000010 <_plain>:\n"
             "  10:\trts\n"
             "  30:\tjsr %%pc@(0 <_ep>)\n");
    CHECK(run(symtab, d, &n) == 0);

    /* the routine folded into the plain function: fails */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\tbras 10 <_plain>\n"
             "\n00000010 <_plain>:\n"
             "  10:\tmoveml d2-d6,sp@-\n"
             "  14:\tmoveml sp@+,d2-d6\n"
             "  18:\trts\n");
    CHECK(run(symtab, d, &n) == 1);
    CHECK(strstr(rep, "x.c.obj: ep: the __entrypoint routine begins with a jump into another "
                      "routine (0: bras 10 <_plain>): identical code folding") != NULL);

    /* data at an odd offset (a text in the code) that objdump shows as a
       branch into the routine is no instruction */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\trts\n"
             "\n00000010 <_plain>:\n"
             "  13:\tbvss 2 <_ep+0x2>\n"
             "  15:\trts\n");
    CHECK(run(symtab, d, &n) == 0);

    /* a branch of the bit test kind is no branch; a jump inside the routine
       is fine */
    snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
             "00000000 <_ep>:\n"
             "   0:\tbtst d1,0 <_ep>\n"
             "   4:\tbeqs 0 <_ep>\n"
             "   6:\trts\n"
             "\n00000010 <_plain>:\n"
             "  10:\tbset #1,0 <_ep>\n"
             "  14:\trts\n");
    CHECK(run(symtab, d, &n) == 0);

    /* two members: the routine of the second one is checked with its own
       symbols */
    {
        static const char st2[] = HEAD
            "SYMBOL TABLE:\n"
            "00000000 g       .text      0000 01 _f\n"
            "\ny.c.obj:     file format amiga\n\n"
            "SYMBOL TABLE:\n"
            "00000000 g       .text      0000 01 _ep2\n"
            "00000000 g       .text      0000 01 ___blitz_entrypoint_ep2\n";

        snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
                 "00000000 <_f>:\n"
                 "   0:\tmoveal d0,a6\n"
                 "   2:\trts\n"
                 "\ny.c.obj:     file format amiga\n\n"
                 "\nDisassembly of section .text:\n\n"
                 "00000000 <_ep2>:\n"
                 "   0:\tmoveal d0,a6\n"
                 "   2:\trts\n");
        CHECK(run(st2, d, &n) == 1);
        CHECK(n == 1);
        CHECK(strstr(rep, "y.c.obj: ep2: the __entrypoint routine writes a6") != NULL);
    }

    /* a marker without code */
    CHECK(run(symtab, HEAD, &n) == 1);
    CHECK(strstr(rep, "x.c.obj: ep: no code of the __entrypoint routine found") != NULL);

    /* a text in the code (audiolib's mess4 once the code moved) that
       objdump shows as conditional branches into the routine: reported
       without the assembler output, not with it, where _mess its label
       begins data; the same branches from a function still fail */
    {
        static const char st3[] = HEAD
            "SYMBOL TABLE:\n"
            "00000000 l       .text      0000 21 _mess\n"
            "00000010 g       .text      0000 01 _ep\n"
            "00000010 g       .text      0000 01 ___blitz_entrypoint_ep\n"
            "00000020 l       .text      0000 21 _plain\n";
        static const char asmtext[] =
            "#NO_APP\n"
            "\t.text\n"
            "_mess:\n"
            "\t.ascii \"Sound too long\\0\"\n"
            "\t.even\n"
            "\t.globl\t_ep\n"
            "_ep:\n"
            "\tmove.l d0,d6\n"
            "\trts\n"
            "_plain:\n"
            "#APP\n"
            "| 12 \"x.c\" 1\n"
            "\tbge.s _ep+2\n"
            "#NO_APP\n";
        static const struct epcheck_asm asms[] = { { "x.c.obj", asmtext } };
        static const struct epcheck_asm other[] = { { "y.c.obj", asmtext } };

        snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
                 "00000000 <_mess>:\n"
                 "   0:\tmoveal d3,a1\n"
                 "   2:\tbges 12 <_ep+0x2>\n"
                 "   4:\tbgts 10 <_ep>\n"
                 "\n00000010 <_ep>:\n"
                 "  10:\tmovel d0,d6\n"
                 "  12:\trts\n"
                 "\n00000020 <_plain>:\n"
                 "  20:\trts\n");
        CHECK(run(st3, d, &n) == 2);
        CHECK(strstr(rep, "x.c.obj: 2: bges 12 <_ep+0x2>: a call or jump into") != NULL);
        CHECK(run(st3, d, &n, asms, 1) == 0);
        CHECK(run(st3, d, &n, other, 1) == 2);      /* the output of another object */

        snprintf(d, sizeof d, HEAD "\nDisassembly of section .text:\n\n"
                 "00000000 <_mess>:\n"
                 "   0:\tmoveal d3,a1\n"
                 "\n00000010 <_ep>:\n"
                 "  10:\tmovel d0,d6\n"
                 "  12:\trts\n"
                 "\n00000020 <_plain>:\n"
                 "  20:\tbges 12 <_ep+0x2>\n");
        CHECK(run(st3, d, &n, asms, 1) == 1);
    }
}

TEST_CASE("epcheck data labels", "[epcheck]")
{
    char **names;
    size_t n, i;
    std::string all;

    /* gcc's data and functions, a block of assembler with labels on the
       line of their statement and directives that place nothing between,
       an inline routine (data first), labels before an instruction or a
       section switch */
    REQUIRE(epcheck_data_labels("#NO_APP\n"
                                "\t.text\n"
                                "_mess1:\n"
                                "\t.ascii \"a\\0\"\n"
                                "_mess2:\n"
                                "\t.asciz \"b\"\n"
                                "\t.even\n"
                                "_f:\n"
                                "\tmove.l d0,d1\n"
                                "\"_d0a0@g\":\n"
                                "\trts\n"
                                "_bl_asm_data:\n"
                                "#APP\n"
                                "| 27 \"x.c\" 1\n"
                                "\t   .globl  _x,_y\n"
                                "\tcleanup: .long 0\n"
                                "stack:   .long 0\n"
                                "_tab: _tab2:\n"
                                "   .align 2\n"
                                "   dc.w 1,2\n"
                                "_inl:\t.word 0xa000,2f-1f\n"
                                "1: moveq #0,d0\n"
                                "2: rts\n"
                                "code: moveq #1,d0\n"
                                "_last:\n"
                                "\t.section .data\n"
                                "\t.long 0\n"
                                "#NO_APP\n"
                                "_tail:\n"
                                "\t.skip 4\n",
                                &names, &n) == 0);
    for (i = 0; i < n; i++) {
        all += names[i];
        all += ' ';
        free(names[i]);
    }
    free(names);
    CHECK(all == "_mess1 _mess2 _bl_asm_data cleanup stack _tab _tab2 _inl _tail ");

    REQUIRE(epcheck_data_labels("_f:\n\trts\n", &names, &n) == 0);
    CHECK(n == 0);
    CHECK(names == NULL);
}
