/*
 * riamosfunclib - RWE userlib 75: "AMOS functions" - memory banks, file
 * and DOS helpers, caches, hardware registers.
 *   CachesOn/CachesOff bitmask   Reboot   Lisa   MemFree   Timer   KeyCode
 *   MakeDir(dir$)   Rename(old$,new$)   FileSize(name$)   ChangeDir dir$
 *   FindVolume(name)   DeviceName$(volumename$)
 *   GTTagValue([tag])   Min(a,b)   Max(a,b)
 *   CopyByte/CopyWord/CopyLong src,dest,n   FillMem address,length[,value]
 *   BlitterDone   WaitBlitter
 *   banks: Reserve(length)|(bank,length[,requirements])  Start(bank)
 *   Length(bank)  Erase bank  EraseAll  NextBank [start]  SwapBank(a,b)
 *   BankLimit [numbanks]  BLoad(name$[,address[,length[,offset[,memtype]]]])
 *   BSave(name$,address/bank[,length])   SaveExec name$,list()
 *
 * C translation of rwelibsrc/AMOSFunclib/func-library7.bb (1996-09-18) in
 * the state of the reference, AmiBlitz3's SVN RIAmosFuncLib.obj
 * (docs/rwelibs/README.md 3.2): the BSS2 binary, which is func-library7
 * with the UnLock in MakeDir that func-library4-6 have and 7 lost, plus
 * the changes of the AmiBlitz3 team - ChangeDir reads the old lock as a
 * long (MOVE.L, func-library7 and BSS2: MOVE.w), DeviceName$ rewritten
 * (registers kept, the task through mp_SigTask, UnLockDosList with the
 * flags of LockDosList, a terminating 0), the help text "(volumename$)".
 * The declarations equal the reference (ctest
 * rwe_declarations_riamosfunclib), the behaviour is compared with it in
 * the emulator (libs/tests/rwe/riamosfunclib.c).  Notes:
 * docs/rwelibs/port/riamosfunclib.md.
 *
 * Banks: two tables of maxbanks longs (default 50) in one memlib
 * globalloc block (MEMF_CLEAR): lenptr[bank] the length, startptr[bank]
 * the address (exec AllocMem).  A number from 0 to maxbanks-1 is a
 * bank, anything else an address (FillMem, BLoad, BSave).  init opens
 * dos.library and allocates the tables; finit makes the directory the
 * first ChangeDir replaced current again, unlocks ChangeDir's lock,
 * frees every bank and the tables, closes dos.library.
 *
 * The short per-call commands are assembler entries without a thunk
 * (speed, tests/perf blist): Start, Length, BankLimit without an
 * argument, FillMem, Min, Max, CopyByte/CopyWord/CopyLong, KeyCode,
 * Timer, Lisa, BlitterDone and WaitBlitter; the rest is C behind thunks
 * that keep d1/a0/a1 (statements also d0) - at least what the original
 * keeps.  The original calls its own routines through ALibJsr (BLoad:
 * FileSize, Reserve, Start, BLoad; Reserve: NextBank, Reserve); here they
 * are plain C calls.  Further assembler: the thunks, the two inline forms
 * of GTTagValue (copied by the compiler).
 *
 * Fixed (intended deviations):
 *   - EraseAll counts the whole long from maxbanks-1 down to 0; the
 *     original counted with DBRA on the low word: with more than 65536
 *     banks only those down to the next multiple of 65536 were freed,
 *     BankLimit 0 ran through 65536 negative banks (#495).
 *   - CopyByte/CopyWord/CopyLong and FillMem copy or fill nothing for a
 *     count of 0 (FillMem also for a negative one, as the copies); the
 *     original tested the count only after the first unit (SUBQ.l/BNE):
 *     2^32 units (#492).
 *   - Reserve(length) returns -1 when every bank is in use; the original
 *     tested the sign of the length, not NextBank's -1, and reserved
 *     "bank -1" (the entry before the start table is the last length,
 *     the one before the length table memlib's header) (#498).
 *   - A bank number is 0 to maxbanks-1 (unsigned compares): Start,
 *     Length, SwapBank and Erase treat a negative one as a free bank,
 *     Reserve(bank,...) returns 0 for a bank outside, NextBank -1 for a
 *     start outside, FillMem/BLoad/BSave take a negative number as an
 *     address.  The original compared signed (a negative bank indexed
 *     before the tables) and Reserve(bank,...) not at all (a bank >=
 *     maxbanks wrote behind the start table) (#484).
 *   - ChangeDir does not test CurrentDir's result (the previous current
 *     directory, which may be 0): the new lock is remembered and the
 *     result is -1; the original returned 0 for a previous directory 0
 *     with the new lock already current and not remembered (#490).
 *   - ChangeDir keeps the current directory it replaces first (the
 *     program's own, also 0); finit makes it current again before it
 *     unlocks the last ChangeDir lock (if the program did not change the
 *     directory itself since), and clears oldlock; BankLimit does not
 *     touch the directory.  The original kept no copy: finit and
 *     BankLimit unlocked the last ChangeDir lock while it was still the
 *     current directory, without clearing oldlock (a second finit or
 *     BankLimit, or the next ChangeDir, unlocked it again) (#491).
 *   - BankLimit n returns the new number of banks, as BankLimit without
 *     an argument; the original returned the address of the new start
 *     table (init's d0) (#483).
 *   - Reserve(length) returns -1 for a negative length, as for its other
 *     failures; the original returned 0, the number of the first bank
 *     (#500).
 *   - NextBank without an argument searches from bank 0 (the manual:
 *     "the first available bank"); the original shared the routine of
 *     the form with an argument and started at whatever d0 held (#497).
 *   - BLoad opens the file before it touches a bank: a file that cannot
 *     be opened leaves the bank as it was; the original erased the bank
 *     and reserved it anew first, and left it so (a bank in use lost its
 *     contents and got the new length, a free bank stayed reserved) (#487).
 *   - BLoad reports a failed read (Read's -1) with 0; the original tested
 *     Read's result for 0 only (#488).
 *   - BLoad(name$) returns -1 for every failure: no bank (Reserve fails)
 *     and a failed load (the bank is erased again), as for an empty or
 *     missing file.  The original returned 0 (the number of the first
 *     bank) when Reserve failed and the bank, left reserved with undefined
 *     contents, when the load failed (#486).
 *   - BSave(name$,bank,length) writes at most the bank's length (the
 *     manual: "If length > bank length, then the length of the bank is
 *     saved instead"); the original wrote that many bytes from the bank's
 *     start, whatever the bank's size (#489).
 *   - MakeDir unlocks the lock CreateDir returns; the original unlocked
 *     whatever CreateDir left in d1 (the dos.library of OS 3.2 leaves the
 *     lock there too, other versions a scratch value: the lock leaked or
 *     garbage was unlocked) (#496).
 *   - DeviceName$ cuts a ":" at the end of its argument only when the
 *     argument is not empty; the original tested the byte before the
 *     argument's 0 also for an empty one and cleared a ":" of the part
 *     of the string expression in front ("X:"+DeviceName$("") gave "X"
 *     and a 0) (#493).
 *   - DeviceName$ returns "" for an entry without a handler (dol_Task,
 *     its task or the task's name 0); the original read through
 *     dol_Task without a check (the long at address 16 as the task, and
 *     the string that leads to) (#494).
 *   - SaveExec returns 0 when the file cannot be created, and 0 without
 *     creating a file for an empty list; the original returned the file
 *     name's address for both, wrote the empty list's tail node as a
 *     hunk, and left the file open for a list whose first pointer is 0
 *     (#501).
 *   - SaveExec counts only the code hunks it writes: the header's table
 *     size and the hunk number of each RELOC32 block (the hunk's own
 *     index among them); the original counted every item, also the
 *     skipped symbol and other ones (#502).
 *   - SaveExec writes a loadable executable for any number of code
 *     hunks: the header with last hunk = n-1 and one size per hunk, a
 *     HUNK_END behind every hunk; a list without code items writes no
 *     file (0).  The original wrote one size slot (the sum, last hunk 0)
 *     and one HUNK_END behind all hunks: with two or more code hunks
 *     LoadSeg refused the file (#503).
 *   - FindVolume returns -1 when FindDosEntry finds the name and 0
 *     otherwise, as the manual documents; the original returned the
 *     DosList entry, taken after UnLockDosList (#1082).
 *   - FindVolume, DeviceName$, CachesOn, CachesOff and Reboot work on
 *     Kickstart 1.x; the original called LockDosList, FindDosEntry,
 *     UnLockDosList (dos V36), CacheControl and ColdReboot (exec V36)
 *     without a version check, a crash there.  Below V36 the DOS device
 *     list is walked under Forbid (blitzdos.h), the cache commands return
 *     0, Reboot runs Commodore's reset routine for Kickstarts before 2.0
 *     (#1145).
 * Not defects: SaveExec stops at the node whose next is 0 - the list is
 * Exec-style, so that is the header's tail (lh_Tail), not an item, and
 * every item is written (an empty list, whose head is the tail, is
 * tested first, #501); init and BankLimit do not check globalloc's
 * result, but memlib raises "Out of Memory" itself; DeviceName$ takes the
 * name from the string space (a3), not from d0, but in compiled code d0
 * always is the argument at a3 (#493).  Documented
 * behaviour, not a defect: Reserve(bank,...) and BLoad into a bank erase
 * a bank in use before the new allocation, also when that fails (the
 * manual: "If the bank does exist, Blitz will erase the bank from memory,
 * and allocate a new one"; the other order would need the memory of
 * both banks at once) (#499); BLoad's error check (bloadchk) starts with
 * an RTS, switched off on purpose: BLoad reports a missing file with the
 * result 0, as the manual says, instead of stopping a program that tests
 * it with "Unable to load file!" (#485).
 */
