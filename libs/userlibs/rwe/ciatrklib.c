/*
 * ciatrklib - RWE userlib 56 (#ciatrklib): the CIA Protracker library
 * V1.02b (Crossbones/Binary Assault 1995, from Neil O'Rourke's tracker
 * library) - LoadTrackerModule, StartTracker, StopTracker, DecodeModule,
 * GetTrackerSize, GetTrackerLocation, FreeTrackerModule, GetTrackerEvent,
 * CheckTrackerEvent, WaitTrackerEvent, CheckTrackerID, ModuleToChip,
 * GetModuleName$, ModulePositionJump, GetModulePosition, PauseModule,
 * ChangeTrackerVBlank, PlayTracker, TrackerVolume, ChangeTrackerMask,
 * ModulePatterns.
 *
 * C translation of rwelibsrc/ptlib/CIATrackerLib1.bb; reference the
 * reference build of the source by blitz2 2.10 (refbuild).  The play
 * routine is the Protracker 2.3A CIA play routine (Peter "Crayon" Hanning,
 * Mushroom Studios, released as Public Domain; archive/README.md) with the
 * library's changes: the busy-wait fix of Delirium Softdesign
 * (mt_PlaySamples), a master volume (TrackerVolume), a channel mask
 * (ChangeTrackerMask: a masked channel writes its registers into
 * fake_channel) and effect 8 as the "tracker event".  Notes:
 * docs/rwelibs/port/ciatrklib.md.
 *
 * Modules: a table of 10 slots {address, length, flag} (flag 0 = given by
 * DecodeModule, 1 = loaded, 2 = copied to chip memory), slots 0-8 allowed
 * by the error checks.  The library's init installs the CIA interrupt
 * (mt_music every 1/50 s, tempo commands reprogram the timer); after
 * ChangeTrackerVBlank the program calls PlayTracker itself.
 *
 * Data: the three blocks of the original - the library's variables
 * (pause_status ... modtable), the CIA part (RealTempo ... musintname)
 * and the play routine's (mt_FunkTable ... nor_LstEvt) - are structs with
 * the original's layout: the original's play routine read behind
 * mt_PeriodTable into mt_chan1temp and behind mt_SampleStarts (fixed
 * below), and the test finds the blocks in both builds.
 *
 * Everything is C; the entries are thunks, the hardware registers
 * volatile accesses of the original's width.
 *
 * Kept on purpose (not fixed, decision):
 *   - BUG(orig) (#440): LoadTrackerModule: the chip memory is not checked (not a bug in practice: a failing globalloc never returns, memlib ends the program with "Out of Memory!").
 *   - BUG(orig) (#441): LoadTrackerModule: the runtime errors after Lock (no FileInfoBlock, Examine
 *     failing) leave the lock allocated.
 *   - BUG(orig) (#433): DecodeModule: when the chip memory for its copy is missing the slot keeps the old address with flag 2 and
 *     the new length (not a bug in practice: a failing globalloc never returns, memlib ends the program with "Out of Memory!").  The size is computed with mt_init's scan
 *     (below).
 * Not defects: GetTrackerEvent changes only the low byte of d0 (it is
 * declared #byte).  By design (#446): ModuleToChip does nothing and
 * returns its argument; the documentation of the library says so (the
 * copy is part of DecodeModule since 1.02a, the command only still
 * tokenises for old programs).
 *
 * Fixed in the play routine (intended deviations):
 *   - mt_LowMask starts as $FF, so the first 1xx/2xx slides by its whole
 *     parameter; the original started it as 0, and the first 1xx/2xx
 *     before any E1x/E2x did not slide (#478).
 *   - The tremolo's ramp-down waveform takes its half from the sign of
 *     the tremolo position; the original tested the VIBRATO position
 *     (#482).
 *   - mt_SetPeriod: a note period below the table (1-112) takes the last
 *     entry of the finetune's row; the original compared 37 entries and
 *     took entry 37, the second of the next row (for finetune -1 the
 *     effect word of voice 1) (#481).
 *   - 9xx with a note applies the sample offset once to n_start/n_length;
 *     the original's mt_SetRegs called mt_CheckMoreEfx and then
 *     mt_SetPeriod, which ran it again: Paula got the offset once, the
 *     voice (retrig, note delay, a following note without a sample
 *     number) twice (#473).
 *   - mt_SampleOffset compares the offset with n_length unsigned: 9xx on
 *     a sample of $8000 words (64 KB) or more moves the start; the
 *     original compared signed (CMP.w, BGE) and set the length to 1
 *     (#472).
 *   - The loop start of a sample is start + repeat * 2 doubled as a long;
 *     the original doubled the repeat as a word (ASL.w), so loops from
 *     32768 words (64 KB) on started 64 KB too early (#479).
 *   - The arpeggio compares the 36 entries of the finetune's row and
 *     plays at most the row's last entry; the original compared 37 and
 *     read up to 15 words behind the row: the next finetune's row (a low
 *     note), for finetune -1 mt_chan1temp (#474).
 *   - F00 stops the module (as in every Protracker), and the voices
 *     behind an F00 on voice 1-3 read their notes from the pattern; the
 *     original's mt_end loaded a0, the pattern pointer of mt_GetNewNote,
 *     with $DFF000, and they read the custom chip registers ($DFF000 +
 *     the pattern offset) (#475).
 *   - mt_init's scan of the song positions (also _modtochip's, the size
 *     of DecodeModule's copy) reads all 128 positions with one DBRA per
 *     byte and compares unsigned; the original read positions 0-126
 *     (SUBQ for a new maximum, DBRA otherwise; a new maximum at 126 read
 *     ~64 KB more), and patterns >= $80 never counted (BGT) (#477).
 *   - mt_init sets the sample number of every note above 31 to 0 in the
 *     patterns (the module is changed in memory); the original's
 *     mt_PlayVoice took the start of such a sample from behind
 *     mt_SampleStarts (32: 0, 33: mt_SongDataPtr, ...) and its header
 *     from the position table and the patterns (#480).
 *   - mt_init masks the finetune byte of the 31 sample headers to 0-15
 *     (the module is changed in memory); the original took it unmasked,
 *     and every period lookup (n_finetune * 72) of a byte above 15 read
 *     behind the period table - into its own code (#476).
 *
 * Fixed (intended deviation, #449): ResetCIAInt leaves the audio filter
 * (bit 1 of CIA-A PRA) as it is; the original toggled it (BCHG
 * #1,$bfe001, a debug leftover) at every removal of the CIA interrupt.
 * Fixed (intended deviation, #451): StartTracker of an empty slot returns
 * False (0); the original set d0 to 0 and then restored the registers
 * with MOVEM, which put the argument, the slot number, back into d0.
 * Fixed (intended deviation, #437): GetModuleName$ of an empty slot is
 * the empty string; the original left through 'namefalse with d0 = the
 * slot's table offset (slot*10) and wrote nothing, not even the 0.
 * Fixed (intended deviation, #430): CheckTrackerID of "not a module" and
 * of an empty slot is False (0); the original returned the long at
 * ADDRESS 0 (MOVE.l 0,d0).
 * Fixed (intended deviation, #431): CheckTrackerEvent without a new event
 * is False (0); the original loaded the last event's value into the low
 * byte of d0 and left the rest of d0 as it was.
 * Fixed (intended deviation, #442): LoadTrackerModule's length is the
 * file size + 3; the original added the 3 as a byte (ADD.b), so a size
 * with a low byte of $FD-$FF lost the carry and the module was loaded
 * 253 bytes short.
 * Fixed (intended deviation, #444): after a Read error LoadTrackerModule
 * unlocks no lock a file handle owns; the original opened the file with
 * OpenFromLock (the handle takes the lock over, Close frees it) and
 * unlocked that lock a second time.
 * Fixed (intended deviation, #1146): LoadTrackerModule opens the file by
 * its name (Open, MODE_OLDFILE) while it holds the lock, and unlocks the
 * lock after Close: one path on every Kickstart.  The original called
 * OpenFromLock, a dos.library V36 function: on Kickstart 1.x a crash.  A
 * failed open (a directory: locked and examined, not opened) frees the
 * slot, unlocks the lock and returns IoErr(); the original passed the
 * handle to Read untested (on the a1200 its OpenFromLock of a directory
 * in RAM: gives the same results: regression test
 * ciatrklib-load-open-fails).
 * Fixed (intended deviation, #443): LoadTrackerModule is declared with
 * !libs {#doslib,#la6}, so the compiler loads DOSBase into a6; the
 * original's !libs was commented out and the dos calls went through
 * whatever a6 held at the call.
 * Fixed (intended deviation, #453): WaitTrackerEvent is declared with
 * !libs {#graphicslib,#la6}, so the compiler loads GfxBase into a6; the
 * original's !libs was commented out and WaitTOF went through whatever
 * a6 held at the call.
 * Fixed (intended deviation, #432): DecodeModule compares the module's
 * address with $200000 unsigned; the original's BLT took every address
 * from $80000000 up for chip memory and did not copy such a module.
 * Fixed (intended deviation, #434): DecodeModule's copy to chip memory
 * has the size + 3; the original added the 3 as a word (ADD #3,d0), so a
 * size with a low word of $FFFD-$FFFF was copied 64 KB short.
 * Fixed (intended deviation, #445): ModulePatterns returns the number of
 * patterns (the highest pattern number of the song positions + 1, as the
 * documentation says); the original returned the song length (byte 950).
 * Fixed (intended deviation, #447): ModulePositionJump n continues at
 * song position n; the original stored n, which the next tick's
 * mt_NextPosition incremented, so the song went on at n + 1.
 * Fixed (intended deviation, #452): TrackerVolume 0 and 64 change the
 * volumes of the notes that play, as every other volume does; the
 * original called Change_Volume_Levels only for 0 < volume < 64.
 * Fixed (intended deviation, #448): ResetCIAInt removes the interrupt
 * with the bit of its timer (1 for timer B, 0 for timer A); the original
 * overwrote the MOVEQ #1 for timer B with a MOVEQ #0 and always removed
 * the vector of bit 0.
 * Fixed (intended deviation, #450): SetCIAInt passes the ICR bit 0
 * (timer A of ciaa) or 1 (timer B of ciab) to AddICRVector; the original
 * loaded the long at the ADDRESS 1 or 2 (MOVE.l %00000001,D0 without
 * `#`): an address error on a 68000, an invalid bit with ExecBase above
 * 16 MB (in Amiberry the interrupt never played).
 * Fixed (intended deviation, #436): FreeTrackerModule of the module that
 * plays is a runtime error ("Tracker: Stop the module before freeing
 * it.", the error check _freecheck); the original freed it and the play
 * routine went on reading the freed memory, also with runtime error
 * checking.  Without the debugger it is still freed (a programming
 * error, as the documentation of LoadTrackerModule says).
 * Fixed (intended deviation, #439): E8x (Karplus-Strong) on a voice
 * without a loop (loop length 0) does nothing; the original's DBRA
 * counter was $FFFE, it rewrote 64 KB from the loop start (address 0 on
 * a voice that played no sample yet).
 * Fixed (intended deviation, #435): the tracker event (effect 8xx) is
 * seen on the row's own tick too (mt_CheckMoreEfx); the original saw it
 * only in mt_CheckEfx, on the ticks between the rows: never at speed 1
 * (WaitTrackerEvent waited forever), one tick late at other speeds.
 * Fixed (intended deviation, #438): mt_init clears the first long of
 * every sample that lies inside the module, as Protracker does (a
 * sample without a loop then repeats two zero bytes); the original
 * compared the module's LENGTH with the sample addresses (CMP.l a2,a4)
 * and practically never cleared them (every such sample ended in a loop
 * of its first two bytes, a buzz or a DC level).
 * Fixed (intended deviation, #1076): PauseModule pauses only a module
 * that plays (mt_Enable) and continues only the module it paused;
 * StartTracker, StopTracker, ChangeTrackerVBlank and freeing the paused
 * module's slot (FreeTrackerModule, and LoadTrackerModule or
 * DecodeModule into that slot) end the pause.  The original toggled its
 * own state whatever happened in between: after a pause, the next call
 * did not pause a module started again, and played a stopped module or
 * the module of a freed slot (the freed memory) again; two calls after a
 * StopTracker played the stopped module again.  Accepted with the fix:
 * StopTracker followed by two PauseModule no longer continues the
 * module, and a module that stopped itself (F00) cannot be continued
 * that way.
 * Fixed (intended deviation, #1165): init clears the play type that
 * ChangeTrackerVBlank sets; the original kept it in the library's data,
 * so after a run that called ChangeTrackerVBlank the next run of the
 * program from the editor installed no CIA interrupt (in init nor in
 * StartTracker) and a program that never calls PlayTracker stayed
 * silent.
 *
 * DIFF: none in the results.  The C build keeps a3 in FreeTrackerModule
 * (the original's LEA modtable,a3 changes the string pointer).
 */
