/*
 * statline_volamos.h - the @stat line (statline.h) of a compile on the
 * host under volamos (tools/lib/volamos), for the test runners: one line
 * per configuration or cell compiled there, with machine=volamos and
 * snapshot=host, the time of the compile as session and timed, no wait
 * for a slot.  testinfo stats and the measured COST count it as a warm
 * session (teststats.h).
 */
#ifndef STATLINE_VOLAMOS_H
#define STATLINE_VOLAMOS_H

#include <string.h>
#include "statline.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The machine and snapshot values of a host compile. */
#define STATLINE_MACHINE_HOST  "volamos"
#define STATLINE_SNAPSHOT_HOST "host"

/**
 * @brief Fill the @stat line of a host compile; the verdict is set by the
 *        caller once it is known.
 * @param s        out: the line (initialised here, statline_init)
 * @param work     the work directory of the pass: its last part is the test
 * @param config   the configuration (or cell)
 * @param seconds  the wall time of the compile
 * @param limit    its time limit (seconds)
 * @param end      "done" or "timeout"
 */
static inline void statline_host(struct statline *s, const char *work, const char *config, double seconds,
                                 unsigned limit, const char *end)
{
    const char *base = work ? strrchr(work, '/') : NULL;

    statline_init(s);
    statline_set(s->test, sizeof s->test, base && base[1] ? base + 1 : work);
    statline_set(s->config, sizeof s->config, config);
    statline_set(s->machine, sizeof s->machine, STATLINE_MACHINE_HOST);
    statline_set(s->snapshot, sizeof s->snapshot, STATLINE_SNAPSHOT_HOST);
    statline_set(s->end, sizeof s->end, end);
    s->session = seconds;
    s->wait = 0;
    s->timed = seconds;
    s->limit = limit;
}


#ifdef __cplusplus
}
#endif

#endif