#include "blitzlib.h"
#include "blitzobj.h"
#include "blitzexec.h"
#include "blitzdos.h"
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/doshunks.h>
#define __NOLIBBASE__
#define DOS_BASE_NAME dos
#include <proto/dos.h>
#undef __NOLIBBASE__

/* entry points (thunks and asm, below) */
void _cacheon(void), _cacheoff(void), _reboot(void), _lisa(void);
void _makedir(void), _rename(void), _memfree(void), riamosfunclib_gttags(void);
void _gttags2(void), _timer(void), _min(void), _max(void), _copybyte(void);
void _copyword(void), _copylong(void), _filesize(void), _bload4(void);
void _bload1(void), _bload0(void), _bload(void), _bload2(void), _bsave2(void);
void _bsave(void), _start(void), _length(void), _erase(void), _eraseall(void);
void _allocmem2(void), _allocmem1(void), riamosfunclib_allocmem(void);
void _findfreebank(void), _nextbank0(void), _fillmemzeros(void), _fillmem(void), _keycode(void);
void _blitdone(void), _blitwait(void), riamosfunclib_finddev(void);
void _swapbank(void), _getdevname(void), _cd(void), _banklimit(void);
void _getbanklimit(void), _saveexec(void), riamosfunclib_libinit(void);
void riamosfunclib_libfinit(void);
static void bloadchk(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !libheader {#riamosfunclib,init,0,finit,errors} */
BLITZ_LIBHEADER(LIB_riamosfunclib, init, BL_NORET, finit, BLITZ_ERROR_AREA);

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_cacheon, 0, 0);
BLITZ_NAME("CachesOn", "bitmask");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_reboot, 0, 0);
BLITZ_NAME("Reboot", " -- performs a cold reboot");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_lisa, 0, 0);
BLITZ_NAME("Lisa", " -- returns Lisa chip version");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_STRING);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_makedir), 0, 0);
BLITZ_NAME("MakeDir", "(dirname$)");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_STRING, BL_STRING);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_rename), 0, 0);
BLITZ_NAME("Rename", "(oldfilename$,newfilename$)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_memfree, 0, 0);
BLITZ_NAME("MemFree", "");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_gttags2, 0, 0);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(riamosfunclib_gttags, 0, 0);
BLITZ_NAME("GTTagValue", "([tagvalue])");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_timer, 0, 0);
BLITZ_NAME("Timer", "");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_min, 0, 0);
BLITZ_NAME("Min", "(a,b)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_copybyte, 0, 0);
BLITZ_NAME("CopyByte", "sourceaddr,destaddr,bytes");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_copyword, 0, 0);
BLITZ_NAME("CopyWord", "sourceaddr,destaddr,words");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_copylong, 0, 0);
BLITZ_NAME("CopyLong", "sourceaddr,destaddr,longs");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_max, 0, 0);
BLITZ_NAME("Max", "(a,b)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_STRING);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_filesize), 0, 0);
BLITZ_NAME("FileSize", "(filename$)");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_STRING);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_bload4), bloadchk, 0);
BLITZ_ARGS(BL_STRING, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_bload1), bloadchk, 0);
BLITZ_ARGS(BL_STRING, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_bload0), bloadchk, 0);
BLITZ_ARGS(BL_STRING, BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_bload), bloadchk, 0);
BLITZ_ARGS(BL_STRING, BL_LONG, BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_bload2), bloadchk, 0);
BLITZ_NAME("BLoad", "(filename$,[address,[,length,[offset,[memtype]]]])");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_STRING, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_bsave2), 0, 0);
BLITZ_ARGS(BL_STRING, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_bsave), 0, 0);
BLITZ_NAME("BSave", "(filename$,address/bank[,length])");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_start, 0, 0);
BLITZ_NAME("Start", "(bank)");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_length, 0, 0);
BLITZ_NAME("Length", "(bank)");

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_erase, 0, 0);
BLITZ_NAME("Erase", "bank");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_eraseall, 0, 0);
BLITZ_NAME("EraseAll", "");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_allocmem2, 0, 0);
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_allocmem1, 0, 0);
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(riamosfunclib_allocmem, 0, 0);
BLITZ_NAME("Reserve", "(length)|(bank,length[,requirements])");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_nextbank0, 0, 0);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_findfreebank, 0, 0);
BLITZ_NAME("NextBank", "[startbank]");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_cacheoff, 0, 0);
BLITZ_NAME("CachesOff", "bitmask");

BLITZ_NULLSUB(0, 0, 0);

BLITZ_ASTATEMENT();
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_fillmemzeros, 0, 0);
BLITZ_ARGS(BL_LONG, BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_fillmem, 0, 0);
BLITZ_NAME("FillMem", "address,length[,value]");

BLITZ_AFUNCTION(BL_WORD);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_keycode, 0, 0);
BLITZ_NAME("KeyCode", "");

BLITZ_NULLSUB(0, 0, 0);

BLITZ_NULLSUB(0, 0, 0);

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_blitdone, 0, 0);
BLITZ_NAME("BlitterDone", "");

BLITZ_ASTATEMENT();
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_blitwait, 0, 0);
BLITZ_NAME("WaitBlitter", "");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(riamosfunclib_finddev), 0, 0);
BLITZ_NAME("FindVolume", "(volumename)");

BLITZ_NULLSUB(0, 0, 0);

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_swapbank, 0, 0);
BLITZ_NAME("SwapBank", "(sourcebank,destbank)");