#include "blitzlib.h"
#include "blitzexec.h"
#include <exec/interrupts.h>
#include <hardware/custom.h>
#include <hardware/cia.h>
#include <graphics/gfxbase.h>
#include <dos/dos.h>
#define __NOLIBBASE__
#define DOS_BASE_NAME dos
#include <proto/dos.h>
#undef __NOLIBBASE__

/* entry points (thunks, below) */
void _loadtrkmodule(void), _StartTrkModule(void), _StopTracker(void);
void _decodemod(void), _gettrklen(void), _gettrkloc(void);
void _freetrackermodule(void), _gettrackerevent(void);
void _checktrackerevent(void), _waittrackerevent(void), _checkid(void);
void _modtochip2(void), _getmodulename(void), _modulepositionjump(void);
void _getmoduleposition(void), _pausemodule(void), _change_playtype(void);
void _Play_Tracker(void), _Volume_Control(void), _ChangeTrackerMask(void);
void _maxpatterns(void), _inittrackerlib(void), _finittrackerlib(void);
void ciatrklib_mt_music(void), _loadcheck(void), _checkused(void);
void _decodecheck(void), _freecheck(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !libheader {#ciatrklib,init,0,finit,_runerrors} */
BLITZ_LIBHEADER(LIB_ciatrklib, init, BL_NORET, finit, BLITZ_ERROR_AREA);

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_STRING);
BLITZ_LIBS(LIB_doslib, BL_LA6);         /* Fixed (#443): the original's !libs is empty */
BLITZ_SUBS(_loadtrkmodule, _loadcheck, 0);
BLITZ_NAME("LoadTrackerModule", "(TrackerModule#,Name)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_StartTrkModule, _checkused, 0);
BLITZ_NAME("StartTracker", "(TrackerModule#)");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_StopTracker, 0, 0);
BLITZ_NAME("StopTracker", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_decodemod, _decodecheck, 0);
BLITZ_NAME("DecodeModule", "TrackerModule#,ModuleAddress");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_gettrklen, _checkused, 0);
BLITZ_NAME("GetTrackerSize", "(TrackerModule#)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_gettrkloc, _checkused, 0);
BLITZ_NAME("GetTrackerLocation", "(TrackerModule#)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_freetrackermodule, _freecheck, 0);
BLITZ_NAME("FreeTrackerModule", "TrackerModule#");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_gettrackerevent, 0, 0);
BLITZ_NAME("GetTrackerEvent", "");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_checktrackerevent, 0, 0);
BLITZ_NAME("CheckTrackerEvent", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS(LIB_graphicslib, BL_LA6);    /* Fixed (#453): the original's !libs is empty */
BLITZ_SUBS(_waittrackerevent, 0, 0);
BLITZ_NAME("WaitTrackerEvent", "");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_checkid, _checkused, 0);
BLITZ_NAME("CheckTrackerID", "(TrackerModule#)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_modtochip2, 0, 0);
BLITZ_NAME("ModuleToChip", "(TrackerModule#)");

BLITZ_AFUNCTION(BL_STRING);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_getmodulename, _checkused, 0);
BLITZ_NAME("GetModuleName$", "(TrackerModule#)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_BYTE);
BLITZ_LIBS0();
BLITZ_SUBS(_modulepositionjump, 0, 0);
BLITZ_NAME("ModulePositionJump", "(Position#)");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_getmoduleposition, 0, 0);
BLITZ_NAME("GetModulePosition", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_pausemodule, 0, 0);
BLITZ_NAME("PauseModule", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_change_playtype, 0, 0);
BLITZ_NAME("ChangeTrackerVBlank", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_Play_Tracker, 0, 0);
BLITZ_NAME("PlayTracker", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_Volume_Control, 0, 0);
BLITZ_NAME("TrackerVolume", "(Volume Range: 0-64)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_WORD);
BLITZ_LIBS0();
BLITZ_SUBS(_ChangeTrackerMask, 0, 0);
BLITZ_NAME("ChangeTrackerMask", "Channel_Mask");

BLITZ_AFUNCTION(BL_BYTE);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_maxpatterns, _checkused, 0);
BLITZ_NAME("ModulePatterns", "(Module #)");

/* #InHouse=0: TrackerLine, TrackerPatternToMem and TrackerSongPos are
   not part of the library (CNIF) */

BLITZ_NULLSUB_AT(init, _inittrackerlib, 0, 0);
BLITZ_NULLSUB_AT(finit, _finittrackerlib, 0, 0);

BLITZ_LIBFIN();

/* ---------------------------------------------------------------- data */

#define CUSTOM ((volatile struct Custom *)0xdff000)
#define CIAAPRA (*(volatile UBYTE *)0xbfe001)
#define VPOSR_LO (*(volatile UBYTE *)0xdff006)  /* the vertical position, bits 0-7 */
#define ID(a, b, c, d) ((ULONG)(a) << 24 | (ULONG)(b) << 16 | (c) << 8 | (d))
#define WORDAT(p) (*(UWORD *)(p))
#define LONGAT(p) (*(ULONG *)(p))

typedef volatile struct AudChannel aud_t;

/* the CIAs: struct CIA at the base of the chip ($BFD000 ciab / $BFE001
   ciaa), its registers $100 apart */
static_assert(__builtin_offsetof(struct CIA, ciatalo) == 0x400);
static_assert(__builtin_offsetof(struct CIA, ciacrb) == 0xf00);

/* a module slot: Dc.l address, length, Dc.w flag (10 bytes) */
struct modent {
    UBYTE *addr;
    ULONG len;
    UWORD flag;
};

/* the library's variables (pause_status ... modtable) */
static struct {
    UBYTE pause_status, play_type;
    UWORD old_volume, master_volume, volume_flag;
    UBYTE master_mask, master_mask_lo;  /* Dc.w; BSET/BTST/BCLR address its first byte */
    struct modent modtable[10];         /* Dc.l x25: 10 slots */
} libvars;

/* the CIA part (RealTempo ... musintname), then mt_end's custom chip base
   endcustom (C only: the original has LEA $DFF000,A0 in mt_end's code).
   mt_end reads it every time (volatile), so this long behind the CIA part
   is the one place the emulator test (libs/tests/rwe/ciatrklib.c, F00)
   points to RAM, whatever code GCC makes of mt_end. */
static struct {
    UWORD RealTempo;
    volatile struct CIA *CIAAaddr;
    char CIAAname[14], CIABname[14];
    struct Library *CIAAbase;
    ULONG TimerFlag, TimerValue;
    UBYTE *mt_data;
    char GfxName[18];
    struct Interrupt MusicIntServer;
    char musintname[20];
    volatile struct Custom *volatile endcustom;
} ciapart = {
    125, NULL, "ciaa.resource", "ciab.resource", NULL, 0, 0, NULL, "graphics.library",
    { { NULL, NULL, NT_INTERRUPT, 5, ciapart.musintname }, NULL, (VOID (*)())ciatrklib_mt_music },
    "Protracker MusicInt", CUSTOM,
};

/* a voice of the play routine (mt_chanNtemp, 44 bytes) */
struct chan {
    union {
        ULONG l;                        /* the note as read from the pattern */
        struct { UWORD note; UBYTE cmd, cmdlo; } f;
    } n;                                /* 0 n_note, 2 n_cmd, 3 n_cmdlo */
    UBYTE *start;                       /* 4 */
    UWORD length;                       /* 8 */
    UBYTE *loopstart;                   /* 10 */
    UWORD replen;                       /* 14 */
    UWORD period;                       /* 16 */
    UBYTE finetune, volume;             /* 18, 19 */
    UWORD dmabit;                       /* 20 */
    UBYTE toneportdirec, toneportspeed; /* 22, 23 */
    UWORD wantedperiod;                 /* 24 */
    UBYTE vibratocmd, vibratopos;       /* 26, 27 */
    UBYTE tremolocmd, tremolopos;       /* 28, 29 */
    UBYTE wavecontrol, glissfunk;       /* 30, 31 */
    UBYTE sampleoffset, pattpos;        /* 32, 33 */
    UBYTE loopcount, funkoffset;        /* 34, 35 */
    UBYTE *wavestart;                   /* 36 */
    UWORD reallength;                   /* 40 */
    UWORD pad;
};
_Static_assert(__builtin_offsetof(struct chan, wavestart) == 36, "n_wavestart");
_Static_assert(sizeof(struct chan) == 44, "mt_chanNtemp");

#define CMDW(ch) ((UWORD)((ch)->n.f.cmd << 8 | (ch)->n.f.cmdlo))  /* MOVE.W n_cmd(A6) */

