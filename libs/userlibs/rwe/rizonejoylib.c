/*
 * rizonejoylib - RWE userlib 64 (Reflective Images, 12/8/95): screen
 * zones (rectangles and circles, in up to 16 zone tables) and joystick
 * reading (two ports, the four player adaptor, the CD32 pad) - ZoneInit,
 * SetZone, Zone, ZoneTest, ZoneTable, JFire, JVert, JHoriz, AllFire,
 * ZoneTableSize, NewZoneTable, UseZoneTable, FreeZoneTable,
 * ZoneTableNumber, ZoneMode, SetZoneMode, JAdaptorStatus,
 * GetZoneX1/Y1/X2/Y2, ReadJoyPad.
 *
 * C translation of rwelibsrc/zonejoylib/ZoneJoy-Library4.bb (versions 3
 * and 4 have the same declarations; the reference build of 4 is the one
 * that equals the binary, docs/rwelibs/README.md 3.1); reference BSS2
 * RIZONEJOYLIB.OBJ.  Notes: docs/rwelibs/port/rizonejoylib.md.
 *
 * A zone table: count.l, then per zone x1.w, x2.w, y1.w, y2.w; x1 < 0 =
 * not set (ZoneInit: all -1); a circle has y2 = -1, x2 = the radius
 * squared (a word), (x1, y1) the centre.  init allocates table 0 with
 * 256 zones (MEMF_PUBLIC), finit frees every table.  The 68020 mode
 * (ZoneMode, SetZoneMode; on by default on a 68020 or better) tests
 * rectangles with CMP2 (the original's code: only called on a 68020 or
 * better), the 68000 mode compares words; both give the same results.
 *
 * Zone, ZoneTest, JFire, JVert, JHoriz and AllFire are assembler entries
 * (speed: a game tests a point and reads the joystick every frame,
 * tests/perf bzone), the rest C.  ReadJoyPad clocks the CD32 pad's shift
 * register through the fire line; its delays are CIA reads (each
 * synchronised to the E clock), kept as the same volatile accesses in
 * the same order, so its timing does not depend on the code around them.
 *
 * Documented behaviour, no defects (RIZoneJoyLib.guide):
 *   - FreeZoneTable always makes table 0 the current one: "When
 *     successfully called, this command will free the zonetable and
 *     change the currently used zonetable to table number 0" (#869).
 *   - ReadJoyPad reads the mouse port for port number 2 and the joystick
 *     port for every other number: the manual names 1 and 2, and its own
 *     example reads the joystick port with ReadJoyPad(0) (#877).
 * The manual differs from the library (the library kept, #1137): its
 * ZoneTable layout is "+0: x1, +2: y1, +4: x2, +6: y2" with "+4: radius
 * of zone" for a circle, the library's x1, x2, y1, y2 with the radius
 * squared in x2 (as its GetZoneX2 entry says); "8 words (16 bytes)" per
 * zone and "2048 bytes" for table 0 are 8 bytes and 2052 bytes; tables
 * "from 1 to 65536" zones are 1 to 65535; ReadJoyPad's port numbers as
 * above.
 * Kept on purpose (not fixed, decision):
 *   - BUG(orig) (#1153), wontfix: the zone tests square the word
 *     differences x - x1, y - y1, so a point more than 32767 from a
 *     circle's centre (far outside any screen) wraps and may hit the
 *     circle; not changed, long differences would cost an instruction per
 *     zone in the per-frame loop (test `rwe/rizonejoylib-circle-distance-word`).
 * Fixed (intended deviations):
 *   - NewZoneTable, UseZoneTable and FreeZoneTable compare the table
 *     number unsigned: a negative number is refused (0).  The original
 *     compared it signed (BPL on number - 16): UseZoneTable -1 selected
 *     entry -1 of the list, _zonetable itself, FreeZoneTable -1 and
 *     NewZoneTable -1 freed the current table and left it there (#872).
 *   - ZoneInit (one zone and a range) and SetZone (both forms) compare the
 *     zone number unsigned: a negative number is refused.  The original
 *     checked only the upper bound (CMP.l : BMI): zone -1 is the 8 bytes
 *     in front of zone 0, the long in front of the table block and the
 *     table's count (#873).
 *   - SetZone and ZoneInit compute a zone's offset as a long: zone 8192
 *     and above of a table of up to 65535 zones are their own.  The
 *     original's ASL.w #3 kept the low word, so zone n of a large table
 *     was zone n mod 8192 (#878).
 *   - ZoneTest finds its start zone through the whole number: from zone
 *     256 on the original tested the wrong zones under the right numbers
 *     (MOVE.b, the low byte, while it counts a word); its range checks
 *     are unsigned with it, a negative start is beyond the table (the
 *     last zone), a negative end refused (#881).
 *   - The 68000 mode tests x <= x2 and y <= y2 with signed compares
 *     (BLT); the original took the sign of the word differences x2 - x,
 *     y2 - y (BMI), wrong when a difference is beyond 32767 (#879).
 *   - The 68020 mode compares the squared distance of a point from a
 *     circle's centre with the radius squared as longs, as the 68000 mode
 *     does; the original compared them as words (CMP.w): a point whose
 *     squared distance has a low word at or below the radius squared hit
 *     (radius 10: the point 256 to the side), and a radius of 182 or more
 *     (a radius squared above 32767) missed (#880).
 *   - Both modes take only y2 = -1 for a circle's mark, and SetZone with
 *     four coordinates refuses a rectangle whose bottom edge is -1 (0,
 *     nothing stored); rectangles with y2 <= -2 are rectangles in both
 *     modes.  The original's 68020 mode took every zone with a negative
 *     y2 for a circle, its 68000 mode y2 = -1, and SetZone stored a
 *     bottom edge of -1 (#866).  With #879 and #880 the two modes give
 *     the same results for every zone SetZone makes.
 *   - SetZone num,x,y,radius refuses a radius outside 0-255 (0, nothing
 *     stored); the original stored the low word of the radius squared,
 *     so radius 256 and more wrapped (256: a circle of radius 0, 300:
 *     radius 156) (#867, W7 decision Q1 (a)).
 *   - GetZoneX1/Y1/X2/Y2 return -1 without a table and for a zone at or
 *     beyond the table's count (the manual: "If the zone number supplied
 *     goes outside the size of the zonetable, then this command returns
 *     -1"), and index the zone as a long.  The original compared the
 *     count with the field's offset (0/2/4/6) instead of the zone number:
 *     no range check, -1 for some fields of a table of up to 6 zones, a
 *     word index, and without a table it read address 0 (#870).
 *   - Without a table (init could not allocate table 0) SetZone returns
 *     0 (nothing set) and ZoneTable 0; the original returned -1 for both,
 *     "done" and an address (#876, D-018).
 *   - FreeZoneTable clears the table's list entry.  The original left
 *     the freed block there: finit (or NewZoneTable of the number) freed
 *     it a second time, and UseZoneTable of the number selected it
 *     (#868).
 *   - finit clears the list entries and the current table after it
 *     frees the tables, and init clears all 16 entries.  The original's
 *     finit left them set and its init cleared only entry 0: the next
 *     run of a program with the library still loaded (from the editor)
 *     found the tables of the run before, freed, and its finit freed
 *     them again (#871).
 *   - init sets the four player adaptor's status to on, the manual's
 *     "Default status for the adaptor is on"; the original kept the
 *     status of the run before, so after JAdaptorStatus Off a second run
 *     from the editor started with the adaptor off (#1132).
 *   - NewZoneTable clears the zones of the new table and leaves the
 *     current table alone ("all zones are automatically reset in the new
 *     table and ... creating a table does not make it the current
 *     table"); a replaced current table stays current under its new
 *     block.  The original ran ZoneInit on the current table (_zonetable)
 *     and left AllocMem's garbage in the new one, and a replaced current
 *     table left _zonetable on the freed block (#875).
 *   - If NewZoneTable freed the old table of that number and the AllocMem
 *     fails, the table no longer exists: its entry is cleared, 0 is
 *     returned, and if it was the current table, table 0 becomes current
 *     (as after FreeZoneTable).  The original left the freed block in the
 *     entry (UseZoneTable selected it, finit freed it again) and in
 *     _zonetable (#874, D-018).
 *   - NewZoneTable accepts a table of one zone ("The new zonetables can
 *     be from 1 to 65536 in size"); the original took 2 to 65535 zones.
 *     65536 and more stay refused (the zone loops count in words) (#1136).
 * Original behaviour that is no defect: JHoriz(1) "right" returns d0
 * unchanged (the port number 1, which is also the result for "right").
 */