/* AmiBlitz3: "(volumename$)" (func-library7 and BSS2: "volumename$") */
BLITZ_AFUNCTION(BL_STRING);
BLITZ_ARGS(BL_STRING);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_getdevname), 0, 0);
BLITZ_NAME("DeviceName$", "(volumename$)");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_STRING);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_cd), 0, 0);
BLITZ_NAME("ChangeDir", "dir$");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_banklimit, 0, 0);
BLITZ_ARGS0();
BLITZ_LIBS0();
BLITZ_SUBS(_getbanklimit, 0, 0);
BLITZ_NAME("BankLimit", "[numbanks]");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_STRING, BL_ARRAY);
BLITZ_LIBS0();
BLITZ_SUBS(BLITZ_AMIGAONLY(_saveexec), 0, 0);
BLITZ_NAME("SaveExec", "filename$,list()");

BLITZ_NULLSUB_AT(finit, riamosfunclib_libfinit, 0, 0);
BLITZ_NULLSUB_AT(init, riamosfunclib_libinit, 0, 0);

BLITZ_LIBFIN();

#define FIBSIZE 264             /* AllocMem'd for Examine (no AllocDosObject:
                                   OS 1.3, see the source's header) */

/* the bank tables and their size (used: the assembler entries read them) */
static ULONG *lenptr __attribute__((used)), *startptr __attribute__((used));
static LONG maxbanks __attribute__((used)) = 50;
static BPTR oldlock;                    /* ChangeDir's current directory */
static BPTR startdir;                   /* the one the first ChangeDir replaced */
static BOOL startkept;                  /* startdir is set (it may be 0) */
static struct DosLibrary *dosbase_;     /* _dosbase */
static const char dosname[] = "dos.library";
static BPTR fh;                         /* SaveExec's file */
static ULONG hunkbuff[8];

/* the table entry of bank n: offset n*4 (ASL.l #2, a long addition) */
#define ENTRY(tab, n) (*(ULONG *)((ULONG)(tab) + ((ULONG)(n) << 2)))

/* n is a bank: 0 to maxbanks-1.  Fixed (#484): the original compared
   signed, a negative number was a bank before the tables */
#define ISBANK(n) ((ULONG)(n) < (ULONG)maxbanks)

/* ------------------------------------------------------------- banks */

/* the address and the length of a bank, 0 for a free bank or a number
   outside 0..maxbanks-1 (fixed, #484: the original compared signed and
   read before the tables for a negative one); the commands Start and
   Length are the assembler entries further down */
static inline ULONG start_c(LONG bank)
{
    if (!ISBANK(bank))
        return 0;
    return ENTRY(startptr, bank);
}

static inline ULONG length_c(LONG bank)
{
    if (!ISBANK(bank))
        return 0;
    return ENTRY(lenptr, bank);
}

/* eraseit: free the bank, clear both entries */
static void eraseit(LONG bank)
{
    APTR mem = (APTR)ENTRY(startptr, bank);
    ULONG len;

    ENTRY(startptr, bank) = 0;
    len = ENTRY(lenptr, bank);
    ENTRY(lenptr, bank) = 0;
    FreeMem(mem, len);
}

/* empty: AllocMem(len, flags) into the bank, -1 / 0 */
static BB_BOOL newbank(LONG bank, ULONG len, ULONG flags)
{
    APTR mem = AllocMem(len, flags);

    if (!mem)
        return BB_FALSE;
    ENTRY(startptr, bank) = (ULONG)mem;
    ENTRY(lenptr, bank) = len;
    return BB_TRUE;
}

/**
 * @brief Erase bank: frees a bank (FreeMem) if it is in use.
 *
 * Nothing for a number that is no bank (Start gives 0; fixed, #484: the
 * original freed an "entry" before the tables for a negative one).
 * @param bank  d0: the bank
 * Returns nothing (all registers kept).
 */
static void BLITZ_ROUTINE erase_c(LONG bank BL_REG(d0))
{
    if (start_c(bank))
        eraseit(bank);
}

/**
 * @brief EraseAll: frees every bank in use, from maxbanks-1 down to 0.
 *
 * Fixed (#495): the count is the whole long; the original counted with
 * DBRA on the low word - with more than 65536 banks only those down to
 * the next multiple of 65536 were freed, BankLimit 0 ran through 65536
 * negative banks.
 * Returns nothing (all registers kept).
 */
static void BLITZ_ROUTINE eraseall_c(void)
{
    LONG n;

    for (n = maxbanks - 1; n >= 0; n--)
        if (start_c(n))
            eraseit(n);
}

/**
 * @brief Reserve(bank,length,requirements): allocates a bank (exec
 * AllocMem).
 *
 * A bank in use is erased first, also when the new allocation fails
 * (#499).  Fixed (#484): 0 for a bank outside 0..maxbanks-1; the
 * original did not check - bank >= maxbanks wrote behind the start
 * table, a negative bank before the tables.
 * @param bank   d0: the bank
 * @param len    d1: the length
 * @param flags  d2: the memory requirements (MEMF_...)
 * @return d0: -1 if allocated, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE allocmem_c(LONG bank BL_REG(d0), ULONG len BL_REG(d1),
                                        ULONG flags BL_REG(d2))
{
    if (!ISBANK(bank))
        return BB_FALSE;                        /* fixed (#484) */
    if (start_c(bank))
        eraseit(bank);
    return newbank(bank, len, flags);
}

/**
 * @brief Reserve(bank,length): as above with MEMF_PUBLIC.
 * @param bank  d0: the bank
 * @param len   d1: the length
 * @return d0: -1 if allocated, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE allocmem1_c(LONG bank BL_REG(d0), ULONG len BL_REG(d1))
{
    return allocmem_c(bank, len, MEMF_PUBLIC);
}

/**
 * @brief NextBank [startbank]: the first free bank from startbank on.
 *
 * Fixed (#484): -1 for a start outside 0..maxbanks-1; the original
 * compared signed and searched from a negative start before the tables.
 * @param bank  d0: startbank
 * @return d0: the bank, -1 if none is free
 */
static ULONG BLITZ_ROUTINE findfreebank_c(LONG bank BL_REG(d0))
{
    for (; ISBANK(bank); bank++)
        if (!start_c(bank))
            return (ULONG)bank;
    return (ULONG)-1;
}

/**
 * @brief NextBank: the first free bank (from bank 0).
 *
 * Fixed (#497): the original used findfreebank for this form too and
 * started at whatever d0 held.
 * @return d0: the bank, -1 if none is free
 */
static ULONG BLITZ_ROUTINE nextbank0_c(void)
{
    return findfreebank_c(0);
}

/**
 * @brief Reserve(length): allocates the next free bank (NextBank from 0,
 * MEMF_PUBLIC).
 *
 * Fixed (#498): -1 when every bank is in use; the original tested only
 * the sign of the length and reserved "bank -1".  Fixed (#500): -1 for a
 * negative length; the original returned 0, a bank number.
 * @param len  d0: the length
 * @return d0: the bank number, -1 for a negative length, if no bank is
 *         free or if AllocMem fails
 */
static ULONG BLITZ_ROUTINE allocmem2_c(LONG len BL_REG(d0))
{
    ULONG bank = findfreebank_c(0);

    if (len < 0)
        return (ULONG)-1;                       /* fixed (#500) */
    if ((LONG)bank < 0)
        return (ULONG)-1;                       /* fixed (#498) */
    if (!allocmem1_c((LONG)bank, (ULONG)len))
        return (ULONG)-1;
    return bank;
}