/* the play routine's data (mt_FunkTable ... nor_LstEvt) */
static struct {
    UBYTE FunkTable[16];
    UBYTE VibratoTable[32];
    UWORD PeriodTable[16 * 36];
    struct chan chan[4];
    struct AudChannel fake_channel;     /* the registers of a masked voice */
    UBYTE fake_rest[60 - sizeof(struct AudChannel)];    /* (Dc.l x15) */
    UBYTE *SampleStarts[32];
    UBYTE *SongDataPtr;
    UBYTE speed, counter, SongPos, PBreakPos, PosJumpFlag, PBreakFlag, LowMask;
    UBYTE PattDelTime, PattDelTime2, Enable;
    UWORD PatternPos, DMACONtemp;
    UBYTE TrkEvt, LstEvt;
} playdata = {
    { 0, 5, 6, 7, 8, 10, 11, 13, 16, 19, 22, 26, 32, 43, 64, 128 },
    {   0,  24,  49,  74,  97, 120, 141, 161, 180, 197, 212, 224, 235, 244, 250, 253,
      255, 253, 250, 244, 235, 224, 212, 197, 180, 161, 141, 120,  97,  74,  49,  24 },
    {
        /* Tuning 0, Normal */
        856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
        428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
        214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113,
        /* Tuning 1 */
        850, 802, 757, 715, 674, 637, 601, 567, 535, 505, 477, 450,
        425, 401, 379, 357, 337, 318, 300, 284, 268, 253, 239, 225,
        213, 201, 189, 179, 169, 159, 150, 142, 134, 126, 119, 113,
        /* Tuning 2 */
        844, 796, 752, 709, 670, 632, 597, 563, 532, 502, 474, 447,
        422, 398, 376, 355, 335, 316, 298, 282, 266, 251, 237, 224,
        211, 199, 188, 177, 167, 158, 149, 141, 133, 125, 118, 112,
        /* Tuning 3 */
        838, 791, 746, 704, 665, 628, 592, 559, 528, 498, 470, 444,
        419, 395, 373, 352, 332, 314, 296, 280, 264, 249, 235, 222,
        209, 198, 187, 176, 166, 157, 148, 140, 132, 125, 118, 111,
        /* Tuning 4 */
        832, 785, 741, 699, 660, 623, 588, 555, 524, 495, 467, 441,
        416, 392, 370, 350, 330, 312, 294, 278, 262, 247, 233, 220,
        208, 196, 185, 175, 165, 156, 147, 139, 131, 124, 117, 110,
        /* Tuning 5 */
        826, 779, 736, 694, 655, 619, 584, 551, 520, 491, 463, 437,
        413, 390, 368, 347, 328, 309, 292, 276, 260, 245, 232, 219,
        206, 195, 184, 174, 164, 155, 146, 138, 130, 123, 116, 109,
        /* Tuning 6 */
        820, 774, 730, 689, 651, 614, 580, 547, 516, 487, 460, 434,
        410, 387, 365, 345, 325, 307, 290, 274, 258, 244, 230, 217,
        205, 193, 183, 172, 163, 154, 145, 137, 129, 122, 115, 109,
        /* Tuning 7 */
        814, 768, 725, 684, 646, 610, 575, 543, 513, 484, 457, 431,
        407, 384, 363, 342, 323, 305, 288, 272, 256, 242, 228, 216,
        204, 192, 181, 171, 161, 152, 144, 136, 128, 121, 114, 108,
        /* Tuning -8 */
        907, 856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480,
        453, 428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240,
        226, 214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120,
        /* Tuning -7 */
        900, 850, 802, 757, 715, 675, 636, 601, 567, 535, 505, 477,
        450, 425, 401, 379, 357, 337, 318, 300, 284, 268, 253, 238,
        225, 212, 200, 189, 179, 169, 159, 150, 142, 134, 126, 119,
        /* Tuning -6 */
        894, 844, 796, 752, 709, 670, 632, 597, 563, 532, 502, 474,
        447, 422, 398, 376, 355, 335, 316, 298, 282, 266, 251, 237,
        223, 211, 199, 188, 177, 167, 158, 149, 141, 133, 125, 118,
        /* Tuning -5 */
        887, 838, 791, 746, 704, 665, 628, 592, 559, 528, 498, 470,
        444, 419, 395, 373, 352, 332, 314, 296, 280, 264, 249, 235,
        222, 209, 198, 187, 176, 166, 157, 148, 140, 132, 125, 118,
        /* Tuning -4 */
        881, 832, 785, 741, 699, 660, 623, 588, 555, 524, 494, 467,
        441, 416, 392, 370, 350, 330, 312, 294, 278, 262, 247, 233,
        220, 208, 196, 185, 175, 165, 156, 147, 139, 131, 123, 117,
        /* Tuning -3 */
        875, 826, 779, 736, 694, 655, 619, 584, 551, 520, 491, 463,
        437, 413, 390, 368, 347, 328, 309, 292, 276, 260, 245, 232,
        219, 206, 195, 184, 174, 164, 155, 146, 138, 130, 123, 116,
        /* Tuning -2 */
        868, 820, 774, 730, 689, 651, 614, 580, 547, 516, 487, 460,
        434, 410, 387, 365, 345, 325, 307, 290, 274, 258, 244, 230,
        217, 205, 193, 183, 172, 163, 154, 145, 137, 129, 122, 115,
        /* Tuning -1 */
        862, 814, 768, 725, 684, 646, 610, 575, 543, 513, 484, 457,
        431, 407, 384, 363, 342, 323, 305, 288, 272, 256, 242, 228,
        216, 203, 192, 181, 171, 161, 152, 144, 136, 128, 121, 114,
    },
    { { .dmabit = 1 }, { .dmabit = 2 }, { .dmabit = 4 }, { .dmabit = 8 } },
    { 0 }, { 0 }, { 0 }, NULL,
    6, 0, 0, 0, 0, 0, 0xff,             /* mt_speed 6 ... mt_LowMask $FF (Fixed (#478), was 0) */
    0, 0, 0, 0, 0, 0, 0,
};
_Static_assert(__builtin_offsetof(__typeof__(playdata), chan) == 48 + 1152, "mt_chan1temp");
_Static_assert(sizeof(playdata) == 1584, "mt_FunkTable ... nor_LstEvt");
_Static_assert(sizeof(libvars) == 110, "pause_status ... modtable");
_Static_assert(__builtin_offsetof(__typeof__(ciapart), endcustom) == 110,
               "RealTempo ... musintname");

/* LoadTrackerModule's variables */
static BPTR hand, lock;
static ULONG fname, fib, readerr, thismod;

static const char mess[] = "Tracker: File error! (Not found?)";
static const char mess2[] = "Tracker Library Error";

/* a pointer GCC knows nothing about: the play routine reads behind its
   tables (into the following data, like the original) */
#define LAUNDER(ptr) __asm__("" : "+a"(ptr))

/* LEA modtable,a3: MULU #10,d0: ADDA d0,a3 (word, sign extended) */
static struct modent *slot(ULONG num)
{
    UBYTE *table = (UBYTE *)libvars.modtable;
    LAUNDER(table);
    return (struct modent *)(table + (WORD)bl_mulu_w((UWORD)num, 10));
}

/* the period table of finetune `ft` (MULU #36*2: also > 15) */
static const UWORD *periods(UBYTE ft)
{
    const UWORD *table = playdata.PeriodTable;
    LAUNDER(table);
    return (const UWORD *)((const UBYTE *)table + bl_mulu_w(ft, 36 * 2));
}

/* the registers of the voice of DMA bit `bit` (1, 2, 4, 8) whose Paula
   registers are `paula`: those, or fake_channel if masked */
BL_ALWAYS_INLINE aud_t *voice(UWORD bit, aud_t *paula)
{
    if (libvars.master_mask & bit)
        return paula;
    return &playdata.fake_channel;
}

/* ------------------------------------------------------- memlib calls */

static ULONG globalloc(ULONG size, ULONG flags)
{
    struct bl_regs r = { .d0 = size, .d1 = flags };
    return BLITZ_ALIBJSR(TOK_globalloc, r);
}

static void globfree(ULONG mem, ULONG size)
{
    struct bl_regs r = { .d0 = size, .a1 = mem };
    BLITZ_ALIBJSR(TOK_globfree, r);
}

/* ------------------------------------------------------------ CIA part */

static void mt_end(void);
static void resetciaint(void);

/* a0 of mt_GetNewNote, the pattern data; Fixed (#475): the original's
   mt_end loaded a0 with $DFF000, so after an F00 (mt_SetSpeed: BEQ mt_end)
   the voices behind read their notes from the custom chip registers;
   here mt_end leaves it alone */
static const UBYTE *patdata;

/* SetCIAInt: the interrupt on timer A of ciaa, else timer B of ciab */
static void setciaint(void)
{
    const char *name = ciapart.CIAAname;
    struct Library *res, *gfx;
    UWORD tries = 2;
    ULONG clock;                        /* d7: the PAL/NTSC clock */
    ULONG timerval;                     /* d7: clock/125 */

    for (;;) {
        res = OpenResource((STRPTR)name);
        ciapart.CIAAbase = res;
        if (!res)
            return;
        gfx = OpenLibrary((STRPTR)ciapart.GfxName, 0);
        if (!gfx) {
            resetciaint();              /* BEQ ResetCIAInt */
            return;
        }
        if (((struct GfxBase *)gfx)->DisplayFlags & PAL)
            clock = 1773447;            /* PAL */
        else
            clock = 1789773;            /* NTSC */
        ciapart.TimerValue = clock;
        timerval = bl_divu_w(clock, 125);   /* default: 50 Hz */
        CloseLibrary(gfx);
        if (tries != 2) {               /* 'TryTimerB */
            volatile struct CIA *cia = (volatile struct CIA *)0xbfd000;
            /* Fixed (#450): bit 1, CIAICRB_TB (the original read the long
               at address 2: MOVE.l %00000010,D0 without #) */
            struct bl_regs r = { .d0 = 1, .a1 = (ULONG)&ciapart.MusicIntServer };
            ULONG err = BLITZ_BASEJSR(res, -6, r);      /* AddICRVector */
            ciapart.TimerFlag = 1;
            if (!err) {
                ciapart.CIAAaddr = cia;
                cia->ciatblo = (UBYTE)timerval;
                cia->ciatbhi = (UBYTE)((UWORD)timerval >> 8);
                cia->ciacrb |= 1;
                return;
            }
        } else {                        /* 'TryTimerA */
            volatile struct CIA *cia = (volatile struct CIA *)0xbfe001;
            /* Fixed (#450): bit 0, CIAICRB_TA (the original read the long
               at address 1) */
            struct bl_regs r = { .d0 = 0, .a1 = (ULONG)&ciapart.MusicIntServer };
            ULONG err = BLITZ_BASEJSR(res, -6, r);      /* AddICRVector */
            ciapart.TimerFlag = 0;
            if (!err) {
                ciapart.CIAAaddr = cia;
                cia->ciatalo = (UBYTE)timerval;
                cia->ciatahi = (UBYTE)((UWORD)timerval >> 8);
                cia->ciacra |= 1;
                return;
            }
        }
        name = ciapart.CIABname;              /* 'CIAError */
        if (--tries == 0)
            break;
    }
    ciapart.CIAAbase = NULL;
}

/* ResetCIAInt */
static void resetciaint(void)
{
    struct Library *res = ciapart.CIAAbase;
    volatile struct CIA *cia;

    if (!res)
        return;
    ciapart.CIAAbase = NULL;
    cia = ciapart.CIAAaddr;
    if (ciapart.TimerFlag)
        cia->ciacrb &= ~1;
    else
        cia->ciacra &= ~1;
    {
        /* Fixed (#448): the timer's bit, MOVEQ #1 (B) or #0 (A); the
           original overwrote it with MOVEQ #0,d0 at RemInt */
        struct bl_regs r = { .d0 = ciapart.TimerFlag ? 1 : 0, .a1 = (ULONG)&ciapart.MusicIntServer };
        BLITZ_BASEJSR(res, -12, r);     /* RemICRVector */
    }
    /* Fixed (#449): the original toggles the filter here (BCHG
       #1,$bfe001, a debug leftover) */
}