#include "blitzlib.h"
#include "blitzexec.h"
#include <stddef.h>

/* entry points (thunks, below) */
void _ZoneInit1(void), _ZoneInit2(void), _ZoneInit(void), _SetZone2(void);
void _SetZone(void), _ZoneTest(void), _TestZoneRange2(void);
void _TestZoneRange(void), _ZoneTable(void), _jfire(void), _jvert(void);
void _jhoriz(void), _allfire(void), _allfire2(void), _ZoneTableSize(void);
void _NewZoneTable(void), _UseZoneTable(void), _FreeZoneTable(void);
void _zonetablenumber(void), _zonemode(void), _setzonemode(void);
void _fouradaptor(void), _zoneinfox1(void), _zoneinfoy1(void);
void _zoneinfox2(void), _zoneinfoy2(void), _readjoypad(void);
void rizonejoylib_libfinit(void), _Initmem(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !libheader {#rizonejoylib,init,0,finit,0} */
BLITZ_LIBHEADER(LIB_rizonejoylib, init, BL_NORET, finit, 0);

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_ZoneInit1, 0, 0);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_ZoneInit2, 0, 0);
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_ZoneInit, 0, 0);
BLITZ_NAME("ZoneInit", "[zone_num#]|[#start_num,#end_num] - intialize zones");

BLITZ_ACOMMAND(BL_BYTE);
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_SetZone2, 0, 0);
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_SetZone, 0, 0);
BLITZ_NAME("SetZone", "num,x1,y1[,x2,y2]|[,radius]");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_ZoneTest, 0, 0);
BLITZ_NAME("Zone", "(x,y)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_TestZoneRange2, 0, 0);
BLITZ_ARGS(BL_LONG, BL_LONG, BL_WORD, BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_TestZoneRange, 0, 0);
BLITZ_NAME("ZoneTest", "(start_num[,end_num],x,y)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_ZoneTable, 0, 0);
BLITZ_NAME("ZoneTable", "- returns address of the current zone table");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_jfire, 0, 0);
BLITZ_NAME("JFire", "(port)");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_jvert, 0, 0);
BLITZ_NAME("JVert", "(port)");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_jhoriz, 0, 0);
BLITZ_NAME("JHoriz", "(port)");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_allfire, 0, 0);
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_allfire2, 0, 0);
BLITZ_NAME("AllFire", "([joybits])");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_ZoneTableSize, 0, 0);
BLITZ_NAME("ZoneTableSize", "- returns size of the current zone table");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_NewZoneTable, 0, 0);
BLITZ_NAME("NewZoneTable", "table#,num_zones");

BLITZ_ACOMMAND(BL_BYTE);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_UseZoneTable, 0, 0);
BLITZ_NAME("UseZoneTable", " - select a zone table for use");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_FreeZoneTable, 0, 0);
BLITZ_NAME("FreeZoneTable", "table#");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_zonetablenumber, 0, 0);
BLITZ_NAME("ZoneTableNumber", "- returns the number of the current zone table");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_zonemode, 0, 0);
BLITZ_NAME("ZoneMode", " - returns -1 for 68020 mode or 0 for 68000 mode");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_setzonemode, 0, 0);
BLITZ_NAME("SetZoneMode", "mode");

BLITZ_ACOMMAND(BL_BYTE);
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_fouradaptor, 0, 0);
BLITZ_NAME("JAdaptorStatus", "On/Off - status of four player adaptor reading");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_zoneinfox1, 0, 0);
BLITZ_NAME("GetZoneX1", "(zone) - returns the start x pos of a zone");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_zoneinfoy1, 0, 0);
BLITZ_NAME("GetZoneY1", "(zone) - returns the start y pos of a zone");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_zoneinfox2, 0, 0);
BLITZ_NAME("GetZoneX2", "(zone) - returns the end x pos of a zone");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_zoneinfoy2, 0, 0);
BLITZ_NAME("GetZoneY2", "(zone) - returns the end pos of a zone");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_readjoypad, 0, 0);
BLITZ_NAME("ReadJoyPad", "port#      --B,R,Y,G,FF,RW,PL,0");

BLITZ_NULLSUB_AT(finit, rizonejoylib_libfinit, 0, 0);
BLITZ_NULLSUB_AT(init, _Initmem, 0, 0);

BLITZ_LIBFIN();

/* ------------------------------------------------------------- the data */

/* a zone: a rectangle x1..x2, y1..y2, or a circle (y2 = -1, x2 = the
   radius squared, (x1, y1) the centre); x1 < 0 = not set */
struct zone {
    WORD x1, x2, y1, y2;
};
static_assert(sizeof(struct zone) == 8);

/* a zone table (AllocMem, count * 8 + 4 bytes) */
struct zonetable {
    ULONG count;
    struct zone zones[];
};
static_assert(sizeof(struct zonetable) == 4);

/* endzone, _zonetable, zonetablelist, zones020, is020 in the original's
   order (the entry -1 of the list is _zonetable; the table numbers are
   compared unsigned, #872).  The zone tests (assembler) read it as _zd. */