/**
 * @brief SwapBank(sourcebank,destbank): exchanges two banks (address and
 * length).
 *
 * Both must have a length (a number that is no bank has none; fixed,
 * #484: the original indexed before the tables for a negative one).
 * @param a  d0: sourcebank
 * @param b  d1: destbank
 * @return d0: -1 if swapped, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE swapbank_c(LONG a BL_REG(d0), LONG b BL_REG(d1))
{
    ULONG t;

    if (!length_c(a) || !length_c(b))
        return BB_FALSE;
    t = ENTRY(lenptr, a);
    ENTRY(lenptr, a) = ENTRY(lenptr, b);
    ENTRY(lenptr, b) = t;
    t = ENTRY(startptr, a);
    ENTRY(startptr, a) = ENTRY(startptr, b);
    ENTRY(startptr, b) = t;
    return BB_TRUE;
}

/* ---------------------------------------------------------- init/finit */

/**
 * @brief init: opens dos.library and allocates the bank tables.
 *
 * One memlib globalloc block (MEMF_CLEAR) of 2 * maxbanks longs: the
 * lengths, then the start addresses.  The result is not checked (memlib
 * raises "Out of Memory" itself).
 * @return d0: the start table
 */
static ULONG BLITZ_ROUTINE libinit_c(void)
{
    struct bl_regs r = { .d0 = (ULONG)maxbanks << 3, .d1 = MEMF_CLEAR };

    dosbase_ = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)dosname, 0);
    lenptr = (ULONG *)BLITZ_ALIBJSR(TOK_globalloc, r);  /* unchecked: memlib raises Out of Memory */
    startptr = (ULONG *)((ULONG)lenptr + ((ULONG)maxbanks << 2));
    return (ULONG)startptr;
}

/* the banks part of finit (also BankLimit): every bank and the tables
   freed, dos.library closed */
static void finitbanks(void)
{
    struct bl_regs r = { 0 };

    eraseall_c();
    r.a1 = (ULONG)lenptr;
    r.d0 = (ULONG)maxbanks << 3;
    BLITZ_ALIBJSR(TOK_globfree, r);
    CloseLibrary(&dosbase_->dl_lib);
}

/**
 * @brief finit: makes the directory the first ChangeDir replaced current
 * again, unlocks ChangeDir's lock, frees every bank and the tables, closes
 * dos.library.
 *
 * If the current directory is not ChangeDir's lock (the program changed
 * it itself), it stays.  Fixed (#491): the original unlocked the lock
 * while it was still the current directory and did not clear oldlock.
 */
static void BLITZ_ROUTINE libfinit_c(void)
{
    struct DosLibrary *dos = dosbase_;
    BPTR cur;

    if (startkept) {
        cur = CurrentDir(startdir);
        if (cur != oldlock)
            CurrentDir(cur);                    /* the program's own choice */
        startkept = FALSE;
    }
    if (oldlock) {
        UnLock(oldlock);
        oldlock = 0;
    }
    finitbanks();
}

/**
 * @brief BankLimit numbanks: a new number of banks - finit (every bank
 * freed), the new number, init.
 *
 * Fixed (#483): returns the new number of banks; the original returned
 * the address of the new start table (init's d0).  Fixed (#491): the current directory and ChangeDir's lock stay;
 * the original unlocked the lock as finit does, while it was current.
 * @param n  d0: numbanks
 * @return d0: numbanks
 */
static ULONG BLITZ_ROUTINE banklimit_c(LONG n BL_REG(d0))
{
    finitbanks();
    maxbanks = n;
    libinit_c();
    return (ULONG)maxbanks;                     /* fixed (#483) */
}

/* -------------------------------------------------------------- files */

/**
 * @brief FileSize(filename$): the size of a file.
 *
 * fib_Size of Examine (its result unchecked) into an AllocMem'd
 * FileInfoBlock.
 * @param name  d0: filename$
 * @return d0: the size, 0 without a lock or memory
 */
static ULONG BLITZ_ROUTINE filesize_c(CONST_STRPTR name BL_REG(d0))
{
    struct DosLibrary *dos = dosbase_;
    struct FileInfoBlock *fib = AllocMem(FIBSIZE, MEMF_CLEAR);
    BPTR lock;
    ULONG size = 0;

    if (!fib)
        return 0;
    lock = Lock(name, ACCESS_READ);
    if (lock) {
        Examine(lock, fib);
        UnLock(lock);
        size = (ULONG)fib->fib_Size;
    }
    FreeMem(fib, FIBSIZE);
    return size;
}

/**
 * @brief BLoad(filename$,address,length,offset,memtype): loads a file (or
 * a part of it) to an address or into a bank.
 *
 * Length 0 = the file's size (0 for an empty or missing file).  A number
 * from 0 to maxbanks-1 is a bank: erased and reserved anew with that
 * length and memtype (#499); anything else is an address (fixed, #484: the
 * original compared signed).  The file is opened first: one that cannot
 * be opened leaves the bank as it was (fixed, #487: the original erased
 * and reserved the bank first and left it so).  A failed read (Read's
 * -1) is 0 (fixed, #488: the original tested for 0 only; a short read
 * stays success: a length beyond the file is a valid call).  The error
 * check is switched off (#485, not a defect: see bloadchk).
 * @param name     d0: filename$
 * @param adr      d1: the address or bank
 * @param len      d2: the number of bytes
 * @param offset   d3: the start in the file (0 = from the start)
 * @param memtype  d4: the memory type of a bank
 * @return d0: -1 if something was read, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE bload2_c(CONST_STRPTR name BL_REG(d0), ULONG adr BL_REG(d1),
                                      ULONG len BL_REG(d2), LONG offset BL_REG(d3),
                                      ULONG memtype BL_REG(d4))
{
    struct DosLibrary *dos = dosbase_;
    BPTR file;
    LONG got;

    if (!len) {
        len = filesize_c(name);
        if (!len)
            return BB_FALSE;
    }
    file = Open(name, MODE_OLDFILE);            /* fixed (#487): before the bank */
    if (!file)
        return BB_FALSE;
    if (ISBANK(adr)) {
        LONG bank = (LONG)adr;
        if (length_c(bank))
            eraseit(bank);
        if (!newbank(bank, len, memtype)) {
            Close(file);
            return BB_FALSE;
        }
        adr = start_c(bank);
    }
    if (offset)
        Seek(file, offset, OFFSET_BEGINNING);
    got = Read(file, (APTR)adr, (LONG)len);
    Close(file);
    return got > 0 ? BB_TRUE : BB_FALSE;        /* fixed (#488): -1 failed */
}

/**
 * @brief BLoad(filename$,address,length,offset): as above, memtype 0.
 * @param name    d0: filename$
 * @param adr     d1: the address or bank
 * @param len     d2: the number of bytes (0 = the file's size)
 * @param offset  d3: the start in the file
 * @return d0: -1 if something was read, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE bload_c(CONST_STRPTR name BL_REG(d0), ULONG adr BL_REG(d1),
                                     ULONG len BL_REG(d2), LONG offset BL_REG(d3))
{
    return bload2_c(name, adr, len, offset, 0);
}

/**
 * @brief BLoad(filename$,address,length): as above from the start of the
 * file, memtype 0.
 * @param name  d0: filename$
 * @param adr   d1: the address or bank
 * @param len   d2: the number of bytes (0 = the file's size)
 * @return d0: -1 if something was read, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE bload0_c(CONST_STRPTR name BL_REG(d0), ULONG adr BL_REG(d1),
                                      ULONG len BL_REG(d2))
{
    return bload2_c(name, adr, len, 0, 0);
}

/**
 * @brief BLoad(filename$,address): the whole file to an address or into a
 * bank (memtype 0).
 * @param name  d0: filename$
 * @param adr   d1: the address or bank
 * @return d0: -1 if something was read, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE bload1_c(CONST_STRPTR name BL_REG(d0), ULONG adr BL_REG(d1))
{
    return bload2_c(name, adr, 0, 0, 0);
}

/**
 * @brief BLoad(filename$): loads a file into a new bank (Reserve(length)).
 *
 * Fixed (#486): -1 when Reserve fails, and when the load fails (the bank
 * is erased); the original returned 0 for the first and the bank, still
 * reserved, for the second.
 * @param name  d0: filename$
 * @return d0: the bank, -1 for failure (an empty or missing file, no bank
 *         free or no memory, the load failed)
 */