/* SetTempo: d0 = beats per minute (>= 32), the timer TimerValue / d0 */
static void settempo(UWORD bpm)
{
    volatile struct CIA *cia;
    ULONG count;

    if (!ciapart.CIAAbase)
        return;
    if (bpm < 32)
        bpm = 32;
    ciapart.RealTempo = bpm;
    count = bl_divu_w(ciapart.TimerValue, bpm);
    cia = ciapart.CIAAaddr;
    if (ciapart.TimerFlag) {
        cia->ciatblo = (UBYTE)count;
        cia->ciatbhi = (UBYTE)((UWORD)count >> 8);
    } else {
        cia->ciatalo = (UBYTE)count;
        cia->ciatahi = (UBYTE)((UWORD)count >> 8);
    }
}

/* -------------------------------------------------------- play routine */

/* Set_Volume: volume * master_volume / 64 (MULU, DIVU #$40) */
static UWORD set_volume(UWORD v)
{
    return (UWORD)bl_divu_w(bl_mulu_w(v, libvars.master_volume), 0x40);
}

/* Set_Real_Mask: the DMA bits of masked channels off */
static UWORD set_real_mask(UWORD bits)
{
    return bits & (0xfff0 | libvars.master_mask);
}

/* the highest pattern number of the song positions (mt_init, _modtochip):
   all 128 positions, one DBRA per byte, compared unsigned (Fixed (#477):
   the original read positions 0-126, and on through ~64 KB behind a new
   maximum at 126; signed) */
static ULONG maxpattern(const UBYTE *mod)
{
    const UBYTE *pos = mod + 952;
    WORD left = 127;
    ULONG max = 0;

    do {
        UBYTE pat = *pos++;

        if (pat > max)
            max = pat;
    } while (--left != -1);
    return max;
}

/* the size of the pattern data and samples: 1084 + (max+1)*1024 */
static ULONG patternsize(const UBYTE *mod)
{
    return ((maxpattern(mod) + 1) << 10) + 1084;
}

/* mt_end */
static void mt_end(void)
{
    volatile struct Custom *cu = ciapart.endcustom;

    playdata.Enable = 0;
    cu->aud[0].ac_vol = 0;
    cu->aud[1].ac_vol = 0;
    cu->aud[2].ac_vol = 0;
    cu->aud[3].ac_vol = 0;
    cu->dmacon = 0xf;
}

/* Fixed (#480): the sample number of every note above 31 (byte 0 $20 and
   up: both high nibbles) becomes 0, once at mt_init instead of a test
   per note in mt_PlayVoice; the notes of the counted patterns, inside the
   module when its length is known (more than the header: a loaded or
   copied module; DecodeModule of a chip module gives 1) */
static void clearsamplenums(UBYTE *mod, ULONG modlen)
{
    UBYTE *note = mod + 1084;
    ULONG n = (maxpattern(mod) + 1) << 8;

    if (modlen > 1084 && (modlen - 1084) >> 2 < n)
        n = (modlen - 1084) >> 2;
    for (; n; n--, note += 4)
        if (*note >= 0x20) {
            note[0] &= 0x0f;
            note[2] &= 0x0f;
        }
}

/* Fixed (#476): the finetune byte of the 31 sample headers masked to
   0-15, once at mt_init instead of an AND per note in mt_PlayVoice */
static void maskfinetunes(UBYTE *mod)
{
    int i;

    for (i = 0; i < 31; i++)
        mod[20 + 30 * i + 24] &= 0x0f;
}

/* mt_init: a4 = the module length (4(a3) of the slot).  The first long
   of a sample is cleared if it lies inside the module (fixed, #438: the
   original compared the length with the sample's address); the end is
   the slot's address + length, for a module DecodeModule left in place
   (length 1) the end of its samples */
static void mt_init(ULONG modlen)
{
    UBYTE *hdr = ciapart.mt_data, *sampdata;
    ULONG end;
    int i;

    playdata.SongDataPtr = hdr;
    clearsamplenums(hdr, modlen);
    maskfinetunes(hdr);
    sampdata = hdr + patternsize(hdr);
    end = (ULONG)hdr + modlen;
    if (modlen == 1)
        for (i = 0, end = (ULONG)sampdata; i < 31; i++)
            end += (ULONG)WORDAT(hdr + 42 + 30 * i) << 1;
    for (i = 0; i < 31; i++) {
        if ((ULONG)sampdata + 4 <= end)    /* Fixed (#438): not CMP.l a2,a4 */
            LONGAT(sampdata) = 0;
        playdata.SampleStarts[i] = sampdata;
        sampdata += (ULONG)WORDAT(hdr + 42) << 1;
        hdr += 30;
    }
    CIAAPRA |= 2;                       /* filter off */
    playdata.speed = 6;
    playdata.counter = 0;
    playdata.SongPos = 0;
    playdata.PatternPos = 0;
    mt_end();
}

/* wait until the end of the raster line */
static void waitline(void)
{
    UBYTE v = VPOSR_LO;

    while (VPOSR_LO == v)
        ;
}

/* mt_PlaySamples (the busy-wait fix of Delirium Softdesign): stop the
   channels of d2 that play, start them, then set their periods */
static void playsamples(UWORD chans)
{
    volatile struct Custom *cu = CUSTOM;
    UWORD active, activeint;            /* the playing channels, their INTREQ bits */
    UWORD start, startint;              /* the channels to start, their INTREQ bits */
    UWORD bit;
    aud_t *aud;
    const struct chan *ch;

    waitline();
    for (bit = 1, aud = cu->aud; bit < 16; bit <<= 1, aud++) {
        LAUNDER(aud);
        if (chans & bit)
            aud->ac_per = 1;            /* max. speed */
    }
    active = cu->dmaconr & chans;       /* active channels */
    activeint = (UWORD)(active << 7);
    cu->intreq = activeint;             /* stop channels */
    cu->dmacon = active;
    while ((cu->intreqr & activeint) != activeint) /* mt_Wait2 */
        ;
    start = ~cu->dmaconr & chans;
    startint = (UWORD)(start << 7);
    cu->intreq = startint;
    cu->dmacon = start | 0x8000;        /* start channels */
    while ((cu->intreqr & startint) != startint) /* mt_Wait3 */
        ;
    waitline();
    ch = playdata.chan;
    LAUNDER(ch);
    for (bit = 1, aud = cu->aud; bit < 16; bit <<= 1, aud++, ch++) {
        LAUNDER(aud);
        if (chans & bit)
            aud->ac_per = ch->period;
    }
}

BL_ALWAYS_INLINE void pernop(struct chan *ch, aud_t *aud)
{
    aud->ac_per = ch->period;
}

/* mt_UpdateFunk: invert loop (EFx); its test inline in each caller */
static void updatefunk_do(struct chan *ch)
{
    UBYTE speed = ch->glissfunk >> 4, *pos, *end;

    ch->funkoffset += playdata.FunkTable[speed];
    if (!(ch->funkoffset & 0x80))
        return;
    ch->funkoffset = 0;
    end = ch->loopstart + ch->replen + ch->replen;
    pos = ch->wavestart + 1;
    if (!(pos < end))
        pos = ch->loopstart;
    ch->wavestart = pos;
    *pos = (UBYTE)(0xff - *pos);        /* MOVEQ #-1,D0: SUB.B (A0),D0 */
}

BL_ALWAYS_INLINE void updatefunk(struct chan *ch)
{
    if (ch->glissfunk >= 0x10)
        updatefunk_do(ch);
}

/* mt_Arpeggio */
static void arpeggio(struct chan *ch, aud_t *aud)
{
    UWORD step = (UWORD)(bl_divs_w(playdata.counter, 3) >> 16), halftones; /* DIVS: SWAP */
    const UWORD *table, *p;
    int i;

    if (step == 0) {
        aud->ac_per = ch->period;
        return;
    }
    halftones = step == 2 ? ch->n.f.cmdlo & 15 : ch->n.f.cmdlo >> 4;
    table = periods(ch->finetune);
    /* Fixed (#474): the 36 entries of the row, and the entry `halftones`
       higher at most the row's last; the original compared 37 entries and
       read up to 15 words behind the row */
    for (i = 0, p = table; i < 36; i++, p++)
        if (ch->period >= *p) {
            p += halftones;
            if (p > table + 35)
                p = table + 35;
            aud->ac_per = *p;
            return;
        }
}

/* mt_PortaUp (mt_LowMask: $0F for E1x, else $FF after the first use) */
static void portaup(struct chan *ch, aud_t *aud)
{
    UBYTE delta = ch->n.f.cmdlo & playdata.LowMask;

    playdata.LowMask = 0xff;
    ch->period -= delta;
    if ((WORD)((ch->period & 0x0fff) - 113) < 0)
        ch->period = (ch->period & 0xf000) | 113;
    aud->ac_per = ch->period & 0x0fff;
}

static void portadown(struct chan *ch, aud_t *aud)
{
    UBYTE delta = ch->n.f.cmdlo & playdata.LowMask;

    playdata.LowMask = 0xff;
    ch->period += delta;
    if ((WORD)((ch->period & 0x0fff) - 856) >= 0)
        ch->period = (ch->period & 0xf000) | 856;
    aud->ac_per = ch->period & 0x0fff;
}

static void fineportaup(struct chan *ch, aud_t *aud)
{
    if (playdata.counter)
        return;
    playdata.LowMask = 0x0f;
    portaup(ch, aud);
}

static void fineportadown(struct chan *ch, aud_t *aud)
{
    if (playdata.counter)
        return;
    playdata.LowMask = 0x0f;
    portadown(ch, aud);
}

/* the index of the first period <= d2 in table t (35 if none) */
static UWORD findperiod(const UWORD *table, UWORD per)
{
    UWORD i;

    for (i = 0; i < 36; i++)
        if (per >= table[i])
            return i;
    return 35;
}

/* mt_SetTonePorta */
static void settoneporta(struct chan *ch)
{
    const UWORD *table = periods(ch->finetune);
    UWORD i = findperiod(table, ch->n.f.note & 0x0fff), per;

    if ((ch->finetune & 8) && i)
        i--;
    per = table[i];
    ch->wantedperiod = per;
    ch->toneportdirec = 0;
    if (per == ch->period)
        ch->wantedperiod = 0;
    else if ((WORD)per < (WORD)ch->period)
        ch->toneportdirec = 1;
}

/* mt_TonePortNoChange */
static void toneportnochange(struct chan *ch, aud_t *aud)
{
    UWORD per;

    if (!ch->wantedperiod)
        return;
    if (!ch->toneportdirec) {
        ch->period += ch->toneportspeed;
        if (!((WORD)ch->wantedperiod > (WORD)ch->period)) {
            ch->period = ch->wantedperiod;
            ch->wantedperiod = 0;
        }
    } else {
        ch->period -= ch->toneportspeed;
        if (!((WORD)ch->wantedperiod < (WORD)ch->period)) {
            ch->period = ch->wantedperiod;
            ch->wantedperiod = 0;
        }
    }
    per = ch->period;
    if (ch->glissfunk & 0x0f) {         /* glissando: the table's period */
        const UWORD *table = periods(ch->finetune);
        per = table[findperiod(table, per)];
    }
    aud->ac_per = per;
}

static void toneportamento(struct chan *ch, aud_t *aud)
{
    if (ch->n.f.cmdlo) {
        ch->toneportspeed = ch->n.f.cmdlo;
        ch->n.f.cmdlo = 0;
    }
    toneportnochange(ch, aud);
}

/* the wave value of position `pos` (vibrato and tremolo): sine, ramp
   down (its half from the sign of `pos`), square */
