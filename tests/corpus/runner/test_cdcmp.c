/*
 * test_cdcmp.c - the comparison of a CD result table with the reference
 * (cdcmp.h): a different compile result (result, line, message) or a
 * missing row fails; another size or hash of an ok row is only reported.
 * The comparison with prev (cdcmp_prev) with its size gate (PREV_NOTLARGER,
 * PREV_GROW).
 * The tables are built in memory.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cdcmp.h"

static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
                                          __FILE__, __LINE__, #c); failures++; } } while (0)

#define H1 "1111111111111111111111111111111111111111111111111111111111111111"
#define H2 "2222222222222222222222222222222222222222222222222222222222222222"
#define HEAD "path\tresult\tline\tmessage\tsize\tsha256_masked\txtra\tnote\n"

/* the reference: an ok row, an error row, a third ok row */
#define REF HEAD \
    "A/ONE.BB2\tok\t\t\t100\t" H1 "\town\t\n" \
    "A/TWO.BB2\terror\t7\tSyntax Error\t\t\town\t\n" \
    "A/THREE.BB2\tok\t\t\t300\t" H1 "\town\t#940: a note\n"

static int cmp(const char *out, struct cdcmp_stats *st, char **rep)
{
    return cdcmp_compare("ref.tsv", "out.tsv", REF, out, rep, st);
}