static ULONG BLITZ_ROUTINE bload4_c(CONST_STRPTR name BL_REG(d0))
{
    ULONG size = filesize_c(name), bank;

    if (!size)
        return (ULONG)-1;
    bank = allocmem2_c((LONG)size);
    if ((LONG)bank < 0)
        return (ULONG)-1;                       /* fixed (#486) */
    if (!bload1_c(name, start_c((LONG)bank))) {
        erase_c((LONG)bank);                    /* fixed (#486) */
        return (ULONG)-1;
    }
    return bank;
}

/**
 * @brief BSave(filename$,address/bank,length): writes memory (or a bank)
 * to a file.
 *
 * A number from 0 to maxbanks-1 is a bank, anything else an address
 * (fixed, #484: the original compared signed).  Length 0 = the bank's
 * length (an address without a length: 0); a length beyond the bank's is
 * the bank's (fixed, #489: the original wrote that many bytes from the
 * bank's start, whatever the bank's size).
 * @param name  d0: filename$
 * @param adr   d1: the address or bank
 * @param len   d2: the number of bytes
 * @return d0: -1 if written, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE bsave_c(CONST_STRPTR name BL_REG(d0), ULONG adr BL_REG(d1),
                                     ULONG len BL_REG(d2))
{
    struct DosLibrary *dos = dosbase_;
    BPTR file;
    LONG put;

    if (!len) {
        if (!ISBANK(adr))
            return BB_FALSE;
        len = length_c((LONG)adr);
    }
    if (ISBANK(adr)) {
        if (len > length_c((LONG)adr))
            len = length_c((LONG)adr);          /* fixed (#489) */
        adr = start_c((LONG)adr);
        if (!adr)
            return BB_FALSE;
    }
    file = Open(name, MODE_NEWFILE);
    if (!file)
        return BB_FALSE;
    put = Write(file, (APTR)adr, (LONG)len);
    Close(file);
    return put < 0 ? BB_FALSE : BB_TRUE;
}

/**
 * @brief BSave(filename$,bank): writes a whole bank (an address: nothing).
 * @param name  d0: filename$
 * @param adr   d1: the bank
 * @return d0: -1 if written, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE bsave2_c(CONST_STRPTR name BL_REG(d0), ULONG adr BL_REG(d1))
{
    return bsave_c(name, adr, 0);
}

/**
 * @brief MakeDir(dirname$): creates a directory (dos CreateDir) and gives
 * its lock back.
 *
 * Fixed (#496): the lock CreateDir returns is unlocked; the original
 * unlocked whatever CreateDir left in d1 (JSR _CreateDir : TST.l d0 :
 * BEQ oops : JSR _UnLock; OS 3.2 leaves the lock in d1 as well).
 * @param name  d0: dirname$
 * @return d0: -1 if created, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE makedir_c(CONST_STRPTR name BL_REG(d0))
{
    struct DosLibrary *dos = dosbase_;
    BPTR lock = CreateDir(name);

    if (!lock)
        return BB_FALSE;
    UnLock(lock);                               /* fixed (#496) */
    return BB_TRUE;
}

/**
 * @brief Rename(oldfilename$,newfilename$): renames a file (dos Rename).
 * @param from  d0: oldfilename$
 * @param to    d1: newfilename$
 * @return d0: dos.library's result (DOSTRUE / 0)
 */
static ULONG BLITZ_ROUTINE rename_c(CONST_STRPTR from BL_REG(d0), CONST_STRPTR to BL_REG(d1))
{
    struct DosLibrary *dos = dosbase_;

    return (ULONG)Rename(from, to);
}

/**
 * @brief ChangeDir dir$: makes a directory the current one
 * (CurrentDir(Lock(dir$))).
 *
 * The previous ChangeDir lock is unlocked (AmiBlitz3: MOVE.L oldlock -
 * func-library7 and BSS2 tested and unlocked the word MOVE oldlock,d1
 * left in d1).  The directory the first call replaces (the program's own)
 * is kept for finit (fixed, #491: the original dropped it).  Fixed (#490): CurrentDir's result is not tested (0 is a
 * valid current directory); the original returned 0 for it, with the
 * new lock current but not remembered.
 * @param name  d0: dir$
 * @return d0: -1 if changed, 0 if not
 */
static BB_BOOL BLITZ_ROUTINE cd_c(CONST_STRPTR name BL_REG(d0))
{
    struct DosLibrary *dos = dosbase_;
    BPTR lock = Lock(name, ACCESS_READ), cur;

    if (!lock)
        return BB_FALSE;
    cur = CurrentDir(lock);                     /* fixed (#490): not tested */
    if (!startkept) {
        startdir = cur;                         /* fixed (#491) */
        startkept = TRUE;
    }
    if (oldlock)
        UnLock(oldlock);
    oldlock = lock;
    return BB_TRUE;
}

#define LDF_FINDVOLUME (LDF_READ | LDF_DEVICES | LDF_VOLUMES | LDF_ASSIGNS | LDF_ENTRY)

/**
 * @brief FindVolume(volumename): whether a device, volume or assign of
 * that name is present (FindDosEntry).
 *
 * Fixed (#1082): -1 for a name that is present, as the manual documents;
 * the original returned the entry's address, an entry of the list after
 * UnLockDosList.  Fixed (#1145): below dos.library V36 (no LockDosList)
 * the device list of DosInfo is walked under Forbid; the original called
 * the V36 functions there, a crash on Kickstart 1.x.
 * @param name  d0: the name (without ":")
 * @return d0: -1 if found, 0 if not
 */
static ULONG BLITZ_ROUTINE finddev_c(CONST_STRPTR name BL_REG(d0))
{
    struct DosLibrary *dos = dosbase_;
    struct DosList *dl;

    if (dos->dl_lib.lib_Version < 36) {         /* fixed (#1145) */
        Forbid();
        dl = bl_finddosentry_v34(dos, (const UBYTE *)name,
                                 LDF_DEVICES | LDF_VOLUMES | LDF_ASSIGNS);
        Permit();
        return dl ? (ULONG)-1 : 0;
    }
    dl = LockDosList(LDF_FINDVOLUME);
    if (!dl)
        return 0;
    dl = FindDosEntry(dl, name, LDF_FINDVOLUME);
    UnLockDosList(LDF_FINDVOLUME);
    return dl ? (ULONG)-1 : 0;                  /* fixed (#1082): not dl */
}

/* DeviceName$'s result: the name of dl's handler task with ":" and a 0
   over the argument at a3 (blitz_string); its length, 0 for no entry or
   an entry without a handler task (fixed, #494) */
static ULONG devname(const struct DosList *dl)
{
    const UBYTE *s;
    ULONG n = 0;

    if (!dl || !dl->dol_Task || !dl->dol_Task->mp_SigTask)
        return 0;                               /* fixed (#494): no handler */
    s = (const UBYTE *)((struct Task *)dl->dol_Task->mp_SigTask)->tc_Node.ln_Name;
    if (!s)
        return 0;
    do
        n++;
    while ((*blitz_string++ = *s++) != 0);
    blitz_string[-1] = ':';
    *blitz_string = 0;
    return n;
}