struct zdata {
    UWORD endzone;                                      /* Dc.w 1, unused */
    struct zonetable *zonetable;                        /* _zonetable */
    struct zonetable *list[16];                         /* zonetablelist */
    UBYTE zones020, is020;
} BL_PACKED;
static struct zdata zd __asm__("_zd") __attribute__((used)) = { 1, 0, { 0 }, 0, 0 };
static_assert(sizeof zd == 2 + 4 + 16 * 4 + 2);
/* the offsets the zone tests use */
#define ZD_ZONETABLE 2
#define ZD_ZONES020 70
static_assert(offsetof(struct zdata, zonetable) == ZD_ZONETABLE);
static_assert(offsetof(struct zdata, zones020) == ZD_ZONES020);

static UBYTE fourplayer __asm__("_fourplayer") __attribute__((used)) = 0xff; /* Dc.b -1 */

/* ASL.w #n,d / ADDQ.w: the low word changed, the upper word kept */
#define ASLW(d, n) (((ULONG)(d) & 0xffff0000UL) | (UWORD)((ULONG)(d) << (n)))
#define INCW(d) (((ULONG)(d) & 0xffff0000UL) | (UWORD)((ULONG)(d) + 1))

/* the list entry of a table number: offset n*4 by ASL.w, added as a long */
static struct zonetable **entry(ULONG n)
{
    return (struct zonetable **)((UBYTE *)zd.list + (LONG)ASLW(n, 2));
}

/* the zone at the byte offset `off` (zone# << 3, computed by the caller as
   the original does) */
static struct zone *zone(struct zonetable *zt, ULONG off)
{
    return (struct zone *)((UBYTE *)(zt + 1) + (LONG)off);    /* zt->zones */
}

/* _free_mem: a table of count*8+4 bytes */
static void free_mem(struct zonetable *table)
{
    FreeMem(table, (table->count << 3) + 4);
}

/* ------------------------------------------------------- init, finit */

static void BLITZ_ROUTINE initmem_c(void);

/**
 * @brief finit: frees every zone table of the list.
 *
 * Then the entries and the current table are cleared: fixed (#871), the
 * original left them set for the next run of a program with the library
 * still loaded (from the editor), whose finit freed them again.
 */
static void BLITZ_ROUTINE libfinit_c(void)
{
    int i;

    for (i = 0; i < 16; i++)
        if (zd.list[i]) {
            free_mem(zd.list[i]);
            zd.list[i] = NULL;                          /* fixed (#871) */
        }
    zd.zonetable = NULL;
}

/* ------------------------------------------------------------ ZoneInit */

/**
 * @brief ZoneInit start_num,end_num: clears the zones start..end of the current table.
 *
 * x1..y2 = -1 (not set).  The numbers are compared unsigned: fixed
 * (#873), the original passed a negative start (CMP.l : BMI).
 * @param zonenum  d0: the first zone
 * @param lastnum  d1: the last zone
 * @return d0: end + 1 (the low word), -1 without a table or for a bad range
 */
static ULONG BLITZ_ROUTINE zoneinit_c(ULONG zonenum BL_REG(d0), ULONG lastnum BL_REG(d1))
{
    struct zonetable *zt = zd.zonetable;
    LONG *z;                            /* a zone as two longs: x1/x2, y1/y2 */
    UWORD end;

    if (!zt)
        return (ULONG)-1;                               /* _nozones */
    /* unsigned: fixed (#873) */
    if (zonenum >= zt->count || lastnum >= zt->count || zonenum > lastnum)
        return (ULONG)-1;
    end = (UWORD)(lastnum + 1);                         /* ADDQ.w #1,d1 */
    z = (LONG *)zone(zt, zonenum << 3);                 /* a long: fixed (#878) */
    do {
        *z++ = -1;
        *z++ = -1;
        zonenum = INCW(zonenum);
    } while ((UWORD)zonenum != end);
    return zonenum;
}

/**
 * @brief ZoneInit: clears all zones of the current table.
 *
 * Without a table the original reads the count from address 0 - not
 * observable, left out.
 * @return d0: as ZoneInit start,end; -1 without a table
 */
static ULONG BLITZ_ROUTINE zoneinit1_c(void)
{
    if (!zd.zonetable)
        return (ULONG)-1;
    return zoneinit_c(0, zd.zonetable->count - 1);
}

/**
 * @brief ZoneInit zone_num: clears one zone of the current table.
 *
 * The number is compared unsigned: fixed (#873), the original checked
 * only the upper bound (CMP.l : BMI), a negative number wrote before the
 * table.
 * @param zonenum  d0: the zone
 * @return d0: the zone's byte offset, -1 without a table or out of range
 */
static ULONG BLITZ_ROUTINE zoneinit2_c(ULONG zonenum BL_REG(d0))
{
    struct zonetable *zt = zd.zonetable;
    ULONG off;                          /* d0: the zone's byte offset */
    LONG *z;                            /* the zone as two longs */

    if (!zt || zonenum >= zt->count)                    /* unsigned: fixed (#873) */
        return (ULONG)-1;
    off = zonenum << 3;                                 /* a long: fixed (#878) */
    z = (LONG *)zone(zt, off);
    z[0] = -1;
    z[1] = -1;
    return off;
}

/**
 * @brief init: the 68020 mode and zone table 0 with 256 zones.
 *
 * is020 and the 68020 mode from AttnFlags (AFB_68020); table 0 (2052
 * bytes, MEMF_PUBLIC) is the current one, all zones cleared; without
 * memory there is no table.  All 16 entries of the list are cleared:
 * fixed (#871), the original cleared only entry 0, so the next run of a
 * program with the library still loaded found the tables of the run
 * before, freed by its finit.  The four player adaptor's status is set
 * to on, the manual's default: fixed (#1132), the original kept the
 * status of the run before (after JAdaptorStatus Off the next run
 * started with the adaptor off).
 */
static void BLITZ_ROUTINE initmem_c(void)
{
    UBYTE f = (SysBase->AttnFlags & AFF_68020) ? 0xff : 0;     /* SF/ST */
    struct zonetable *mem;
    int i;

    zd.is020 = f;
    zd.zones020 = f;
    fourplayer = 0xff;                                  /* on: fixed (#1132) */
    zd.zonetable = NULL;
    for (i = 0; i < 16; i++)
        zd.list[i] = NULL;                              /* fixed (#871) */
    mem = AllocMem(2052, MEMF_PUBLIC);
    if (!mem)
        return;
    zd.zonetable = mem;
    zd.list[0] = mem;
    mem->count = 256;
    zoneinit1_c();
}

/* ------------------------------------------------------------- SetZone */