static UBYTE wave(UBYTE pos, UBYTE form)
{
    UBYTE val = (pos >> 2) & 0x1f;

    if (form == 0)
        return playdata.VibratoTable[val];
    val <<= 3;
    if (form != 1)
        return 255;
    if ((BYTE)pos < 0)
        return (UBYTE)(255 - val);
    return val;
}

/* mt_Vibrato2 */
static void vibrato2(struct chan *ch, aud_t *aud)
{
    UWORD delta = wave(ch->vibratopos, ch->wavecontrol & 3);
    UWORD per = ch->period;

    delta = (UWORD)(bl_mulu_w(delta, ch->vibratocmd & 15) >> 7);
    if ((BYTE)ch->vibratopos < 0)
        per -= delta;
    else
        per += delta;
    aud->ac_per = per;
    ch->vibratopos += (ch->vibratocmd >> 2) & 0x3c;
}

/* the new depth/speed nibbles of 4xy / 7xy */
static UBYTE newcmd(UBYTE old, UBYTE cmdlo)
{
    if (cmdlo & 0x0f)
        old = (old & 0xf0) | (cmdlo & 0x0f);
    if (cmdlo & 0xf0)
        old = (old & 0x0f) | (cmdlo & 0xf0);
    return old;
}

static void vibrato(struct chan *ch, aud_t *aud)
{
    if (ch->n.f.cmdlo)
        ch->vibratocmd = newcmd(ch->vibratocmd, ch->n.f.cmdlo);
    vibrato2(ch, aud);
}

static void volumeslide(struct chan *ch, aud_t *aud);

static void toneplusvolslide(struct chan *ch, aud_t *aud)
{
    toneportnochange(ch, aud);
    volumeslide(ch, aud);
}

static void vibratoplusvolslide(struct chan *ch, aud_t *aud)
{
    vibrato2(ch, aud);
    volumeslide(ch, aud);
}

/* mt_Tremolo: the ramp down tests n_tremolopos (Fixed (#482): the original
   tested n_vibratopos) */
static void tremolo(struct chan *ch, aud_t *aud)
{
    UWORD delta;
    WORD vol;

    if (ch->n.f.cmdlo)
        ch->tremolocmd = newcmd(ch->tremolocmd, ch->n.f.cmdlo);
    delta = wave(ch->tremolopos, (ch->wavecontrol >> 4) & 3);
    delta = (UWORD)(bl_mulu_w(delta, ch->tremolocmd & 15) >> 6);
    vol = ch->volume;
    if ((BYTE)ch->tremolopos < 0)
        vol -= delta;
    else
        vol += delta;
    if (vol < 0)
        vol = 0;
    if ((UWORD)vol > 0x40)
        vol = 0x40;
    aud->ac_vol = set_volume(vol);
    ch->tremolopos += (ch->tremolocmd >> 2) & 0x3c;
}

/* mt_SampleOffset */
static void sampleoffset(struct chan *ch)
{
    UWORD offset;

    if (ch->n.f.cmdlo)
        ch->sampleoffset = ch->n.f.cmdlo;
    offset = (UWORD)(ch->sampleoffset << 7);
    if (offset >= ch->length) {         /* Fixed (#472): the original compared signed */
        ch->length = 1;
        return;
    }
    ch->length -= offset;
    ch->start += (UWORD)(offset << 1);
}

static void volslideup(struct chan *ch, aud_t *aud, UBYTE delta)
{
    ch->volume += delta;
    if ((BYTE)(ch->volume - 0x40) >= 0) /* CMP.B #$40: BMI */
        ch->volume = 0x40;
    aud->ac_vol = set_volume(ch->volume);
}

static void volslidedown2(struct chan *ch, aud_t *aud, UBYTE delta)
{
    ch->volume -= delta;
    if ((BYTE)ch->volume < 0)           /* BPL */
        ch->volume = 0;
    aud->ac_vol = set_volume(ch->volume);
}

static void volumeslide(struct chan *ch, aud_t *aud)
{
    UBYTE up = ch->n.f.cmdlo >> 4;

    if (up)
        volslideup(ch, aud, up);
    else
        volslidedown2(ch, aud, ch->n.f.cmdlo & 0x0f);
}

static void positionjump(struct chan *ch)
{
    playdata.SongPos = ch->n.f.cmdlo - 1;
    playdata.PBreakPos = 0;
    playdata.PosJumpFlag = 0xff;
}

static void volumechange(struct chan *ch, aud_t *aud)
{
    UBYTE vol = ch->n.f.cmdlo;

    if (vol > 0x40)
        vol = 0x40;
    ch->volume = vol;
    aud->ac_vol = set_volume(vol);
}

/* mt_PatternBreak: the row in BCD */
static void patternbreak(struct chan *ch)
{
    UBYTE row = (UBYTE)(bl_mulu_w(ch->n.f.cmdlo >> 4, 10) + (ch->n.f.cmdlo & 0x0f));

    playdata.PBreakPos = row > 63 ? 0 : row;
    playdata.PosJumpFlag = 0xff;
}

/* mt_SetSpeed: 0 stops (mt_end), >= 32 is the tempo */
static void setspeed(struct chan *ch)
{
    UBYTE speed = ch->n.f.cmdlo;

    if (!speed) {
        mt_end();
        return;
    }
    if (speed >= 32) {
        settempo(speed);
        return;
    }
    playdata.counter = 0;
    playdata.speed = speed;
}

static void filteronoff(struct chan *ch)
{
    CIAAPRA &= 0xfd;
    CIAAPRA |= (UBYTE)((ch->n.f.cmdlo & 1) << 1);
}

static void jumploop(struct chan *ch)
{
    UBYTE count;

    if (playdata.counter)
        return;
    count = ch->n.f.cmdlo & 0x0f;
    if (!count) {                       /* mt_SetLoop */
        ch->pattpos = (UBYTE)(playdata.PatternPos >> 4);
        return;
    }
    if (ch->loopcount) {
        if (--ch->loopcount == 0)
            return;
    } else {
        ch->loopcount = count;
    }
    playdata.PBreakPos = ch->pattpos;
    playdata.PBreakFlag = 0xff;
}

/* mt_KarplusStrong: averages the bytes of the voice's loop in place;
   without a loop (length 0: a voice that played no sample yet, loop
   start 0) it does nothing (fixed, #439: the original's DBRA counter
   was $FFFE, it rewrote 64 KB from the loop start, from address 0) */
static void karplusstrong(struct chan *ch)
{
    BYTE *pos = (BYTE *)ch->loopstart, *first = pos;
    UWORD n = (UWORD)(ch->replen + ch->replen - 2);

    if (!ch->replen)                    /* Fixed (#439) */
        return;

    do {
        *pos = (BYTE)((pos[0] + pos[1]) >> 1);
        pos++;
    } while (n-- != 0);
    *pos = (BYTE)((*pos + *first) >> 1);
}

/* mt_DoRetrig: the sample from its start, then the loop; the length and
   the period as one long (MOVE.L n_replen(A6),4(A5)) */
static void doretrig(struct chan *ch, aud_t *aud)
{
    aud->ac_ptr = (UWORD *)ch->start;
    aud->ac_len = ch->length;
    playsamples(set_real_mask(ch->dmabit));
    aud->ac_ptr = (UWORD *)ch->loopstart;
    *(volatile ULONG *)&aud->ac_len = (ULONG)ch->replen << 16 | ch->period;
}

static void retrignote(struct chan *ch, aud_t *aud)
{
    UWORD rate = ch->n.f.cmdlo & 0x0f, tick;

    if (!rate)
        return;
    tick = playdata.counter;
    if (!tick && (ch->n.f.note & 0x0fff))
        return;
    if (bl_divu_w(tick, rate) >> 16)    /* DIVU: the remainder */
        return;
    doretrig(ch, aud);
}

static void volumefineup(struct chan *ch, aud_t *aud)
{
    if (playdata.counter)
        return;
    volslideup(ch, aud, ch->n.f.cmdlo & 0x0f);
}

static void volumefinedown(struct chan *ch, aud_t *aud)
{
    if (playdata.counter)
        return;
    volslidedown2(ch, aud, ch->n.f.cmdlo & 0x0f);
}

static void notecut(struct chan *ch, aud_t *aud)
{
    if ((ch->n.f.cmdlo & 0x0f) != playdata.counter)
        return;
    ch->volume = 0;
    aud->ac_vol = 0;
}

/* mt_NoteDelay: the whole note word (sample number too) must be set */
static void notedelay(struct chan *ch, aud_t *aud)
{
    if ((ch->n.f.cmdlo & 0x0f) != playdata.counter)
        return;
    if (!ch->n.f.note)
        return;
    doretrig(ch, aud);
}

static void patterndelay(struct chan *ch)
{
    if (playdata.counter || playdata.PattDelTime2)
        return;
    playdata.PattDelTime = (ch->n.f.cmdlo & 0x0f) + 1;
}

static void funkit(struct chan *ch)
{
    UBYTE speed;

    if (playdata.counter)
        return;
    speed = (UBYTE)((ch->n.f.cmdlo & 0x0f) << 4);
    ch->glissfunk = (ch->glissfunk & 0x0f) | speed;
    if (!speed)
        return;
    updatefunk(ch);
}

/* mt_E_Commands */
static void e_commands(struct chan *ch, aud_t *aud)
{
    UBYTE lo = ch->n.f.cmdlo & 0x0f;

    switch (ch->n.f.cmdlo >> 4) {
    case 0x0: filteronoff(ch); break;
    case 0x1: fineportaup(ch, aud); break;
    case 0x2: fineportadown(ch, aud); break;
    case 0x3: ch->glissfunk = (ch->glissfunk & 0xf0) | lo; break;
    case 0x4: ch->wavecontrol = (ch->wavecontrol & 0xf0) | lo; break;
    case 0x5: ch->finetune = lo; break;
    case 0x6: jumploop(ch); break;
    case 0x7: ch->wavecontrol = (ch->wavecontrol & 0x0f) | (UBYTE)(lo << 4); break;
    case 0x8: karplusstrong(ch); break;
    case 0x9: retrignote(ch, aud); break;
    case 0xa: volumefineup(ch, aud); break;
    case 0xb: volumefinedown(ch, aud); break;
    case 0xc: notecut(ch, aud); break;
    case 0xd: notedelay(ch, aud); break;
    case 0xe: patterndelay(ch); break;
    case 0xf: funkit(ch); break;
    }
}

/* mt_CheckEfx behind its test for no effect */
static void checkefx_cmd(struct chan *ch, aud_t *aud)
{
    UBYTE cmd;

    switch (cmd = ch->n.f.cmd & 0x0f) {
    case 0x0: arpeggio(ch, aud); return;
    case 0x1: portaup(ch, aud); return;
    case 0x2: portadown(ch, aud); return;
    case 0x3: toneportamento(ch, aud); return;
    case 0x4: vibrato(ch, aud); return;
    case 0x5: toneplusvolslide(ch, aud); return;
    case 0x6: vibratoplusvolslide(ch, aud); return;
    case 0xe: e_commands(ch, aud); return;
    }
    aud->ac_per = ch->period;           /* SetBack */
    if (cmd == 7)
        tremolo(ch, aud);
    else if (cmd == 0xa)
        volumeslide(ch, aud);
    else if (cmd == 8)
        playdata.TrkEvt = ch->n.f.cmdlo;       /* nor_TrackEvent */
}

