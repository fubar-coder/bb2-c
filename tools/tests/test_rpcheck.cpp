// test_rpcheck - the check that -mregparm changes no library function that
// assembler calls (tools/lib/rpcheck) with assembler texts from memory, as
// gcc -S -mmangle-regparm writes them: a thunk's jsr to a function with
// BL_REG on every parameter passes, to one with a parameter without it
// fails (the broken input), as do a bsr in an assembler block, a
// BLITZ_ALIAS .set and an "i" operand's mangled name; a function without
// parameters, a C call, a name in a comment or a string and a function of
// another unit called across units are told apart.
#include <cstdio>
#include <cstring>
#include <snitch/snitch.hpp>
extern "C" {
#include "rpcheck.h"
}

static char rep[4096];

static long run(const struct rpcheck_unit *u, size_t n)
{
    FILE *f = fmemopen(rep, sizeof rep, "w");
    long r;

    REQUIRE(f != NULL);
    memset(rep, 0, sizeof rep);
    r = rpcheck_text(u, n, f);
    fclose(f);
    return r;
}

/* the functions as both compiles name them: all (BL_REG on both
   parameters), part (one parameter without), none (no BL_REG: the stack
   without -mregparm), noargs (no parameter: a plain and a SAS label) */
#define DEFS_WITH                                                                          \
    "\"@all\":\n\trts\n"                                                                   \
    "\t.globl\t\"_d1d0@part\"\n\"_d1d0@part\":\n\trts\n"                                    \
    "\"@none\":\n\trts\n"                                                                  \
    "\t.globl\t_noargs\n\t.globl\t\"@noargs\"\n\"@noargs\":\n_noargs:\n\trts\n"
#define DEFS_WITHOUT                                                                       \
    "\"@all\":\n\trts\n"                                                                   \
    "\t.globl\t\"_d1@part\"\n\"_d1@part\":\n\trts\n"                                        \
    "_none:\n\trts\n"                                                                      \
    "\t.globl\t_noargs\n_noargs:\n\trts\n"

static long one(const char *app)
{
    char w[2048], wo[2048];
    struct rpcheck_unit u = { "x.c.obj", w, wo };

    snprintf(w, sizeof w, "#NO_APP\n\t.text\n" DEFS_WITH "_t:\n#APP\n%s\n#NO_APP\n", app);
    snprintf(wo, sizeof wo, "#NO_APP\n\t.text\n" DEFS_WITHOUT "_t:\n#APP\n%s\n#NO_APP\n", app);
    return run(&u, 1);
}

TEST_CASE("rpcheck", "[rpcheck]")
{
    INFO(rep);                          // the report of the last run, shown with a failure

    /* a thunk calling functions that keep their interface: passes */
    CHECK(one("| 12 \"x.c\" 1\n   movem.l d0-d1/a0-a1,-(sp)\n   jsr     _all\n"
              "   jsr     _noargs\n   jsr     _elsewhere\n   rts") == 0);
    CHECK(rep[0] == 0);

    /* the broken input: a parameter without BL_REG */
    CHECK(one("   jsr     _part\n   rts") == 1);
    CHECK(strstr(rep, "x.c.obj: 17: jsr     _part: the function part is called from "
                      "assembler, but -mregparm changes where it takes its arguments (its "
                      "name with -mmangle-regparm: _d1d0@part, without -mregparm: _d1@part): "
                      "BL_REG on every parameter") != NULL);

    /* none: on the stack without -mregparm */
    CHECK(one("   bsr     _none") == 1);
    CHECK(strstr(rep, "the function none is called from assembler") != NULL);
    CHECK(strstr(rep, "(its name with -mmangle-regparm: @none, without -mregparm: _none)") !=
          NULL);

    /* a BLITZ_ALIAS and an "i" operand's mangled name */
    CHECK(one("   .globl  _entry\n   .set    _entry,_part") == 1);
    CHECK(one("   jsr \"_d1d0@part\"") == 1);

    /* twice in a unit: reported once */
    CHECK(one("   jsr _part\n   jsr _part\n   bsr _none") == 2);

    /* names in a comment or a string, part of another name: no reference */
    CHECK(one("   rts | jsr _part\n   .ascii \"_part\"\n   jsr __part\n   jsr x_part") == 0);

    /* C code outside #APP calls part with its registers: no reference */
    {
        static const struct rpcheck_unit u = {
            "x.c.obj",
            "#NO_APP\n" DEFS_WITH "_c:\n\tjsr \"_d1d0@part\"\n\tjra _none\n",
            "#NO_APP\n" DEFS_WITHOUT "_c:\n\tjsr \"_d1@part\"\n\tjra _none\n",
        };

        CHECK(run(&u, 1) == 0);
    }

    /* across units: the thunk in one, the function in the other */
    {
        static const struct rpcheck_unit u[] = {
            { "a.c.obj", "#APP\n   jsr _part\n#NO_APP\n", "#APP\n   jsr _part\n#NO_APP\n" },
            { "b.c.obj", "#NO_APP\n" DEFS_WITH, "#NO_APP\n" DEFS_WITHOUT },
        };

        CHECK(run(u, 2) == 1);
        CHECK(strstr(rep, "a.c.obj: 2: jsr _part: the function part") != NULL);
    }
}