/* doset: zone d0 = x1, x2, y1, y2 */
static BB_BOOL doset(ULONG n, UWORD x1, UWORD y1, UWORD x2, UWORD y2)
{
    struct zonetable *zt = zd.zonetable;
    struct zone *z;

    if (!zt)
        return BB_FALSE;                            /* no table: fixed (#876) */
    if (n >= zt->count)                                 /* unsigned: fixed (#873) */
        return BB_FALSE;
    z = zone(zt, n << 3);                               /* a long: fixed (#878) */
    z->x1 = x1;
    z->x2 = x2;
    z->y1 = y1;
    z->y2 = y2;
    return BB_TRUE;
}

/**
 * @brief SetZone(num,x1,y1,x2,y2): sets a rectangular zone of the current table.
 *
 * The corners are ordered (EXG) so that x1 < x2 and y1 < y2 (the
 * manual's "x2,y2 should be the bottom left" means the bottom right;
 * either order works, #1137).  Without a
 * table the result is 0: fixed (#876, the original returned -1, "done").
 * num is compared unsigned:
 * fixed (#873), the original wrote a negative num before the table.  A
 * rectangle whose bottom edge (the larger y) is -1 is refused: fixed
 * (#866), y2 = -1 marks a circle, the original stored it and the zone
 * tests took it for a circle.
 * @param n   d0: the zone number
 * @param x1  d1: a corner x
 * @param y1  d2: a corner y
 * @param x2  d3: the other corner x
 * @param y2  d4: the other corner y
 * @return d0: BB_TRUE done, BB_FALSE no table, out of range
 *         or a bottom edge of -1
 */
static BB_BOOL BLITZ_ROUTINE setzone_c(ULONG n BL_REG(d0), UWORD x1 BL_REG(d1),
                                       UWORD y1 BL_REG(d2), UWORD x2 BL_REG(d3),
                                       UWORD y2 BL_REG(d4))
{
    UWORD swap;

    if (!((WORD)x2 > (WORD)x1)) {                       /* CMP.w d1,d3:BGT */
        swap = x1;
        x1 = x2;
        x2 = swap;
    }
    if (!((WORD)y2 > (WORD)y1)) {
        swap = y1;
        y1 = y2;
        y2 = swap;
    }
    if ((WORD)y2 == -1)
        return BB_FALSE;                                /* a circle's mark: fixed (#866) */
    return doset(n, x1, y1, x2, y2);
}

/**
 * @brief SetZone(num,x,y,radius): sets a circular zone of the current table.
 *
 * x1, y1 = the centre, x2 = radius^2 (a word), y2 = -1.  The radius is
 * a word, like the coordinates (the original's MULS.w); one outside 0-255
 * is refused (BB_FALSE, nothing stored): fixed (#867, W7 decision Q1
 * (a)), the original stored the radius squared's low word, so radius 256
 * and more wrapped (256: 0, 300: 24464).  Results otherwise as the
 * rectangle form.
 * @param n  d0: the zone number
 * @param x  d1: the centre x
 * @param y  d2: the centre y
 * @param r  d3: the radius (a word, 0-255)
 * @return d0: BB_TRUE done, BB_FALSE no table, out of range
 *         or a radius outside 0-255
 */
static BB_BOOL BLITZ_ROUTINE setzone2_c(ULONG n BL_REG(d0), UWORD x BL_REG(d1),
                                        UWORD y BL_REG(d2), UWORD r BL_REG(d3))
{
    if (r > 255)
        return BB_FALSE;                                /* fixed (#867) */
    return doset(n, x, y, (UWORD)(r * r), 0xffff);
}

/* ---------------------------------------------------------- zone tests */

/*
 * Zone(x,y), ZoneTest(start_num,x,y), ZoneTest(start_num,end_num,x,y):
 * assembler entries for speed (a game's per-frame test of a point against
 * the zone table, bzone in tests/perf), in the original's form and
 * without a thunk.  They change d1-d7 and a0 (ZoneTest with a range keeps
 * d2 and d3), as the original does, which the register rule allows for a
 * user-level function.
 *
 * Zone(x,y) (d0.w x, d1.w y): the first zone of the current table that
 * contains x,y - ZoneTest(0,count-1,x,y); -1 if none or without a table
 * (the original reads the count from address 0 before it notices, not
 * observable: here the table is tested first).
 *
 * ZoneTest(start_num,x,y) (d0 start, d1.w x, d2.w y): whether the zone
 * start contains x,y - ZoneTest(start,start,x,y).
 *
 * ZoneTest(start_num,end_num,x,y) (d0 start, d1 end, d2.w x, d3.w y): the
 * first zone of start..end that contains x,y, its number in d0 (the
 * counter: the low word counted, the upper word of start kept); -1 if
 * none, without a table or zones, or for a bad range (end beyond the
 * table or before start); start beyond the table is the last zone.
 * Rectangles x1 <= x <= x2, y1 <= y <= y2; zones with x1 < 0 are not
 * set.  Fixed (#881): the start zone is found through the whole number
 * (the original took its low byte, MOVE.b: from zone 256 on it tested
 * the wrong zones under the right numbers), and the range is checked
 * unsigned, so a negative start is beyond the table and a negative end
 * refused (the original compared signed, CMP.l : BMI; with its low byte
 * a negative start stayed inside the table).  A count of 0 gives -1, as
 * in the original.
 *
 * In both modes a zone with y2 = -1 is a circle (fixed #866: the
 * original's 68020 mode took every negative y2), tested by its squared
 * distance against the word x2 as longs (fixed #880: the original's
 * 68020 mode compared them as words, CMP.w).  The 68020 mode (zones020
 * set) tests a rectangle with CMP2.w (x1..x2, y1..y2 as bounds), the
 * 68000 mode with x1 > x, y1 > y (BGT) and x2 < x, y2 < y (BLT; fixed
 * #879, the original took the sign of the word differences, BMI): the
 * same results for every zone SetZone makes (x1 <= x2, y1 <= y2), so the
 * mode only chooses the instructions.  Both square the word
 * differences x - x1, y - y1 (MULS.w), as the original: a point more
 * than 32767 from a circle's centre wraps (BUG(orig) (#1153), see the
 * file's head).
 */