/* mt_CheckEfx: the effects of the ticks between the rows */
BL_ALWAYS_INLINE void checkefx(struct chan *ch, aud_t *aud)
{
    updatefunk(ch);
    if (!(CMDW(ch) & 0x0fff))
        pernop(ch, aud);
    else
        checkefx_cmd(ch, aud);
}

/* mt_CheckMoreEfx: the effects of the row's tick; the event 8xx also
   here (fixed, #435: the original saw it only in mt_CheckEfx, on the
   ticks between the rows: never at speed 1, else a tick late) */
static void checkmoreefx(struct chan *ch, aud_t *aud)
{
    updatefunk(ch);
    switch (ch->n.f.cmd & 0x0f) {
    case 0x8: playdata.TrkEvt = ch->n.f.cmdlo; break;  /* Fixed (#435): nor_TrackEvent */
    case 0x9: sampleoffset(ch); return;
    case 0xb: positionjump(ch); return;
    case 0xd: patternbreak(ch); return;
    case 0xe: e_commands(ch, aud); return;
    case 0xf: setspeed(ch); return;
    case 0xc: volumechange(ch, aud); return;
    }
    pernop(ch, aud);
}

/* mt_SetPeriod up to its mt_CheckMoreEfx: a note below 113 (no entry of
   finetune 0's row fits) takes entry 35 (Fixed (#481): the original took
   entry 37, behind the row); the sample is started (not with EDx) */
static inline __attribute__((always_inline)) void setperiod_regs(struct chan *ch, aud_t *aud)
{
    const UWORD *table = playdata.PeriodTable;
    UWORD note = ch->n.f.note & 0x0fff, idx;

    LAUNDER(table);
    for (idx = 0; idx < 36; idx++)
        if (note >= table[idx])
            goto found;
    idx = 35;
found:
    ch->period = periods(ch->finetune)[idx];
    if ((CMDW(ch) & 0x0ff0) == 0x0ed0)          /* note delay */
        return;
    if (!(ch->wavecontrol & 4))
        ch->vibratopos = 0;
    if (!(ch->wavecontrol & 0x40))
        ch->tremolopos = 0;
    aud->ac_ptr = (UWORD *)ch->start;           /* mt_trenoc */
    aud->ac_len = ch->length;
    playdata.DMACONtemp |= ch->dmabit;
}

/* mt_SetPeriod */
static void setperiod(struct chan *ch, aud_t *aud)
{
    setperiod_regs(ch, aud);
    checkmoreefx(ch, aud);
}

/* mt_PlayVoice: the voice's note at pattern data + d1 */
static void playvoice(struct chan *ch, aud_t *aud, const UBYTE *samples, const UBYTE *note)
{
    UWORD sample;

    if (!ch->n.l)
        pernop(ch, aud);
    ch->n.l = LONGAT(note);
    sample = ((ch->n.f.cmd & 0xf0) >> 4) | ((ch->n.f.note >> 8) & 0xf0);
    if (sample) {
        UBYTE *const *starts = playdata.SampleStarts;
        const UBYTE *h;
        UWORD repeat;

        LAUNDER(starts);
        h = samples + bl_mulu_w(sample, 30);
        ch->start = starts[sample - 1]; /* 1-31: mt_init clears higher ones (#480) */
        ch->length = WORDAT(h);
        ch->reallength = WORDAT(h);
        ch->finetune = h[2];
        ch->volume = h[3];
        repeat = WORDAT(h + 4);         /* repeat */
        if (repeat) {
            ch->loopstart = ch->start + ((ULONG)repeat << 1);   /* Fixed (#479): was ASL.W */
            ch->wavestart = ch->loopstart;
            ch->length = WORDAT(h + 4) + WORDAT(h + 6);
            ch->replen = WORDAT(h + 6);
        } else {
            ch->loopstart = ch->start;
            ch->wavestart = ch->start;
            ch->replen = WORDAT(h + 6);
        }
        aud->ac_vol = set_volume(ch->volume);
    }
    if (!(ch->n.f.note & 0x0fff)) {     /* mt_SetRegs: no note */
        checkmoreefx(ch, aud);
        return;
    }
    if ((CMDW(ch) & 0x0ff0) == 0x0e50) {
        ch->finetune = ch->n.f.cmdlo & 0x0f;
        setperiod(ch, aud);
        return;
    }
    switch (ch->n.f.cmd & 0x0f) {
    case 3:
    case 5:
        settoneporta(ch);
        checkmoreefx(ch, aud);
        return;
    case 9:
        /* the offset, then the sample started from it; Fixed (#473): the
           original's mt_SetPeriod ran mt_CheckMoreEfx again, which applied
           the offset a second time to n_start/n_length - here only its
           mt_UpdateFunk */
        checkmoreefx(ch, aud);
        setperiod_regs(ch, aud);
        updatefunk(ch);
        return;
    }
    setperiod(ch, aud);
}

/* mt_NextPosition */
static void nextposition(void)
{
    playdata.PatternPos = (UWORD)(playdata.PBreakPos << 4);
    playdata.PBreakPos = 0;
    playdata.PosJumpFlag = 0;
    playdata.SongPos = (playdata.SongPos + 1) & 0x7f;
    if (playdata.SongPos >= playdata.SongDataPtr[950])
        playdata.SongPos = 0;
}

/* mt_dskip ... mt_NoNewPosYet */
static void dskip(void)
{
    playdata.PatternPos += 16;
    if (playdata.PattDelTime) {
        playdata.PattDelTime2 = playdata.PattDelTime;
        playdata.PattDelTime = 0;
    }
    if (playdata.PattDelTime2 && --playdata.PattDelTime2)
        playdata.PatternPos -= 16;
    if (playdata.PBreakFlag) {
        playdata.PBreakFlag = 0;
        playdata.PatternPos = (UWORD)(playdata.PBreakPos << 4);
        playdata.PBreakPos = 0;
    }
    if (playdata.PatternPos >= 1024)
        nextposition();
    if (playdata.PosJumpFlag)
        nextposition();
}

static void nonewallchannels(void)
{
    struct chan *ch = playdata.chan;
    aud_t *paula = CUSTOM->aud;
    UWORD bit;

    LAUNDER(ch);
    for (bit = 1; bit < 16; bit <<= 1, ch++, paula++) {
        LAUNDER(paula);
        checkefx(ch, voice(bit, paula));
    }
}

/* mt_GetNewNote, mt_SetDMA */
static void getnewnote(void)
{
    const UBYTE *mod = playdata.SongDataPtr;
    const UBYTE *samples = mod + 12;
    ULONG off = (ULONG)mod[952 + playdata.SongPos] << 10;
    const UBYTE *note;
    struct chan *ch;
    aud_t *paula;
    UWORD bit;

    off = (off & 0xffff0000UL) | (UWORD)(off + playdata.PatternPos);  /* ADD.W */
    patdata = mod + 1084;
    note = patdata + off;               /* 0(A0,D1.L) */
    playdata.DMACONtemp = 0;
    ch = playdata.chan;
    LAUNDER(ch);
    for (bit = 1, paula = CUSTOM->aud; bit < 16; bit <<= 1, ch++, paula++, note += 4) {
        LAUNDER(paula);
        playvoice(ch, voice(bit, paula), samples, note);
    }
    playsamples(set_real_mask(playdata.DMACONtemp));   /* mt_SetDMA */
    ch = playdata.chan;
    LAUNDER(ch);
    for (bit = 1, paula = CUSTOM->aud; bit < 16; bit <<= 1, ch++, paula++) {
        LAUNDER(paula);
        if (libvars.master_mask & bit) {
            paula->ac_ptr = (UWORD *)ch->loopstart;
            paula->ac_len = ch->replen;
        }
    }
    dskip();
}

/**
 * @brief PlayTracker: one tick of the play routine (mt_music).
 *
 * Also the code of the CIA interrupt (MusicIntServer); after
 * ChangeTrackerVBlank the program calls PlayTracker itself, once per
 * tick.  Nothing happens unless a module plays (mt_Enable).  The bugs of
 * the Protracker 2.3A routine are listed in the head of the file.
 */
static void BLITZ_ROUTINE mt_music_c(void)
{
    if (!playdata.Enable)
        return;
    playdata.counter++;
    if (playdata.counter < playdata.speed) {          /* mt_NoNewNote */
        nonewallchannels();
        if (playdata.PosJumpFlag)
            nextposition();
        return;
    }
    playdata.counter = 0;
    if (playdata.PattDelTime2) {
        nonewallchannels();
        dskip();
        return;
    }
    getnewnote();
}

/* Change_Volume_Levels */
static void change_volume_levels(void)
{
    int i;

    for (i = 0; i < 4; i++)
        if (libvars.master_mask & (1 << i))
            CUSTOM->aud[i].ac_vol = set_volume(playdata.chan[i].volume);
}

/* ---------------------------------------------------------- the module */

/* _freetrackermodule (FreeTrackerModule, and LoadTrackerModule and
   DecodeModule before loading): an empty slot stays as it is; memory of
   a loaded or copied module (flag 1, 2) is freed, the slot cleared.
   The slot of the module the play routine has (mt_data) ends a pause of
   PauseModule (fixed, #1076: the original's next PauseModule played the
   freed slot's module, or the freed memory) */
static void freetrackermodule_c(ULONG num BL_REG(d0))
{
    struct modent *e = slot(num);

    if (!e->addr)
        return;
    if (e->addr == ciapart.mt_data)
        libvars.pause_status = 0;       /* Fixed (#1076) */
    if (e->flag)
        globfree((ULONG)e->addr, e->len);
    e->addr = NULL;
    e->len = 0;
    e->flag = 0;
}

/**
 * @brief LoadTrackerModule(TrackerModule#,Name): load a module file into
 * chip memory.
 *
 * The slot is freed first; Lock, Examine (FileInfoBlock of memlib),
 * memory of the file size + 3 (fixed, #442: the original added as a
 * byte and lost the carry) from memlib's globalloc (not checked, #440: memlib ends the
 * program when it fails), Open by name while the lock is held, Read,
 * Close, UnLock; flag 1 (fixed, #1146: the original called OpenFromLock,
 * dos V36, and crashed on Kickstart 1.x).  The
 * compiler loads DOSBase into a6 (fixed, #443: the original's !libs was
 * empty, the dos calls went through whatever a6 held).  A
 * failing Lock, FileInfoBlock or Examine is a runtime error ("Tracker:
 * File error! (Not found?)", "Tracker Library Error"), the last two
 * leave the lock allocated (#441).  A failed open frees the slot and
 * unlocks the lock (#1146: the original passed the handle to Read
 * untested).  A Read error frees the slot (fixed,
 * #444: the original also unlocked the lock that OpenFromLock had taken
 * over, a second time after Close).  Error check
 * (_loadcheck): slots 0-8, the slot must be empty.
 * @param num   d0: the slot
 * @param name  d1: the file name
 * @param dos   a6: dos.library (!libs {#doslib,#la6})
 * @return d0: -1 when the file was read, IoErr() after a failed open or
 *         a Read error (so not BB_BOOL)
 */
static ULONG BLITZ_ROUTINE loadtrkmodule_c(ULONG num BL_REG(d0), ULONG name BL_REG(d1),
                                           struct DosLibrary *dos BL_REG(a6))
{
    struct modent *e;
    LONG readlen;
    ULONG size;                         /* d0: the file size */
    ULONG result;                       /* d0: the Read result */