/**
 * @brief DeviceName$(volumename$): the name of the handler task of a
 * device or volume, with ":" (AmiBlitz3's version).
 *
 * A ":" at the end of the argument is cut; the result is written over the
 * argument (a3 = its start, the length below a2), with a terminating 0.
 * The name is taken from the string space (a3), not from d0 (the same
 * string in compiled code).  Fixed (#493): the ":" test only for an
 * argument that is not empty; the original tested -2(a3) also for an
 * empty one, a byte of the expression in front.  Fixed (#494): "" for
 * an entry without a handler task (or name); the original read through
 * dol_Task without a check.  Fixed (#1145): below dos.library V36 (no
 * LockDosList) the device list of DosInfo is walked and the name copied
 * under Forbid; the original called the V36 functions there, a crash on
 * Kickstart 1.x.
 * @param lens  a2: the argument stack, the argument's length at -4(a2)
 * @return d0: the length of the name, 0 ("") if not found
 */
static ULONG BLITZ_ROUTINE getdevname_c(const ULONG *lens BL_REG(a2))
{
    struct DosLibrary *dos = dosbase_;
    struct DosList *dl;
    UBYTE *end = blitz_string - 2;      /* a3 */
    ULONG n;

    if (lens[-1] && *end == ':')                /* fixed (#493): not for "" */
        *end = 0;
    end++;
    blitz_string = end - lens[-1];
    if (dos->dl_lib.lib_Version < 36) {         /* fixed (#1145) */
        Forbid();
        dl = bl_finddosentry_v34(dos, blitz_string, LDF_DEVICES | LDF_VOLUMES);
        n = devname(dl);
        Permit();
        return n;
    }
    dl = LockDosList(LDF_READ | LDF_DEVICES | LDF_VOLUMES);
    if (!dl)
        return 0;
    dl = FindDosEntry(dl, blitz_string, LDF_DEVICES | LDF_VOLUMES);
    UnLockDosList(LDF_READ | LDF_DEVICES | LDF_VOLUMES);
    return devname(dl);
}

/* ------------------------------------------------------------ SaveExec */

/* NEWTYPE .hunk, behind the list node (next.l, prev.l) */
struct hunkitem {
    struct hunkitem *next, *prev;
    UWORD hunktype;
    ULONG hunkloc, hunklen, reloc, reloclen, flags;
} BL_PACKED;

/* the 32 bytes in front of a Blitz list array (linklistlib): struct
   bb_listhead (blitzobj.h) - the current item, the lists of the used and
   the free items, "lIsT" */

/* the size of a code item in longs (its length rounded up) */
static ULONG hunklongs(const struct hunkitem *h)
{
    ULONG bytes = h->hunklen;

    if (bytes & 3)
        bytes = (bytes & ~3UL) + 4;
    return (ULONG)((LONG)bytes >> 2);
}

/* execinit: the file and its HUNK_HEADER - no resident libraries, the
   table size n, first hunk 0, last n-1, one size per code item of the
   list from h on (fixed, #503: the original wrote one size slot, the
   sum, and last 0); -1 / 0 */
static ULONG execinit(CONST_STRPTR name, const struct hunkitem *h, ULONG n)
{
    struct DosLibrary *dos = dosbase_;
    BPTR file = Open(name, MODE_NEWFILE);

    if (!file)
        return 0;
    fh = file;
    hunkbuff[0] = HUNK_HEADER;
    hunkbuff[1] = 0;
    hunkbuff[2] = n;
    hunkbuff[3] = 0;
    hunkbuff[4] = n - 1;
    Write(fh, hunkbuff, 20);
    for (; h->next; h = h->next)
        if (h->hunktype == HUNK_CODE) {
            hunkbuff[0] = hunklongs(h);
            Write(fh, hunkbuff, 4);
        }
    return (ULONG)-1;
}

/* docode: HUNK_CODE (with the memory flags), longs, the data rounded up
   to longs, RELOC32 if there are relocations, HUNK_END (fixed, #503: the
   original wrote one HUNK_END behind all hunks) */
static void docode(const struct hunkitem *h, ULONG num)
{
    struct DosLibrary *dos = dosbase_;
    ULONG longs = hunklongs(h), n;

    hunkbuff[0] = HUNK_CODE | h->flags;
    hunkbuff[1] = longs;
    Write(fh, hunkbuff, 8);
    Write(fh, (APTR)h->hunkloc, (LONG)(longs << 2));
    if (h->reloc) {
        n = (ULONG)((LONG)h->reloclen >> 2);
        hunkbuff[0] = HUNK_RELOC32;
        hunkbuff[1] = n;
        hunkbuff[2] = num;                      /* its own index among the code hunks */
        Write(fh, hunkbuff, 12);
        Write(fh, (APTR)h->reloc, (LONG)(n << 2));
        hunkbuff[0] = 0;
        Write(fh, hunkbuff, 4);
    }
    hunkbuff[0] = HUNK_END;
    Write(fh, hunkbuff, 4);
}

/**
 * @brief SaveExec filename$,list(): writes an executable from a Blitz list
 * of NEWTYPE .hunk (code hunks with RELOC32).
 *
 * Fixed (#501): 0 for a file that cannot be made, and for an empty list
 * (tested before the file is created); the original returned the name's
 * address, wrote an empty list's tail node as a hunk and left the file
 * open for a first pointer 0.  Fixed (#502): only the code hunks written
 * are counted (table size, RELOC32 hunk numbers); the original counted the
 * skipped items too.  Fixed (#503): the header has last = n-1 and one
 * size per hunk, every hunk its HUNK_END; a list without code items
 * writes no file.  The original wrote one size slot (the sum, last 0) and
 * one HUNK_END behind all hunks.
 * @param name  d0: filename$
 * @param list  d1: the list array (its header in front of it)
 * @return d0: -1; 0 if list() is no list, empty or without code items, or
 *         the file cannot be made
 */
static ULONG BLITZ_ROUTINE saveexec_c(CONST_STRPTR name BL_REG(d0), const UBYTE *list BL_REG(d1))
{
    const struct bb_listhead *lh = (const struct bb_listhead *)(list - sizeof(struct bb_listhead));
    struct DosLibrary *dos = dosbase_;
    const struct hunkitem *h, *p;
    ULONG num = 0, n = 0;

    if (lh->id != BB_LISTID)
        return 0;
    h = (const struct hunkitem *)lh->used.mlh_Head;
    if (!h || !h->next)
        return 0;                               /* fixed (#501): empty */
    for (p = h; p->next; p = p->next)           /* fixed (#503): counted first */
        if (p->hunktype == HUNK_CODE)
            n++;
    if (!n)
        return 0;                               /* no code hunk: no file */
    if (!execinit(name, h, n))
        return 0;                               /* fixed (#501) */
    for (; h->next; h = h->next)
        if (h->hunktype == HUNK_CODE)
            docode(h, num++);                   /* fixed (#502): code hunks only */
    Close(fh);
    return (ULONG)-1;
}

/* ------------------------------------------------- exec and hardware */

/**
 * @brief CachesOn bitmask: switches caches on (exec
 * CacheControl(bitmask,bitmask)).
 *
 * Fixed (#1145): below exec V36 (no CacheControl) 0, nothing switched;
 * the original called CacheControl there, a crash on Kickstart 1.x.
 * @param mask  d0: the CACRF_ bits
 * @return d0: the old cache bits, 0 below exec V36
 */
static ULONG BLITZ_ROUTINE cacheon_c(ULONG mask BL_REG(d0))
{
    if (SysBase->LibNode.lib_Version < 36)      /* fixed (#1145) */
        return 0;
    return CacheControl(mask, mask);
}