#define S_(x) BL_STR(x)
BLITZ_ASM_BLOCK(zonetests,
"   .globl  __ZoneTest\n"
"__ZoneTest:\n"
"   move.l  d1,d3\n"                        /* y */
"   move.l  d0,d2\n"                        /* x */
"   move.l  _zd+" S_(ZD_ZONETABLE) ",d1\n"
"   beq.s   9f\n"
"   move.l  d1,a0\n"
"   moveq   #0,d0\n"                        /* from zone 0 */
"   move.l  (a0)+,d1\n"
"   subq.l  #1,d1\n"                        /* to the last: the DBF count */
"   bpl.s   2f\n"
"   bra.s   __TestZoneRange\n"              /* count 0 or above $80000000 */
"   .globl  __TestZoneRange2\n"
"__TestZoneRange2:\n"
"   move.l  d2,d3\n"                        /* y */
"   move.l  d1,d2\n"                        /* x */
"   move.l  d0,d1\n"                        /* end = start */
"   .globl  __TestZoneRange\n"
"__TestZoneRange:\n"
"   move.l  _zd+" S_(ZD_ZONETABLE) ",d4\n"
"   beq.s   9f\n"
"   move.l  d4,a0\n"
"   move.l  (a0)+,d7\n"                     /* the count */
"   cmp.l   d7,d0\n"                        /* unsigned (#881) */
"   bcs.s   1f\n"
"   move.l  d7,d0\n"                        /* start beyond the table: the last */
"   subq.l  #1,d0\n"
"1: cmp.l   d7,d1\n"                        /* end beyond the table (or no zones) */
"   bcc.s   9f\n"
"   cmp.l   d0,d1\n"
"   bcs.s   9f\n"
"   sub.w   d0,d1\n"                        /* the DBF count: end - start */
"   move.l  d0,d4\n"
"   lsl.l   #3,d4\n"                        /* the whole number: fixed (#881) */
"   add.l   d4,a0\n"
"2: tst.b   _zd+" S_(ZD_ZONES020) "\n"
"   beq.s   5f\n"
/* the 68020 mode (only on a 68020 or better: CMP2) */
"3: tst.w   (a0)\n"                         /* x1 < 0: not set */
"   bmi.s   4f\n"
"   cmp.w   #-1,6(a0)\n"
"   beq.s   8f\n"                           /* y2 = -1: a circle, fixed (#866) */
"   .long   0x02d02000\n"                   /* CMP2.w (a0),d2: x1 <= x <= x2 */
"   bcs.s   4f\n"
"   .long   0x02e83000\n"                   /* CMP2.w 4(a0),d3: y1 <= y <= y2 */
"   .word   4\n"
"   bcs.s   4f\n"
"   rts\n"
"4: addq.l  #8,a0\n"
"   addq.w  #1,d0\n"
"   dbf     d1,3b\n"
"9: moveq   #-1,d0\n"
"   rts\n"
"8: movem.w (a0),d4-d7\n"                   /* x1, x2, y1, y2 */
"   sub.w   d2,d4\n"
"   muls.w  d4,d4\n"
"   sub.w   d3,d6\n"
"   muls.w  d6,d6\n"
"   add.l   d6,d4\n"                        /* the squared distance */
"   moveq   #0,d7\n"
"   move.w  d5,d7\n"                        /* the radius squared */
"   cmp.l   d4,d7\n"                        /* as longs: fixed (#880) */
"   blt.s   4b\n"
"   rts\n"
/* the 68000 mode */
"5: move.w  (a0)+,d4\n"                     /* x1; < 0: not set */
"   bmi.s   6f\n"
"   movem.w (a0)+,d5-d7\n"                  /* x2, y1, y2 */
"   cmp.w   #-1,d7\n"
"   beq.s   7f\n"                           /* a circle */
"   cmp.w   d4,d2\n"                        /* x1 > x: BGT */
"   blt.s   0f\n"
"   cmp.w   d6,d3\n"                        /* y1 > y */
"   blt.s   0f\n"
"   cmp.w   d2,d5\n"                        /* x2 < x: BLT, fixed (#879) */
"   blt.s   0f\n"
"   cmp.w   d3,d7\n"                        /* y2 < y */
"   blt.s   0f\n"
"   rts\n"
"6: addq.l  #6,a0\n"
"0: addq.w  #1,d0\n"
"   dbf     d1,5b\n"
"   moveq   #-1,d0\n"
"   rts\n"
"7: sub.w   d2,d4\n"
"   muls.w  d4,d4\n"
"   sub.w   d3,d6\n"
"   muls.w  d6,d6\n"
"   add.l   d6,d4\n"                        /* the squared distance */
"   moveq   #0,d7\n"
"   move.w  d5,d7\n"                        /* the radius squared (ANDI.l #$ffff) */
"   cmp.l   d4,d7\n"
"   blt.s   0b\n"
"   rts");
#undef S_

/* --------------------------------------------------------- zone tables */

/**
 * @brief ZoneTable: the address of the current zone table.
 *
 * The table: the zone count (a long), then per zone x1, x2, y1, y2
 * (words, 8 bytes); a circle has the radius squared in x2 and -1 in y2;
 * table 0 is 2052 bytes.  The manual differs ("+0: x1, +2: y1, +4: x2,
 * +6: y2", "+4: radius of zone", "8 words (16 bytes)", "2048 bytes"); the
 * library's layout is the one programs use (#1137).
 * @return d0: the table, 0 if none (fixed, #876: the original returned -1)
 */
static ULONG BLITZ_ROUTINE zonetable_c(void)
{
    return (ULONG)zd.zonetable;                         /* 0 if none: fixed (#876) */
}

/**
 * @brief ZoneTableSize: the number of zones of the current table.
 * @return d0: the count, 0 without a table
 */
static ULONG BLITZ_ROUTINE zonetablesize_c(void)
{
    return zd.zonetable ? zd.zonetable->count : 0;
}

/* clears every zone of the table zt (x1..y2 = -1, not set) */
static void clearzones(struct zonetable *zt)
{
    LONG *z = (LONG *)(zt + 1);
    ULONG n;

    for (n = zt->count; n; n--) {
        *z++ = -1;
        *z++ = -1;
    }
}

/**
 * @brief NewZoneTable table#,num_zones: allocates zone table n.
 *
 * n 1..15, num_zones 1..65535 (1: fixed, #1136, the original refused a
 * table of one zone, which the manual allows; the manual's 65536 is
 * refused, the zone loops count in words, #1137); an old table of that
 * number is freed first.  All zones of the new table are cleared and the
 * current table stays as it is; a replaced current table stays current under its new
 * block: fixed (#875), the original ran ZoneInit on the current table
 * and left AllocMem's garbage in the new one.  If the AllocMem fails
 * after the free, the table no longer exists (its entry cleared, 0
 * returned) and, if it was the current one, table 0 becomes current:
 * fixed (#874, D-018), the original left the freed block in the entry
 * and in _zonetable.
 * Fixed (#872): n is compared unsigned, a negative n is refused (the
 * original passed it: entry -1 is _zonetable).
 * @param n    d0: the table number
 * @param num  d1: the number of zones
 * @return d0: BB_TRUE done, BB_FALSE bad arguments or no memory
 */