    thismod = num;
    fname = name;
    freetrackermodule_c(num);
    e = slot(thismod);
    lock = Lock((STRPTR)fname, -2);
    if (!lock)
        BLITZ_RUNERR(mess);
    fib = globalloc(512, 0);
    if (!fib)
        BLITZ_RUNERR(mess2);
    if (!Examine(lock, (struct FileInfoBlock *)fib))
        BLITZ_RUNERR(mess);
    size = (ULONG)((struct FileInfoBlock *)fib)->fib_Size;
    e->len = size + 3;                  /* Fixed (#442): not ADD.b */
    globfree(fib, 512);
    e->addr = (UBYTE *)globalloc(e->len, MEMF_CHIP);
    hand = Open((STRPTR)fname, MODE_OLDFILE);   /* fixed (#1146): not OpenFromLock */
    e->flag = 1;
    if (!hand) {                        /* fixed (#1146): checked */
        readerr = (ULONG)IoErr();
        freetrackermodule_c(thismod);
        UnLock(lock);
        return readerr;
    }
    readlen = Read(hand, e->addr, e->len);
    readerr = (ULONG)readlen;
    Close(hand);
    result = readerr;
    readerr = (ULONG)-1;
    if (result == (ULONG)-1) {
        readerr = 0;
        freetrackermodule_c(thismod);
    }
    if (readerr != (ULONG)-1)
        readerr = (ULONG)IoErr();
    UnLock(lock);                       /* after IoErr: the lock is ours, Open took none over */
    return readerr;
}

/* _modtochip: a module outside chip memory (address >= $200000) to chip
   memory; d0 -1 (copied) or 0 (in chip memory already, no memory) */
static BB_BOOL modtochip(ULONG num)
{
    struct modent *e = slot(num);
    UBYTE *src = e->addr, *hdr, *dst;
    ULONG size, n;
    int i;

    if ((ULONG)src < 0x200000)          /* Fixed (#432): unsigned, not BLT */
        return BB_FALSE;
    size = patternsize(src);
    for (i = 0, hdr = src; i < 31; i++, hdr += 30)
        size += (ULONG)WORDAT(hdr + 42) << 1;
    e->flag = 2;
    e->len = size + 3;                  /* Fixed (#434): not ADD.w */
    dst = (UBYTE *)globalloc(e->len, MEMF_CHIP);
    if (!dst)
        return BB_FALSE;
    e->addr = dst;
    n = e->len;
    do
        *dst++ = *src++;
    while (--n);
    return BB_TRUE;
}

/**
 * @brief DecodeModule TrackerModule#,ModuleAddress: use a module in
 * memory.
 *
 * The slot gets the address, length 1 (so CheckTrackerID works) and
 * flag 0.  A module in chip memory (an address below $200000, compared
 * unsigned: fixed, #432, the original's BLT took every address from
 * $80000000 up for chip memory) stays where it is; one from other
 * memory is copied to chip memory, with the size + 3 (fixed, #434: the
 * original added the 3 as a word), flag 2; when
 * that memory is missing the slot keeps the old address with flag 2 and
 * the new length (#433; memlib's globalloc ends the program instead).
 * The size comes from mt_init's scan of the song positions (all 128,
 * Fixed (#477)).
 * Error check (_decodecheck): slots 0-8, no loaded or copied module in
 * the slot.
 * @param num   d0: the slot
 * @param addr  d1: the module
 */
static void BLITZ_ROUTINE decodemod_c(ULONG num BL_REG(d0), ULONG addr BL_REG(d1))
{
    struct modent *e = slot(num);

    e->addr = (UBYTE *)addr;
    e->len = 1;                         /* (so CheckTrackerID works) */
    e->flag = 0;
    modtochip(num);
}

/**
 * @brief GetTrackerSize(TrackerModule#): the length of a slot's module.
 *
 * Error check (_checkused): slots 0-8, a module in the slot.
 * @param num  d0.w: the slot
 * @return d0: the length (file size + 3 for a loaded one, see
 *         LoadTrackerModule; 1 for a module DecodeModule left in place)
 */
static ULONG BLITZ_ROUTINE gettrklen_c(ULONG num BL_REG(d0))
{
    return slot(num)->len;
}

/**
 * @brief GetTrackerLocation(TrackerModule#): the address of a slot's
 * module.
 *
 * Error check (_checkused): slots 0-8, a module in the slot.
 * @param num  d0: the slot
 * @return d0: the address, 0 for an empty slot
 */
static ULONG BLITZ_ROUTINE gettrkloc_c(ULONG num BL_REG(d0))
{
    return (ULONG)slot(num)->addr;
}

/**
 * @brief FreeTrackerModule TrackerModule#: free a slot's module.
 *
 * The memory of a loaded or copied module is freed; a module that plays
 * from the slot is not stopped.  Error check (_freecheck): slots 0-8,
 * and not the loaded or copied module that plays (fixed, #436: the
 * original's _slotcheck let it be freed while the play routine went on
 * reading it).
 * @param num  d0: the slot
 */
static void BLITZ_ROUTINE freetrk_c(ULONG num BL_REG(d0))
{
    freetrackermodule_c(num);
}

/**
 * @brief CheckTrackerID(TrackerModule#): is the slot's module a
 * Protracker module?
 *
 * Tests the id at $438 for "M.K." or "M!K!".  "Not a module" and an
 * empty slot (length 0) are False (fixed, #430: the original returned
 * the long at ADDRESS 0, MOVE.l 0,d0).  Error check (_checkused): slots
 * 0-8, a module in the slot.
 * @param num  d0: the slot
 * @return d0: -1 for a module, else 0
 */
static ULONG BLITZ_ROUTINE checkid_c(ULONG num BL_REG(d0))
{
    struct modent *e = slot(num);
    ULONG id;

    if (!e->len)
        return BB_FALSE;                /* Fixed (#430): not MOVE.l 0,d0 */
    id = LONGAT(e->addr + 0x438);
    if (id == ID('M', '.', 'K', '.') || id == ID('M', '!', 'K', '!'))
        return BB_TRUE;
    return BB_FALSE;                    /* Fixed (#430) */
}

/**
 * @brief ModuleToChip(TrackerModule#): does nothing (RTS).
 *
 * By design (#446): the module is not copied, DecodeModule does that;
 * the documentation: "the command has no function".
 * @param arg  d0: the slot
 * @return d0: the argument
 */
static ULONG BLITZ_ROUTINE modtochip2_c(ULONG arg BL_REG(d0))
{
    return arg;
}

/**
 * @brief GetModuleName$(TrackerModule#): the name of a slot's module.
 *
 * Up to 20 characters of the module's name, at a3, and a 0.  An empty
 * slot is the empty string (fixed, #437: the original wrote nothing, not
 * even the 0, and returned slot*10 as the length).  Error check
 * (_checkused): slots 0-8, a module in the slot.
 * @param num  d0: the slot
 * @return d0: the length (counted as a word)
 */
static ULONG BLITZ_ROUTINE getmodulename_c(ULONG num BL_REG(d0))
{
    const UBYTE *name = slot(num)->addr;
    UWORD left = 19;
    ULONG len;                          /* d0: the name length */

    if (!name) {                        /* fixed (#437): the empty string */
        *blitz_string = 0;
        return 0;
    }
    len = 0;
    do {
        if (!*name)
            break;
        BL_SETW(len, len + 1);          /* ADDQ #1,d0 */
        *blitz_string++ = *name++;
    } while (left-- != 0);
    *blitz_string = 0;
    return len;
}

/**
 * @brief StartTracker(TrackerModule#): play a slot's module.
 *
 * Resets the CIA tempo (removes the interrupt), installs it again
 * unless ChangeTrackerVBlank was used, mt_init (its scan: Fixed
 * (#477); the first long of every sample inside the module cleared,
 * fixed, #438) and enables playing.  Error check
 * (_checkused): slots 0-8, a module in the slot.
 * @param num  d0: the slot
 * @return d0: -1 when it plays; 0 for an empty slot (fixed, #451: the
 *         original's MOVEM restored the slot number over the 0)
 */
static ULONG BLITZ_ROUTINE starttrkmodule_c(ULONG num BL_REG(d0))
{
    struct modent *e = slot(num);

    if (!e->addr)
        return 0;                       /* fixed (#451): not the slot number */
    ciapart.mt_data = e->addr;
    resetciaint();                      /* _ResetCIATempo */
    if (libvars.play_type != 1)
        setciaint();
    mt_init(e->len);
    playdata.Enable = 0xff;
    libvars.pause_status = 0;           /* Fixed (#1076): ends a pause */
    return BB_TRUE;
}

/**
 * @brief StopTracker: stop playing (mt_end: volumes 0, audio DMA off).
 *
 * Ends a pause of PauseModule (fixed, #1076: the original left it, the
 * next PauseModule played the stopped module again).
 */
static void BLITZ_ROUTINE stoptracker_c(void)
{
    mt_end();
    playdata.Enable = 0;
    libvars.pause_status = 0;           /* Fixed (#1076) */
}

/**
 * @brief ModulePatterns(Module #): the number of patterns of the module.
 *
 * The highest pattern number of the song positions + 1, from mt_init's
 * scan (fixed, #445: the original returned the song length, byte 950 of
 * the module).  Error check (_checkused): slots 0-8, a module in the
 * slot.
 * @param num  d0: the slot
 * @return d0.b: the number of patterns, 0 for an empty slot
 */
static ULONG BLITZ_ROUTINE maxpatterns_c(ULONG num BL_REG(d0))
{
    const UBYTE *mod = slot(num)->addr;

    if (!mod)
        return 0;
    return (UBYTE)(maxpattern(mod) + 1);        /* Fixed (#445): not 950(a1) */
}

/* ------------------------------------------------------------ the rest */

/**
 * @brief GetTrackerEvent: the value of the last tracker event (effect 8).
 *
 * Effect 8 is seen on the row's tick (fixed, #435: the original saw it
 * only on the ticks between the rows).  Only the low byte of d0 changes (declared #byte, not a defect).
 * @param old  d0: the caller's d0
 * @return d0.b: the event value
 */
static ULONG BLITZ_ROUTINE gettrackerevent_c(ULONG old BL_REG(d0))
{
    return BL_SETB(old, playdata.TrkEvt);
}

/**
 * @brief CheckTrackerEvent: has a new tracker event come?
 *
 * A new event (one that differs from the last seen) is marked seen.
 * No new event is False (fixed, #431: the original loaded only the low
 * byte of d0 with the last event's value).
 * @param old  d0: the caller's d0
 * @return d0.w: -1 for a new event (a word, not BB_BOOL); else 0
 */
static ULONG BLITZ_ROUTINE checktrackerevent_c(ULONG old BL_REG(d0))
{
    if (playdata.LstEvt == playdata.TrkEvt)
        return 0;                       /* Fixed (#431): not MOVE.b nor_LstEvt,d0 */
    playdata.LstEvt = playdata.TrkEvt;
    return BL_SETW(old, 0xffff);
}

/**
 * @brief WaitTrackerEvent: wait for the next tracker event.
 *
 * Marks the current event seen, then WaitTOF (-270) until the event
 * changes.  The compiler loads GfxBase into a6 (fixed, #453: the
 * original's !libs was empty, WaitTOF went through whatever a6 held).
 * @param caller_a6  a6: graphics.library (!libs {#graphicslib,#la6})
 */