/**
 * @brief CachesOff bitmask: switches caches off (exec
 * CacheControl(0,bitmask)).
 *
 * Fixed (#1145): below exec V36 (no CacheControl) 0, nothing switched;
 * the original called CacheControl there, a crash on Kickstart 1.x.
 * @param mask  d0: the CACRF_ bits
 * @return d0: the old cache bits, 0 below exec V36
 */
static ULONG BLITZ_ROUTINE cacheoff_c(ULONG mask BL_REG(d0))
{
    if (SysBase->LibNode.lib_Version < 36)      /* fixed (#1145) */
        return 0;
    return CacheControl(0, mask);
}

/* Commodore's reset for exec below V36 (no ColdReboot), from the
   ColdReboot autodoc: in supervisor mode the start address of the
   Kickstart ROM (its size stands at $1000000-$14, the initial PC at
   offset 4) minus 2, the second RESET of the ROM's entry; RESET resets
   the hardware (the ROM overlay is back at 0), the JMP that the CPU has
   fetched with it goes there.  RESET and JMP must share a longword: of
   the two copies the one at a longword address is taken (a library's
   code is only word aligned in a program).  Does not return.  In
   assembler by nature (supervisor mode, RESET). */
void riamosfunclib_oldreboot(void) __attribute__((noreturn));
BLITZ_ASM_ROUTINE(riamosfunclib_oldreboot,
"   movea.l 4.w,a6\n"
"   lea     1f(pc),a5\n"
"   jsr     -30(a6)\n"                 /* Supervisor(a5) */
"1: lea     0x1000000,a0\n"
"   suba.l  -0x14(a0),a0\n"            /* the ROM's start */
"   movea.l 4(a0),a0\n"                /* its initial PC */
"   subq.l  #2,a0\n"                   /* the second RESET there */
"   lea     2f(pc),a1\n"
"   move.l  a1,d0\n"
"   btst    #1,d0\n"
"   beq.s   2f\n"
"   bra.s   3f\n"
"2: reset\n"
"   jmp     (a0)\n"
"   nop\n"
"3: reset\n"                           /* 2f + 6: at a longword if 2f is not */
"   jmp     (a0)");

/**
 * @brief Reboot: a cold reboot (exec ColdReboot); does not return.
 *
 * Fixed (#1145): below exec V36 (no ColdReboot) Commodore's reset routine
 * for older Kickstarts; the original called ColdReboot there, a crash on
 * Kickstart 1.x.
 */
static void BLITZ_ROUTINE reboot_c(void)
{
    if (SysBase->LibNode.lib_Version < 36)      /* fixed (#1145) */
        riamosfunclib_oldreboot();
    ColdReboot();
}

/**
 * @brief MemFree: the free public memory (AvailMem(MEMF_PUBLIC)).
 * @return d0: the bytes
 */
static ULONG BLITZ_ROUTINE memfree_c(void)
{
    return AvailMem(MEMF_PUBLIC);
}

/*
 * Short per-call commands as assembler entries without a thunk (speed:
 * a program calls them in its inner loops, tests/perf blist), in the
 * original's form unless said otherwise.  Each changes only the
 * registers named; the original changes the same or more (the library
 * test's KEEPS).  The bank tables and their size are reached
 * pc-relative.
 *
 * Start(bank) (d0): the address of a bank; Length(bank) (d0): its
 * length.  Result 0 for a free bank or a number outside 0..maxbanks-1.
 * Fixed (#484): the number is compared unsigned (the original compared
 * signed and read before the tables for a negative one).  Change d0, a0.
 *
 * BankLimit: maxbanks, the number of banks (50 at the start).  Changes
 * d0.
 *
 * FillMem address,length[,value] (d0, d1, d2.b; the form without a value
 * fills with 0): a number from 0 to maxbanks-1 is a bank, filled from its
 * start (nothing for a free bank); anything else is an address (fixed,
 * #484: the original compared signed, a negative number was a bank
 * before the tables).  Fixed (#492): nothing for a length of 0 or below;
 * the original filled 2^32 bytes for 0 (it tested the length only after
 * the first byte).  The original stores byte by byte (SUBQ.l/BNE); here
 * an odd first byte is stored alone, then longs of four copies of the
 * value (DBF, the count's upper word in an outer loop), then the last 0
 * to 3 bytes: the same bytes in memory.  Changes d0, d1, a0 (the
 * original also a6, and d2 in the form without a value).
 *
 * Min(a,b), Max(a,b) (d0, d1): the smaller or larger of two signed
 * longs.  Change d0.
 *
 * CopyByte/CopyWord/CopyLong sourceaddr,destaddr,n (d0, d1, d2): copies
 * n bytes, words or longs, ascending.  Result d0: 0 for n <= 0, else the
 * source (as the original leaves it).  Fixed (#492): nothing for a count
 * of 0 or below; the original copied 2^32 units for 0 (the count tested
 * after the first unit; TST.l d2 : BMI).  The original counts with
 * SUBQ.l/BNE, here DBF with the count's upper word in an outer loop.
 * Change d0 (only for n <= 0), d2, a0, a1.
 *
 * KeyCode: the raw keyboard byte of CIA-A SDR ($BFEC01), not decoded.
 * Timer: the CIA-A TOD counter (vertical blanks), high, mid, low byte
 * (the read of high latches it), the 24-bit count (a word function: its
 * low word).  Lisa: the Lisa (Denise) chip version, DENISEID ($DFF07C),
 * MOVE.w: the high word of d0 stays.  BlitterDone: -1 if the blitter is
 * idle, 0 if busy (one BTST of DMACONR's BBUSY, no Agnus wait).  They
 * change d0.  WaitBlitter: waits until the blitter is idle (DMACONR's
 * BBUSY); keeps every register.
 */