static BB_BOOL BLITZ_ROUTINE newzonetable_c(ULONG n BL_REG(d0), ULONG num BL_REG(d1))
{
    struct zonetable **e, *old, *mem;

    /* n unsigned: fixed (#872) */
    if (!n || n >= 16 || !num || num >= 65536)        /* 1 zone: fixed (#1136) */
        return BB_FALSE;                                /* _return0 */
    e = entry(n);
    old = *e;
    if (old) {
        free_mem(old);
        *e = NULL;                                      /* fixed (#874) */
    }
    mem = AllocMem((num << 3) + 4, MEMF_PUBLIC);
    if (!mem) {
        if (old && zd.zonetable == old)
            zd.zonetable = zd.list[0];                  /* fixed (#874) */
        return BB_FALSE;
    }
    *e = mem;
    mem->count = num;
    clearzones(mem);                                    /* the new table: fixed (#875) */
    if (old && zd.zonetable == old)
        zd.zonetable = mem;                             /* stays current: fixed (#875) */
    return BB_TRUE;
}

/**
 * @brief UseZoneTable table#: makes table n the current one.
 *
 * Fixed (#872): n is compared unsigned, a negative n is refused (the
 * original passed it and selected entry -1, _zonetable itself).
 * @param n  d0: the table number (< 16)
 * @return d0: BB_TRUE done, BB_FALSE n too large or no such table
 */
static BB_BOOL BLITZ_ROUTINE usezonetable_c(ULONG n BL_REG(d0))
{
    struct zonetable **e;

    if (n >= 16)                                        /* unsigned: fixed (#872) */
        return BB_FALSE;
    e = entry(n);
    if (!*e)
        return BB_FALSE;
    zd.zonetable = *e;
    return BB_TRUE;
}

/**
 * @brief FreeZoneTable table#: frees zone table n (1..15).
 *
 * The entry is cleared: fixed (#868), the original left the freed block
 * there.  Table 0 always becomes the current one, as the manual
 * documents ("change the currently used zonetable to table number 0";
 * no defect, #869).  Fixed (#872): n is compared unsigned, a negative n
 * is refused (the original freed the current table).
 * @param n  d0: the table number
 * @return d0: BB_TRUE done, BB_FALSE bad number or no such table
 */
static BB_BOOL BLITZ_ROUTINE freezonetable_c(ULONG n BL_REG(d0))
{
    struct zonetable **e;

    if (!n || n >= 16)                                  /* unsigned: fixed (#872) */
        return BB_FALSE;
    e = entry(n);
    if (!*e)
        return BB_FALSE;
    free_mem(*e);
    *e = NULL;                                          /* fixed (#868) */
    zd.zonetable = zd.list[0];
    return BB_TRUE;
}

/**
 * @brief ZoneTableNumber: the number of the current zone table.
 * @return d0: its index in the list, -1 without a table (or not listed)
 */
static ULONG BLITZ_ROUTINE zonetablenumber_c(void)
{
    int i;

    if (!zd.zonetable)
        return (ULONG)-1;
    for (i = 0; i < 16; i++)
        if (zd.list[i] == zd.zonetable)
            return i;
    return (ULONG)-1;
}

/**
 * @brief ZoneMode: -1 for the 68020 mode, 0 for the 68000 mode.
 *
 * MOVE.b zones020,d0: the thunk replaces the low byte of d0 only.
 * @return d0.b: the mode byte ($FF or 0, or what SetZoneMode stored)
 */
static ULONG BLITZ_ROUTINE zonemode_c(void)
{
    return zd.zones020;
}

/**
 * @brief SetZoneMode mode: sets the zone test mode, only on a 68020 or better.
 *
 * Both modes give the same results for every zone SetZone makes (#866,
 * #879, #880 fixed); the mode only chooses the instructions of Zone and
 * ZoneTest (CMP2 in the 68020 mode).
 * @param mode  d0.b: the mode byte (non-zero: 68020 mode)
 */
static void BLITZ_ROUTINE setzonemode_c(ULONG mode BL_REG(d0))
{
    if (zd.is020)
        zd.zones020 = (UBYTE)mode;
}

/* GetZoneX1/X2/Y1/Y2(zone) (d0.w): field off of the zone (its byte offset
   in struct zone); the low word of d0 replaced (MOVE.w), -1 without a
   table or for a zone at or beyond the count.  Fixed (#870): the zone
   (the word, unsigned) is checked against the count and indexed as a
   long; the original compared the count with the field's offset (CMP.l
   d1,d2 : BGT), so it checked no zone and returned -1 for some fields
   of a table of up to 6 zones, indexed with a word (ASL.w, 0(a0,d0.w))
   and read the table at address 0 without one. */
static ULONG zoneinfo(ULONG zonenum, UWORD off)
{
    const struct zonetable *zt = zd.zonetable;
    ULONG n = (UWORD)zonenum;

    if (!zt || n >= zt->count)
        return (ULONG)-1;
    return (zonenum & 0xffff0000UL)
        | *(const UWORD *)((const UBYTE *)(zt + 1) + (n << 3) + off);
}

/* GetZoneX1(zone), GetZoneX2(zone), GetZoneY1(zone), GetZoneY2(zone):
   d0.w = the zone, d0 = the field (the low word replaced), -1 without a
   table or for a zone the table does not have (fixed, #870) */
#define ZONEINFO(f, member)                                                  \
    static ULONG BLITZ_ROUTINE f(ULONG zonenum BL_REG(d0))                   \
    {                                                                        \
        return zoneinfo(zonenum, offsetof(struct zone, member));             \
    }
/** @brief GetZoneX1(zone): the start x of a zone (see ZONEINFO). */
ZONEINFO(zoneinfox1_c, x1)
/** @brief GetZoneX2(zone): the end x (circle: radius^2) of a zone. */
ZONEINFO(zoneinfox2_c, x2)
/** @brief GetZoneY1(zone): the start y of a zone. */
ZONEINFO(zoneinfoy1_c, y1)
/** @brief GetZoneY2(zone): the end y of a zone (circle: -1). */
ZONEINFO(zoneinfoy2_c, y2)

/* ----------------------------------------------------------- joysticks */

#define CIAA_PRA   (*(volatile UBYTE *)0xbfe001)    /* /FIR1 bit 7, /FIR0 bit 6 */
#define CIAA_DDRA  (*(volatile UBYTE *)0xbfe201)
#define POTGO      (*(volatile UWORD *)0xdff034)
#define POTINP     (*(volatile UWORD *)0xdff016)