int main(void)
{
    struct cdcmp_stats st;
    char *rep;
    int rc;

    /* the same table */
    rc = cmp(REF, &st, &rep);
    CHECK(rc == 0 && st.sources == 3 && st.equal == 3 && !st.different && !st.missing
          && !st.exe_differ);
    CHECK(strstr(rep, "3 sources, 3 equal, 0 different, 0 missing\n"));
    free(rep);

    /* another executable only (size and hash): information, no difference */
    rc = cmp(HEAD
             "A/ONE.BB2\tok\t\t\t96\t" H2 "\town\t\n"
             "A/TWO.BB2\terror\t7\tSyntax Error\t\t\town\t\n"
             "A/THREE.BB2\tok\t\t\t300\t" H2 "\town\t#940: a note\n",
             &st, &rep);
    CHECK(rc == 0 && st.equal == 3 && st.exe_differ == 2 && !st.different);
    CHECK(strstr(rep, "A/ONE.BB2: executable differs (informational): size 100 -> 96, "
                      "sha256_masked 111111111111 -> 222222222222"));
    CHECK(strstr(rep, "2 of the equal with another executable: information"));
    free(rep);

    /* the compile result differs: an error line, a message, ok -> error,
       error -> ok: each one fails and names the fields */
    rc = cmp(HEAD
             "A/ONE.BB2\tok\t\t\t100\t" H1 "\town\t\n"
             "A/TWO.BB2\terror\t8\tSyntax Error\t\t\town\t\n"
             "A/THREE.BB2\tok\t\t\t300\t" H1 "\town\t\n",
             &st, &rep);
    CHECK(rc == 1 && st.different == 1 && st.equal == 2);
    CHECK(strstr(rep, "A/TWO.BB2: line 7 -> 8"));
    free(rep);
    rc = cmp(HEAD
             "A/ONE.BB2\tok\t\t\t100\t" H1 "\town\t\n"
             "A/TWO.BB2\terror\t7\tIllegal Function\t\t\town\t\n"
             "A/THREE.BB2\tok\t\t\t300\t" H1 "\town\t\n",
             &st, &rep);
    CHECK(rc == 1 && strstr(rep, "message Syntax Error -> Illegal Function"));
    free(rep);
    rc = cmp(HEAD
             "A/ONE.BB2\terror\t3\tSyntax Error\t\t\town\t\n"
             "A/TWO.BB2\tok\t\t\t10\t" H1 "\town\t\n"
             "A/THREE.BB2\tok\t\t\t300\t" H1 "\town\t\n",
             &st, &rep);
    CHECK(rc == 1 && st.different == 2
          && strstr(rep, "A/ONE.BB2: result ok -> error line  -> 3 message  -> Syntax Error")
          && strstr(rep, "A/TWO.BB2: result error -> ok line 7 ->  message Syntax Error -> "));
    free(rep);

    /* a missing row and an extra row fail */
    rc = cmp(HEAD
             "A/ONE.BB2\tok\t\t\t100\t" H1 "\town\t\n"
             "A/TWO.BB2\terror\t7\tSyntax Error\t\t\town\t\n"
             "A/FOUR.BB2\tok\t\t\t1\t" H1 "\town\t\n",
             &st, &rep);
    CHECK(rc == 1 && st.missing == 2 && strstr(rep, "A/THREE.BB2: not in out.tsv")
          && strstr(rep, "A/FOUR.BB2: not in the reference"));
    free(rep);

    /* a malformed table */
    rc = cmp(HEAD "A/ONE.BB2\tok\n", &st, &rep);
    CHECK(rc == 2 && strstr(rep, "out.tsv: line 2: not 8 tab separated fields"));
    free(rep);

    /* the comparison with the previous commit (cdcmp_prev): every field,
       the executable too, must be the same */
    {
        struct prevint pi = { 0 };
        char msg[300];
        const char *same = REF;
        const char *exe = HEAD
            "A/ONE.BB2\tok\t\t\t96\t" H2 "\town\t\n"
            "A/TWO.BB2\terror\t7\tSyntax Error\t\t\town\t\n"
            "A/THREE.BB2\tok\t\t\t300\t" H1 "\town\t#940: a note\n";

        /* the same: no difference */
        rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, same, &pi, 0, NULL, &rep, &st);
        CHECK(rc == 0 && st.sources == 3 && st.equal == 3 && !st.different);
        CHECK(strstr(rep, "3 sources, 3 the same as prev, 0 different (0 intended), 0 not in both"));
        CHECK(!strstr(rep, "prev differs in"));
        free(rep);
        /* another executable (size and hash): a difference, unlike in the
           comparison with the original; unlisted it fails and names the entry */
        rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, exe, &pi, 0, NULL, &rep, &st);
        CHECK(rc == 1 && st.different == 1
              && strstr(rep, "A/ONE.BB2: DIFFERS (prev -> now): size 96 -> 100; sha256_masked "
                          "2222222222222222222222222222222222222222 -> "
                          "1111111111111111111111111111111111111111;"));
        CHECK(!strstr(rep, "(intended)")
              && strstr(rep, "prev differs in: PREV_INTENDED=\"corpus_cd_prev:A/ONE.BB2\""));
        free(rep);
        /* listed: intended, passes (the row is reported) */
        CHECK(prevint_add(&pi, "corpus_cd_prev:A/ONE.BB2", msg, sizeof msg) == 0);
        rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, exe, &pi, 0, NULL, &rep, &st);
        CHECK(rc == 0 && strstr(rep, "(intended)") && strstr(rep, "1 different (1 intended)"));
        free(rep);
        /* many differences: the list is longer than any fixed buffer and
           complete, its last entry and the closing quote included */
        {
            size_t cap = 200 * 160 + sizeof HEAD, na, nb;
            char *a = malloc(cap), *b = malloc(cap), last[200];
            int i, n;

            CHECK(a && b);
            na = (size_t)snprintf(a, cap, "%s", HEAD);
            nb = (size_t)snprintf(b, cap, "%s", HEAD);
            for (i = 0; i < 200; i++) {
                n = snprintf(a + na, cap - na,
                             "LONG/DRAWER/OF/THE/CD/SOURCE_%03d.BB2\tok\t\t\t96\t" H1 "\town\t\n", i);
                if (n < 0 || (size_t)n >= cap - na) {
                    CHECK(!"the row fits into a");
                    break;
                }
                na += (size_t)n;
                n = snprintf(b + nb, cap - nb,
                             "LONG/DRAWER/OF/THE/CD/SOURCE_%03d.BB2\tok\t\t\t92\t" H2 "\town\t\n", i);
                if (n < 0 || (size_t)n >= cap - nb) {
                    CHECK(!"the row fits into b");
                    break;
                }
                nb += (size_t)n;
            }
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", a, b, &pi, 0, NULL, &rep, &st);
            snprintf(last, sizeof last, "corpus_cd_prev:LONG/DRAWER/OF/THE/CD/SOURCE_199.BB2\"\n");
            CHECK(rc == 1 && st.different == 200 && strstr(rep, "prev differs in: PREV_INTENDED=\"")
                  && strstr(rep, last));
            free(rep);
            free(a);
            free(b);
        }
        prevint_free(&pi);
        CHECK(prevint_add(&pi, "corpus_cd_prev:A/ONE.BB2", msg, sizeof msg) == 0);
        /* listed, but the same: stale */
        rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, same, &pi, 0, NULL, &rep, &st);
        CHECK(rc == 1 && strstr(rep, "STALE corpus_cd_prev:A/ONE.BB2"));
        free(rep);
        /* partial (only=): a run that compared one source of the table; the entry of a source it
           did not compare is no typo (stale only without partial), the entry of a source it did
           compare and that does not differ still is */
        {
            const char *two[] = { "A/TWO.BB2" };
            char *sub = cdcmp_restrict(REF, two, 1);
            struct prevint p2 = { 0 };

            CHECK(prevint_add(&p2, "corpus_cd_prev:A/ONE.BB2", msg, sizeof msg) == 0);
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", sub, sub, &p2, 0, NULL, &rep, &st);
            CHECK(rc == 1 && strstr(rep, "STALE corpus_cd_prev:A/ONE.BB2"));
            free(rep);
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", sub, sub, &p2, 1, NULL, &rep, &st);
            CHECK(rc == 0 && st.sources == 1 && !strstr(rep, "STALE"));
            free(rep);
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, same, &p2, 1, NULL, &rep, &st);
            CHECK(rc == 1 && strstr(rep, "STALE corpus_cd_prev:A/ONE.BB2"));
            free(rep);
            prevint_free(&p2);
            free(sub);
        }
        /* the entry of another test does not count; a row that is in one table
           only is a difference, a result that changed too */
        rc = cdcmp_prev("corpus_cd_x_prev", "cur.tsv", "prev.tsv", REF, HEAD
                        "A/ONE.BB2\terror\t3\tSyntax Error\t\t\town\t\n"
                        "A/TWO.BB2\terror\t7\tSyntax Error\t\t\town\t\n"
                        "A/FIVE.BB2\tok\t\t\t1\t" H1 "\town\t\n", &pi, 0, NULL, &rep, &st);
        CHECK(rc == 1 && st.missing == 2 && st.different == 3);
        CHECK(strstr(rep, "A/ONE.BB2: DIFFERS (prev -> now): result error -> ok;")
              && strstr(rep, "A/THREE.BB2: DIFFERS (prev -> now): not in the prev table")
              && strstr(rep, "A/FIVE.BB2: DIFFERS (prev -> now): only in the prev table"));
        free(rep);
        prevint_free(&pi);
        /* ON: every difference is intended */
        CHECK(prevint_add(&pi, "ON", msg, sizeof msg) == 0);
        rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, exe, &pi, 0, NULL, &rep, &st);
        CHECK(rc == 0 && st.different == 1);
        free(rep);
        prevint_free(&pi);
        /* the size gate (PREV_NOTLARGER): the executable of A/ONE.BB2 is 100 bytes now, 96 in
           exe (prev): listed in PREV_INTENDED only it fails, in PREV_GROW too it passes; a
           PREV_GROW entry of a row that is not larger is stale */
        {
            struct prevint grow = { 0 };
            struct cdcmp_size gate = { 1, &grow };
            const char *smaller = HEAD
                "A/ONE.BB2\tok\t\t\t104\t" H2 "\town\t\n"
                "A/TWO.BB2\terror\t7\tSyntax Error\t\t\town\t\n"
                "A/THREE.BB2\tok\t\t\t300\t" H2 "\town\t#940: a note\n";

            CHECK(prevint_add(&pi, "corpus_cd_prev:A/ONE.BB2", msg, sizeof msg) == 0);
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, exe, &pi, 0, &gate, &rep, &st);
            CHECK(rc == 1 && strstr(rep, "A/ONE.BB2: DIFFERS (prev -> now): size 96 -> 100;")
                  && strstr(rep, "(intended), GROWN by 4 bytes (not in PREV_GROW)\n")
                  && strstr(rep, "larger than prev: PREV_GROW=\"corpus_cd_prev:A/ONE.BB2\"\n"));
            free(rep);
            /* without the gate the same tables pass */
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, exe, &pi, 0, NULL, &rep, &st);
            CHECK(rc == 0 && !strstr(rep, "GROWN") && !strstr(rep, "larger than prev"));
            free(rep);
            /* listed in PREV_GROW: passes, reported */
            CHECK(prevint_add_grow(&grow, "corpus_cd_prev:A/ONE.BB2", msg, sizeof msg) == 0);
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, exe, &pi, 0, &gate, &rep, &st);
            CHECK(rc == 0 && strstr(rep, "(intended), grown by 4 bytes (intended: PREV_GROW)\n")
                  && strstr(rep, "larger than prev: PREV_GROW=\"corpus_cd_prev:A/ONE.BB2\"\n")
                  && !strstr(rep, "STALE"));
            free(rep);
            prevint_free(&grow);
            /* smaller (104 in prev), and A/THREE.BB2 of the same size with another hash: both
               sizes given, nothing grew */
            CHECK(prevint_add(&pi, "corpus_cd_prev:A/THREE.BB2", msg, sizeof msg) == 0);
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, smaller, &pi, 0, &gate, &rep, &st);
            CHECK(rc == 0 && strstr(rep, "A/ONE.BB2: DIFFERS (prev -> now): size 104 -> 100;")
                  && strstr(rep, "A/THREE.BB2: DIFFERS (prev -> now): size 300 -> 300; sha256_masked")
                  && !strstr(rep, "rown by") && !strstr(rep, "larger than prev"));
            free(rep);
            prevint_free(&pi);
            /* stale: listed in PREV_GROW, the same table (and one of a source that is not there) */
            CHECK(prevint_add_grow(&grow, "corpus_cd_prev:A/ONE.BB2", msg, sizeof msg) == 0);
            CHECK(prevint_add_grow(&grow, "corpus_cd_prev:A/NOSUCH.BB2", msg, sizeof msg) == 0);
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, same, &pi, 0, &gate, &rep, &st);
            CHECK(rc == 1 && strstr(rep, "STALE grow=corpus_cd_prev:A/ONE.BB2: in PREV_GROW, but")
                  && strstr(rep, "STALE grow=corpus_cd_prev:A/NOSUCH.BB2"));
            free(rep);
            /* partial (only=): the entry of a source not compiled is not stale */
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, same, &pi, 1, &gate, &rep, &st);
            CHECK(rc == 1 && strstr(rep, "STALE grow=corpus_cd_prev:A/ONE.BB2")
                  && !strstr(rep, "NOSUCH"));
            free(rep);
            prevint_free(&grow);
            /* an error row against an ok row has no size to compare: not judged by its size */
            CHECK(prevint_add(&pi, "corpus_cd_prev:A/ONE.BB2", msg, sizeof msg) == 0);
            rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, HEAD
                            "A/ONE.BB2\terror\t3\tSyntax Error\t\t\town\t\n"
                            "A/TWO.BB2\terror\t7\tSyntax Error\t\t\town\t\n"
                            "A/THREE.BB2\tok\t\t\t300\t" H1 "\town\t#940: a note\n", &pi, 0, &gate, &rep, &st);
            CHECK(rc == 0 && !strstr(rep, "rown by"));
            free(rep);
            prevint_free(&pi);
        }
        /* a malformed table */
        rc = cdcmp_prev("corpus_cd_prev", "cur.tsv", "prev.tsv", REF, HEAD "A/ONE.BB2\tok\n", &pi, 0, NULL, &rep,
                        &st);
        CHECK(rc == 2 && strstr(rep, "prev.tsv: line 2: not 8 tab separated fields"));
        free(rep);
        prevint_free(&pi);
    }

    /* cdcmp_restrict: the reference of a run that compiled two of the three sources */
    {
        const char *two[] = { "A/THREE.BB2", "A/ONE.BB2" };
        const char *none[] = { "A/NOSUCH.BB2" };
        char *sub = cdcmp_restrict(REF, two, 2);

        CHECK(sub && !strcmp(sub, HEAD
                             "A/ONE.BB2\tok\t\t\t100\t" H1 "\town\t\n"
                             "A/THREE.BB2\tok\t\t\t300\t" H1 "\town\t#940: a note\n"));
        /* the run's table has the same two rows: no difference, and no row is missing
           for the source that was not compiled (against the whole table it is) */
        rc = cdcmp_compare("ref.tsv", "out.tsv", sub, sub, &rep, &st);
        CHECK(rc == 0 && st.sources == 2 && st.equal == 2 && !st.missing);
        free(rep);
        rc = cdcmp_compare("ref.tsv", "out.tsv", REF, sub, &rep, &st);
        CHECK(rc == 1 && st.missing == 1);
        free(rep);
        /* a selected source whose result differs from the reference is a difference */
        rc = cdcmp_compare("ref.tsv", "out.tsv", sub, HEAD
                           "A/ONE.BB2\terror\t3\tSyntax Error\t\t\town\t\n"
                           "A/THREE.BB2\tok\t\t\t300\t" H1 "\town\t#940: a note\n", &rep, &st);
        CHECK(rc == 1 && st.different == 1 && strstr(rep, "A/ONE.BB2"));
        free(rep);
        free(sub);
        /* a path that is not in the table: the header only; a prefix of a path is no match */
        sub = cdcmp_restrict(REF, none, 1);
        CHECK(sub && !strcmp(sub, HEAD));
        free(sub);
        {
            const char *prefix[] = { "A/ONE" };

            sub = cdcmp_restrict(REF, prefix, 1);
            CHECK(sub && !strcmp(sub, HEAD));
            free(sub);
        }
    }

    return failures ? 1 : 0;
}
