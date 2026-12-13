/*
 * corpus.c - one pass of the corpus check, see corpus.h.
 */
#define _XOPEN_SOURCE 700       /* nftw, strdup, strndup */
#include <errno.h>
#include <ftw.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "amiga_emulation.h"
#include "bugorig.h"
#include "bugorigcmp.h"
#include "corpus.h"
#include "prevcmp.h"
#include "serial.h"
#include "rundir.h"
#include "runwork.h"
#include "statline_emulation.h"
#include "statline_volamos.h"
#include "util.h"
#include "volamos.h"

#define VOLUME "CORPUS"                 /* the configuration's directory */

/* ------------------------------------------------------------ strings */


/* ------------------------------------------------------- the pass file */

void corpus_free(struct corpus_pass *p)
{
    size_t i;

    free(p->work);
    free(p->report);
    free(p->ted);
    free(p->launcher);
    free(p->gate);
    free(p->defaultdbug);
    free(p->publish);
    free(p->run_dir);
    free(p->expect);
    free(p->wrap);
    free(p->wrap_args);
    free(p->runwrap);
    free(p->runwrap_args);
    free(p->runargs);
    free(p->launcherargs);
    for (i = 0; i < p->nsargs; i++) {
        free(p->sargs_name[i]);
        free(p->sargs[i]);
    }
    free(p->sargs_name);
    free(p->sargs);
    for (i = 0; i < p->nsinputs; i++) {
        free(p->sinput_name[i]);
        free(p->sinput[i]);
    }
    free(p->sinput_name);
    free(p->sinput);
    free(p->machine);
    free(p->rcput);
    free(p->orig);
    free(p->orig_by);
    free(p->record_to);
    free(p->test);
    free(p->expect_dir);
    prevint_free(&p->intended);
    prevint_free(&p->grow);
    for (i = 0; i < p->nunjudged; i++) {
        free(p->unjudged[i].entry);
        free(p->unjudged[i].config);
        free(p->unjudged[i].name);
        free(p->unjudged[i].reason);
    }
    free(p->unjudged);
    cexp_free(&p->expected);
    free(p->fix);
    free(p->observe_to);
    for (i = 0; i < p->nfiles; i++) {
        free(p->file_dest[i]);
        free(p->file_src[i]);
        free(p->file_tag[i]);
    }
    free(p->file_dest);
    free(p->file_src);
    free(p->file_tag);
    for (i = 0; i < p->ndirs; i++)
        free(p->dirs[i]);
    free(p->dirs);
    for (i = 0; i < p->nremoves; i++)
        free(p->removes[i]);
    free(p->removes);
    for (i = 0; i < p->njoblines; i++)
        free(p->joblines[i]);
    free(p->joblines);
    for (i = 0; i < p->nuae; i++)
        free(p->uae[i]);
    free(p->uae);
    for (i = 0; i < CORPUS_FLOPPIES; i++)
        free(p->floppy[i]);
    for (i = 0; i < p->nbuilds; i++) {
        free(p->builds[i].dir);
        free(p->builds[i].blitz2);
        free(p->builds[i].deflibs);
        free(p->builds[i].acidlibs);
    }
    free(p->builds);
    for (i = 0; i < p->nbjobs; i++) {
        free(p->bjobs[i].part);
        free(p->bjobs[i].src);
        free(p->bjobs[i].dest);
    }
    free(p->bjobs);
    for (i = 0; i < p->nconfigs; i++) {
        free(p->configs[i].tag);
        free(p->configs[i].base);
        free(p->configs[i].blitz2);
        free(p->configs[i].deflibs);
        free(p->configs[i].acidlibs);
    }
    free(p->configs);
    for (i = 0; i < p->nsources; i++) {
        free(p->sources[i]);
        free(p->source_names ? p->source_names[i] : NULL);
    }
    free(p->sources);
    free(p->source_names);
    for (i = 0; i < p->nmounts; i++) {
        free(p->mount_name[i]);
        free(p->mount_dir[i]);
    }
    free(p->mount_name);
    free(p->mount_dir);
    memset(p, 0, sizeof *p);
}

static int fail(struct corpus_pass *p, char *err, size_t errlen, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(err, errlen, fmt, ap);
    va_end(ap);
    corpus_free(p);
    return -1;
}

/* the next field up to '|' (malloc'd) */
static char *field(const char **s)
{
    const char *e = strchr(*s, '|');
    char *f;

    if (!e)
        e = *s + strlen(*s);
    f = strndup(*s, (size_t)(e - *s));
    *s = *e ? e + 1 : e;
    return f;
}

/* appends v to the list (takes it); 0 = ok */
static int push(char ***list, size_t *n, char *v)
{
    char **l = realloc(*list, (*n + 1) * sizeof *l);

    if (!l)
        return -1;
    *list = l;
    l[(*n)++] = v;
    return 0;
}

/* a path inside the volume: relative, no colon, no empty or .. part */
static int inside(const char *d)
{
    const char *s = d;

    if (!*d || *d == '/' || strchr(d, ':') || strchr(d, '\\'))
        return 0;
    for (;;) {
        size_t n = strcspn(s, "/");

        if (!n || (n == 2 && !strncmp(s, "..", 2)))
            return 0;
        if (!s[n])
            return 1;
        s += n + 1;
    }
}