BLITZ_ASM_BLOCK(entries,
"   .globl  __start\n"
"__start:\n"
"   move.l  _startptr(pc),a0\n"
"   bra.s   1f\n"
"   .globl  __length\n"
"__length:\n"
"   move.l  _lenptr(pc),a0\n"
"1: cmp.l   _maxbanks(pc),d0\n"
"   bcc.s   2f\n"                           /* fixed (#484): unsigned */
"   asl.l   #2,d0\n"
"   move.l  0(a0,d0.l),d0\n"
"   rts\n"
"2: moveq   #0,d0\n"
"   rts\n"

"   .globl  __getbanklimit\n"
"__getbanklimit:\n"
"   move.l  _maxbanks(pc),d0\n"
"   rts\n"

"   .globl  __fillmemzeros\n"
"__fillmemzeros:\n"
"   move.l  d2,-(sp)\n"
"   moveq   #0,d2\n"
"   bsr.s   __fillmem\n"
"   move.l  (sp)+,d2\n"
"   rts\n"
"   .globl  __fillmem\n"
"__fillmem:\n"
"   cmp.l   _maxbanks(pc),d0\n"
"   bcc.s   1f\n"                           /* an address (fixed, #484) */
"   move.l  _startptr(pc),a0\n"
"   asl.l   #2,d0\n"
"   move.l  0(a0,d0.l),d0\n"
"   beq.s   9f\n"                           /* a free bank: nothing */
"1: tst.l   d1\n"
"   ble.s   9f\n"                           /* nothing (#492) */
"   move.l  d0,a0\n"
"   btst    #0,d0\n"
"   beq.s   2f\n"
"   move.b  d2,(a0)+\n"                     /* an odd first byte */
"   subq.l  #1,d1\n"
"   beq.s   9f\n"
"2: move.b  d2,d0\n"
"   lsl.w   #8,d0\n"
"   move.b  d2,d0\n"
"   swap    d0\n"
"   move.b  d2,d0\n"
"   lsl.w   #8,d0\n"
"   move.b  d2,d0\n"                        /* four copies of the value */
"   move.w  d1,-(sp)\n"                     /* the last 0 to 3 bytes */
"   lsr.l   #2,d1\n"
"   beq.s   5f\n"
"   subq.l  #1,d1\n"
"3: move.l  d0,(a0)+\n"
"   dbf     d1,3b\n"
"   swap    d1\n"                           /* the count's upper word */
"   subq.w  #1,d1\n"
"   bcs.s   5f\n"
"   swap    d1\n"                           /* d1.w = $ffff: 65536 more */
"   bra.s   3b\n"
"5: move.w  (sp)+,d1\n"
"   and.w   #3,d1\n"
"   bra.s   7f\n"
"6: move.b  d0,(a0)+\n"
"7: dbf     d1,6b\n"
"9: rts\n"

"   .globl  __min\n"
"__min:\n"
"   cmp.l   d0,d1\n"
"   bgt.s   1f\n"
"   move.l  d1,d0\n"
"1: rts\n"
"   .globl  __max\n"
"__max:\n"
"   cmp.l   d0,d1\n"
"   blt.s   1f\n"
"   move.l  d1,d0\n"
"1: rts\n"

"   .globl  __copybyte\n"
"__copybyte:\n"
"   move.l  d0,a0\n"
"   move.l  d1,a1\n"
"   tst.l   d2\n"
"   ble.s   8f\n"                           /* nothing (#492) */
"   subq.l  #1,d2\n"
"1: move.b  (a0)+,(a1)+\n"
"   dbf     d2,1b\n"
"   swap    d2\n"
"   subq.w  #1,d2\n"
"   bcs.s   9f\n"
"   swap    d2\n"
"   bra.s   1b\n"
"   .globl  __copyword\n"
"__copyword:\n"
"   move.l  d0,a0\n"
"   move.l  d1,a1\n"
"   tst.l   d2\n"
"   ble.s   8f\n"
"   subq.l  #1,d2\n"
"2: move.w  (a0)+,(a1)+\n"
"   dbf     d2,2b\n"
"   swap    d2\n"
"   subq.w  #1,d2\n"
"   bcs.s   9f\n"
"   swap    d2\n"
"   bra.s   2b\n"
"   .globl  __copylong\n"
"__copylong:\n"
"   move.l  d0,a0\n"
"   move.l  d1,a1\n"
"   tst.l   d2\n"
"   ble.s   8f\n"
"   subq.l  #1,d2\n"
"3: move.l  (a0)+,(a1)+\n"
"   dbf     d2,3b\n"
"   swap    d2\n"
"   subq.w  #1,d2\n"
"   bcs.s   9f\n"
"   swap    d2\n"
"   bra.s   3b\n"
"8: moveq   #0,d0\n"
"9: rts\n"

"   .globl  __keycode\n"
"__keycode:\n"
"   moveq   #0,d0\n"
"   move.b  0xbfec01,d0\n"
"   rts\n"
"   .globl  __timer\n"
"__timer:\n"
"   moveq   #0,d0\n"
"   move.b  0xbfea01,d0\n"
"   lsl.l   #8,d0\n"
"   move.b  0xbfe901,d0\n"
"   lsl.l   #8,d0\n"
"   move.b  0xbfe801,d0\n"
"   rts\n"
"   .globl  __lisa\n"
"__lisa:\n"
"   move.w  0xdff07c,d0\n"
"   rts\n"
"   .globl  __blitdone\n"
"__blitdone:\n"
"   btst    #6,0xdff002\n"
"   bne.s   1f\n"
"   moveq   #-1,d0\n"
"   rts\n"
"1: moveq   #0,d0\n"
"   rts\n"
"   .globl  __blitwait\n"
"__blitwait:\n"
"   btst    #6,0xdff002\n"
"   bne.s   __blitwait\n"
"   rts\n"
);

/**
 * @brief GTTagValue([tagvalue]): GadTools' tag base TAG_USER|$80000 (+
 * tagvalue in d0) - inline code, copied by the compiler.
 *
 * _gttags: the form with an argument (ADDI.l to d0), _gttags2: without.
 * @par Result
 * d0: the tag
 */
BLITZ_INLINE(riamosfunclib_gttags, "addi.l #0x80080000,d0");
BLITZ_INLINE(_gttags2, "move.l #0x80080000,d0");

/* the error check of BLoad: the original starts with an RTS - its Lock
   test of the file name and the runtime error "Unable to load file!"
   behind it are never reached (not ported).  Not a defect (#485): the
   check is switched off on purpose, BLoad reports a missing file with
   the result 0 (the manual: "-1 for success, or 0 for failure (not
   enough RAM, file does not exist)") */
static void BLITZ_ERRCHK bloadchk(void)
{
}

/* Registers: the original changes d0-d7, a0-a2 and a6 in places; the
   thunks keep d1/a0/a1 (statements d0 too), the C code d2-d7/a2-a6. */
BLITZ_THUNK(_cacheon, cacheon_c, "d1/a0-a1");
BLITZ_THUNK(_cacheoff, cacheoff_c, "d1/a0-a1");
BLITZ_THUNK(_reboot, reboot_c, "d0-d1/a0-a1");
BLITZ_THUNK(_makedir, makedir_c, "d1/a0-a1");
BLITZ_THUNK(_rename, rename_c, "d1/a0-a1");
BLITZ_THUNK(_memfree, memfree_c, "d1/a0-a1");
BLITZ_THUNK(_filesize, filesize_c, "d1/a0-a1");
BLITZ_THUNK(_bload4, bload4_c, "d1/a0-a1");
BLITZ_THUNK(_bload1, bload1_c, "d1/a0-a1");
BLITZ_THUNK(_bload0, bload0_c, "d1/a0-a1");
BLITZ_THUNK(_bload, bload_c, "d1/a0-a1");
BLITZ_THUNK(_bload2, bload2_c, "d1/a0-a1");
BLITZ_THUNK(_bsave2, bsave2_c, "d1/a0-a1");
BLITZ_THUNK(_bsave, bsave_c, "d1/a0-a1");
BLITZ_THUNK(_erase, erase_c, "d0-d1/a0-a1");
BLITZ_THUNK(_eraseall, eraseall_c, "d0-d1/a0-a1");
BLITZ_THUNK(_allocmem2, allocmem2_c, "d1/a0-a1");
BLITZ_THUNK(_allocmem1, allocmem1_c, "d1/a0-a1");
BLITZ_THUNK(riamosfunclib_allocmem, allocmem_c, "d1/a0-a1");
BLITZ_THUNK(_findfreebank, findfreebank_c, "d1/a0-a1");
BLITZ_THUNK(_nextbank0, nextbank0_c, "d1/a0-a1");
BLITZ_THUNK(riamosfunclib_finddev, finddev_c, "d1/a0-a1");
BLITZ_THUNK(_swapbank, swapbank_c, "d1/a0-a1");
BLITZ_THUNK(_getdevname, getdevname_c, "d1/a0-a1");
BLITZ_THUNK(_cd, cd_c, "d1/a0-a1");
BLITZ_THUNK(_banklimit, banklimit_c, "d1/a0-a1");
BLITZ_THUNK(_saveexec, saveexec_c, "d1/a0-a1");
BLITZ_THUNK(riamosfunclib_libinit, libinit_c, "d1/a0-a1");
BLITZ_THUNK(riamosfunclib_libfinit, libfinit_c, "d0-d1/a0-a1");