/*
 * JFire, JVert, JHoriz, AllFire: assembler entries for speed (a game reads
 * the joystick every frame, bzone in tests/perf), in the original's form
 * and without a thunk.  They change d0 and d1, as the original does (which
 * also changes d2 in JVert), which the register rule allows for a
 * user-level function.  The port number is counted down with SUBQ.b
 * instead of compared with CMPI.b; JHoriz(1) "right" adds the 1 back, so
 * it returns d0 unchanged like the original.
 *
 * JFire(port) (d0.b): ports 1, 2: CIAA PRA /FIR1 resp. /FIR0 ($bfe001
 * bit 7 / 6) = 1, the second button through POTGO/POTINP ($dff034,
 * $dff016 bit 6 / 2) + 2; ports 3, 4: the four player adaptor, CIAB PRA
 * ($bfd000) SEL bit 2 / BUSY bit 0 = 1, 0 if the adaptor is switched off
 * (JAdaptorStatus); other ports 0.
 *
 * JVert(port), JHoriz(port) (d0.b): ports 1, 2 from JOY1DAT resp. JOY0DAT
 * ($dff00c / $dff00a): JVert -1 up, 1 down (bit 8 resp. bit 0 of
 * d ^ d >> 1), JHoriz -1 left (bit 9), 1 right (bit 1, tested first);
 * ports 3, 4 from CIAA PRB ($bfe101): the first bit clear -1, else the
 * second clear 1 (JVert bits 0/1 resp. 4/5, JHoriz 2/3 resp. 6/7), 0 if
 * the adaptor is switched off; 0 for none or another port.
 *
 * AllFire([joybits]) (d0.b, without: %1111): bit n-1 asks for port n
 * (3 and 4 only with the adaptor switched on); a bit per pressed fire
 * button.  AllFire without joybits reads the four ports in the same order
 * without testing bits (the original went through AllFire(%1111));
 * AllFire(joybits) shifts the bits out with LSR.b instead of testing them
 * with BTST.
 */
BLITZ_ASM_BLOCK(joysticks,
"   .globl  __jfire\n"
"__jfire:\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljf1\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljf2\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljf3\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljf4\n"
".Ljf0:\n"
"   moveq   #0,d0\n"
"   rts\n"
".Ljf1:\n"
"   moveq   #0,d0\n"
"   btst    #7,0xbfe001\n"                  /* /FIR1 */
"   bne.s   1f\n"
"   moveq   #1,d0\n"
"1: move.w  #0x4f00,0xdff034\n"             /* POTGO */
"   btst    #6,0xdff016\n"                  /* POTINP */
"   bne.s   2f\n"
"   addq.w  #2,d0\n"
"2: rts\n"
".Ljf2:\n"
"   moveq   #0,d0\n"
"   btst    #6,0xbfe001\n"                  /* /FIR0 */
"   bne.s   1f\n"
"   moveq   #1,d0\n"
"1: move.w  #0xf400,0xdff034\n"
"   btst    #2,0xdff016\n"
"   bne.s   2f\n"
"   addq.w  #2,d0\n"
"2: rts\n"
".Ljf3:\n"
"   tst.b   _fourplayer\n"
"   beq.s   .Ljf0\n"
"   moveq   #0,d0\n"
"   btst    #2,0xbfd000\n"                  /* SEL */
"   bne.s   1f\n"
"   moveq   #1,d0\n"
"1: rts\n"
".Ljf4:\n"
"   tst.b   _fourplayer\n"
"   beq.s   .Ljf0\n"
"   moveq   #0,d0\n"
"   btst    #0,0xbfd000\n"                  /* BUSY */
"   bne.s   1f\n"
"   moveq   #1,d0\n"
"1: rts\n"

"   .globl  __jvert\n"
"__jvert:\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljv1\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljv2\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljv3\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljv4\n"
".Ljv0:\n"
"   moveq   #0,d0\n"
"   rts\n"
".Ljv1:\n"
"   move.w  0xdff00c,d1\n"                  /* JOY1DAT */
".Ljvd:\n"
"   move.w  d1,d0\n"
"   lsr.w   #1,d0\n"
"   eor.w   d0,d1\n"
"   btst    #8,d1\n"
"   bne.s   .Ljhl\n"                        /* up: -1 */
"   moveq   #1,d0\n"
"   and.w   d1,d0\n"                        /* down: 1, else 0 */
"   rts\n"
".Ljv2:\n"
"   move.w  0xdff00a,d1\n"                  /* JOY0DAT */
"   bra.s   .Ljvd\n"
".Ljv3:\n"
"   tst.b   _fourplayer\n"
"   beq.s   .Ljv0\n"
"   move.b  0xbfe101,d1\n"                  /* CIAA PRB */
"   moveq   #-1,d0\n"
"   btst    #0,d1\n"
"   beq.s   1f\n"
"   moveq   #0,d0\n"
"   btst    #1,d1\n"
"   bne.s   1f\n"
"   moveq   #1,d0\n"
"1: rts\n"
".Ljv4:\n"
"   tst.b   _fourplayer\n"
"   beq.s   .Ljv0\n"
"   move.b  0xbfe101,d1\n"
"   moveq   #-1,d0\n"
"   btst    #4,d1\n"
"   beq.s   1f\n"
"   moveq   #0,d0\n"
"   btst    #5,d1\n"
"   bne.s   1f\n"
"   moveq   #1,d0\n"
"1: rts\n"

"   .globl  __jhoriz\n"
"__jhoriz:\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljh1\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljh2\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljh3\n"
"   subq.b  #1,d0\n"
"   beq.s   .Ljh4\n"
".Ljh0:\n"
"   moveq   #0,d0\n"
"   rts\n"
".Ljh1:\n"
"   move.w  0xdff00c,d1\n"                  /* JOY1DAT */
"   btst    #1,d1\n"
"   bne.s   .Ljhr1\n"
".Ljhd:\n"
"   btst    #9,d1\n"
"   beq.s   .Ljh0\n"
".Ljhl:\n"
"   moveq   #-1,d0\n"                       /* left (JVert: up) */
"   rts\n"
".Ljhr1:\n"
"   addq.b  #1,d0\n"                        /* right: d0 as it came, 1 */
"   rts\n"
".Ljh2:\n"
"   move.w  0xdff00a,d1\n"                  /* JOY0DAT */
"   btst    #1,d1\n"
"   beq.s   .Ljhd\n"
"   moveq   #1,d0\n"
"   rts\n"
".Ljh3:\n"
"   tst.b   _fourplayer\n"
"   beq.s   .Ljh0\n"
"   move.b  0xbfe101,d1\n"                  /* CIAA PRB */
"   moveq   #-1,d0\n"
"   btst    #2,d1\n"
"   beq.s   1f\n"
"   moveq   #0,d0\n"
"   btst    #3,d1\n"
"   bne.s   1f\n"
"   moveq   #1,d0\n"
"1: rts\n"
".Ljh4:\n"
"   tst.b   _fourplayer\n"
"   beq.s   .Ljh0\n"
"   move.b  0xbfe101,d1\n"
"   moveq   #-1,d0\n"
"   btst    #6,d1\n"
"   beq.s   1f\n"
"   moveq   #0,d0\n"
"   btst    #7,d1\n"
"   bne.s   1f\n"
"   moveq   #1,d0\n"
"1: rts\n"

"   .globl  __allfire\n"
"__allfire:\n"                              /* all four ports: no bit tests */
"   moveq   #0,d0\n"
"   btst    #7,0xbfe001\n"                  /* port 1: /FIR1 */
"   bne.s   1f\n"
"   addq.b  #1,d0\n"
"1: btst    #6,0xbfe001\n"                  /* port 2: /FIR0 */
"   bne.s   2f\n"
"   addq.b  #2,d0\n"
"2: tst.b   _fourplayer\n"
"   beq.s   4f\n"
"   btst    #2,0xbfd000\n"                  /* port 3: SEL */
"   bne.s   3f\n"
"   addq.b  #4,d0\n"
"3: btst    #0,0xbfd000\n"                  /* port 4: BUSY */
"   bne.s   4f\n"
"   addq.b  #8,d0\n"
"4: rts\n"
"   .globl  __allfire2\n"
"__allfire2:\n"
"   move.b  d0,d1\n"
"   tst.b   _fourplayer\n"
"   bne.s   1f\n"
"   andi.b  #3,d1\n"
"1: moveq   #0,d0\n"
"   lsr.b   #1,d1\n"
"   bcc.s   2f\n"
"   btst    #7,0xbfe001\n"                  /* port 1: /FIR1 */
"   bne.s   2f\n"
"   addq.b  #1,d0\n"
"2: lsr.b   #1,d1\n"
"   bcc.s   3f\n"
"   btst    #6,0xbfe001\n"                  /* port 2: /FIR0 */
"   bne.s   3f\n"
"   addq.b  #2,d0\n"
"3: lsr.b   #1,d1\n"
"   bcc.s   4f\n"
"   btst    #2,0xbfd000\n"                  /* port 3: SEL */
"   bne.s   4f\n"
"   addq.b  #4,d0\n"
"4: lsr.b   #1,d1\n"
"   bcc.s   5f\n"
"   btst    #0,0xbfd000\n"                  /* port 4: BUSY */
"   bne.s   5f\n"
"   addq.b  #8,d0\n"
"5: rts\n"
);