static void BLITZ_ROUTINE waittrackerevent_c(const void *caller_a6 BL_REG(a6))
{
    checktrackerevent_c(0);
    for (;;) {
        struct bl_regs r = { 0 };
        BLITZ_BASEJSR(caller_a6, -270, r);
        if (playdata.LstEvt != playdata.TrkEvt) {
            playdata.LstEvt = playdata.TrkEvt;
            return;
        }
    }
}

/**
 * @brief ModulePositionJump (Position#): jump to a song position.
 *
 * Stores n - 1, as effect Bxx does: at the next tick mt_NextPosition
 * increments it and the song continues at position n (fixed, #447: the
 * original stored n, the song went on at n + 1).
 * @param pos  d0.b: the position
 */
static void BLITZ_ROUTINE modulepositionjump_c(ULONG pos BL_REG(d0))
{
    playdata.SongPos = (UBYTE)(pos - 1);        /* Fixed (#447): SUBQ.B #1 as mt_PositionJump */
    playdata.PBreakPos = 0;
    playdata.PosJumpFlag = 0xff;
}

/**
 * @brief GetModulePosition: the current song position.
 * @param old  d0: the caller's d0
 * @return d0.b: the position (the rest of d0 as it was)
 */
static ULONG BLITZ_ROUTINE getmoduleposition_c(ULONG old BL_REG(d0))
{
    return BL_SETB(old, playdata.SongPos);
}

/**
 * @brief PauseModule: pause or continue the playing module.
 *
 * Toggles: a module that plays (mt_Enable) is stopped (mt_end), the
 * module this call paused plays on at the next call.  Fixed (#1076):
 * StartTracker, StopTracker, ChangeTrackerVBlank and freeing the paused
 * module's slot end the pause, and without a module that plays the
 * call does nothing; the original toggled its state whatever happened
 * in between, so after a pause the next PauseModule only enabled
 * playing (a module started again was not paused, a stopped one or the
 * module of a freed slot played again), and two calls played a
 * stopped module again (tests ciatrklib-pause-state-kept,
 * ciatrklib-pause-after-stop).  Accepted: a module that stopped itself
 * (F00) is not continued by two PauseModule any more.
 */
static void BLITZ_ROUTINE pausemodule_c(void)
{
    if (libvars.pause_status == 0) {
        if (!playdata.Enable)
            return;                     /* Fixed (#1076): only a module that plays */
        libvars.pause_status = 1;
        mt_end();
    } else if (libvars.pause_status == 1) {
        libvars.pause_status = 0;
        playdata.Enable = 0xff;
    }
}

/**
 * @brief ChangeTrackerVBlank: play without the CIA interrupt.
 *
 * Stops playing (mt_end) and removes the CIA interrupt (ResetCIAInt);
 * from then on the program calls PlayTracker
 * itself and StartTracker installs no interrupt.  Ends a pause of
 * PauseModule (fixed, #1076).
 */
static void BLITZ_ROUTINE change_playtype_c(void)
{
    libvars.play_type = 1;
    mt_end();
    libvars.pause_status = 0;           /* Fixed (#1076) */
    resetciaint();
}

/**
 * @brief TrackerVolume (Volume Range: 0-64): the master volume.
 *
 * Values above 64 are ignored.  Every volume 0-64 also changes the
 * volumes of the notes that play now (Change_Volume_Levels; fixed, #452:
 * the original did that only for 0 < volume < 64, so TrackerVolume 0 and
 * 64 did not reach them); new notes get note volume * master / 64.
 * @param vol  d0.w: the volume
 */
static void BLITZ_ROUTINE volume_control_c(ULONG vol BL_REG(d0))
{
    if ((UWORD)vol > 0x40)
        return;
    libvars.old_volume = libvars.master_volume;
    libvars.master_volume = (UWORD)vol;
    /* Fixed (#452): no test of 0 < volume < 64 before the change */
    libvars.volume_flag = (UWORD)(libvars.master_volume - libvars.old_volume);
    change_volume_levels();
}

/**
 * @brief ChangeTrackerMask Channel_Mask: the voices to play.
 *
 * Bit 0 = voice 1 ... bit 3 = voice 4.  A masked voice writes its
 * registers into fake_channel; its volume is set to 0 at once.
 * @param mask  d0.w: the voice bits
 */
static void BLITZ_ROUTINE changetrackermask_c(ULONG mask BL_REG(d0))
{
    int i;

    for (i = 0; i < 4; i++) {
        if (mask & (1 << i)) {
            libvars.master_mask |= 1 << i;
        } else {
            libvars.master_mask &= ~(1 << i);
            CUSTOM->aud[i].ac_vol = 0;
        }
    }
}

/**
 * @brief init: install the CIA interrupt and clear the module slots.
 *
 * SetCIAInt (mt_music every 1/50 s on timer A of ciaa, else timer B of
 * ciab; the ICR bits 0 and 1, fixed, #450: the original read them from
 * the addresses 1 and 2),
 * slots 0-7 cleared (DBNE from 7), master volume 64, all four voices on.
 * The play type is cleared first (fixed, #1165: the original kept it,
 * so after a run with ChangeTrackerVBlank the next run of the program
 * from the editor installed no CIA interrupt, here nor in StartTracker,
 * and played nothing without PlayTracker).
 */
static void BLITZ_ROUTINE inittrackerlib_c(void)
{
    int i;

    libvars.play_type = 0;              /* Fixed (#1165): not kept from a run before */
    setciaint();                        /* the CIA interrupt (the original: unless play_type 1) */
    for (i = 0; i < 8; i++) {           /* DBNE d0 from 7: slots 0-7 */
        libvars.modtable[i].addr = NULL;
        libvars.modtable[i].len = 0;
        libvars.modtable[i].flag = 0;
    }
    libvars.master_volume = 0x40;
    libvars.master_mask |= 0x0f;
    libvars.volume_flag = 0;
}

/**
 * @brief finit: stop playing and remove the CIA interrupt.
 *
 * ResetCIAInt (unless ChangeTrackerVBlank removed it) removes the vector
 * with its timer's bit (fixed, #448: the original always used bit 0); it
 * leaves the filter as it is (fixed, #449).  The
 * module slots are not freed here.
 */
static void BLITZ_ROUTINE finittrackerlib_c(void)
{
    stoptracker_c();
    if (libvars.play_type != 1)
        resetciaint();
}

/* Registers: the thunks keep d0-d1/a0-a1 but the result; the C code
   keeps d2-d7/a2-a6 (the original keeps all of them but its results and
   scratch registers: LoadTrackerModule d0-d3, DecodeModule d0-d5 ...). */
BLITZ_THUNK(_loadtrkmodule, loadtrkmodule_c, "d1/a0-a1");
BLITZ_THUNK(_StartTrkModule, starttrkmodule_c, "d1/a0-a1");
BLITZ_THUNK(_StopTracker, stoptracker_c, "d0-d1/a0-a1");
BLITZ_THUNK(_decodemod, decodemod_c, "d0-d1/a0-a1");
BLITZ_THUNK(_gettrklen, gettrklen_c, "d1/a0-a1");
BLITZ_THUNK(_gettrkloc, gettrkloc_c, "d1/a0-a1");
BLITZ_THUNK(_freetrackermodule, freetrk_c, "d0-d1/a0-a1");
BLITZ_THUNK(_gettrackerevent, gettrackerevent_c, "d1/a0-a1");
BLITZ_THUNK(_checktrackerevent, checktrackerevent_c, "d1/a0-a1");
BLITZ_THUNK(_waittrackerevent, waittrackerevent_c, "d0-d1/a0-a1");
BLITZ_THUNK(_checkid, checkid_c, "d1/a0-a1");
BLITZ_THUNK(_modtochip2, modtochip2_c, "d1/a0-a1");
BLITZ_THUNK(_getmodulename, getmodulename_c, "d1/a0-a1");
BLITZ_THUNK(_modulepositionjump, modulepositionjump_c, "d0-d1/a0-a1");
BLITZ_THUNK(_getmoduleposition, getmoduleposition_c, "d1/a0-a1");
BLITZ_THUNK(_pausemodule, pausemodule_c, "d0-d1/a0-a1");
BLITZ_THUNK(_change_playtype, change_playtype_c, "d0-d1/a0-a1");
BLITZ_THUNK(_Play_Tracker, mt_music_c, "d0-d1/a0-a1");
BLITZ_THUNK(ciatrklib_mt_music, mt_music_c, "d0-d1/a0-a1"); /* is_Code */
BLITZ_THUNK(_Volume_Control, volume_control_c, "d0-d1/a0-a1");
BLITZ_THUNK(_ChangeTrackerMask, changetrackermask_c, "d0-d1/a0-a1");
BLITZ_THUNK(_maxpatterns, maxpatterns_c, "d1/a0-a1");
BLITZ_THUNK(_inittrackerlib, inittrackerlib_c, "d0-d1/a0-a1");
BLITZ_THUNK(_finittrackerlib, finittrackerlib_c, "d0-d1/a0-a1");

/* ------------------------------------------------- error checks (_runerrors) */

BLITZ_ERRCHK_MESSAGE(msg00, "Tracker: You may only use slots 0-8.");
BLITZ_ERRCHK_MESSAGE(msg01, "Tracker: Cannot load module on top of another.");
BLITZ_ERRCHK_MESSAGE(msg02, "Tracker: Load/Decode module first.");
BLITZ_ERRCHK_MESSAGE(msg03, "Tracker: Decode to an empty slot.");
BLITZ_ERRCHK_MESSAGE(msg04, "Tracker: Stop the module before freeing it.");

/* _slotcheck: CMP #9,d0 (word) */
static void BLITZ_ERRCHK slotcheck_c(ULONG num BL_REG(d0))
{
    if ((UWORD)num >= 9)
        BLITZ_RUNERR(msg00);
}

static void BLITZ_ERRCHK loadcheck_c(ULONG num BL_REG(d0))
{
    slotcheck_c(num);
    if (slot(num)->addr)
        BLITZ_RUNERR(msg01);
}

static void BLITZ_ERRCHK checkused_c(ULONG num BL_REG(d0))
{
    slotcheck_c(num);
    if (!slot(num)->addr)
        BLITZ_RUNERR(msg02);
}

static void BLITZ_ERRCHK decodecheck_c(ULONG num BL_REG(d0))
{
    struct modent *e;

    slotcheck_c(num);
    e = slot(num);
    if (e->flag && e->addr)
        BLITZ_RUNERR(msg03);
}

/* FreeTrackerModule: _slotcheck, and the memory of a loaded or copied
   module (flag 1, 2) that plays (mt_data, mt_Enable) is not freed
   (fixed, #436: the original has only _slotcheck) */
static void BLITZ_ERRCHK freecheck_c(ULONG num BL_REG(d0))
{
    struct modent *e;

    slotcheck_c(num);
    e = slot(num);
    if (e->addr && e->flag && e->addr == ciapart.mt_data && playdata.Enable)
        BLITZ_RUNERR(msg04);
}

BLITZ_ERRCHK_THUNK(_loadcheck, loadcheck_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(_checkused, checkused_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(_decodecheck, decodecheck_c, "d0-d1/a0-a1");
BLITZ_ERRCHK_THUNK(_freecheck, freecheck_c, "d0-d1/a0-a1");