int corpus_parse(const char *text, struct corpus_pass *p, char *err, size_t errlen)
{
    const char *line = text;
    unsigned no = 0;
    size_t i, k;

    memset(p, 0, sizeof *p);
    p->timeout = 300;
    p->host_limit = CORPUS_HOST_LIMIT;
    p->parallel = 1;
    p->stack = 4000;                    /* the compiler: the shell's default */
    p->run_stack = CORPUS_RUN_STACK;
    p->run = 1;
    p->min_free = RUNWORK_MIN_FREE_MIB;
    while (*line) {
        const char *eol = strchr(line, '\n'), *v;
        char key[32], *val;
        size_t n;

        if (!eol)
            eol = line + strlen(line);
        no++;
        n = (size_t)(eol - line);
        if (n && line[n - 1] == '\r')
            n--;
        if (!n || *line == '#') {
            line = *eol ? eol + 1 : eol;
            continue;
        }
        if (!(v = memchr(line, '=', n)) || (size_t)(v - line) >= sizeof key)
            return fail(p, err, errlen, "line %u: expected KEY=VALUE", no);
        memcpy(key, line, (size_t)(v - line));
        key[v - line] = 0;
        v++;
        if (!(val = strndup(v, n - (size_t)(v - line))))
            return fail(p, err, errlen, "out of memory");
        line = *eol ? eol + 1 : eol;

        if (!strcmp(key, "work") || !strcmp(key, "report") || !strcmp(key, "ted")
            || !strcmp(key, "launcher") || !strcmp(key, "gate") || !strcmp(key, "defaultdbug")
            || !strcmp(key, "publish") || !strcmp(key, "run_dir") || !strcmp(key, "expect") || !strcmp(key, "rcput")
            || !strcmp(key, "orig") || !strcmp(key, "orig_by") || !strcmp(key, "test")
            || !strcmp(key, "expect_dir") || !strcmp(key, "record_to")) {
            char **dst = !strcmp(key, "work") ? &p->work : !strcmp(key, "report") ? &p->report
                         : !strcmp(key, "ted") ? &p->ted : !strcmp(key, "launcher") ? &p->launcher
                         : !strcmp(key, "gate") ? &p->gate : !strcmp(key, "expect") ? &p->expect
                         : !strcmp(key, "defaultdbug") ? &p->defaultdbug
                         : !strcmp(key, "rcput") ? &p->rcput : !strcmp(key, "orig") ? &p->orig
                         : !strcmp(key, "orig_by") ? &p->orig_by
                         : !strcmp(key, "test") ? &p->test
                         : !strcmp(key, "expect_dir") ? &p->expect_dir
                         : !strcmp(key, "publish") ? &p->publish
                         : !strcmp(key, "run_dir") ? &p->run_dir : &p->record_to;

            free(*dst);
            *dst = val;
            continue;
        }
        if (!strcmp(key, "runtime_errors") || !strcmp(key, "overflow_check") || !strcmp(key, "debug_info") || !strcmp(key, "serial")
            || !strcmp(key, "regression") || !strcmp(key, "run") || !strcmp(key, "rtg") || !strcmp(key, "must_compile") || !strcmp(key, "mask_traps")
            || !strcmp(key, "notlarger") || !strcmp(key, "cell") || !strcmp(key, "editrun") || !strcmp(key, "host_compile")
            || !strcmp(key, "timeout") || !strcmp(key, "parallel") || !strcmp(key, "host_limit")
            || !strcmp(key, "stack") || !strcmp(key, "fixed") || !strcmp(key, "hang_after")
            || !strcmp(key, "crash_grace")) {
            char *e;
            unsigned long u = strtoul(val, &e, 10);

            if (!strcmp(key, "runtime_errors") || !strcmp(key, "overflow_check") || !strcmp(key, "debug_info") || !strcmp(key, "serial")
                || !strcmp(key, "regression") || !strcmp(key, "run") || !strcmp(key, "rtg")
                || !strcmp(key, "must_compile") || !strcmp(key, "mask_traps") || !strcmp(key, "cell")
                || !strcmp(key, "notlarger")
                || !strcmp(key, "editrun") || !strcmp(key, "host_compile")) {
                if (strcmp(val, "on") && strcmp(val, "off")) {
                    free(val);
                    return fail(p, err, errlen, "line %u: %s=on or %s=off", no, key, key);
                }
                *(!strcmp(key, "runtime_errors") ? &p->runtime_errors
                  : !strcmp(key, "overflow_check") ? &p->overflow_check
                  : !strcmp(key, "debug_info") ? &p->debug_info
                  : !strcmp(key, "serial") ? &p->serial
                  : !strcmp(key, "run") ? &p->run
                  : !strcmp(key, "rtg") ? &p->rtg
                  : !strcmp(key, "must_compile") ? &p->must_compile
                  : !strcmp(key, "cell") ? &p->cell
                  : !strcmp(key, "editrun") ? &p->editrun
                  : !strcmp(key, "host_compile") ? &p->host_compile
                  : !strcmp(key, "notlarger") ? &p->notlarger
                  : !strcmp(key, "mask_traps") ? &p->mask_traps : &p->regression)
                    = !strcmp(val, "on");
            } else if (!*val || *e || !u) {
                free(val);
                return fail(p, err, errlen, "line %u: %s needs a number > 0", no, key);
            } else if (!strcmp(key, "timeout"))
                p->timeout = (unsigned)u;
            else if (!strcmp(key, "parallel"))
                p->parallel = (unsigned)u;
            else if (!strcmp(key, "fixed"))
                p->fixed = (unsigned)u;
            else if (!strcmp(key, "hang_after"))
                p->hang_after = (unsigned)u;
            else if (!strcmp(key, "crash_grace"))
                p->crash_grace = (unsigned)u;
            else if (!strcmp(key, "host_limit"))
                p->host_limit = (unsigned)u;
            else {
                p->stack = (unsigned)u;
                p->run_stack = (unsigned)u;
            }
            free(val);
            continue;
        }
        if (!strcmp(key, "min_free")) {
            char *e;
            unsigned long long u = strtoull(val, &e, 10);
            int bad = !*val || *e || *val == '-';

            free(val);
            if (bad)
                return fail(p, err, errlen, "line %u: min_free needs a number (MiB, 0 = no check)",
                            no);
            p->min_free = u;
            continue;
        }
        if (!strcmp(key, "crash_check") || !strcmp(key, "end_on_alert")) {
            int check = !strcmp(key, "crash_check");

            if (strcmp(val, check ? "off" : "any")) {
                free(val);
                return fail(p, err, errlen, check ? "line %u: crash_check=off" : "line %u: end_on_alert=any", no);
            }
            *(check ? &p->crash_check_off : &p->end_on_alert) = 1;
            free(val);
            continue;
        }
        if (!strcmp(key, "hang_from")) {
            if (strcmp(val, "run")) {
                free(val);
                return fail(p, err, errlen, "line %u: hang_from=run", no);
            }
            p->hang_from_run = 1;
            free(val);
            continue;
        }
        if (!strcmp(key, "record")) {
            if (strcmp(val, "check") && strcmp(val, "write")) {
                free(val);
                return fail(p, err, errlen, "line %u: record=check or record=write", no);
            }
            p->record = !strcmp(val, "check") ? CORPUS_RECORD_CHECK : CORPUS_RECORD_WRITE;
            free(val);
            continue;
        }
        if (!strcmp(key, "layout")) {
            if (strcmp(val, "stack")) {
                free(val);
                return fail(p, err, errlen, "line %u: layout=stack", no);
            }
            p->layout_stack = 1;
            free(val);
            continue;
        }
        if (!strcmp(key, "config")) {
            struct corpus_config c, *v2;
            const char *s = val;
            char *expect, *b;

            c.tag = field(&s);
            expect = field(&s);
            c.blitz2 = field(&s);
            c.deflibs = field(&s);
            c.acidlibs = field(&s);
            /* exe:BASE, output:BASE: compared with the configuration BASE
               instead of the reference */
            c.base = NULL;
            if (expect && (b = strchr(expect, ':')) != NULL) {
                *b++ = 0;
                c.base = *b ? strdup(b) : NULL;
                if (!c.base)
                    *expect = 0;
            }
            c.expect = expect && !strcmp(expect, "ref") ? CORPUS_REF
                       : expect && !strcmp(expect, "exe") ? CORPUS_EXE
                       : expect && !strcmp(expect, "exeinfo") ? CORPUS_EXEINFO : CORPUS_OUTPUT;
            if (!c.tag || !*c.tag || !expect || !c.acidlibs || !*c.acidlibs || *s
                || (strcmp(expect, "ref") && strcmp(expect, "exe") && strcmp(expect, "exeinfo")
                    && strcmp(expect, "output"))
                || (c.base && (c.expect == CORPUS_REF || c.expect == CORPUS_EXEINFO))
                || (c.expect == CORPUS_REF && p->nconfigs)
                || !(v2 = realloc(p->configs, (p->nconfigs + 1) * sizeof *v2))) {
                free(c.tag);
                free(c.base);
                free(expect);
                free(c.blitz2);
                free(c.deflibs);
                free(c.acidlibs);
                free(val);
                return fail(p, err, errlen,
                            "line %u: config=TAG|ref|exe|exeinfo|output|BLITZ2|DEFLIBS|"
                            "ACIDLIBS (the first and only the first is ref; exe:BASE and "
                            "output:BASE compare with the configuration BASE)", no);
            }
            free(expect);
            free(val);
            p->configs = v2;
            p->configs[p->nconfigs++] = c;
            continue;
        }
        if (!strcmp(key, "intended")) {
            char msg[300];
            int r = prevint_add(&p->intended, val, msg, sizeof msg);

            free(val);
            if (r)
                return fail(p, err, errlen, "line %u: intended=%s", no,
                            r < 0 ? msg : "TEST:NAME or ON (a library path is not for the corpus)");
            continue;
        }
        if (!strcmp(key, "grow")) {
            char msg[300];
            int r = prevint_add_grow(&p->grow, val, msg, sizeof msg);

            free(val);
            if (r)
                return fail(p, err, errlen, "line %u: grow=%s", no, msg);
            continue;
        }
        if (!strcmp(key, "unjudged")) {
            /* TEST:CONFIG:NAME|REASON; checked against the pass below */
            struct corpus_unjudged u = { 0 }, *v2;
            char *bar = strchr(val, '|'), *c1 = strchr(val, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
            char *c3 = c2 ? strchr(c2 + 1, ':') : NULL;

            if (!bar || !c1 || !c2 || c2 > bar || c1 == val || c2 == c1 + 1 || bar == c2 + 1
                || !bar[1] || (c3 && c3 < bar)) {
                free(val);
                return fail(p, err, errlen, "line %u: unjudged=TEST:CONFIG:NAME|REASON", no);
            }
            u.entry = strndup(val, (size_t)(bar - val));
            u.config = strndup(c1 + 1, (size_t)(c2 - c1 - 1));
            u.name = strndup(c2 + 1, (size_t)(bar - c2 - 1));
            u.reason = strdup(bar + 1);
            free(val);
            if (!u.entry || !u.config || !u.name || !u.reason
                || !(v2 = realloc(p->unjudged, (p->nunjudged + 1) * sizeof *v2))) {
                free(u.entry);
                free(u.config);
                free(u.name);
                free(u.reason);
                return fail(p, err, errlen, "out of memory");
            }
            p->unjudged = v2;
            p->unjudged[p->nunjudged++] = u;
            continue;
        }
        if (!strcmp(key, "source")) {
            char **v2 = realloc(p->sources, (p->nsources + 1) * sizeof *v2), **n2;
            char *bar = strchr(val, '|'), *name = NULL;

            if (v2)
                p->sources = v2;
            if (!v2 || !(n2 = realloc(p->source_names, (p->nsources + 1) * sizeof *n2))) {
                free(val);
                return fail(p, err, errlen, "out of memory");
            }
            p->source_names = n2;
            if (bar) {
                *bar = 0;
                if (!*val || !inside(bar + 1) || !(name = strdup(bar + 1))) {
                    free(val);
                    return fail(p, err, errlen, "line %u: source=PATH[|NAME] (NAME a path inside the volume)", no);
                }
            }
            p->source_names[p->nsources] = name;
            p->sources[p->nsources++] = val;
            continue;
        }
        if (!strcmp(key, "mount")) {
            const char *s = val;
            char *name = field(&s), *dir = field(&s), **n2, **d2;

            if (!name || !*name || !dir || !*dir || *s || strchr(name, ':')
                || !(n2 = realloc(p->mount_name, (p->nmounts + 1) * sizeof *n2))
                || !(p->mount_name = n2, d2 = realloc(p->mount_dir, (p->nmounts + 1) * sizeof *d2))) {
                free(name);
                free(dir);
                free(val);
                return fail(p, err, errlen, "line %u: mount=NAME|DIR (NAME without colon)", no);
            }
            p->mount_dir = d2;
            p->mount_name[p->nmounts] = name;
            p->mount_dir[p->nmounts++] = dir;
            free(val);
            continue;
        }
        if (!strcmp(key, "file")) {
            const char *s = val;
            char *dest = field(&s), *src = field(&s), **d2, **s2, **t2;
            /* a third field (also an empty one) is the configuration */
            char *tag = s > val && s[-1] == '|' ? field(&s) : NULL;

            if (!dest || !src || !inside(dest) || !*src || (tag && !*tag) || *s
                || !(d2 = realloc(p->file_dest, (p->nfiles + 1) * sizeof *d2))
                || !(p->file_dest = d2, s2 = realloc(p->file_src, (p->nfiles + 1) * sizeof *s2))
                || !(p->file_src = s2, t2 = realloc(p->file_tag, (p->nfiles + 1) * sizeof *t2))) {
                free(dest);
                free(src);
                free(tag);
                free(val);
                return fail(p, err, errlen,
                            "line %u: file=DEST|SRC[|TAG] (DEST inside the volume)", no);
            }
            p->file_tag = t2;
            p->file_tag[p->nfiles] = tag;
            p->file_dest[p->nfiles] = dest;
            p->file_src[p->nfiles++] = src;
            free(val);
            continue;
        }
        if (!strcmp(key, "dir") || !strcmp(key, "remove")) {
            int d = !strcmp(key, "dir");

            if (!inside(val) || push(d ? &p->dirs : &p->removes, d ? &p->ndirs : &p->nremoves, val)) {
                free(val);
                return fail(p, err, errlen, "line %u: %s=DEST (inside the volume)", no, key);
            }
            continue;
        }
        if (!strcmp(key, "machine")) {
            if (!*val || !amiga_emulation_machine_known(val)) {
                free(val);
                return fail(p, err, errlen, "line %u: machine=NAME (a1200, a500, a500-68010, a500-204, a600)", no);
            }
            free(p->machine);
            p->machine = val;
            continue;
        }
        if (!strcmp(key, "uae")) {
            const char *eq = strchr(val, '=');

            if (!eq || eq == val || push(&p->uae, &p->nuae, val)) {
                free(val);
                return fail(p, err, errlen, "line %u: uae=KEY=VALUE", no);
            }
            continue;
        }
        if (!strcmp(key, "floppy")) {
            /* N|SRC: N a drive 0 to 3, once per drive, SRC not empty */
            unsigned unit = (unsigned)(val[0] - '0');

            if (val[0] < '0' || unit >= CORPUS_FLOPPIES || val[1] != '|' || !val[2]
                || p->floppy[unit]) {
                free(val);
                return fail(p, err, errlen,
                            "line %u: floppy=N|SRC (N from 0 to 3, once per drive)", no);
            }
            p->floppy[unit] = strdup(val + 2);
            free(val);
            if (!p->floppy[unit])
                return fail(p, err, errlen, "line %u: out of memory", no);
            continue;
        }
        if (!strcmp(key, "build")) {
            const char *f = val;
            char *dir = field(&f), *b2 = field(&f), *def = field(&f), *acid = field(&f), *re = field(&f);
            char *ov = *f ? field(&f) : strdup("off");
            char *di = *f ? field(&f) : strdup("off");
            struct corpus_build *nb = NULL;
            int ok = dir && b2 && def && acid && re && ov && inside(dir) && *b2 && *def && *acid && !*f
                     && (!strcmp(re, "on") || !strcmp(re, "off")) && (!strcmp(ov, "on") || !strcmp(ov, "off"))
                     && di && (!strcmp(di, "on") || !strcmp(di, "off"));

            if (ok && (nb = realloc(p->builds, (p->nbuilds + 1) * sizeof *nb))) {
                p->builds = nb;
                nb[p->nbuilds].dir = dir;
                nb[p->nbuilds].blitz2 = b2;
                nb[p->nbuilds].deflibs = def;
                nb[p->nbuilds].acidlibs = acid;
                nb[p->nbuilds].runtime_errors = !strcmp(re, "on");
                nb[p->nbuilds].overflow_check = !strcmp(ov, "on");
                nb[p->nbuilds++].debug_info = !strcmp(di, "on");
                free(di);
                free(re);
                free(ov);
                free(val);
                continue;
            }
            free(dir);
            free(b2);
            free(def);
            free(acid);
            free(re);
            free(ov);
            free(di);
            free(val);
            return fail(p, err, errlen, "line %u: build=DIR|BLITZ2|DEFLIBS|ACIDLIBS|on|off[|on|off[|on|off]] (DIR inside the volume)",
                        no);
        }
        if (!strcmp(key, "build_job")) {
            const char *f = val;
            char *part = field(&f), *src = field(&f), *dest = field(&f);
            struct corpus_build_job *nj = NULL;
            int ok = part && src && dest && *part && *src && inside(dest) && !*f
                     && (!strcmp(part, "-") || inside(part));

            if (ok && (nj = realloc(p->bjobs, (p->nbjobs + 1) * sizeof *nj))) {
                p->bjobs = nj;
                if (!strcmp(part, "-")) {
                    free(part);
                    part = NULL;
                }
                nj[p->nbjobs].part = part;
                nj[p->nbjobs].src = src;
                nj[p->nbjobs++].dest = dest;
                free(val);
                continue;
            }
            free(part);
            free(src);
            free(dest);
            free(val);
            return fail(p, err, errlen, "line %u: build_job=PART|SRC|DEST (PART - or the DIR of a build=, DEST "
                        "inside the volume)", no);
        }
        if (!strcmp(key, "jobline")) {
            if (!*val || push(&p->joblines, &p->njoblines, val)) {
                free(val);
                return fail(p, err, errlen, "line %u: jobline=LINE", no);
            }
            continue;
        }
        if (!strcmp(key, "runargs")) {
            if (!*val) {
                free(val);
                return fail(p, err, errlen, "line %u: runargs=ARGS", no);
            }
            free(p->runargs);
            p->runargs = val;
            continue;
        }
        if (!strcmp(key, "args") || !strcmp(key, "input")) {
            /* the arguments or the input of one source's program */
            int in = !strcmp(key, "input");
            const char *r = val;
            char *name = field(&r), *arg = strchr(val, '|') ? strdup(r) : NULL;
            char ***names = in ? &p->sinput_name : &p->sargs_name, ***vals = in ? &p->sinput : &p->sargs;
            size_t *cnt = in ? &p->nsinputs : &p->nsargs;
            char **n2 = NULL, **v2 = NULL;

            if (name && *name && arg && *arg && (!in || inside(arg))
                && (n2 = realloc(*names, (*cnt + 1) * sizeof *n2)) != NULL
                && (*names = n2, v2 = realloc(*vals, (*cnt + 1) * sizeof *v2)) != NULL) {
                *vals = v2;
                (*names)[*cnt] = name;
                (*vals)[(*cnt)++] = arg;
                free(val);
                continue;
            }
            free(name);
            free(arg);
            free(val);
            return fail(p, err, errlen, "line %u: %s", no,
                        in ? "input=NAME|DEST (DEST inside the volume)" : "args=NAME|ARGS");
        }
        if (!strcmp(key, "launcherargs")) {
            if (!*val) {
                free(val);
                return fail(p, err, errlen, "line %u: launcherargs=ARGS", no);
            }
            free(p->launcherargs);
            p->launcherargs = val;
            continue;
        }
        if (!strcmp(key, "wrap") || !strcmp(key, "runwrap")) {
            const char *s = val;
            char *path = field(&s), *args = *val && strchr(val, '|') ? strdup(s) : NULL;
            int run = !strcmp(key, "runwrap");

            if (!path || !*path || (strchr(val, '|') && !args)) {
                free(path);
                free(args);
                free(val);
                return fail(p, err, errlen, "line %u: %s=PATH[|ARGS]", no, key);
            }
            free(run ? p->runwrap : p->wrap);
            free(run ? p->runwrap_args : p->wrap_args);
            *(run ? &p->runwrap : &p->wrap) = path;
            *(run ? &p->runwrap_args : &p->wrap_args) = args;
            free(val);
            continue;
        }
        if (!strcmp(key, "cli")) {
            /* a command-line compile of a cell (change ab3-test-model) */
            if (strcmp(val, "ab3") && strcmp(val, "amiblitz3")) {
                free(val);
                return fail(p, err, errlen, "line %u: cli=ab3 or cli=amiblitz3", no);
            }
            p->cli = !strcmp(val, "ab3") ? CORPUS_CLI_AB3 : CORPUS_CLI_AMIBLITZ3;
            free(val);
            continue;
        }
        free(val);
        return fail(p, err, errlen, "line %u: unknown key %s", no, key);
    }
    if (p->cli && ((!p->cell && p->run) || p->editrun || p->wrap || p->nbuilds || p->nbjobs || p->njoblines
                   || p->overflow_check || p->debug_info))
        return fail(p, err, errlen, "cli= needs cell=on or run=off, and no editrun=, wrap=, build=, build_job=, "
                    "jobline=, overflow_check=on, debug_info=on");
    if (!p->work || !p->report || !p->ted || (p->run && !p->launcher))
        return fail(p, err, errlen, "work, report, ted and launcher are needed");
    if (p->hang_from_run && (!p->hang_after || !p->run))
        return fail(p, err, errlen, "hang_from=run needs hang_after= and runs (not run=off)");
    if (p->must_compile && p->run)
        return fail(p, err, errlen, "must_compile=on needs run=off");
    /* a host compile never runs a program: a pass that runs its programs is refused
       (a cell's run is the case runner's: it decides the host compile itself) */
    if (p->host_compile && p->run && !p->cell)
        return fail(p, err, errlen, "host_compile=on needs run=off (or cell=on)");
    /* compile only: nothing that belongs to the runs */
    if (!p->run && (p->launcher || p->gate || p->serial || p->runwrap || p->runargs || p->launcherargs
                      || p->expect))
        return fail(p, err, errlen, "run=off: no launcher, gate, serial, runwrap, runargs, launcherargs, "
                    "expect");
    /* a cell of the BASIC test model: one configuration and one source, no
       judging of the pass's own */
    if ((p->nbuilds || p->nbjobs) && !p->cell)
        return fail(p, err, errlen, "build= and build_job= need cell=on");
    /* a run from the editor: a cell's, without the settings of the shell start */
    if (p->editrun && !p->cell)
        return fail(p, err, errlen, "editrun=on needs cell=on");
    /* args= and input=: a program that runs, a source of the pass, once */
    if ((p->nsargs || p->nsinputs) && (!p->run || p->editrun))
        return fail(p, err, errlen, "args= and input= need runs from the shell (not run=off, editrun=on)");
    /* AmigaDOS 1.3's Execute reads a < in the script as the start of a
       parameter and the job does not start at all */
    if (p->nsinputs && amiga_emulation_machine_kickstart(p->machine) < 36)
        return fail(p, err, errlen, "input= needs Kickstart 2.0 or later (machine=%s): the job script of "
                    "Kickstart 1.x cannot redirect the input", p->machine);
    for (int in = 0; in < 2; in++) {
        char **names = in ? p->sinput_name : p->sargs_name;
        size_t n = in ? p->nsinputs : p->nsargs;

        for (i = 0; i < n; i++) {
            int found = 0;

            for (k = 0; k < i; k++)
                if (!strcmp(names[i], names[k]))
                    return fail(p, err, errlen, "%s=%s twice", in ? "input" : "args", names[i]);
            for (k = 0; k < p->nsources && !found; k++) {
                char *sn = corpus_source_name(p, k);

                found = sn && !strcmp(sn, names[i]);
                free(sn);
            }
            if (!found)
                return fail(p, err, errlen, "%s=%s: no source of that name", in ? "input" : "args",
                            names[i]);
        }
    }
    if (p->editrun && (p->runwrap || p->runargs || p->launcherargs))
        return fail(p, err, errlen, "editrun=on: the program runs from the editor; no %s",
                    p->runwrap ? "runwrap=" : p->runargs ? "runargs=" : "launcherargs=");
    for (i = 0; i < p->nbuilds; i++)
        for (k = 0; k < i; k++)
            if (!strcasecmp(p->builds[i].dir, p->builds[k].dir))
                return fail(p, err, errlen, "build=%s twice", p->builds[i].dir);
    for (i = 0; i < p->nbjobs; i++) {
        if (!p->bjobs[i].part)
            continue;
        for (k = 0; k < p->nbuilds && strcmp(p->bjobs[i].part, p->builds[k].dir); k++)
            ;
        if (k == p->nbuilds)
            return fail(p, err, errlen, "build_job=%s|...: no build=%s", p->bjobs[i].part, p->bjobs[i].part);
    }
    if (p->cell) {
        if (p->nconfigs != 1 || p->nsources != 1 || p->expect || p->expect_dir || p->orig || p->fixed
            || p->regression || p->record || p->gate || p->publish)
            return fail(p, err, errlen, "cell=on: one configuration and one source, no expect=, "
                        "expect_dir=, orig=, fixed=, regression=, record=, gate=, publish=");
        goto common;
    }
    /* a fixed bug-orig test and an expect test have no reference, every
       other pass one first */
    if (p->fixed && p->regression)
        return fail(p, err, errlen, "fixed= and regression=on exclude each other");
    if (p->fixed || p->regression) {
        const char *key = p->fixed ? "fixed=" : "regression=on";

        if (!p->expect)
            return fail(p, err, errlen, "%s needs expect=", key);
        if (!p->nconfigs || p->configs[0].expect == CORPUS_REF || !p->nsources)
            return fail(p, err, errlen, "%s: configurations without a reference (no "
                        "EXPECT ref) and a source are needed", key);
    } else if (p->orig && !p->expect)
        return fail(p, err, errlen, "orig= needs expect=");
    else if (p->nconfigs && p->configs[0].expect != CORPUS_REF)
        return fail(p, err, errlen, "the first configuration is the reference (EXPECT ref)");
    else if ((p->nconfigs < 2 && !p->expect_dir && !p->must_compile) || !p->nconfigs || !p->nsources)
        return fail(p, err, errlen, "a reference, another configuration and sources are needed "
                    "(with expect_dir= or must_compile=on the reference alone is enough)");
    /* a bug-orig test is judged against the recorded original */
    if (p->expect && !p->fixed && !p->regression && !p->orig)
        return fail(p, err, errlen, "a bug-orig test (expect= without fixed= and "
                    "regression=on) needs orig=, the recorded observation of the original");
    if (p->orig && p->regression)
        return fail(p, err, errlen, "orig= belongs to a bug-orig test, not to regression=on");
    if (p->record && p->fixed)
        return fail(p, err, errlen, "record= needs the reference (a pass without fixed=)");
    /* the compare test of the recorded original: of a pass with the
       reference */
    if (p->record && !p->orig)
        return fail(p, err, errlen, "record= needs orig= (a bug-orig test with the reference)");
    if ((p->record == CORPUS_RECORD_WRITE) != (p->record_to != NULL)
        || (p->record_to && !*p->record_to))
        return fail(p, err, errlen, "record=write and record_to=PATH belong together");
    if (p->layout_stack && p->record != CORPUS_RECORD_WRITE)
        return fail(p, err, errlen, "layout=stack needs record=write");
    /* the expected outputs: for the runs of a pass that compares */
    if (p->expect_dir && (!*p->expect_dir || !p->run || p->expect))
        return fail(p, err, errlen, "expect_dir=DIR: not with run=off or expect=");
    if (p->expect && p->nsources != 1)
        return fail(p, err, errlen, "expect= needs exactly one source");
common:
    /* Kickstart 1.x: no $RC (rcput instead), no gate (reqclosetest needs V36) */
    if (amiga_emulation_machine_kickstart(p->machine) < 36 && (!p->rcput || p->gate))
        return fail(p, err, errlen, "machine=%s (Kickstart 1.x) needs rcput= and no gate=",
                    p->machine);
    if ((p->intended.n || p->intended.all) && !p->test)
        return fail(p, err, errlen, "intended= needs test= (the ctest name)");
    if (p->notlarger && !p->test)
        return fail(p, err, errlen, "notlarger=on needs test= (the ctest name)");
    if (p->grow.n && !p->notlarger)
        return fail(p, err, errlen, "grow= needs notlarger=on");
    /* names: one directory per configuration, AmigaDOS ignores case */
    for (i = 0; i < p->nconfigs; i++)
        for (k = 0; k < i; k++)
            if (!strcasecmp(p->configs[i].tag, p->configs[k].tag))
                return fail(p, err, errlen, "configuration %s twice", p->configs[i].tag);
    /* exe:BASE, output:BASE: BASE is another configuration of the pass */
    for (i = 0; i < p->nconfigs; i++) {
        if (!p->configs[i].base)
            continue;
        for (k = 0; k < p->nconfigs; k++)
            if (k != i && !strcmp(p->configs[i].base, p->configs[k].tag))
                break;
        if (k == p->nconfigs)
            return fail(p, err, errlen, "configuration %s: %s is no other configuration",
                        p->configs[i].tag, p->configs[i].base);
    }
    /* the configuration of a file= with TAG */
    for (i = 0; i < p->nfiles; i++) {
        if (!p->file_tag[i])
            continue;
        for (k = 0; k < p->nconfigs; k++)
            if (!strcmp(p->file_tag[i], p->configs[k].tag))
                break;
        if (k == p->nconfigs)
            return fail(p, err, errlen, "file=%s: no configuration %s", p->file_dest[i],
                        p->file_tag[i]);
    }
    /* unjudged=: an entry of this pass, one of its configurations and sources */
    if (p->nunjudged && (!p->expect_dir || !p->test))
        return fail(p, err, errlen, "unjudged= needs expect_dir= and test= (the ctest name)");
    for (i = 0; i < p->nunjudged; i++) {
        const struct corpus_unjudged *u = &p->unjudged[i];
        size_t n = strlen(p->test);
        int found = 0;

        if (strncmp(u->entry, p->test, n) || u->entry[n] != ':')
            return fail(p, err, errlen, "unjudged=%s: not an entry of the pass %s", u->entry,
                        p->test);
        for (k = 0; k < p->nconfigs && strcmp(u->config, p->configs[k].tag); k++)
            ;
        if (k == p->nconfigs)
            return fail(p, err, errlen, "unjudged=%s: the pass has no configuration %s",
                        u->entry, u->config);
        for (k = 0; k < p->nsources && !found; k++) {
            char *a = corpus_source_name(p, k);

            found = a && !strcmp(a, u->name);
            free(a);
        }
        if (!found)
            return fail(p, err, errlen, "unjudged=%s: the pass has no program %s", u->entry,
                        u->name);
        for (k = 0; k < i; k++)
            if (!strcmp(u->entry, p->unjudged[k].entry))
                return fail(p, err, errlen, "unjudged=%s twice", u->entry);
    }
    for (i = 0; i < p->nsources; i++)
        for (k = 0; k < i; k++) {
            char *a = corpus_source_name(p, i), *b = corpus_source_name(p, k);
            int same = a && b && !strcasecmp(a, b);

            free(a);
            free(b);
            if (same)
                return fail(p, err, errlen, "two sources named like %s", p->sources[i]);
        }
    return 0;
}

/* the configuration k is not run: it and the files only for it go */
static void drop_config(struct corpus_pass *p, size_t k)
{
    size_t i, j = 0;

    for (i = 0; i < p->nfiles; i++) {
        if (p->file_tag[i] && !strcmp(p->file_tag[i], p->configs[k].tag)) {
            free(p->file_dest[i]);
            free(p->file_src[i]);
            free(p->file_tag[i]);
            continue;
        }
        p->file_dest[j] = p->file_dest[i];
        p->file_src[j] = p->file_src[i];
        p->file_tag[j++] = p->file_tag[i];
    }
    p->nfiles = j;
    free(p->configs[k].tag);
    free(p->configs[k].base);
    free(p->configs[k].blitz2);
    free(p->configs[k].deflibs);
    free(p->configs[k].acidlibs);
    memmove(p->configs + k, p->configs + k + 1, (p->nconfigs - k - 1) * sizeof *p->configs);
    p->nconfigs--;
}

void corpus_select(struct corpus_pass *p)
{
    /* a fixed test has no reference (its orig= is only checked) */
    if (!p->orig || p->fixed)
        return;
    if (p->record)
        while (p->nconfigs > 1)
            drop_config(p, 1);
    else
        drop_config(p, 0);
}

int corpus_layout(struct corpus_pass *p, FILE *log)
{
    if (!p->layout_stack)
        return 0;
    p->stack += CORPUS_LAYOUT_STACK;
    p->run_stack += CORPUS_LAYOUT_STACK;
    if (log)
        fprintf(log, "corpus: layout: Stack %u (%u bytes more: the memory of the compiler and "
                "the program lies elsewhere)\n", p->stack, (unsigned)CORPUS_LAYOUT_STACK);
    return 0;
}

/* the index of the configuration tag, nconfigs if none */
static size_t config_index(const struct corpus_pass *p, const char *tag)
{
    size_t k;

    for (k = 0; k < p->nconfigs && strcmp(p->configs[k].tag, tag); k++)
        ;
    return k;
}

/* only the configurations k0 and k1 (k1 >= k0; k0 == k1: one) stay */
static void keep_configs(struct corpus_pass *p, size_t k0, size_t k1)
{
    while (p->nconfigs > k1 + 1)
        drop_config(p, k1 + 1);
    while (k1 > k0 + 1)
        drop_config(p, --k1);
    while (k0 > 0) {
        drop_config(p, 0);
        k0--;
    }
}

/* the source i stays (keep[i]) or goes */
static void keep_sources(struct corpus_pass *p, const unsigned char *keep)
{
    size_t i, j = 0;

    for (i = 0; i < p->nsources; i++) {
        if (keep[i])
            p->sources[j++] = p->sources[i];
        else
            free(p->sources[i]);
    }
    p->nsources = j;
}

int corpus_update(struct corpus_pass *p, const char *tag, const struct cexp_fix *fix,
                  size_t nfix, char *err, size_t errlen)
{
    size_t k;

    if (!p->expect_dir) {
        snprintf(err, errlen, "the pass has no expect_dir=");
        return -1;
    }
    if ((k = config_index(p, tag)) == p->nconfigs) {
        snprintf(err, errlen, "the pass has no configuration %s", tag);
        return -1;
    }
    cexp_free(&p->expected);
    if (cexp_load(&p->expected, p->expect_dir, CEXP_MISSING_OK, err, errlen))
        return -1;
    if (nfix && !(p->fix = malloc(nfix * sizeof *p->fix))) {
        snprintf(err, errlen, "out of memory");
        return -1;
    }
    if (nfix)
        memcpy(p->fix, fix, nfix * sizeof *fix);
    p->nfix = nfix;
    /* the others are not run; nothing is compared with them */
    keep_configs(p, k, k);
    p->configs[0].expect = CORPUS_OUTPUT;
    free(p->configs[0].base);
    p->configs[0].base = NULL;
    p->update = CORPUS_UPDATE_OUT;
    return 0;
}

int corpus_observe(struct corpus_pass *p, const char *tag, const char *dir, int layout_stack,
                   char *err, size_t errlen)
{
    size_t k = config_index(p, tag);

    if (k == p->nconfigs) {
        snprintf(err, errlen, "the pass has no configuration %s", tag);
        return -1;
    }
    /* the observations are the expected data of a corpus pass; a bug-orig
       pass has its own record (record=), and its selection would drop the
       one configuration kept here */
    if (p->orig || p->expect || p->record) {
        snprintf(err, errlen, "--observe is not for a bug-orig or expect pass (orig=, expect=, "
                 "record=)");
        return -1;
    }
    free(p->work);
    free(p->report);
    /* a work directory and report of its own beside DIR: the two runs of
       the record use the same pass file at the same time, and the pass's
       own work directory belongs to its test */
    p->work = str_printf("%s.work", dir);
    p->report = str_printf("%s.txt", dir);
    if (!(p->observe_to = strdup(dir)) || !p->work || !p->report) {
        snprintf(err, errlen, "out of memory");
        return -1;
    }
    keep_configs(p, k, k);
    p->configs[0].expect = CORPUS_OUTPUT;
    free(p->configs[0].base);
    p->configs[0].base = NULL;
    p->layout_stack = layout_stack;
    return 0;
}

int corpus_only(struct corpus_pass *p, const char *const *names, size_t n, char *err,
                size_t errlen)
{
    unsigned char *keep;
    size_t i, k;

    if (!n)
        return 0;
    if (!(keep = calloc(p->nsources ? p->nsources : 1, 1))) {
        snprintf(err, errlen, "out of memory");
        return -1;
    }
    for (k = 0; k < n; k++) {
        int found = 0;

        for (i = 0; i < p->nsources; i++) {
            char *nm = corpus_source_name(p, i);

            if (nm && !strcmp(nm, names[k]))
                keep[i] = found = 1;
            free(nm);
        }
        if (!found) {
            snprintf(err, errlen, "%s: no source of the pass", names[k]);
            free(keep);
            return -1;
        }
    }
    keep_sources(p, keep);
    free(keep);
    return 0;
}

char *corpus_expect_path(const struct corpus_pass *p, size_t i, const char *ext)
{
    char *n = corpus_source_name(p, i);
    char *path = n ? str_printf("%s/%s%s", p->expect_dir, n, ext) : NULL;

    free(n);
    return path;
}

int corpus_load_expect(struct corpus_pass *p, char *err, size_t errlen)
{
    size_t i, k;

    if (!p->expect_dir)
        return 0;
    cexp_free(&p->expected);
    if (cexp_load(&p->expected, p->expect_dir, CEXP_STRICT, err, errlen))
        return -1;
    for (i = 0; i < p->nsources; i++)
        for (k = 0; k < (p->serial ? 2u : 1u); k++) {
            char *n = corpus_source_name(p, i);
            int missing = !n || !cexp_has(cexp_find(&p->expected, n), k ? CEXP_SERIAL : CEXP_OUT);

            if (missing)
                snprintf(err, errlen, "no %s/%s%s (the expected output: cmake --build --preset "
                         "amiga --target corpus-expect-update)", p->expect_dir, n ? n : "?",
                         k ? ".serial" : ".out");
            free(n);
            if (missing)
                return -1;
        }
    return 0;
}

int corpus_expect_diff(const uint8_t *want, size_t wlen, const uint8_t *got, size_t glen,
                       char *what, size_t len)
{
    return cexp_diff(want, wlen, got, glen, what, len);
}

/* the files of configuration c are there */
static int config_files(const struct corpus_pass *p, size_t c)
{
    return !access(p->configs[c].blitz2, R_OK) && !access(p->configs[c].deflibs, R_OK)
           && !access(p->configs[c].acidlibs, R_OK);
}

/* 1 = the file names "NAME:" (case ignored), e.g. a string "BB2:..." */
static int names_volume(const char *path, const char *name)
{
    size_t len, n = strlen(name), i;
    uint8_t *d = read_file(path, &len);
    int found = 0;

    for (i = 0; d && !found && i + n < len; i++)
        found = !strncasecmp((const char *)d + i, name, n) && d[i + n] == ':';
    free(d);
    return found;
}

/* a pass that compares with expect_dir= without the CD (corpus_skip_missing) */
static void skip_missing_expect(struct corpus_pass *p, FILE *log)
{
    size_t k, i, j;

    if (p->defaultdbug && access(p->defaultdbug, R_OK)) {
        if (log)
            fprintf(log, "corpus: no %s - run without blitz2:defaultdbug\n", p->defaultdbug);
        free(p->defaultdbug);
        p->defaultdbug = NULL;
    }
    for (k = 0; k < p->nmounts;) {
        if (!access(p->mount_dir[k], R_OK | X_OK)) {
            k++;
            continue;
        }
        for (i = j = 0; i < p->nsources; i++) {
            if (names_volume(p->sources[i], p->mount_name[k])) {
                if (log)
                    fprintf(log, "corpus: no %s for %s: - %s left out\n", p->mount_dir[k],
                            p->mount_name[k], p->sources[i]);
                free(p->sources[i]);
                continue;
            }
            p->sources[j++] = p->sources[i];
        }
        p->nsources = j;
        free(p->mount_name[k]);
        free(p->mount_dir[k]);
        memmove(p->mount_name + k, p->mount_name + k + 1, (p->nmounts - k - 1) * sizeof *p->mount_name);
        memmove(p->mount_dir + k, p->mount_dir + k + 1, (p->nmounts - k - 1) * sizeof *p->mount_dir);
        p->nmounts--;
    }
}

/* the configuration prev (exe:BASE) of a build whose compiler exists but whose libraries or
   userlibs for this pass do not (a commit that adds a variant or a userlib: the previous commit
   has no such file): 1 = its files are all there */
static int prev_files_ok(const struct corpus_pass *p, size_t c)
{
    size_t i;

    for (i = 0; i < p->nfiles; i++)
        if (p->file_tag[i] && !strcmp(p->file_tag[i], p->configs[c].tag) && access(p->file_src[i], R_OK))
            return 0;
    return config_files(p, c);
}

void corpus_skip_missing(struct corpus_pass *p, FILE *log)
{
    size_t c;

    /* prev without its libraries: not judged (a missing compiler is a skipped run, as before) */
    for (c = p->nconfigs; c-- > 1;)
        if (p->configs[c].base && !strcmp(p->configs[c].tag, "prev") && p->nconfigs > 1
            && !access(p->configs[c].blitz2, R_OK) && !prev_files_ok(p, c)) {
            if (log)
                fprintf(log, "corpus: prev: libraries or userlibs of the previous commit are missing - not judged\n");
            drop_config(p, c);
        }

    if (p->expect_dir && !p->orig && !p->expect && !p->update && !p->observe_to) {
        skip_missing_expect(p, log);
        return;
    }
    if (!p->orig || p->record || p->fixed)
        return;
    /* the CD's libraries (port) and blitz2:defaultdbug are missing without
       the CD: the other configurations are judged without them (one stays
       if none is there: the run is skipped) */
    for (c = p->nconfigs; c-- > 0;)
        if (p->nconfigs > 1 && !config_files(p, c)) {
            if (log)
                fprintf(log, "corpus: %s: no %s - not judged\n", p->configs[c].tag,
                        access(p->configs[c].blitz2, R_OK) ? p->configs[c].blitz2
                        : access(p->configs[c].deflibs, R_OK) ? p->configs[c].deflibs
                        : p->configs[c].acidlibs);
            drop_config(p, c);
        }
    /* the module is never part of a program (CREATE EXECUTABLE links
       runerrlib and rundebuglib; only COMPILE/RUN hands blitz2:defaultdbug
       to dhandlerlib): the run goes without it */
    if (p->defaultdbug && access(p->defaultdbug, R_OK)) {
        if (log)
            fprintf(log, "corpus: no %s - run without blitz2:defaultdbug\n", p->defaultdbug);
        free(p->defaultdbug);
        p->defaultdbug = NULL;
    }
}

char *corpus_name(const char *source)
{
    const char *b = strrchr(source, '/') ? strrchr(source, '/') + 1 : source;
    size_t n = strlen(b);

    if (n > 4 && !strcasecmp(b + n - 4, ".bb2"))
        n -= 4;
    return strndup(b, n);
}

/* the extension of the text source of cli= (".ab3", ".bb"), or "" */
static const char *cli_ext(const char *source)
{
    const char *b = strrchr(source, '/') ? strrchr(source, '/') + 1 : source;
    size_t n = strlen(b);

    if (n > 4 && !strcasecmp(b + n - 4, ".ab3"))
        return b + n - 4;
    if (n > 3 && !strcasecmp(b + n - 3, ".bb"))
        return b + n - 3;
    return "";
}

/* the name of a source of p: with cli= its text driver's name without
   .ab3 or .bb */
static char *name_of(const struct corpus_pass *p, const char *source)
{
    if (p->cli && *cli_ext(source)) {
        const char *b = strrchr(source, '/') ? strrchr(source, '/') + 1 : source;

        return strndup(b, strlen(b) - strlen(cli_ext(source)));
    }
    return corpus_name(source);
}

char *corpus_source_name(const struct corpus_pass *p, size_t i)
{
    if (p->source_names && p->source_names[i])
        return strdup(p->source_names[i]);
    return name_of(p, p->sources[i]);
}

char *corpus_source_file(const struct corpus_pass *p, size_t i)
{
    if (p->source_names && p->source_names[i])
        return str_printf("n%03zu", i);
    return name_of(p, p->sources[i]);
}

void corpus_mask_traps(uint8_t *data, size_t len)
{
    prevcmp_mask_traps(data, len);
}

/* ------------------------------------------------------------- files */


/* ------------------------------------------------------------- staging */

/* the machine has Kickstart 1.x: AmigaDOS 1.3 scripts, rcput */
static int kick1x(const struct corpus_pass *p)
{
    return amiga_emulation_machine_kickstart(p->machine) < 36;
}

/* ------------------------------------------------------------ floppies */

char *corpus_floppy_path(const struct corpus_pass *p, size_t c, unsigned unit)
{
    return str_printf("%s/%s/emu/df%u.adf", p->work, p->configs[c].tag, unit);
}

int corpus_floppy_stage(const struct corpus_pass *p, size_t c, char *err, size_t errlen)
{
    unsigned u;

    for (u = 0; u < CORPUS_FLOPPIES; u++) {
        char *to;

        if (!p->floppy[u])
            continue;
        to = corpus_floppy_path(p, c, u);
        if (!to || copy_file(p->floppy[u], to)) {
            snprintf(err, errlen, "cannot copy the floppy image %s to %s", p->floppy[u],
                     to ? to : "DF?");
            free(to);
            return -1;
        }
        free(to);
    }
    return 0;
}

size_t corpus_floppy_changes(const struct corpus_pass *p, size_t c,
                             struct amiga_emulation_option *out, char *paths[CORPUS_FLOPPIES])
{
    static const char *const key[] = { "floppy0", "floppy1", "floppy2", "floppy3" };
    static const char *const typekey[] = { "floppy0type", "floppy1type", "floppy2type",
                                           "floppy3type" };
    static const char *const count[] = { "1", "1", "2", "3", "4" };
    size_t n = 0;
    unsigned u, last = 0;

    for (u = 0; u < CORPUS_FLOPPIES; u++)
        paths[u] = NULL;
    for (u = 0; u < CORPUS_FLOPPIES; u++) {
        if (!p->floppy[u])
            continue;
        if (!(paths[u] = corpus_floppy_path(p, c, u)))
            return (size_t)-1;
        if (u) {
            out[n].key = typekey[u];
            out[n++].value = "0";
        }
        out[n].key = key[u];
        out[n++].value = paths[u];
        last = u + 1;
    }
    if (n) {
        out[n].key = "nr_floppies";
        out[n++].value = count[last];
        /* turbo floppy: Amiberry 8.5.0 writes bigmfmbuf[-1] when a write DMA starts
           within 16 bits of the index and sets the write protect flags (#1322) */
        out[n].key = "floppy_speed";
        out[n++].value = "0";
    }
    return n;
}

/* the directory of configuration c: WORK/TAG/vol = CORPUS:, WORK/TAG/emu */
static char *dir_of(const struct corpus_pass *p, size_t c, const char *sub)
{
    return str_printf("%s/%s/%s", p->work, p->configs[c].tag, sub);
}

/* creates WORK/TAG/SUB */
static int mkdir_sub(const struct corpus_pass *p, size_t c, const char *sub)
{
    char *d = dir_of(p, c, sub);
    int r = d ? mkdir_p(d) : -1;

    free(d);
    return r;
}

char *corpus_direct(const char *blitz2, const char *ted)
{
    const char *b = strrchr(blitz2, '/'), *t, *prog;
    struct stat st;
    char *path;

    b = b ? b + 1 : blitz2;
    if (!ted || strcmp((t = strrchr(ted, '/')) ? t + 1 : ted, "tedstub"))
        return NULL;
    if (!strcmp(b, "blitz2"))
        prog = "tedstub-c";
    else if (!strcmp(b, "blitz2-ab3"))
        prog = "tedstub-ab3";
    else
        return NULL;
    path = str_printf("%.*s%s", (int)(b - blitz2), blitz2, prog);
    if (path && (stat(path, &st) || !S_ISREG(st.st_mode))) {
        free(path);
        path = NULL;
    }
    return path;
}

/* copies from to vol/rel (its parent directories made); 0 = ok */
static int copy_into(const char *from, const char *vol, const char *rel)
{
    char *to = str_printf("%s/%s", vol, rel), *slash;
    int r = -1;

    if (!to)
        return -1;
    if ((slash = strrchr(to, '/'))) {
        *slash = 0;
        r = mkdir_p(to);
        *slash = '/';
    }
    if (!r)
        r = copy_file(from, to);
    free(to);
    return r;
}

/* the data of a cell (build=, build_job=): the jobs of the cell's own list
   to jobs, every part's compiler, sources and job list */
static int stage_builds(const struct corpus_pass *p, const char *vol, struct text *jobs, FILE *log)
{
    for (size_t k = 0; k < p->nbuilds; k++) {
        const struct corpus_build *b = &p->builds[k];
        char *direct = corpus_direct(b->blitz2, p->ted);
        struct { const char *from, *to; } files[] = {
            { direct ? direct : b->blitz2, "blitz2/blitz2" }, { direct ? NULL : p->ted, "blitz2/ted" },
            { b->deflibs, "blitz2/deflibs" }, { b->acidlibs, "blitz2/acidlibs" },
        };
        struct text pj = { 0 };
        char *d, *to;
        int bad;

        for (size_t i = 0; i < sizeof files / sizeof files[0]; i++) {
            char *rel;

            if (!files[i].from)
                continue;
            rel = str_printf("%s/%s", b->dir, files[i].to);
            bad = !rel || copy_into(files[i].from, vol, rel);
            free(rel);
            if (bad) {
                fprintf(log, "corpus: cannot copy %s to %s\n", files[i].from, b->dir);
                free(direct);
                return -1;
            }
        }
        free(direct);
        if (!(d = str_printf("%s/%s/blitz2/userlibs", vol, b->dir)) || mkdir_p(d)) {
            free(d);
            fprintf(log, "corpus: cannot create %s\n", b->dir);
            return -1;
        }
        free(d);
        text_add(&pj, "log=" VOLUME ":%s/session.log\ndefaults=" VOLUME ":%s/defaults.xtra\n", b->dir, b->dir);
        if (!b->runtime_errors)
            text_add(&pj, "runerr=off\n");
        if (b->overflow_check)
            text_add(&pj, "overflow=on\n");
        if (b->debug_info)
            text_add(&pj, "debuginfo=on\n");
        for (size_t i = 0; i < p->nbjobs; i++)
            if (p->bjobs[i].part && !strcmp(p->bjobs[i].part, b->dir))
                text_add(&pj, "job=b%03zu|" VOLUME ":%s/src/b%03zu.bb2|" VOLUME ":%s\n", i, b->dir, i,
                         p->bjobs[i].dest);
        to = str_printf("%s/%s/jobs", vol, b->dir);
        bad = pj.bad || !to || write_file(to, pj.p, pj.n);
        free(to);
        free(pj.p);
        if (bad) {
            fprintf(log, "corpus: cannot write the job list of %s\n", b->dir);
            return -1;
        }
    }
    for (size_t i = 0; i < p->nbjobs; i++) {
        const struct corpus_build_job *j = &p->bjobs[i];
        char *src = j->part ? str_printf("%s/src/b%03zu.bb2", j->part, i) : str_printf("src/b%03zu.bb2", i);
        char *dest = str_printf("%s/%s", vol, j->dest), *slash = dest ? strrchr(dest, '/') : NULL;
        int bad = !src || !dest || copy_into(j->src, vol, src);

        if (!bad && slash) {
            *slash = 0;
            bad = mkdir_p(dest);
        }
        free(dest);
        if (bad) {
            fprintf(log, "corpus: cannot stage %s for %s\n", j->src, j->dest);
            free(src);
            return -1;
        }
        if (!j->part)
            text_add(jobs, "job=b%03zu|" VOLUME ":%s|" VOLUME ":%s\n", i, src, j->dest);
        free(src);
    }
    return 0;
}

int corpus_stage(const struct corpus_pass *p, size_t c, FILE *log)
{
    const struct corpus_config *cf = &p->configs[c];
    char *root = str_printf("%s/%s", p->work, cf->tag), *vol = dir_of(p, c, "vol");
    /* the command-line compile (cli=) has no job list */
    char *direct = p->cli ? NULL : corpus_direct(cf->blitz2, p->ted);
    struct { const char *from, *to; } files[] = {
        { direct ? direct : cf->blitz2, "blitz2/blitz2" }, { direct ? NULL : p->ted, "blitz2/ted" },
        { cf->deflibs, "blitz2/deflibs" }, { cf->acidlibs, "blitz2/acidlibs" },
        { p->defaultdbug, "blitz2/defaultdbug" }, { p->launcher, "run" },
        { p->gate, "gate" }, { p->wrap, "wrap" }, { p->runwrap, "runwrap" },
        { kick1x(p) ? p->rcput : NULL, "rcput" },
    };
    struct text jobs = { 0 };
    size_t i;
    int r = -1;

    if (!root || !vol)
        goto out;
    rm_tree(root);
    if (mkdir_sub(p, c, "vol/blitz2/userlibs") || mkdir_sub(p, c, "vol/src")
        || mkdir_sub(p, c, "vol/out") || mkdir_sub(p, c, "emu")) {
        fprintf(log, "corpus: %s: cannot create the directories\n", root);
        goto out;
    }
    {
        char ferr[400];

        if (corpus_floppy_stage(p, c, ferr, sizeof ferr)) {
            fprintf(log, "corpus: %s\n", ferr);
            goto out;
        }
    }
    for (i = 0; i < sizeof files / sizeof files[0]; i++) {
        char *to;

        if (!files[i].from)
            continue;
        to = str_printf("%s/%s", vol, files[i].to);
        if (!to || copy_file(files[i].from, to)) {
            fprintf(log, "corpus: cannot copy %s\n", files[i].from);
            free(to);
            goto out;
        }
        free(to);
    }
    for (i = 0; i < p->nfiles; i++) {
        char *to, *slash;
        int bad;

        if (p->file_tag[i] && strcmp(p->file_tag[i], cf->tag))
            continue;
        to = str_printf("%s/%s", vol, p->file_dest[i]);
        slash = to ? strrchr(to, '/') : NULL;
        bad = !to;

        if (slash) {
            *slash = 0;
            bad = mkdir_p(to);
            *slash = '/';
        }
        if (bad || copy_file(p->file_src[i], to)) {
            fprintf(log, "corpus: cannot copy %s to %s\n", p->file_src[i], p->file_dest[i]);
            free(to);
            goto out;
        }
        free(to);
    }
    for (i = 0; i < p->ndirs; i++) {
        char *d = str_printf("%s/%s", vol, p->dirs[i]);

        if (!d || mkdir_p(d)) {
            fprintf(log, "corpus: cannot create %s\n", p->dirs[i]);
            free(d);
            goto out;
        }
        free(d);
    }
    for (i = 0; i < p->nremoves; i++) {
        char *d = str_printf("%s/%s", vol, p->removes[i]);

        if (!d) {
            fprintf(log, "corpus: out of memory\n");
            goto out;
        }
        rm_tree(d);
        free(d);
    }
    text_add(&jobs, "log=" VOLUME ":out/session.log\ndefaults=" VOLUME ":out/defaults.xtra\n");
    if (!p->runtime_errors)
        text_add(&jobs, "runerr=off\n");
    if (p->overflow_check)
        text_add(&jobs, "overflow=on\n");
    if (p->debug_info)
        text_add(&jobs, "debuginfo=on\n");
    for (i = 0; i < p->nsources; i++) {
        /* cli=: the text driver keeps its extension, no job of tedstub */
        const char *ext = p->cli ? cli_ext(p->sources[i]) : "";
        char *name = corpus_source_file(p, i), *to = str_printf("%s/src/%s%s", vol, name, *ext ? ext : ".bb2");

        if (!name || !to || copy_file(p->sources[i], to)) {
            fprintf(log, "corpus: cannot copy %s\n", p->sources[i]);
            free(name);
            free(to);
            goto out;
        }
        if (!p->cli)
            text_add(&jobs, "job=j%03zu|" VOLUME ":src/%s.bb2|" VOLUME ":out/%s\n", i, name, name);
        free(name);
        free(to);
    }
    if (stage_builds(p, vol, &jobs, log))
        goto out;
    for (i = 0; i < p->njoblines; i++)
        text_add(&jobs, "%s\n", p->joblines[i]);
    /* editrun=on: the program runs from the editor, its console a file */
    if (p->editrun) {
        char *name = corpus_source_file(p, 0);

        if (!name) {
            fprintf(log, "corpus: out of memory\n");
            goto out;
        }
        text_add(&jobs, "run=r001|" VOLUME ":src/%s.bb2|" VOLUME ":out/%s.con\n", name, name);
        free(name);
    }
    {
        char *to = str_printf("%s/jobs", vol);

        r = jobs.bad || !to || write_file(to, jobs.p, jobs.n) ? -1 : 0;
        free(to);
    }
out:
    free(jobs.p);
    free(direct);
    free(root);
    free(vol);
    return r;
}

/* AmigaDOS 1.3 (Kickstart 1.x, tools/lib/amiga_emulation/README.md "Machine
   a500"): the redirection right behind the command name, no $RC and no >> -
   rcput appends rc=N; no gate (corpus_parse) */
/* the value of a per-source key (args=, input=) for source i, or NULL */
static const char *per_source(const struct corpus_pass *p, size_t i, char **names, char **vals, size_t n)
{
    char *sn = corpus_source_name(p, i);
    const char *v = NULL;

    for (size_t k = 0; sn && k < n && !v; k++)
        if (!strcmp(names[k], sn))
            v = vals[k];
    free(sn);
    return v;
}

static void compile13(const struct corpus_pass *p, struct text *s)
{
    text_add(s, "Assign blitz2: " VOLUME ":blitz2\n"
            "Stack %u\n", p->stack);
    if (p->wrap)
        text_add(s, VOLUME ":wrap >" VOLUME ":out/blitz2.out %s%sblitz2:blitz2 " VOLUME ":jobs\n",
            p->wrap_args ? p->wrap_args : "", p->wrap_args ? " " : "");
    else
        text_add(s, "blitz2:blitz2 >" VOLUME ":out/blitz2.out " VOLUME ":jobs\n");
    text_add(s, VOLUME ":rcput " VOLUME ":out/blitz2.out\n"
            "Assign blitz2:\n");
}

static void run13(const struct corpus_pass *p, struct text *s)
{
    size_t i;

    for (i = 0; p->run && !p->editrun && i < p->nsources; i++) {
        char *n = corpus_source_file(p, i);
        const char *args = per_source(p, i, p->sargs_name, p->sargs, p->nsargs);

        if (!args)
            args = p->runargs;
        text_add(s, "If EXISTS " VOLUME ":out/%s\n"
                "  " VOLUME ":run >" VOLUME ":out/%s.run %s%s%s%s%s" VOLUME ":out/%s%s%s\n"
                "  " VOLUME ":rcput " VOLUME ":out/%s.run\n"
                "EndIf\n", n, n,
                p->launcherargs ? p->launcherargs : "",
                p->launcherargs ? " " : "", p->runwrap ? VOLUME ":runwrap " : "",
                p->runwrap_args ? p->runwrap_args : "", p->runwrap_args ? " " : "", n,
                args ? " " : "", args ? args : "", n);
        free(n);
    }
}

/* the compile parts of the data (build=), before the cell's compile:
   blitz2: assigned to the part's compiler, its job list, rc=N behind its
   output */
static void build_parts(const struct corpus_pass *p, struct text *s)
{
    for (size_t k = 0; k < p->nbuilds; k++) {
        const char *d = p->builds[k].dir;

        text_add(s, "Assign blitz2: " VOLUME ":%s/blitz2\nStack %u\n", d, p->stack);
        if (kick1x(p))
            text_add(s, "blitz2:blitz2 >" VOLUME ":%s/blitz2.out " VOLUME ":%s/jobs\n"
                    VOLUME ":rcput " VOLUME ":%s/blitz2.out\n", d, d, d);
        else
            text_add(s, "blitz2:blitz2 " VOLUME ":%s/jobs >" VOLUME ":%s/blitz2.out\n"
                    "Echo \"rc=$RC\" >>" VOLUME ":%s/blitz2.out\n", d, d, d);
        text_add(s, "Assign blitz2:\n");
    }
}

/* the compile: the job list through blitz2 (and wrap=), rc=N behind its output */
static void compile_part(const struct corpus_pass *p, struct text *s)
{
    if (p->cli) {
        /* the command-line compile (cli=): Blitz3: again before every compile
           (AmiBlitz3 removes it when it ends); the current directory the
           source's (AmiBlitz3 writes there, the system volume is read-only) */
        char *n = corpus_source_file(p, 0);

        text_add(s, "Assign blitz2: " VOLUME ":blitz2\n"
                "Assign Blitz3: " VOLUME ":Blitz3\n"
                "Stack %u\n"
                "Cd " VOLUME ":src\n"
                "%s >" VOLUME ":out/blitz2.out -s " VOLUME ":src/%s%s -e " VOLUME ":out/%s%s\n"
                "Echo \"rc=$RC\" >>" VOLUME ":out/blitz2.out\n"
                "Cd SYS:\n"
                "Assign blitz2:\n", p->stack,
                p->cli == CORPUS_CLI_AB3 ? "blitz2:blitz2" : "Blitz3:Amiblitz3", n ? n : "",
                p->nsources ? cli_ext(p->sources[0]) : "", n ? n : "", p->runtime_errors ? "" : " -r");
        free(n);
        return;
    }
    build_parts(p, s);
    if (kick1x(p)) {
        compile13(p, s);
        return;
    }
    text_add(s, "Assign blitz2: " VOLUME ":blitz2\n"
            "Stack %u\n"
            "%s%s%sblitz2:blitz2 " VOLUME ":jobs >" VOLUME ":out/blitz2.out\n"
            "Echo \"rc=$RC\" >>" VOLUME ":out/blitz2.out\n"
            "Assign blitz2:\n", p->stack, p->wrap ? VOLUME ":wrap " : "",
            p->wrap_args ? p->wrap_args : "", p->wrap_args ? " " : "");
}

/* the runs: every program through the launcher (behind the gate), rc=N behind
   its output; none with editrun=on (the program ran from the editor in the
   compile) */
static void run_part(const struct corpus_pass *p, struct text *s)
{
    size_t i;

    if (p->run && !p->editrun)
        text_add(s, "Stack %u\n", p->run_stack);   /* the programs; the compiler ran on p->stack */

    if (kick1x(p)) {
        run13(p, s);
        return;
    }
    if (p->gate)
        text_add(s, "SetEnv REQCLOSELOG " VOLUME ":out/reqclose.log\n"
                VOLUME ":run " VOLUME ":gate >" VOLUME ":out/gate.run\n"
                "Set gate $RC\n"
                "Echo \"rc=$gate\" >>" VOLUME ":out/gate.run\n"
                "If VAL $gate EQ 0\n");
    for (i = 0; p->run && !p->editrun && i < p->nsources; i++) {
        char *n = corpus_source_file(p, i);
        const char *args = per_source(p, i, p->sargs_name, p->sargs, p->nsargs);
        const char *in = per_source(p, i, p->sinput_name, p->sinput, p->nsinputs);

        if (!args)
            args = p->runargs;
        text_add(s, "If EXISTS " VOLUME ":out/%s\n"
                "  " VOLUME ":run %s%s%s%s%s%s%s%s" VOLUME ":out/%s%s%s >" VOLUME ":out/%s.run\n"
                "  Echo \"rc=$RC\" >>" VOLUME ":out/%s.run\n"
                "EndIf\n", n, in ? "<" VOLUME ":" : "", in ? in : "", in ? " " : "",
                p->launcherargs ? p->launcherargs : "",
                p->launcherargs ? " " : "", p->runwrap ? VOLUME ":runwrap " : "",
                p->runwrap_args ? p->runwrap_args : "", p->runwrap_args ? " " : "", n,
                args ? " " : "", args ? args : "", n, n);
        free(n);
    }
    if (p->gate)
        text_add(s, "EndIf\nUnSetEnv REQCLOSELOG\n");
}

static char *script_of(const struct corpus_pass *p, int compile, int run)
{
    struct text s = { 0 };

    if (compile)
        compile_part(p, &s);
    if (run)
        run_part(p, &s);
    if (s.bad) {
        free(s.p);
        return NULL;
    }
    return s.p ? s.p : strdup("");
}

char *corpus_script(const struct corpus_pass *p)
{
    return script_of(p, 1, 1);
}

char *corpus_script_compile(const struct corpus_pass *p)
{
    return script_of(p, 1, 0);
}

char *corpus_script_run(const struct corpus_pass *p)
{
    return script_of(p, 0, 1);
}

/* ------------------------------------------------------------ running */

char *corpus_hang_arm(const struct corpus_pass *p, const char *vol, const char *cell)
{
    char *n, *arm;

    if (!p->hang_from_run)
        return NULL;
    n = p->gate ? NULL : p->nsources ? corpus_source_file(p, 0) : NULL;
    /* editrun=on: the console of the run from the editor, which tedstub
       opens when the program starts */
    arm = p->gate ? str_printf("%s%s%s/out/gate.run", vol, cell ? "/" : "", cell ? cell : "")
          : n ? str_printf("%s%s%s/out/%s.%s", vol, cell ? "/" : "", cell ? cell : "", n, p->editrun ? "con" : "run")
              : NULL;
    free(n);
    return arm;
}

/* the emulator changes of rtg= and uae= in ch (room for nrtg + nuae), their
   keys in keys (the caller frees them); the number, (size_t)-1 = out of
   memory */
static size_t emulator_changes(const struct corpus_pass *p, struct amiga_emulation_option *ch, char **keys)
{
    size_t nrtg = p->rtg ? amiga_emulation_rtg_count : 0, i;

    for (i = 0; i < nrtg; i++)
        ch[i] = amiga_emulation_rtg[i];
    for (i = 0; i < p->nuae; i++) {
        char *eq;

        if (!(keys[i] = strdup(p->uae[i])))
            return (size_t)-1;
        eq = strchr(keys[i], '=');
        *eq = 0;
        ch[nrtg + i].key = keys[i];
        ch[nrtg + i].value = eq + 1;
    }
    return nrtg + i;
}

unsigned long long corpus_emulator_key(const struct corpus_pass *p)
{
    size_t nrtg = p->rtg ? amiga_emulation_rtg_count : 0, n;
    struct amiga_emulation_option *ch = calloc(nrtg + p->nuae + 1, sizeof *ch);
    char **keys = calloc(p->nuae + 1, sizeof *keys);
    struct amiga_emulation_params ep = { 0 };
    unsigned long long k = 0;

    if (ch && keys && (n = emulator_changes(p, ch, keys)) != (size_t)-1) {
        ep.machine = p->machine;
        ep.changes = ch;
        ep.nchanges = n;
        k = amiga_emulation_inputs_key(&ep);
    }
    for (size_t i = 0; keys && i < p->nuae; i++)
        free(keys[i]);
    free(keys);
    free(ch);
    return k;
}

struct amiga_emulation *corpus_session_start(const struct corpus_pass *p, size_t c, const char *text,
                                             unsigned port, const struct corpus_volume *vols,
                                             size_t nvols, char *err, size_t errlen)
{
    char *vol = vols ? strdup(vols[0].host_dir) : dir_of(p, c, "vol"), *emu = dir_of(p, c, "emu");
    char *tcp = str_printf("TCP://127.0.0.1:%u", port);
    size_t nown = vols ? nvols : 1;     /* the writable volumes */
    struct amiga_emulation_mount *m = calloc(p->nmounts + nown, sizeof *m);
    struct amiga_emulation_option serial[] = {
        { "serial_port", tcp }, { "serial_on_demand", "false" },
        { "serial_direct", "false" }, { "serial_hardware_ctsrts", "false" },
    };
    size_t nserial = port ? sizeof serial / sizeof serial[0] : 0;
    size_t nrtg = p->rtg ? amiga_emulation_rtg_count : 0;
    struct amiga_emulation_option *ch =
        calloc(nserial + nrtg + CORPUS_FLOPPY_CHANGES + p->nuae + 1, sizeof *ch);
    char *fpaths[CORPUS_FLOPPIES] = { NULL };
    size_t nflop = 0;
    char **keys = calloc(p->nuae + 1, sizeof *keys);
    struct amiga_emulation_params ep = { 0 };
    struct amiga_emulation *e = NULL;
    char *arm = NULL;
    size_t i;

    if (vol && emu && m && tcp && ch && keys) {
        for (i = 0; i < nserial; i++)
            ch[i] = serial[i];
        for (i = 0; i < nrtg; i++)
            ch[nserial + i] = amiga_emulation_rtg[i];
        nflop = corpus_floppy_changes(p, c, ch + nserial + nrtg, fpaths);
        if (nflop == (size_t)-1) {
            snprintf(err, errlen, "out of memory");
            goto done;
        }
        for (i = 0; i < p->nuae && (keys[i] = strdup(p->uae[i])); i++) {
            char *eq = strchr(keys[i], '=');

            *eq = 0;
            ch[nserial + nrtg + nflop + i].key = keys[i];
            ch[nserial + nrtg + nflop + i].value = eq + 1;
        }
        ep.machine = p->machine;
        ep.changes = ch;
        ep.nchanges = nserial + nrtg + nflop + i;
        /* a snapshot key would hold the copy of the image, new in every run */
        ep.cold = nflop > 0;
        /* CORPUS: the configuration's directory (or the volumes given), the
           read-only volumes */
        if (vols)
            for (i = 0; i < nvols; i++) {
                m[i].volume = vols[i].volume;
                m[i].host_dir = vols[i].host_dir;
                m[i].writable = 1;
            }
        else {
            m[0].volume = VOLUME;
            m[0].host_dir = vol;
            m[0].writable = 1;
        }
        for (i = 0; i < p->nmounts; i++) {
            m[i + nown].volume = p->mount_name[i];
            m[i + nown].host_dir = p->mount_dir[i];
        }
        ep.mounts = m;
        ep.nmounts = p->nmounts + nown;
        ep.script = text;
        ep.timeout = p->timeout;
        ep.hang_after = p->hang_after;
        ep.crash_check = p->crash_check_off;
        ep.crash_grace = p->crash_grace;
        ep.end_on_alert = p->end_on_alert;
        /* from the first program run: the file it creates first (the gate's, else
           the first program's), so that a compile silent for long does not count */
        if (p->hang_from_run) {
            /* a bundle: the first cell's directory in its volume */
            arm = corpus_hang_arm(p, vol, vols ? vols[0].cell : NULL);
            ep.hang_arm = arm;
            /* nothing to arm by: no hang check */
            if (!arm)
                ep.hang_after = 0;
        }
        ep.work_dir = emu;
        e = amiga_emulation_start(&ep, err, errlen);
    } else
        snprintf(err, errlen, "out of memory");
done:
    for (i = 0; i < CORPUS_FLOPPIES; i++)
        free(fpaths[i]);
    free(arm);
    free(m);
    for (i = 0; keys && i < p->nuae; i++)
        free(keys[i]);
    free(keys);
    free(ch);
    free(tcp);
    free(vol);
    free(emu);
    return e;
}

/* port != 0: the serial port is a TCP server on 127.0.0.1:port */
static struct amiga_emulation *start(const struct corpus_pass *p, size_t c, const char *text,
                                     unsigned port, char *err, size_t errlen)
{
    return corpus_session_start(p, c, text, port, NULL, 0, err, errlen);
}

/* ------------------------------------------------------------ the host */

unsigned long long corpus_host_source_bytes(const struct corpus_pass *p)
{
    struct stat st;

    return p->nsources == 1 && !stat(p->sources[0], &st) ? (unsigned long long)st.st_size : 0;
}

int corpus_host_refusal(const struct corpus_pass *p, char *why, size_t len)
{
    size_t i;

    if (p->machine && strcmp(p->machine, "a1200")) {
        snprintf(why, len, "machine=%s", p->machine);
        return 1;
    }
    for (i = 0; i < CORPUS_FLOPPIES && !p->floppy[i]; i++)
        ;
    {
        const char *r = p->nuae ? "uae" : p->rtg ? "rtg" : i < CORPUS_FLOPPIES ? "floppy"
                        : p->nmounts ? "mount" : p->serial ? "serial" : p->wrap ? "wrap"
                        : p->editrun ? "editrun" : NULL;

        if (r) {
            snprintf(why, len, "%s", r);
            return 1;
        }
    }
    for (i = 0; i < p->njoblines; i++)
        if (!strncmp(p->joblines[i], "run=", 4) || !strncmp(p->joblines[i], "menu=", 5)
            || !strncmp(p->joblines[i], "cli=", 4) || !strncmp(p->joblines[i], "help=", 5)) {
            snprintf(why, len, "jobline=%.*s", (int)strcspn(p->joblines[i], "=|"), p->joblines[i]);
            return 1;
        }
    {
        int orig = p->orig != NULL;
        const char *r;

        for (i = 0; i < p->nconfigs; i++)
            orig |= p->configs[i].expect == CORPUS_EXEINFO;
        r = p->nremoves ? "remove" : p->defaultdbug ? "defaultdbug"
                        : p->cli == CORPUS_CLI_AMIBLITZ3 ? "cli=amiblitz3" : orig ? "originals" : NULL;

        if (r) {
            snprintf(why, len, "%s", r);
            return 1;
        }
    }
    if (p->nsources != 1) {
        snprintf(why, len, "%zu sources", p->nsources);
        return 1;
    }
    {
        unsigned long long bytes = corpus_host_source_bytes(p);

        if (bytes > CORPUS_HOST_MAX_BYTES) {
            snprintf(why, len, "a source of %llu bytes, over the host's %u", bytes, CORPUS_HOST_MAX_BYTES);
            return 1;
        }
    }
    return 0;
}

/* the volume TEST: of the host compiles with $AMIGA_EMULATION_COVERAGE, in
   WORK/TAG: the coverage build's compilers write TEST:cov/PROGRAM.cov */
#define HOST_TEST_DIR "emu/volamos-test"

/* $AMIGA_EMULATION_COVERAGE (amiga_emulation.h, "Coverage"), NULL: none */
static const char *coverage_env(void)
{
    const char *v = getenv("AMIGA_EMULATION_COVERAGE");

    return v && *v ? v : NULL;
}

int corpus_host_collect(const struct corpus_pass *p, size_t c)
{
    char err[512], *d;
    int r;

    if (!coverage_env())
        return 0;
    if (!(d = dir_of(p, c, HOST_TEST_DIR))) {
        fprintf(stderr, "corpus: coverage: out of memory\n");
        return -1;
    }
    if ((r = amiga_emulation_cov_collect(d, coverage_env(), err, sizeof err)) < 0)
        fprintf(stderr, "corpus: coverage: %s\n", err);
    free(d);
    return r;
}

/* the strings of one volamos call (host_call) */
struct host_strs {
    char *sys, *vol, *test, *program, *assign[2], *arg[5], *out;
};

static void host_strs_free(struct host_strs *s)
{
    free(s->sys);
    free(s->vol);
    free(s->test);
    free(s->program);
    for (size_t i = 0; i < 2; i++)
        free(s->assign[i]);
    for (size_t i = 0; i < 5; i++)
        free(s->arg[i]);
    free(s->out);
    memset(s, 0, sizeof *s);
}

/* the call of step k of h: k < nbuilds the build= part k, else the compile
   (as compile_part: the job list, or the command line of cli=ab3); with
   $AMIGA_EMULATION_COVERAGE also the volume TEST: (WORK/TAG/HOST_TEST_DIR,
   its cov created; one directory for all the steps).  0 = ok, -1 = out of
   memory, -2 = TEST:cov not created */
static int host_call(const struct corpus_host_run *h, size_t k, struct host_strs *s, struct volamos_call *call)
{
    const struct corpus_pass *p = h->p;
    int bad;

    memset(call, 0, sizeof *call);
    s->sys = dir_of(p, h->c, "emu/volamos-sys");
    s->vol = dir_of(p, h->c, "vol");
    if (!s->sys || !s->vol)
        return -1;
    if (coverage_env()) {
        if (!(s->test = dir_of(p, h->c, HOST_TEST_DIR)))
            return -1;
        if (mkdir_p(s->test) || amiga_emulation_cov_prepare(s->test))
            return -2;
        call->test_dir = s->test;
    }
    call->nargs = 1;
    if (k < p->nbuilds) {
        const char *d = p->builds[k].dir;

        s->program = str_printf("%s/%s/blitz2/blitz2", s->vol, d);
        s->assign[0] = str_printf("blitz2:" VOLUME ":%s/blitz2", d);
        s->arg[0] = str_printf(VOLUME ":%s/jobs", d);
        s->out = str_printf("%s/%s/blitz2.out", s->vol, d);
        bad = !s->program || !s->assign[0] || !s->arg[0] || !s->out;
    } else if (p->cli) {
        char *n = corpus_source_file(p, 0);

        s->program = str_printf("%s/blitz2/blitz2", s->vol);
        s->assign[0] = strdup("blitz2:" VOLUME ":blitz2");
        s->assign[1] = strdup("Blitz3:" VOLUME ":Blitz3");
        s->arg[0] = strdup("-s");
        s->arg[1] = n ? str_printf(VOLUME ":src/%s%s", n, p->nsources ? cli_ext(p->sources[0]) : "") : NULL;
        s->arg[2] = strdup("-e");
        s->arg[3] = n ? str_printf(VOLUME ":out/%s", n) : NULL;
        s->arg[4] = p->runtime_errors ? NULL : strdup("-r");
        s->out = str_printf("%s/out/blitz2.out", s->vol);
        free(n);
        bad = !s->program || !s->assign[0] || !s->assign[1] || !s->arg[0] || !s->arg[1] || !s->arg[2]
              || !s->arg[3] || (!p->runtime_errors && !s->arg[4]) || !s->out;
        call->nargs = p->runtime_errors ? 4 : 5;
        call->cwd = VOLUME ":src";
    } else {
        s->program = str_printf("%s/blitz2/blitz2", s->vol);
        s->assign[0] = strdup("blitz2:" VOLUME ":blitz2");
        s->arg[0] = strdup(VOLUME ":jobs");
        s->out = str_printf("%s/out/blitz2.out", s->vol);
        bad = !s->program || !s->assign[0] || !s->arg[0] || !s->out;
    }
    if (bad)
        return -1;
    call->volamos = h->volamos;
    call->libs_dir = h->libs_dir;
    call->sys_dir = s->sys;
    call->volume = VOLUME;
    call->volume_dir = s->vol;
    call->assigns = (const char *const *)s->assign;
    call->nassigns = s->assign[1] ? 2 : 1;
    call->stack = p->stack;
    call->timeout = p->timeout;
    call->host_limit = p->host_limit;
    call->program = s->program;
    call->args = (const char *const *)s->arg;
    call->out = s->out;
    call->log = h->log;
    return 0;
}

/* starts step k of h; 0 = started, -1 = not (h->r) */
static int host_step(struct corpus_host_run *h, size_t k)
{
    struct host_strs s = { 0 };
    struct volamos_call call;
    int r;

    h->step = k;
    if ((r = host_call(h, k, &s, &call)) != 0) {
        memset(&h->r, 0, sizeof h->r);
        h->r.end = VOLAMOS_FAILED;
        if (r == -2)
            snprintf(h->r.why, sizeof h->r.why, "cannot create %.150s/cov", s.test);
        else
            snprintf(h->r.why, sizeof h->r.why, "out of memory");
        host_strs_free(&s);
        return -1;
    }
    r = volamos_start(&call, &h->proc, &h->r);
    host_strs_free(&s);
    return r;
}

int corpus_host_start(struct corpus_host_run *h, const struct corpus_pass *p, size_t c,
                      const struct volamos_probe *vp, const char *slot_dir, int wait)
{
    memset(h, 0, sizeof *h);
    h->p = p;
    h->c = c;
    h->volamos = vp->path;
    h->libs_dir = vp->libs_dir;
    h->nsteps = p->nbuilds + 1;
    h->slot = -1;
    if (!slot_dir) {
        h->r.end = VOLAMOS_FAILED;
        snprintf(h->r.why, sizeof h->r.why, "no host slot directory (out of memory)");
        return -1;
    }
    if ((h->slot = volamos_slot_take(slot_dir, wait, &h->wait)) < 0) {
        int e = errno;

        if (!wait && e == EAGAIN)
            return 1;
        h->r.end = VOLAMOS_FAILED;
        snprintf(h->r.why, sizeof h->r.why, "cannot take a host slot in %s: %s", slot_dir, strerror(e));
        return -1;
    }
    if (!(h->log = str_printf("%s/%s.volamos.log", p->work, p->configs[c].tag))) {
        h->r.end = VOLAMOS_FAILED;
        snprintf(h->r.why, sizeof h->r.why, "out of memory");
        return -1;
    }
    return host_step(h, 0);
}

/* frees the host slot of h */
static void host_slot_free(struct corpus_host_run *h)
{
    if (h->slot >= 0)
        close(h->slot);
    h->slot = -1;
}

int corpus_host_poll(struct corpus_host_run *h, int wait)
{
    for (;;) {
        if (!volamos_poll(&h->proc, wait, &h->r))
            return 0;
        h->seconds += h->r.seconds;
        /* the next part after a part that ended normally */
        if (h->r.end != VOLAMOS_DONE || h->step + 1 >= h->nsteps || host_step(h, h->step + 1)) {
            host_slot_free(h);
            return 1;
        }
    }
}

void corpus_host_free(struct corpus_host_run *h)
{
    if (h->proc.pid) {
        struct volamos_result r;

        kill(h->proc.pid, SIGKILL);
        volamos_poll(&h->proc, 1, &r);
    }
    host_slot_free(h);
    free(h->log);
    h->log = NULL;
}

/* prints up to 10 lines of a volamos log, indented */
static void print_log_head(const char *path, FILE *log)
{
    size_t len, n = 0;
    char *t = (char *)read_file(path, &len), *l = t;

    while (l && *l && n < 10) {
        size_t k = strcspn(l, "\n");

        fprintf(log, "corpus:   %.*s\n", (int)k, l);
        l += k + (l[k] == '\n');
        n++;
    }
    free(t);
}

/* the compiles of every configuration of a staged pass on the host (host_compile=on):
   at most `parallel` at a time.  1 = done there (st, stl filled), 0 = the
   emulator compiles them (the reason printed; the configurations must be staged
   again), 2 = error */
static int host_pass(const struct corpus_pass *p, const char *base, enum amiga_emulation_status *st,
                     struct statline *stl, int *ran, FILE *log)
{
    const struct volamos_probe *vp;
    struct corpus_host_run *h;
    unsigned char *ended;
    char why[200], *slots;
    size_t next = 0, done = 0, running = 0, c;
    int fell = 0, pending = 0;
    struct timespec first = { 0, 0 };

    if (!p->host_compile)
        return 0;
    if (corpus_host_refusal(p, why, sizeof why)) {
        fprintf(log, "corpus: compiles in the emulator: the pass needs it (%s)\n", why);
        return 0;
    }
    vp = volamos_available();
    if (!vp->usable) {
        fprintf(log, "corpus: %s: compiles in the emulator\n", vp->why);
        return 0;
    }
    h = calloc(p->nconfigs, sizeof *h);
    ended = calloc(p->nconfigs, 1);
    if (!h || !ended) {
        free(h);
        free(ended);
        fprintf(log, "corpus: out of memory\n");
        return 2;
    }
    *ran = 1;
    slots = volamos_slot_dir();
    while (done < p->nconfigs) {
        int any = 0;

        while (next < p->nconfigs && running < p->parallel) {
            /* wait for a host slot only while none of this pass runs: one that
               holds a slot takes a free one or tries again after its own end;
               the time from the first try is the configuration's wait */
            struct timespec t;
            int r;

            if (!pending) {
                clock_gettime(CLOCK_MONOTONIC, &first);
                pending = 1;
            }
            r = corpus_host_start(&h[next], p, next, vp, slots, running == 0);
            if (r == 1)
                break;
            pending = 0;
            clock_gettime(CLOCK_MONOTONIC, &t);
            h[next].wait = (double)(t.tv_sec - first.tv_sec) + (double)(t.tv_nsec - first.tv_nsec) / 1e9;
            fprintf(log, "corpus: %s: volamos (host)\n", p->configs[next].tag);
            fflush(log);
            if (r) {
                ended[next] = 1;
                done++;
                fell = 1;
            } else
                running++;
            next++;
        }
        for (c = 0; c < next; c++)
            if (!ended[c] && corpus_host_poll(&h[c], 0)) {
                ended[c] = 1;
                done++;
                running--;
                any = 1;
                fell |= h[c].r.end == VOLAMOS_FAILED || h[c].r.end == VOLAMOS_SLOW;
            }
        /* a fallback: the emulator compiles every configuration, the rest
           of the host compiles is of no use */
        if (fell)
            break;
        if (!any && done < p->nconfigs) {
            struct timespec ts = { 0, 10 * 1000000L };

            nanosleep(&ts, NULL);
        }
    }
    /* the reasons of a fallback (a configuration still running is stopped
       by corpus_host_free) */
    for (c = 0; c < next; c++) {
        if (!ended[c])
            continue;
        if (h[c].r.end == VOLAMOS_SLOW)
            fprintf(log, "corpus: %s: volamos stopped (%s): the pass compiles in the emulator\n",
                    p->configs[c].tag, h[c].r.why);
        else if (h[c].r.end == VOLAMOS_FAILED) {
            fprintf(log, "corpus: %s: volamos failed (%s; %s): the pass compiles in the emulator\n",
                    p->configs[c].tag, h[c].r.why, h[c].log ? h[c].log : "no log");
            if (h[c].log)
                print_log_head(h[c].log, log);
        }
    }
    for (c = 0; !fell && c < p->nconfigs; c++) {
        st[c] = h[c].r.end == VOLAMOS_DONE ? AMIGA_EMULATION_DONE : AMIGA_EMULATION_TIMEOUT;
        statline_host(&stl[c], base, p->configs[c].tag, h[c].seconds, h[c].wait, p->timeout,
                      volamos_end_name(h[c].r.end));
        corpus_host_collect(p, c);
    }
    for (c = 0; c < next; c++)
        corpus_host_free(&h[c]);
    free(slots);
    free(h);
    free(ended);
    return fell ? 0 : 1;
}

/* ------------------------------------------------------------ results */

/* the RESULT line of job ID in the session log ("" if none) */
static char *result_of(const char *log, size_t id)
{
    char key[32];
    const char *s;

    snprintf(key, sizeof key, "RESULT\tj%03zu\t", id);
    if (!log || !(s = strstr(log, key)))
        return strdup("no RESULT (compiler crashed or hung?)");
    s += strlen(key);
    return strndup(s, strcspn(s, "\n"));
}

struct outcome {
    uint8_t *exe, *run, *serial;   /* serial: sent over the serial port */
    size_t exelen, runlen, seriallen;
    char *result;
};

static void load_outcome(const struct corpus_pass *p, size_t c, size_t i, const char *log,
                         struct outcome *o)
{
    char *n = corpus_source_file(p, i);
    char *exe = str_printf("%s/%s/vol/out/%s", p->work, p->configs[c].tag, n);
    char *run = str_printf("%s/%s/vol/out/%s.run", p->work, p->configs[c].tag, n);
    char *serial = str_printf("%s/%s/vol/out/%s.serial", p->work, p->configs[c].tag, n);

    memset(o, 0, sizeof *o);
    if (exe)
        o->exe = read_file(exe, &o->exelen);
    if (run)
        o->run = read_file(run, &o->runlen);
    if (serial && p->serial)
        o->serial = read_file(serial, &o->seriallen);
    if (o->exe && (p->runtime_errors || p->mask_traps))
        corpus_mask_traps(o->exe, o->exelen);
    if (p->cli) {
        /* a command-line compile (cli=): no tedstub; the executable, else the
           compiler's console output (its first lines) */
        char *con = str_printf("%s/%s/vol/out/blitz2.out", p->work, p->configs[c].tag);
        size_t cl = 0;
        char *t = con ? (char *)read_file(con, &cl) : NULL;

        if (o->exe)
            o->result = str_printf("ok %zu", o->exelen);
        else
            o->result = str_printf("error %.*s", (int)(t ? strcspn(t, "\n") : 0), t ? t : "");
        free(t);
        free(con);
    } else
        o->result = result_of(log, i);
    free(n);
    free(exe);
    free(run);
    free(serial);
}

static void free_outcome(struct outcome *o)
{
    free(o->serial);
    free(o->exe);
    free(o->run);
    free(o->result);
}

/* rc of the gate (gate.run's last "rc=" line), -1 if not there */
static int gate_rc(const struct corpus_pass *p, size_t c)
{
    char *path = str_printf("%s/%s/vol/out/gate.run", p->work, p->configs[c].tag);
    size_t len;
    char *t = path ? (char *)read_file(path, &len) : NULL, *s;
    int rc = -1;

    for (s = t; s && (s = strstr(s, "rc=")); s += 3)
        rc = atoi(s + 3);
    free(t);
    free(path);
    return rc;
}

static int same(const uint8_t *a, size_t al, const uint8_t *b, size_t bl)
{
    return a && b && al == bl && !memcmp(a, b, al);
}

/* the outcome configuration c is compared with: the reference's (ref, already
   loaded) or, with exe:BASE / output:BASE, that of BASE (loaded into base) */
static const struct outcome *compared_with(const struct corpus_pass *p, size_t c, size_t i,
                                           char **slog, const struct outcome *ref,
                                           struct outcome *base)
{
    size_t k;

    if (!p->configs[c].base)
        return ref;
    for (k = 0; k < p->nconfigs; k++)
        if (!strcmp(p->configs[c].base, p->configs[k].tag)) {
            load_outcome(p, k, i, slog[k], base);
            return base;
        }
    memset(base, 0, sizeof *base);        /* checked by corpus_parse */
    return ref;
}

/* ------------------------------------------------------------ bug-orig */

/* the observation of configuration c (bugorig_observe) */
static int observe(const struct corpus_pass *p, size_t c, enum amiga_emulation_status st,
                   const char *slog, struct bugorig_obs *o)
{
    char *n = corpus_source_file(p, 0);
    char *run = n ? str_printf("%s/%s/vol/out/%s.run", p->work, p->configs[c].tag, n) : NULL;
    char *b2 = str_printf("%s/%s/vol/out/blitz2.out", p->work, p->configs[c].tag);
    size_t len;
    char *rt = run ? (char *)read_file(run, &len) : NULL, *bt = b2 ? (char *)read_file(b2, &len) : NULL;
    struct bugorig_outputs out = { amiga_emulation_status_name(st), slog, bt, rt, "j000" };
    int r = n && run && b2 ? bugorig_observe(&out, o) : -1;

    free(rt);
    free(bt);
    free(run);
    free(b2);
    free(n);
    return r;
}

/* a bug-orig test with orig=, before the sessions: loads the recorded
   observation of the original into orig (the caller frees it) and checks
   it against the expectation.  -1 = go on; 3 = BROKEN (the original shows
   the expected behaviour: the test does not show a bug; the report is
   written); 2 = error (the file is missing: it is recorded by the target
   bug-orig-record; or malformed) */
static int check_orig(const struct corpus_pass *p, struct bugorig_obs *orig, FILE *log)
{
    struct bugorig_obs e;
    size_t len;
    char err[600], *etext = (char *)read_file(p->expect, &len);
    char *otext = (char *)read_file(p->orig, &len);
    int rc = 2;

    memset(orig, 0, sizeof *orig);
    if (!etext || bugorig_parse(etext, &e, err, sizeof err)) {
        fprintf(log, "corpus: %s: %s\n", p->expect, etext ? err : "cannot read it");
        goto out;
    }
    if (!otext) {
        fprintf(log, "corpus: no %s, the recorded observation of the original: record it with "
                "the target bug-orig-record\n", p->orig);
        goto out_e;
    }
    if (bugorig_load_orig(otext, p->orig, orig, err, sizeof err)) {
        fprintf(log, "corpus: %s\n", err);
        goto out_e;
    }
    rc = -1;
    if (bugorig_matches(&e, orig)) {
        struct text rep = { 0 };
        char *name = corpus_source_name(p, 0);

        text_add(&rep, "== bug-orig %s: runtime error checking %s, expectation %s, original %s\n"
                 "BROKEN TEST: the original shows the expected (correct) behaviour - it does not "
                 "have the bug, or the expectation describes the bug\n",
                 name ? name : "?", p->runtime_errors ? "on" : "off", p->expect, p->orig);
        if (rep.bad || write_file(p->report, rep.p, rep.n))
            fprintf(log, "corpus: cannot write %s\n", p->report);
        else
            fwrite(rep.p, 1, rep.n, log);
        free(rep.p);
        free(name);
        bugorig_free(orig);
        rc = 3;
    }
out_e:
    bugorig_free(&e);
out:
    free(etext);
    free(otext);
    return rc;
}

int corpus_record_check(const char *orig, const char *obs, char *msg, size_t msglen)
{
    struct bugorigcmp_obs o, g;
    size_t len;
    char *text = (char *)read_file(orig, &len);
    int r;

    if (!text) {
        snprintf(msg, msglen, "no %s, the recorded observation of the original: record it with "
                 "the target bug-orig-record", orig);
        return 2;
    }
    r = bugorigcmp_parse(text, orig, BUGORIGCMP_ORIG, &o, msg, msglen);
    free(text);
    if (r)
        return 2;
    if (bugorigcmp_parse(obs, "the observation", BUGORIGCMP_RUN, &g, msg, msglen)) {
        bugorigcmp_free(&o);
        return 2;
    }
    r = bugorigcmp_compare(&o, &g, msg, msglen);
    bugorigcmp_free(&o);
    bugorigcmp_free(&g);
    return r;
}

/* the compare test of the recorded original (record=check): the
   observation of the one configuration (the reference) against orig=; 0 =
   it matches, 1 = it differs, 2 = no observation or no recorded original.
   record=write: the observation into record_to=; 0 = written, 2 = not */
static int record(const struct corpus_pass *p, enum amiga_emulation_status st, const char *slog,
                  struct statline *stl, FILE *log)
{
    struct bugorig_obs o;
    struct text t, rep = { 0 };
    char err[600];
    int rc;

    /* a session that could not run is no observation (a timeout is one) */
    if (st == AMIGA_EMULATION_FAILED || st == AMIGA_EMULATION_EXITED) {
        fprintf(log, "corpus: %s: session %s (%s/%s/emu)\n", p->configs[0].tag,
                amiga_emulation_status_name(st), p->work, p->configs[0].tag);
        return 2;
    }
    if (observe(p, 0, st, slog, &o)) {
        fprintf(log, "corpus: cannot observe %s\n", p->configs[0].tag);
        return 2;
    }
    if (bugorig_format(&o, p->orig_by, &t, err, sizeof err)) {
        fprintf(log, "corpus: %s: %s\n", p->configs[0].tag, err);
        bugorig_free(&o);
        return 2;
    }
    bugorig_free(&o);
    if (p->record == CORPUS_RECORD_WRITE) {
        /* the recording run of the target bug-orig-record: into the build
           directory, never orig= */
        rc = write_file(p->record_to, t.p, t.n) ? 2 : 0;
        free(t.p);
        if (rc)
            fprintf(log, "corpus: cannot write %s\n", p->record_to);
        else {
            statline_set(stl[0].verdict, sizeof stl[0].verdict, "recorded");
            fprintf(log, "corpus: the observation of the original in %s (session %s)\n",
                    p->record_to, amiga_emulation_status_name(st));
        }
        return rc;
    }
    rc = corpus_record_check(p->orig, t.p, err, sizeof err);
    free(t.p);
    if (rc == 2) {
        fprintf(log, "corpus: %s\n", err);
        return 2;
    }
    statline_set(stl[0].verdict, sizeof stl[0].verdict, rc ? "differs" : "same");
    text_add(&rep, "== the original against its recorded observation %s (session %s)\n", p->orig,
             amiga_emulation_status_name(st));
    if (rc)
        text_add(&rep, "DIFFERS: %s - the original or the recording changed: record it again "
                 "with the target bug-orig-record and review the difference\n", err);
    else
        text_add(&rep, "SAME\n");
    if (rep.bad || write_file(p->report, rep.p, rep.n)) {
        fprintf(log, "corpus: cannot write %s\n", p->report);
        rc = 2;
    } else
        fwrite(rep.p, 1, rep.n, log);
    free(rep.p);
    return rc;
}

/* bug-orig mode (expect=): every configuration judged against the
   expectation and the recorded observation of the original (orig, NULL
   for a fixed test and an expect test); exit status in corpus.h */
static int judge(const struct corpus_pass *p, const struct bugorig_obs *orig,
                 const enum amiga_emulation_status *st, char **slog, struct statline *stl,
                 FILE *log)
{
    struct bugorig_obs e, *o = calloc(p->nconfigs, sizeof *o);
    struct text rep = { 0 };
    char err[300], *name = corpus_source_name(p, 0);
    size_t len, c;
    char *etext = (char *)read_file(p->expect, &len);
    int rc = 2, worst = 0;

    if (!o || !name) {
        fprintf(log, "corpus: out of memory\n");
        goto out;
    }
    if (!etext || bugorig_parse(etext, &e, err, sizeof err)) {
        fprintf(log, "corpus: %s: %s\n", p->expect, etext ? err : "cannot read it");
        goto out;
    }
    /* a session that could not run is no observation (a timeout is one: a
       crash or a hang; a halt too: a crash that halted the CPU) */
    for (c = 0; c < p->nconfigs; c++)
        if (st[c] == AMIGA_EMULATION_FAILED || st[c] == AMIGA_EMULATION_EXITED) {
            fprintf(log, "corpus: %s: session %s (%s/%s/emu)\n", p->configs[c].tag,
                    amiga_emulation_status_name(st[c]), p->work, p->configs[c].tag);
            goto out_e;
        }
    for (c = 0; c < p->nconfigs; c++)
        if (observe(p, c, st[c], slog[c], &o[c])) {
            fprintf(log, "corpus: out of memory\n");
            goto out_e;
        }
    /* what each configuration showed, for writing an expectation */
    for (c = 0; c < p->nconfigs; c++) {
        struct text t = { 0 };
        char *path = str_printf("%s/%s/observation", p->work, p->configs[c].tag);
        size_t k;

        for (k = 0; k < o[c].n; k++)
            text_add(&t, "[%s]\n%s", o[c].sec[k].name, o[c].sec[k].text);
        if (t.bad || !path || write_file(path, t.p ? t.p : "", t.n))
            fprintf(log, "corpus: cannot write %s\n", path ? path : "the observation");
        free(t.p);
        free(path);
    }
    if (p->fixed)
        text_add(&rep, "== fixed bug-orig %s (#%u): runtime error checking %s, expectation %s\n",
            name, p->fixed, p->runtime_errors ? "on" : "off", p->expect);
    else
        text_add(&rep, "== %s %s: runtime error checking %s, expectation %s%s%s\n",
            p->regression ? "expect test" : "bug-orig", name,
            p->runtime_errors ? "on" : "off", p->expect, orig ? ", original " : "",
            orig ? p->orig : "");
    /* a fixed test (fixed=) and an expect test (regression=on) have no
       original: every configuration judged against the expectation.  That
       the recorded original does not match the expectation was checked
       before the sessions (check_orig) */
    for (c = 0; c < p->nconfigs; c++) {
        struct text why = { 0 };
        enum bugorig_verdict v = bugorig_judge(&e, orig, &o[c], &why);
        /* REGRESSED (no reference) counts like REPRODUCED: exit 1 */
        static const int order[] = { [BUGORIG_FIXED] = 0, [BUGORIG_REPRODUCED] = 1,
                                     [BUGORIG_DIFFERS] = 2, [BUGORIG_BROKEN] = 3,
                                     [BUGORIG_REGRESSED] = 1 };

        statline_set(stl[c].verdict, sizeof stl[c].verdict, bugorig_verdict_name(v));
        text_add(&rep, "%s: %s%s\n", p->configs[c].tag, bugorig_verdict_name(v),
            v == BUGORIG_FIXED ? " - the configuration behaves correctly"
            : v == BUGORIG_REGRESSED && p->regression ? " - THE CONFIGURATION DOES NOT BEHAVE "
                                                        "AS EXPECTED"
            : v == BUGORIG_REGRESSED ? " - THE FIX IS UNDONE: the configuration does not behave "
                                       "correctly"
            : v == BUGORIG_REPRODUCED ? " - the bug of the original, reproduced on purpose"
            : " - THE PORT DOES NOT REPRODUCE THE ORIGINAL");
        if (why.p)
            text_add(&rep, "%s", why.p);
        free(why.p);
        if (order[v] > worst)
            worst = order[v];
    }
    for (c = 0; c < p->nconfigs; c++)
        text_add(&rep, "session %s: %s (observation: %s/%s/observation)\n", p->configs[c].tag,
            amiga_emulation_status_name(st[c]), p->work, p->configs[c].tag);
    if (rep.bad || write_file(p->report, rep.p, rep.n)) {
        fprintf(log, "corpus: cannot write %s\n", p->report);
        goto out_e;
    }
    fwrite(rep.p, 1, rep.n, log);
    rc = (int[]){ 0, 1, 4, 3 }[worst];
out_e:
    bugorig_free(&e);
out:
    for (c = 0; o && c < p->nconfigs; c++)
        bugorig_free(&o[c]);
    free(o);
    free(etext);
    free(name);
    free(rep.p);
    return rc;
}

/* ------------------------------------------------------ expected outputs */

/* the report of an update or an observation: written and logged; 2 = it
   could not be written */
static int report_out(const struct corpus_pass *p, struct text *rep, FILE *log)
{
    if (rep->bad || write_file(p->report, rep->p, rep->n)) {
        fprintf(log, "corpus: cannot write %s\n", p->report);
        return 2;
    }
    fwrite(rep->p, 1, rep->n, log);
    return 0;
}

/* a report into memory (open_memstream), for the corpusexpect functions */
struct memrep {
    char *p;
    size_t n;
    FILE *f;
};

/* corpus_update with CORPUS_UPDATE_OUT: the output of the one configuration
   into expect_dir= (cexp_update); 0 = every source done, 1 = some refused
   (the report says which), 2 = error */
static int write_update(const struct corpus_pass *p, enum amiga_emulation_status st,
                        const char *slog, struct statline *stl, FILE *log)
{
    struct text rep = { 0 };
    struct cexp_set run;
    struct cexp_plan pl = { 0 };
    struct memrep mr = { 0 };
    size_t i;
    int rc = 0;
    char err[700];

    memset(&run, 0, sizeof run);
    run.run = 1;
    text_add(&rep, "== expected outputs of %s (runtime error checking %s, %zu sources) -> %s\n",
        p->configs[0].tag, p->runtime_errors ? "on" : "off", p->nsources, p->expect_dir);
    if (st != AMIGA_EMULATION_DONE) {
        text_add(&rep, "session %s: %s (%s/%s/emu) - nothing written\n", p->configs[0].tag,
            amiga_emulation_status_name(st), p->work, p->configs[0].tag);
        statline_set(stl[0].verdict, sizeof stl[0].verdict, "differs");
        return report_out(p, &rep, log) ? 2 : 1;
    }
    for (i = 0; i < p->nsources && !rc; i++) {
        struct outcome o;
        char *name = corpus_source_name(p, i), fn[200];

        load_outcome(p, 0, i, slog, &o);
        if (!o.exe)
            text_add(&rep, "%-16s does not compile: %s\n", name ? name : "?", o.result);
        else if (p->serial && o.run && strstr((const char *)o.run, "TIMEOUT"))
            text_add(&rep, "%-16s TIMEOUT\n", name ? name : "?");
        else if (name && o.run) {
            snprintf(fn, sizeof fn, "%s.out", name);
            rc = cexp_add(&run, fn, o.run, o.runlen, err, sizeof err);
            if (!rc && p->serial && o.serial) {
                snprintf(fn, sizeof fn, "%s.serial", name);
                rc = cexp_add(&run, fn, o.serial, o.seriallen, err, sizeof err);
            }
        }
        /* a source without its files: cexp_update names it (no output) */
        if (!rc && name && !cexp_find(&run, name)) {
            snprintf(fn, sizeof fn, "%s.out", name);
            rc = cexp_add(&run, fn, "", 0, err, sizeof err);
            if (!rc) {
                struct cexp_prog *pr = (struct cexp_prog *)cexp_find(&run, name);

                free(pr->f[CEXP_OUT][CEXP_PLAIN].data);
                pr->f[CEXP_OUT][CEXP_PLAIN].data = NULL;
            }
        }
        free_outcome(&o);
        free(name);
    }
    if (!rc && !(mr.f = open_memstream(&mr.p, &mr.n)))
        rc = -1;
    if (rc) {
        fprintf(log, "corpus: %s\n", rc == -1 ? "out of memory" : err);
        cexp_free(&run);
        free(rep.p);
        return 2;
    }
    run.pass = p->expected.pass;
    rc = cexp_update(&run, &p->expected, p->serial, p->fix, p->nfix, &pl, mr.f);
    run.pass = NULL;
    if (rc >= 0 && cexp_plan_apply(&pl, p->expect_dir, mr.f, err, sizeof err)) {
        fprintf(mr.f, "%s\n", err);
        rc = 2;
    }
    fclose(mr.f);
    text_add(&rep, "%s", mr.p ? mr.p : "");
    free(mr.p);
    if (rc < 0) {
        fprintf(log, "corpus: out of memory\n");
        rc = 2;
    }
    text_add(&rep, "%zu sources, %s\n", p->nsources,
        rc == 0 ? "the expected data written" : "a program refused (nothing written for it)");
    statline_set(stl[0].verdict, sizeof stl[0].verdict, rc ? "differs" : "recorded");
    cexp_plan_free(&pl);
    cexp_free(&run);
    if (report_out(p, &rep, log))
        rc = 2;
    free(rep.p);
    return rc;
}

/* corpus_observe: the observations of the one configuration into
   observe_to= (NAME.out, NAME.serial); 0 = written, 2 = the
   session failed or a file could not be written */
static int write_observed(const struct corpus_pass *p, enum amiga_emulation_status st,
                          const char *slog, struct statline *stl, FILE *log)
{
    struct text rep = { 0 };
    size_t i, written = 0;
    int rc = 0;

    text_add(&rep, "== observations of %s (runtime error checking %s, %zu sources%s) -> %s\n",
        p->configs[0].tag, p->runtime_errors ? "on" : "off", p->nsources,
        p->layout_stack ? ", the larger Stack" : "", p->observe_to);
    if (st == AMIGA_EMULATION_FAILED || st == AMIGA_EMULATION_EXITED) {
        text_add(&rep, "session %s: %s (%s/%s/emu) - nothing written\n", p->configs[0].tag,
            amiga_emulation_status_name(st), p->work, p->configs[0].tag);
        statline_set(stl[0].verdict, sizeof stl[0].verdict, "differs");
        report_out(p, &rep, log);
        free(rep.p);
        return 2;
    }
    rm_tree(p->observe_to);
    if (mkdir_p(p->observe_to)) {
        fprintf(log, "corpus: cannot create %s\n", p->observe_to);
        free(rep.p);
        return 2;
    }
    for (i = 0; !rc && i < p->nsources; i++) {
        struct outcome o;
        char *name = corpus_source_name(p, i);
        char *out = name ? str_printf("%s/%s.out", p->observe_to, name) : NULL;
        char *ser = name ? str_printf("%s/%s.serial", p->observe_to, name) : NULL;

        load_outcome(p, 0, i, slog, &o);
        if (!out || !ser)
            rc = 2;
        else if (!o.exe)
            text_add(&rep, "%-16s does not compile: %s\n", name, o.result);
        else {
            if ((o.run && write_file(out, o.run, o.runlen))
                || (p->serial && o.serial && write_file(ser, o.serial, o.seriallen)))
                rc = 2;
            written++;
        }
        if (rc)
            fprintf(log, "corpus: cannot write the observation of %s\n", name ? name : "?");
        free_outcome(&o);
        free(name);
        free(out);
        free(ser);
    }
    text_add(&rep, "%zu sources, %zu observed (session %s)\n", p->nsources, written,
        amiga_emulation_status_name(st));
    statline_set(stl[0].verdict, sizeof stl[0].verdict, rc ? "differs" : "recorded");
    if (report_out(p, &rep, log))
        rc = 2;
    free(rep.p);
    return rc;
}

/* expect_dir=: the output (CEXP_OUT) or serial data (CEXP_SERIAL) of
   configuration cf for source name against the files that apply to it;
   1 = it differs (each applying file's first difference to detail);
   matched: the qualifier of the file it equals */
static int expect_judge(const struct corpus_pass *p, const char *name, enum cexp_obs ob,
                        const struct corpus_config *cf, const uint8_t *got, size_t glen,
                        struct text *detail, enum cexp_qual *matched)
{
    const struct cexp_prog *pr = name ? cexp_find(&p->expected, name) : NULL;
    enum cexp_side side = cexp_side_of_tag(cf->tag);
    enum cexp_qual q[2];
    size_t n = cexp_applies(pr, ob, side, q), k;
    int d = cexp_judge(pr, ob, side, got, glen, matched);

    if (d < 0)
        text_add(detail, "  %s: no expected file %s/%s.%s\n", cf->tag, p->expect_dir,
            name ? name : "?", cexp_obs_name(ob));
    for (k = 0; d > 0 && k < n; k++) {
        char fn[200], what[700];

        cexp_file_name(pr, ob, q[k], fn, sizeof fn);
        cexp_diff(pr->f[ob][q[k]].data, pr->f[ob][q[k]].len, got, glen, what, sizeof what);
        text_add(detail, "  %s: %s/%s %s\n", cf->tag, p->expect_dir, fn, what);
    }
    return d != 0;
}

/* " (matched [orig])", " (matched [fixed #N])" for a qualified file */
static void add_matched(struct text *rep, const struct corpus_pass *p, const char *name,
                        enum cexp_obs ob, enum cexp_qual q)
{
    const struct cexp_prog *pr = name ? cexp_find(&p->expected, name) : NULL;

    if (q == CEXP_ORIG)
        text_add(rep, " (matched [orig])");
    else if (q == CEXP_FIXED && pr)
        text_add(rep, " (matched [fixed #%u])", pr->issue[ob]);
}

/* The differences of the configuration tagged prev are judged against the
   PREV_INTENDED entries (previntended.h): differs = this source differs in
   it; returns 1 if that is an error.  The name goes to list as an entry
   (TEST:NAME), the report line gets " (intended)". */
static int prev_judge(struct corpus_pass *p, const struct corpus_config *cf, const char *name,
                      int differs, struct text *rep, struct text *list)
{
    int v;

    if (!p->test || !name || strcmp(cf->tag, "prev"))
        return differs;
    v = prevint_judge(&p->intended, p->test, name, NULL, differs);
    if (v == PREVINT_SAME)
        return 0;
    text_add(list, "%s%s:%s", list->n ? ";" : "", p->test, name);
    if (v == PREVINT_INTENDED)
        text_add(rep, " (intended)");
    return v == PREVINT_DIFFERS;
}

enum corpus_size corpus_size_judge(struct corpus_pass *p, const char *tag, const char *name, size_t now,
                                   size_t prev)
{
    int v;

    if (!p->notlarger || !p->test || !name || strcmp(tag, "prev"))
        return CORPUS_SIZE_OK;
    v = prevint_judge(&p->grow, p->test, name, NULL, now > prev);
    return v == PREVINT_SAME ? CORPUS_SIZE_OK : v == PREVINT_INTENDED ? CORPUS_SIZE_GROW : CORPUS_SIZE_GROWN;
}

const char *corpus_size_stale(const struct corpus_pass *p, size_t *cursor)
{
    return p->test ? prevint_stale(&p->grow, p->test, 0, cursor) : NULL;
}

/* the name of the configuration that configuration cf compares with */
static const char *base_tag(const struct corpus_pass *p, const struct corpus_config *cf)
{
    return cf->base ? cf->base : p->configs[0].tag;
}

/* The size gate (corpus_size_judge) of the executables rb (the one compared with: this build's)
   and o (of configuration cf) of source name: a growth goes to list as an entry (TEST:NAME),
   the report line says by how much.  1 = an error (larger, not listed) */
static int size_gate(struct corpus_pass *p, const struct corpus_config *cf, const char *name,
                     const struct outcome *rb, const struct outcome *o, struct text *rep,
                     struct text *list)
{
    enum corpus_size v;

    if (cf->expect != CORPUS_EXE || !rb->exe || !o->exe)
        return 0;
    v = corpus_size_judge(p, cf->tag, name, rb->exelen, o->exelen);
    if (v == CORPUS_SIZE_OK)
        return 0;
    text_add(list, "%s%s:%s", list->n ? ";" : "", p->test, name);
    text_add(rep, v == CORPUS_SIZE_GROW ? ", grown by %zu bytes (intended: PREV_GROW)"
                                        : ", GROWN by %zu bytes (not in PREV_GROW)",
             rb->exelen - o->exelen);
    return v == CORPUS_SIZE_GROWN;
}

/* unjudged=: the entry of source name in configuration cf, or NULL */
static struct corpus_unjudged *unjudged_of(struct corpus_pass *p, const struct corpus_config *cf,
                                           const char *name)
{
    size_t i;

    for (i = 0; name && i < p->nunjudged; i++)
        if (!strcmp(p->unjudged[i].config, cf->tag) && !strcmp(p->unjudged[i].name, name))
            return &p->unjudged[i];
    return NULL;
}

int corpus_run(struct corpus_pass *p, FILE *log)
{
    struct amiga_emulation **e = calloc(p->nconfigs, sizeof *e);
    enum amiga_emulation_status *st = calloc(p->nconfigs, sizeof *st);
    struct responder **resp = calloc(p->nconfigs, sizeof *resp);
    int *nsessions = calloc(p->nconfigs, sizeof *nsessions);
    char **slog = calloc(p->nconfigs, sizeof *slog);
    struct statline *stl = calloc(p->nconfigs, sizeof *stl);   /* test[0]: joined */
    int *vbad = calloc(p->nconfigs, sizeof *vbad);             /* the verdict "differs" */
    char *text = corpus_script(p), err[300];
    struct text rep = { 0 }, prevdiff = { 0 };   /* prevdiff: the entries of the prev differences */
    struct text prevgrow = { 0 };       /* the entries of the executables larger than prev's */
    int prev_session_lost = 0;                   /* the session of prev ended without a result */
    size_t c, i, next = 0, done = 0, announced = 0;   /* announced: sessions logged */
    unsigned waiting_port = 0;  /* the port of resp[next] */
    long bad = 0;
    struct bugorig_obs orig = { 0 };
    struct runwork rw = { NULL, NULL, -1 };
    char *base = p->work;       /* work=; p->work is the run directory while it runs */
    int rc = 2, ran = 0;        /* ran: a session has started */

    if (!e || !st || !resp || !nsessions || !slog || !stl || !vbad || !text)
        goto out;
    /* the recorded original against the expectation: no session if the test
       shows no bug (BROKEN) or the recording is missing */
    if (p->orig && !p->record && (rc = check_orig(p, &orig, log)) >= 0)
        goto out;
    rc = 2;
    /* the expected data belong to the repository: malformed or missing, the
       pass is broken (also where it would be skipped) */
    if (p->expect_dir && !p->update && !p->observe_to
        && corpus_load_expect(p, err, sizeof err)) {
        fprintf(log, "corpus: %s\n", err);
        goto out;
    }
    if (!p->nconfigs) {
        fprintf(log, "corpus: no configuration left\n");
        goto out;
    }
    if (!p->nsources) {
        fprintf(log, "corpus: no source left - skipped\n");
        rc = 77;
        goto out;
    }
    /* without the files of the pass (the CD's libraries...) or the emulator:
       skipped */
    for (c = 0; c < p->nconfigs; c++) {
        const char *f[] = { p->configs[c].blitz2, p->configs[c].deflibs, p->configs[c].acidlibs,
                            p->ted, p->launcher, p->defaultdbug, p->gate,
                            kick1x(p) ? p->rcput : NULL };

        for (i = 0; i < sizeof f / sizeof f[0]; i++)
            if (f[i] && access(f[i], R_OK)) {
                fprintf(log, "corpus: no %s - skipped\n", f[i]);
                rc = 77;
                goto out;
            }
    }
    for (i = 0; i <= p->nfiles + 1; i++) {
        const char *f = i < p->nfiles ? p->file_src[i] : i == p->nfiles ? p->wrap : p->runwrap;

        if (f && access(f, R_OK)) {
            fprintf(log, "corpus: no %s - skipped\n", f);
            rc = 77;
            goto out;
        }
    }
    for (i = 0; i < p->nmounts; i++)
        if (access(p->mount_dir[i], R_OK | X_OK)) {
            fprintf(log, "corpus: no %s for %s: - skipped\n", p->mount_dir[i], p->mount_name[i]);
            rc = 77;
            goto out;
        }
    for (i = 0; i < p->nsources; i++)
        if (access(p->sources[i], R_OK)) {
            fprintf(log, "corpus: no %s\n", p->sources[i]);
            goto out;
        }
    /* publish=NAME needs the run directory: before any session */
    if (p->publish) {
        char *run = rundir_path(p->run_dir);

        if (!run) {
            fprintf(log, "corpus: publish=%s needs a run directory: set " RUNDIR_ENV
                    " or the pass key run_dir=\n", p->publish);
            goto out;
        }
        free(run);
    }
    /* a run directory of its own (runwork.h); the configurations' fixed
       directories of the runners before it go */
    if (runwork_open(&rw, p->work, err, sizeof err)) {
        fprintf(log, "corpus: %s\n", err);
        goto out;
    }
    for (c = 0; c < p->nconfigs; c++)
        if (strncmp(p->configs[c].tag, RUNWORK_PREFIX, strlen(RUNWORK_PREFIX))) {
            char *old = str_printf("%s/%s", p->work, p->configs[c].tag);

            if (old)
                rm_tree(old);
            free(old);
        }
    base = p->work;
    p->work = rw.dir;
    if (runwork_space(base, p->min_free, err, sizeof err)) {
        fprintf(log, "corpus: %s\n", err);
        goto out;
    }
    for (c = 0; c < p->nconfigs; c++)
        if (corpus_stage(p, c, log))
            goto out;
    /* host_compile=on: every configuration under volamos, or (a fallback) every
       one staged again and compiled in the emulator: one runtime per pass */
    {
        int host_ran = 0, h = host_pass(p, base, st, stl, &host_ran, log);

        if (h == 2)
            goto out;
        if (h == 1)
            next = done = p->nconfigs;
        if (host_ran)
            ran = 1;
        for (c = 0; h == 0 && host_ran && c < p->nconfigs; c++)
            if (corpus_stage(p, c, log))
                goto out;
    }
    /* at most `parallel` sessions at a time, started in order, each
       collected as soon as it has ended; with serial=on each one with its
       own port and remote end.  No free emulator slot while sessions of
       this pass run: the start is tried again every
       AMIGA_EMULATION_SLOT_RETRY_MS, any slot that becomes free is taken
       (the slot limit is hard; the remote end of the session not started
       stays for the next try) */
    while (done < p->nconfigs) {
        int ended;

        while (next < p->nconfigs && next - done < p->parallel) {
            unsigned port = 0;

            if (resp[next])
                port = waiting_port;
            else if (p->serial
                     && (!(port = serial_free_port()) || !(resp[next] = serial_start(port)))) {
                fprintf(log, "corpus: %s: no TCP port for the serial port\n",
                        p->configs[next].tag);
                goto out;
            }
            waiting_port = port;
            if (next >= announced) {
                fprintf(log, "corpus: %s: emulator session%s\n", p->configs[next].tag,
                        port ? ", serial port" : "");
                fflush(log);
            }
            if (!(e[next] = start(p, next, text, port, err, sizeof err)) && next > done
                && amiga_emulation_no_slot()) {
                if (next >= announced)
                    fprintf(log, "corpus: %s: %s - waiting for a slot\n", p->configs[next].tag,
                            err);
                announced = next + 1;
                break;
            }
            announced = next + 1;
            if (!e[next]) {
                fprintf(log, "corpus: %s: %s - skipped\n", p->configs[next].tag, err);
                rc = next ? 2 : 77;
                goto out;
            }
            next++;
            ran = 1;
        }
        /* the session that has ended; none within the time: start again */
        if ((ended = amiga_emulation_wait_any(e, p->nconfigs, AMIGA_EMULATION_SLOT_RETRY_MS)) < 0)
            continue;
        c = (size_t)ended;
        st[c] = amiga_emulation_join(e[c]);
        statline_session(&stl[c], base, p->configs[c].tag, e[c]);
        amiga_emulation_free(e[c]);
        e[c] = NULL;
        if (resp[c]) {
            char *out = dir_of(p, c, "vol/out");

            nsessions[c] = out ? serial_stop(resp[c], out) : -1;
            resp[c] = NULL;
            free(out);
        }
        done++;
    }
    /* a disk that filled up during the sessions: the files may be cut
       short, no verdict */
    if (runwork_space(base, p->min_free, err, sizeof err)) {
        fprintf(log, "corpus: %s\n", err);
        goto out;
    }

    for (c = 0; c < p->nconfigs; c++) {
        char *path = str_printf("%s/%s/vol/out/session.log", p->work, p->configs[c].tag);
        size_t len;

        slog[c] = path ? (char *)read_file(path, &len) : NULL;
        free(path);
    }
    if (p->record) {
        rc = record(p, st[0], slog[0], stl, log);
        goto out;
    }
    if (p->observe_to) {
        rc = write_observed(p, st[0], slog[0], stl, log);
        goto out;
    }
    if (p->update == CORPUS_UPDATE_OUT) {
        rc = write_update(p, st[0], slog[0], stl, log);
        goto out;
    }
    if (p->expect) {
        rc = judge(p, p->orig && !p->fixed ? &orig : NULL, st, slog, stl, log);
        goto out;
    }
    text_add(&rep, "== runtime error checking %s, %zu sources:", p->runtime_errors ? "on" : "off",
        p->nsources);
    for (c = 0; c < p->nconfigs; c++)
        text_add(&rep, " %s%s", p->configs[c].tag, c || p->expect_dir ? "" : " (reference)");
    text_add(&rep, "\n");
    if (p->expect_dir)
        text_add(&rep, "expected outputs: %s\n", p->expect_dir);
    if (p->serial)
        for (c = 0; c < p->nconfigs; c++) {
            text_add(&rep, "serial port %s: %d sessions\n", p->configs[c].tag, nsessions[c]);
            if (nsessions[c] < 0) {
                bad++;
                vbad[c] = 1;
            }
        }
    for (c = 0; c < p->nconfigs; c++)
        if (st[c] != AMIGA_EMULATION_DONE) {
            text_add(&rep, "session %s: %s (%s/%s/emu)\n", p->configs[c].tag,
                amiga_emulation_status_name(st[c]), p->work, p->configs[c].tag);
            vbad[c] = 1;
            /* the session of prev that ends without a result (timeout, crash) is a
               difference of the sources without result, judged against PREV_INTENDED
               below (prev_session_lost); every other session fails the pass */
            if (p->test && !strcmp(p->configs[c].tag, "prev"))
                prev_session_lost = 1;
            else
                bad++;
        }
    if (p->gate)
        for (c = 0; c < p->nconfigs; c++)
            if (gate_rc(p, c) != 0) {
                text_add(&rep, "gate %s: rc %d - the programs did not run (%s/%s/vol/out/gate.run)\n",
                    p->configs[c].tag, gate_rc(p, c), p->work, p->configs[c].tag);
                bad++;
                vbad[c] = 1;
            }
    for (i = 0; i < p->nsources; i++) {
        struct outcome ref, o;
        struct text detail = { 0 };     /* expect_dir=: where the outputs differ */
        char *name = corpus_source_name(p, i);
        int diff = 0;

        load_outcome(p, 0, i, slog[0], &ref);
        text_add(&rep, "%-16s", name ? name : "?");
        /* compile only: the reference's result, and its executable (if any) */
        if (!p->run) {
            int noresult = !strncmp(ref.result, "no RESULT", 9);

            if (noresult) {
                text_add(&rep, " reference: %s", ref.result);
                diff = 1;
                vbad[0] = 1;
            } else
                text_add(&rep, " %s", ref.exe ? "compiles" : "does not compile");
            if (p->must_compile && !noresult && !ref.exe) {
                text_add(&rep, " (must compile: %s)", ref.result);
                diff = 1;
                vbad[0] = 1;
            }
            for (c = 1; c < p->nconfigs; c++) {
                const struct corpus_config *cf = &p->configs[c];
                struct outcome bo;
                const struct outcome *rb = compared_with(p, c, i, slog, &ref, &bo);
                int ok;

                load_outcome(p, c, i, slog[c], &o);
                ok = !strcmp(rb->result, o.result);
                text_add(&rep, "; %s:%s", cf->tag, ok ? " result same" : " RESULT DIFFERS (");
                if (!ok)
                    text_add(&rep, "%s / %s)", rb->result, o.result);
                if (cf->expect == CORPUS_EXE && (rb->exe || o.exe)) {
                    int same_exe = same(rb->exe, rb->exelen, o.exe, o.exelen);

                    if (!same_exe && o.exe && rb->exe)
                        text_add(&rep, ", EXE DIFFERS (%s %zu, %s %zu bytes)", base_tag(p, cf),
                                 rb->exelen, cf->tag, o.exelen);
                    else
                        text_add(&rep, same_exe ? ", exe identical" : o.exe ? ", AN EXE" : ", NO EXE");
                    ok &= same_exe;
                }
                ok = !prev_judge(p, cf, name, !ok, &rep, &prevdiff);
                if (size_gate(p, cf, name, rb, &o, &rep, &prevgrow))
                    ok = 0;
                diff |= !ok;
                vbad[c] |= !ok;
                free_outcome(&o);
                if (rb == &bo)
                    free_outcome(&bo);
            }
            text_add(&rep, "\n");
            bad += diff;
            free_outcome(&ref);
            free(name);
            continue;
        }
        if (!ref.exe) {
            text_add(&rep, " reference did not compile: %s\n", ref.result);
            bad++;
            vbad[0] = 1;
            free_outcome(&ref);
            free(name);
            continue;
        }
        /* with expect_dir= the reference's output is judged as well */
        for (c = p->expect_dir ? 0 : 1; c < p->nconfigs; c++) {
            const struct corpus_config *cf = &p->configs[c];
            struct outcome bo;
            const struct outcome *rb = compared_with(p, c, i, slog, &ref, &bo);
            int cdiff = 0;
            enum cexp_qual mq = CEXP_PLAIN;
            struct corpus_unjudged *uj = NULL;   /* unjudged= */

            load_outcome(p, c, i, slog[c], &o);
            text_add(&rep, "%s %s:", c > (p->expect_dir ? 0u : 1u) ? ";" : "", cf->tag);
            if (c && cf->expect == CORPUS_EXEINFO) {
                /* against the original only outputs and errors count: another
                   executable is information, none at all is an error */
                int ok = same(rb->exe, rb->exelen, o.exe, o.exelen);
                char hr[CEXP_HASHLEN + 1], ho[CEXP_HASHLEN + 1];

                if (ok)
                    text_add(&rep, " exe identical,");
                else if (o.exe && rb->exe) {
                    cexp_exe_hash(rb->exe, rb->exelen, hr);
                    cexp_exe_hash(o.exe, o.exelen, ho);
                    text_add(&rep, " exe differs (informational: %.12s, %.12s),", hr, ho);
                } else
                    text_add(&rep, o.exe ? " exe differs (informational)," : " NO EXE (%s),",
                             o.result);
                cdiff |= !o.exe;
            } else if (c && cf->expect == CORPUS_EXE) {
                int ok = same(rb->exe, rb->exelen, o.exe, o.exelen);

                if (ok)
                    text_add(&rep, " exe identical,");
                else if (o.exe && rb->exe)
                    text_add(&rep, " EXE DIFFERS (%s %zu, %s %zu bytes),", base_tag(p, cf), rb->exelen,
                             cf->tag, o.exelen);
                else
                    text_add(&rep, o.exe ? " EXE DIFFERS," : " NO EXE (%s),", o.result);
                cdiff |= !ok;
            }
            if (p->expect_dir && (uj = unjudged_of(p, cf, name)) != NULL) {
                /* not judged: only whether it is as expected again (STALE) */
                struct text scratch = { 0 };

                uj->seen = 1;
                uj->matched = o.run && !expect_judge(p, name, CEXP_OUT, cf, o.run, o.runlen,
                                                     &scratch, &mq);
                if (p->serial)
                    uj->matched &= o.serial && !expect_judge(p, name, CEXP_SERIAL, cf, o.serial,
                                                             o.seriallen, &scratch, &mq);
                free(scratch.p);
                text_add(&rep, " not judged");
                text_add(&detail, "  %s: %s is not judged in this configuration: %s\n", cf->tag,
                         name, uj->reason);
            } else if (p->expect_dir) {
                int d = expect_judge(p, name, CEXP_OUT, cf, o.run, o.runlen, &detail, &mq);

                text_add(&rep, !o.run ? " NO OUTPUT" : d ? " OUTPUT DIFFERS" : " output as expected");
                if (o.run && !d)
                    add_matched(&rep, p, name, CEXP_OUT, mq);
                cdiff |= d;
            } else {
                if (!o.run)
                    text_add(&rep, " NO OUTPUT");
                else if (same(rb->run, rb->runlen, o.run, o.runlen))
                    text_add(&rep, " output same");
                else
                    text_add(&rep, " OUTPUT DIFFERS");
                cdiff |= !same(rb->run, rb->runlen, o.run, o.runlen);
            }
            if (p->serial && !uj) {
                if (p->expect_dir) {
                    int d = expect_judge(p, name, CEXP_SERIAL, cf, o.serial, o.seriallen, &detail,
                                         &mq);

                    text_add(&rep, !o.serial ? ", NO SERIAL DATA" : d ? ", SERIAL DATA DIFFERS"
                                   : ", serial data as expected");
                    if (o.serial && !d)
                        add_matched(&rep, p, name, CEXP_SERIAL, mq);
                    cdiff |= d;
                } else {
                    int ok = same(rb->serial, rb->seriallen, o.serial, o.seriallen);

                    text_add(&rep, !rb->serial ? ", NO REFERENCE SERIAL DATA"
                                   : ok ? ", serial data same" : ", SERIAL DATA DIFFERS");
                    cdiff |= !ok;
                }
                if (o.run && strstr((const char *)o.run, "TIMEOUT")) {
                    text_add(&rep, ", TIMEOUT");
                    cdiff = 1;
                }
            }
            cdiff = prev_judge(p, cf, name, cdiff, &rep, &prevdiff);
            cdiff |= size_gate(p, cf, name, rb, &o, &rep, &prevgrow);
            diff |= cdiff;
            vbad[c] |= cdiff;
            free_outcome(&o);
            if (rb == &bo)
                free_outcome(&bo);
        }
        if (p->serial && !p->expect_dir && ref.run && strstr((const char *)ref.run, "TIMEOUT")) {
            text_add(&rep, "; reference: TIMEOUT");
            diff = 1;
            vbad[0] = 1;
        }
        text_add(&rep, "\n");
        if (detail.p)
            text_add(&rep, "%s", detail.p);
        free(detail.p);
        bad += diff;
        free_outcome(&ref);
        free(name);
    }
    /* a lost session of prev without any source that differs (every result was there
       or the same): nothing names it, the pass fails */
    if (prev_session_lost && !prevdiff.n) {
        text_add(&rep, "session prev ended without a result, but no source differs\n");
        bad++;
    }
    /* a stale entry: listed, but prev does not differ */
    if (p->test) {
        size_t cur = 0;
        const char *stale;

        while ((stale = prevint_stale(&p->intended, p->test, 0, &cur)) != NULL) {
            text_add(&rep, "STALE %s: intended, but prev does not differ in it (or the source "
                           "is not in this pass)\n", stale);
            bad++;
            for (c = 0; c < p->nconfigs; c++)
                if (!strcmp(p->configs[c].tag, "prev"))
                    vbad[c] = 1;
        }
    }
    /* a stale grow= entry: listed, but the executable is not larger than prev's */
    {
        size_t cur = 0;
        const char *stale;

        while ((stale = corpus_size_stale(p, &cur)) != NULL) {
            text_add(&rep, "STALE grow=%s: in PREV_GROW, but the executable is not larger than prev's "
                           "(or the source is not in this pass)\n", stale);
            bad++;
            for (c = 0; c < p->nconfigs; c++)
                if (!strcmp(p->configs[c].tag, "prev"))
                    vbad[c] = 1;
        }
    }
    /* a stale unjudged= entry: the program's output is as expected again */
    for (i = 0; i < p->nunjudged; i++)
        if (p->unjudged[i].seen && p->unjudged[i].matched) {
            text_add(&rep, "STALE unjudged=%s: its output is as expected, judge it again (remove "
                           "the entry from CORPUS_UNJUDGED)\n", p->unjudged[i].entry);
            bad++;
            for (c = 0; c < p->nconfigs; c++)
                if (!strcmp(p->configs[c].tag, p->unjudged[i].config))
                    vbad[c] = 1;
        }
    if (prevdiff.n)
        text_add(&rep, "prev differs in: PREV_INTENDED=\"%s\"\n", prevdiff.p);
    if (prevgrow.n)
        text_add(&rep, "larger than prev: PREV_GROW=\"%s\"\n", prevgrow.p);
    text_add(&rep, "%zu checks, %ld with differences\n", p->nsources, bad);
    if (rep.bad || write_file(p->report, rep.p, rep.n)) {
        fprintf(log, "corpus: cannot write %s\n", p->report);
        goto out;
    }
    fwrite(rep.p, 1, rep.n, log);
    rc = bad ? 1 : 0;
    for (c = 0; c < p->nconfigs; c++)
        statline_set(stl[c].verdict, sizeof stl[c].verdict, vbad[c] ? "differs" : "same");
out:
    /* the sessions' @stat lines (statline.h), after the report */
    for (c = 0; stl && c < p->nconfigs; c++)
        if (stl[c].test[0])
            statline_write(log, &stl[c]);
    for (c = 0; e && c < p->nconfigs; c++)
        if (e[c]) {
            amiga_emulation_join(e[c]);
            amiga_emulation_free(e[c]);
        }
    for (c = 0; resp && c < p->nconfigs; c++)
        if (resp[c]) {
            char *out = dir_of(p, c, "vol/out");

            serial_stop(resp[c], out ? out : ".");
            free(out);
        }
    /* a passed run goes (publish=NAME: it becomes the fixture NAME of the
       run directory), a failed one stays for a look (runwork.h) */
    if (rw.fd >= 0) {
        rc = runwork_finish(&rw, ran, rc, p->publish, p->run_dir, log, "corpus");
        p->work = base;
    }
    for (c = 0; slog && c < p->nconfigs; c++)
        free(slog[c]);
    free(slog);
    bugorig_free(&orig);
    free(stl);
    free(vbad);
    free(resp);
    free(nsessions);
    free(e);
    free(st);
    free(text);
    free(rep.p);
    free(prevdiff.p);
    free(prevgrow.p);
    return rc;
}