/**
 * @brief JAdaptorStatus On/Off: switches the reading of the four player adaptor.
 *
 * On by default ($FF); with 0, ports 3 and 4 read as nothing.
 * @param status  d0.b: the new status
 * @return d0: the old status in the low byte, d0's upper bytes kept
 */
static ULONG BLITZ_ROUTINE fouradaptor_c(ULONG status BL_REG(d0))
{
    UBYTE old = fourplayer;

    fourplayer = (UBYTE)status;
    return (status & 0xffffff00UL) | old;
}

/* ReadJoyPad(port) (d0.w): the 8 bits of a CD32 pad, clocked through the
   fire line (`fire` in CIAA PRA/DDRA), the data from POTINP bit `data`;
   5 (later 8) CIA reads as the delay */
static ULONG readpad(UBYTE fire, UWORD go, UWORD data)
{
    ULONG r = 0;
    WORD i = 7;
    UWORD pot;

    CIAA_DDRA |= fire;                                  /* BSET #7,$bfe201 */
    CIAA_PRA &= (UBYTE)~fire;
    POTGO = go;
    goto first;
    do {
        (void)CIAA_PRA;
        (void)CIAA_PRA;
        (void)CIAA_PRA;
first:
        (void)CIAA_PRA;
        (void)CIAA_PRA;
        (void)CIAA_PRA;
        (void)CIAA_PRA;
        (void)CIAA_PRA;
        pot = POTINP;
        CIAA_PRA |= fire;
        CIAA_PRA &= (UBYTE)~fire;
        if (!(pot & data))
            r |= 1UL << i;                              /* BSET d1,d0 */
    } while (--i >= 0);                                 /* DBF */
    CIAA_DDRA &= (UBYTE)~fire;
    POTGO = 0xffff;
    return r;
}

/**
 * @brief ReadJoyPad(port#): the buttons of a CD32 pad.
 *
 * Clocks the pad's shift register through the fire line (see readpad).
 * Every port number but 2 reads the joystick port: documented, no
 * defect (#877; the manual names 1 for the joystick port and 2 for the
 * mouse port, and its example reads the joystick port with
 * ReadJoyPad(0)).
 * @param port  d0.w: the port (2 = the mouse port, any other number the
 *              joystick port)
 * @return d0: bits 7..0 = B, R, Y, G, FF, RW, PL, 0 (as the help text)
 */
static ULONG BLITZ_ROUTINE readjoypad_c(UWORD port BL_REG(d0))
{
    if (port == 2)
        return readpad(0x40, 0xf600, 0x0400);           /* readmouseport */
    return readpad(0x80, 0x6f00, 0x4000);
}

/* Registers: the original changes d0 and, depending on the routine,
   d1-d7, a0, a1, a6; the thunks keep d1/a0/a1, the C code d2-d7/a2-a6
   (Zone, ZoneTest and the joystick reads are assembler entries, above).
   ZoneMode replaces only the low byte of d0 (MOVE.b). */
BLITZ_THUNK(rizonejoylib_libfinit, libfinit_c, "d0-d1/a0-a1");
BLITZ_THUNK(_Initmem, initmem_c, "d1/a0-a1");
BLITZ_THUNK(_ZoneInit1, zoneinit1_c, "d1/a0-a1");
BLITZ_THUNK(_ZoneInit2, zoneinit2_c, "d1/a0-a1");
BLITZ_THUNK(_ZoneInit, zoneinit_c, "d1/a0-a1");
BLITZ_THUNK(_SetZone2, setzone2_c, "d1/a0-a1");
BLITZ_THUNK(_SetZone, setzone_c, "d1/a0-a1");
BLITZ_THUNK(_ZoneTable, zonetable_c, "d1/a0-a1");
BLITZ_THUNK(_ZoneTableSize, zonetablesize_c, "d1/a0-a1");
BLITZ_THUNK(_NewZoneTable, newzonetable_c, "d1/a0-a1");
BLITZ_THUNK(_UseZoneTable, usezonetable_c, "d1/a0-a1");
BLITZ_THUNK(_FreeZoneTable, freezonetable_c, "d1/a0-a1");
BLITZ_THUNK(_zonetablenumber, zonetablenumber_c, "d1/a0-a1");
BLITZ_THUNK_POST(_zonemode, zonemode_c, "d0-d1/a0-a1", "move.b d0,3(sp)");
BLITZ_THUNK(_setzonemode, setzonemode_c, "d0-d1/a0-a1");
BLITZ_THUNK(_zoneinfox1, zoneinfox1_c, "d1/a0-a1");
BLITZ_THUNK(_zoneinfox2, zoneinfox2_c, "d1/a0-a1");
BLITZ_THUNK(_zoneinfoy1, zoneinfoy1_c, "d1/a0-a1");
BLITZ_THUNK(_zoneinfoy2, zoneinfoy2_c, "d1/a0-a1");
BLITZ_THUNK(_fouradaptor, fouradaptor_c, "d1/a0-a1");
BLITZ_THUNK(_readjoypad, readjoypad_c, "d1/a0-a1");
