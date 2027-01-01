/*
 * amiga_emulation_crash.c - the crash check's replies and rules (see
 * amiga_emulation.h, "The crash check"): the parsing of Amiberry's
 * DEBUG_STATUS, MONITOR exception and READ_MEM replies and the
 * classification of an exception stop and of exec's alert words.  Pure
 * functions; the supervisor (amiga_emulation.c) asks and acts.
 */
#include <stddef.h>
#include <string.h>

#include "amiga_emulation.h"

/* the hex number of exactly 1 to 8 digits at s, ending at one of the
   characters of ends (or the string's end); the end in *end; -1 if none */
static int hex_field(const char *s, const char *ends, unsigned long *v, const char **end)
{
    unsigned long x = 0;
    size_t n = 0;

    for (; s[n]; n++) {
        char c = s[n];
        unsigned d;

        if (c >= '0' && c <= '9')
            d = (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f')
            d = (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F')
            d = (unsigned)(c - 'A' + 10);
        else
            break;
        if (n == 8)
            return -1;
        x = x << 4 | d;
    }
    if (!n || (s[n] && !strchr(ends, s[n])))
        return -1;
    *v = x;
    *end = s + n;
    return 0;
}

/* the decimal number of at most 32 bits at s (no sign, no blanks); the
   end in *end; -1 if none */
static int dec_field(const char *s, unsigned long *v, const char **end)
{
    unsigned long long x = 0;
    size_t n = 0;

    for (; s[n] >= '0' && s[n] <= '9'; n++) {
        if (n == 10)
            return -1;
        x = x * 10 + (unsigned)(s[n] - '0');
    }
    if (!n || x > 0xFFFFFFFFull)
        return -1;
    *v = (unsigned long)x;
    *end = s + n;
    return 0;
}

int amiga_emulation_debug_status(const char *reply, unsigned *vector, unsigned long *pc)
{
    static const char exc[] = "winuae-exception:", fpc[] = "winuae-faultpc:";
    const char *p, *r, *end;
    unsigned long v, a;

    if (!reply || strncmp(reply, "OK\t", 3))
        return -1;
    if (!(p = strstr(reply, "\tstopped=")) || (p[9] != '0' && p[9] != '1')
        || (p[10] && p[10] != '\t'))
        return -1;
    if (p[9] == '0')
        return 0;
    /* stopped: the reason, the last field */
    if (!(r = strstr(reply, "\treason=")))
        return -1;
    r += 8;
    if (!(p = strstr(r, exc)))
        return 2;               /* a breakpoint, a step: not an exception */
    if (hex_field(p + sizeof exc - 1, ";", &v, &end) || *end != ';' || v < 2 || v > 255)
        return -1;
    if (strncmp(end + 1, fpc, sizeof fpc - 1) || hex_field(end + sizeof fpc, ";", &a, &end) || *end != ';')
        return -1;
    if (vector)
        *vector = (unsigned)v;
    if (pc)
        *pc = a;
    return 1;
}

/* the value of "key": in the JSON text s as a decimal number */
static int json_number(const char *s, const char *key, unsigned long *v)
{
    const char *p = strstr(s, key), *end;

    return p && !dec_field(p + strlen(key), v, &end) && (*end == ',' || *end == '}') ? 0 : -1;
}

int amiga_emulation_parse_exception(const char *reply, struct amiga_emulation_exception *x)
{
    static const char regs[] = "\"registers\":[", fault[] = "\"memory_fault\":";
    const char *last, *p, *end;
    unsigned long v, r[18];
    size_t n;

    if (!reply || !x || strncmp(reply, "OK\t{", 4) || !(last = strstr(reply, "\"last\":{")))
        return -1;
    last += 7;
    memset(x, 0, sizeof *x);
    if (json_number(last, "\"vector\":", &v) || v < 2 || v > 255)
        return -1;
    x->vector = (unsigned)v;
    if (json_number(last, "\"instruction_pc\":", &x->pc))
        return -1;
    /* D0-D7, A0-A7, SR, PC: the SR at the fault is the 17th */
    if (!(p = strstr(last, regs)))
        return -1;
    p += sizeof regs - 1;
    for (n = 0; n < 18; n++) {
        if (dec_field(p, &r[n], &end))
            return -1;
        p = end;
        if (*p == ']')
            break;
        if (*p++ != ',')
            return -1;
    }
    if (n < 16 || *p != ']' || r[16] > 0xFFFF)
        return -1;
    x->sr = (unsigned)r[16];
    if (!(p = strstr(last, fault)))
        return -1;
    p += sizeof fault - 1;
    if (!strncmp(p, "null", 4))
        return 0;
    if (*p != '{' || json_number(p, "\"address\":", &x->fault_address))
        return -1;
    x->has_fault_address = 1;
    return 0;
}

int amiga_emulation_parse_read_mem(const char *reply, unsigned long *value)
{
    const char *end;
    unsigned long v;

    if (!reply || strncmp(reply, "OK\t", 3) || dec_field(reply + 3, &v, &end) || *end)
        return -1;
    *value = v;
    return 0;
}

int amiga_emulation_exception_untrapped(unsigned sr, int trap_known, unsigned long trap_code)
{
    /* supervisor mode: the system itself (an interrupt, a library in
       Supervisor(), exec's boot); else the task's trap code: exec's or
       dos's in ROM, none readable, or none at all (0, an odd address: a
       task whose structure is gone) is the requester or the guru */
    if (sr & 0x2000)
        return 1;
    return !trap_known || !trap_code || (trap_code & 1)
           || (trap_code >= AMIGA_EMULATION_ROM_START && trap_code <= AMIGA_EMULATION_ROM_END);
}

int amiga_emulation_alert_check(const struct amiga_emulation_alert_words *base,
                                const struct amiga_emulation_alert_words *now,
                                unsigned long *code, unsigned long *task)
{
    unsigned long c, t;

    if (!base || !now)
        return AMIGA_EMULATION_ALERT_NONE;
    if (now->zero == AMIGA_EMULATION_ALERT_HELP && base->zero != AMIGA_EMULATION_ALERT_HELP) {
        /* the alert on its way through the reset: "HELP" at 0, the code
           and task at $100 */
        c = now->help_alert;
        t = now->help_task;
    } else if ((now->last_alert != base->last_alert || now->last_task != base->last_task)
               && now->last_alert != 0xFFFFFFFFul) {
        /* exec's LastAlert, set by Alert() or after the reset */
        c = now->last_alert;
        t = now->last_task;
    } else {
        return AMIGA_EMULATION_ALERT_NONE;
    }
    if (!c)         /* read while exec writes the words: "HELP" comes before the code */
        return AMIGA_EMULATION_ALERT_NONE;
    if (code)
        *code = c;
    if (task)
        *task = t;
    /* a dead end: bit 31, or the bare vector Kickstart 1.3 stores */
    return c & 0x80000000ul || c < 0x100 ? AMIGA_EMULATION_ALERT_DEADEND
                                         : AMIGA_EMULATION_ALERT_RECOVERABLE;
}
